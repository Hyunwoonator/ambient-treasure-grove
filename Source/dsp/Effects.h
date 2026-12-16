// Ambient Treasure Grove — "Glass FX" chain:
// light chorus -> ping-pong delay -> bright shimmer reverb -> high-shelf gloss -> soft limiter
#pragma once

#include "DspCore.h"

namespace atg
{
struct FxParams
{
    float chorusMix  = 0.3f;
    float chorusRate = 0.3f;   // Hz
    float delayMix   = 0.2f;
    float delayFb    = 0.4f;
    float delayTime  = 0.5f;   // seconds
    float revMix     = 0.4f;
    float revRt60    = 6.0f;   // seconds
    float revSize    = 1.0f;   // 0.7 .. 1.3
    float shimmer    = 0.2f;   // 0 .. 0.5 feedback into the tank
    float damping    = 8000.0f;
    float shelfDb    = 4.0f;
    float masterGain = 0.7f;
};

//==============================================================================
struct Chorus
{
    DelayLine l, r;
    float lfo = 0.0f, sr = 48000.0f;

    void prepare (float sampleRate) { sr = sampleRate; l.init ((int) (0.05f * sr)); r.init ((int) (0.05f * sr)); }
    void reset() { l.clear(); r.clear(); }

    inline void process (float& L, float& R, float mix, float rate)
    {
        lfo += rate / sr;
        if (lfo >= 1.0f) lfo -= 1.0f;
        const auto& s = sine();
        const float base = 0.011f * sr, depth = 0.0025f * sr;
        const float dL = base + depth * (0.5f + 0.5f * s (lfo));
        const float dR = base + depth * (0.5f + 0.5f * s (lfo + 0.25f));
        l.push (L);
        r.push (R);
        const float wl = l.read (dL), wr = r.read (dR);
        L = L * (1.0f - 0.35f * mix) + wr * 0.8f * mix; // cross-feed for glassy width
        R = R * (1.0f - 0.35f * mix) + wl * 0.8f * mix;
    }
};

//==============================================================================
struct PingPongDelay
{
    DelayLine l, r;
    OnePole lpL, lpR, hpL, hpR;
    float sr = 48000.0f, time = 24000.0f;

    void prepare (float sampleRate)
    {
        sr = sampleRate;
        l.init ((int) (2.1f * sr));
        r.init ((int) (2.1f * sr));
        lpL.setCutoff (5500.0f, sr); lpR.setCutoff (5500.0f, sr);
        hpL.setCutoff (180.0f, sr);  hpR.setCutoff (180.0f, sr);
        time = 0.5f * sr;
    }

    void reset() { l.clear(); r.clear(); lpL.reset(); lpR.reset(); hpL.reset(); hpR.reset(); }

    inline void process (float& L, float& R, float mix, float fb, float timeSec)
    {
        const float target = std::clamp (timeSec, 0.05f, 2.0f) * sr;
        time += 0.0002f * (target - time); // glide gently on tempo changes
        const float oL = l.read (time), oR = r.read (time);
        const float in = 0.5f * (L + R);
        l.push (in + fb * hpR.hp (lpR.lp (oR)));
        r.push (fb * hpL.hp (lpL.lp (oL)));
        L += mix * oL;
        R += mix * oR;
    }
};

//==============================================================================
// Octave-up granular pitch shifter (two crossfaded taps, Hann windows)
struct OctaveShifter
{
    DelayLine buf;
    float phase = 0.0f, window = 2048.0f;

    void prepare (float sr) { window = 0.07f * sr; buf.init ((int) (window * 2.0f + 8.0f)); phase = 0.0f; }
    void reset() { buf.clear(); }

    inline float process (float x)
    {
        buf.push (x);
        phase -= 1.0f / window;          // ratio 2 -> delay shrinks one sample per sample
        if (phase < 0.0f) phase += 1.0f;
        float p2 = phase + 0.5f;
        if (p2 >= 1.0f) p2 -= 1.0f;
        const auto& s = sine();
        const float g1 = 0.5f - 0.5f * s (phase + 0.25f);  // Hann (cos via shifted sine)
        const float g2 = 0.5f - 0.5f * s (p2 + 0.25f);
        return g1 * buf.read (2.0f + phase * window) + g2 * buf.read (2.0f + p2 * window);
    }
};

//==============================================================================
struct Allpass
{
    DelayLine d;
    int len = 100;
    float g = 0.6f;
    void prepare (int lengthSamples, float gain) { len = std::max (1, lengthSamples); g = gain; d.init (len + 2); }
    void reset() { d.clear(); }
    inline float process (float x)
    {
        const float vd = d.readInt (len);
        const float v  = x + g * vd;
        d.push (v);
        return vd - g * v;
    }
};

//==============================================================================
// 8-line FDN with a shimmer (octave-up) feedback path
struct ShimmerReverb
{
    static constexpr int N = 8;
    DelayLine lines[N];
    float baseLen[N] {}, gains[N] {}, dampState[N] {};
    float dampA = 0.5f, sr = 48000.0f;
    Allpass diff[4];
    OctaveShifter shifter;
    OnePole shimHp, shimLp;
    float shimSample = 0.0f;
    float modPh[2] { 0.0f, 0.37f };
    float curRt = -1.0f, curSize = -1.0f, curDamp = -1.0f;

    void prepare (float sampleRate)
    {
        sr = sampleRate;
        const float ms[N] = { 31.3f, 37.9f, 41.3f, 47.1f, 53.9f, 61.7f, 67.3f, 79.1f };
        for (int i = 0; i < N; ++i)
        {
            baseLen[i] = ms[i] * 0.001f * sr;
            lines[i].init ((int) (baseLen[i] * 1.45f + 0.004f * sr + 8.0f));
        }
        const float apMs[4] = { 4.7f, 3.6f, 12.7f, 9.3f };
        for (int i = 0; i < 4; ++i) diff[i].prepare ((int) (apMs[i] * 0.001f * sr), 0.62f);
        shifter.prepare (sr);
        shimHp.setCutoff (350.0f, sr);
        shimLp.setCutoff (9000.0f, sr);
        curRt = curSize = curDamp = -1.0f;
        reset();
    }

    void reset()
    {
        for (auto& l : lines) l.clear();
        for (auto& d : diff) d.reset();
        for (auto& s : dampState) s = 0.0f;
        shifter.reset();
        shimHp.reset(); shimLp.reset();
        shimSample = 0.0f;
    }

    void update (float rt60, float size, float damping)
    {
        if (std::abs (rt60 - curRt) < 0.01f && std::abs (size - curSize) < 0.001f && std::abs (damping - curDamp) < 1.0f)
            return;
        curRt = rt60; curSize = size; curDamp = damping;
        for (int i = 0; i < N; ++i)
        {
            const float lenSec = baseLen[i] * size / sr;
            gains[i] = std::pow (10.0f, -3.0f * lenSec / std::max (0.3f, rt60));
        }
        dampA = 1.0f - std::exp (-kTwoPi * damping / sr);
    }

    inline void process (float inL, float inR, float& outL, float& outR, float shimmer, float size)
    {
        float in = 0.5f * (inL + inR) + shimmer * shimSample;
        for (auto& d : diff) in = d.process (in);

        const auto& s = sine();
        modPh[0] += 0.13f / sr; if (modPh[0] >= 1.0f) modPh[0] -= 1.0f;
        modPh[1] += 0.21f / sr; if (modPh[1] >= 1.0f) modPh[1] -= 1.0f;
        const float modDepth = 0.0012f * sr;

        float o[N];
        float sum = 0.0f;
        for (int i = 0; i < N; ++i)
        {
            float len = baseLen[i] * size;
            if (i == 1) len += modDepth * (1.0f + s (modPh[0]));
            if (i == 6) len += modDepth * (1.0f + s (modPh[1]));
            o[i] = lines[i].read (len);
            sum += o[i];
        }
        sum *= 2.0f / (float) N; // Householder reflection

        static constexpr float inSign[N] = { 1, -1, 1, -1, 1, -1, 1, -1 };
        for (int i = 0; i < N; ++i)
        {
            const float f = o[i] - sum;
            dampState[i] += dampA * (f - dampState[i]);
            lines[i].push (dampState[i] * gains[i] + in * inSign[i] * 0.35f);
        }

        outL = 0.5f * (o[0] - o[2] + o[4] - o[6] + 0.5f * o[1]);
        outR = 0.5f * (o[1] - o[3] + o[5] - o[7] + 0.5f * o[2]);

        // shimmer: octave-up copy of the tail, fed back into the tank
        float sh = shifter.process (shimLp.lp (shimHp.hp (0.5f * (outL + outR))));
        shimSample = sh / (1.0f + std::abs (sh)); // gentle safety saturation
    }
};

//==============================================================================
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1[2] {}, z2[2] {};

    void setHighShelf (float f0, float gainDb, float sr)
    {
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w0 = kTwoPi * f0 / sr;
        const float c = std::cos (w0), sn = std::sin (w0);
        const float alpha = sn / 2.0f * std::sqrt (2.0f);
        const float sA = 2.0f * std::sqrt (A) * alpha;
        const float a0 = (A + 1) - (A - 1) * c + sA;
        b0 = A * ((A + 1) + (A - 1) * c + sA) / a0;
        b1 = -2.0f * A * ((A - 1) + (A + 1) * c) / a0;
        b2 = A * ((A + 1) + (A - 1) * c - sA) / a0;
        a1 = 2.0f * ((A - 1) - (A + 1) * c) / a0;
        a2 = ((A + 1) - (A - 1) * c - sA) / a0;
    }

    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0.0f; }

    inline float process (float x, int ch)
    {
        const float y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return y;
    }
};

//==============================================================================
inline float softLimit (float x)
{
    const float a = std::abs (x);
    if (a < 0.85f) return x;
    const float over = (a - 0.85f) / 0.15f;
    const float y = 0.85f + 0.15f * std::tanh (over);
    return x < 0.0f ? -y : y;
}

//==============================================================================
struct FxChain
{
    Chorus chorus;
    PingPongDelay delay;
    ShimmerReverb reverb;
    Biquad shelf;
    OnePole dcL, dcR;
    float sr = 48000.0f, curShelf = -100.0f;
    Smoothed sRevMix, sDelayMix, sChorusMix, sShimmer, sMaster, sSize;

    void prepare (float sampleRate)
    {
        sr = sampleRate;
        chorus.prepare (sr);
        delay.prepare (sr);
        reverb.prepare (sr);
        dcL.setCutoff (18.0f, sr);
        dcR.setCutoff (18.0f, sr);
        curShelf = -100.0f;
        for (auto* s : { &sRevMix, &sDelayMix, &sChorusMix, &sShimmer, &sMaster, &sSize })
            s->coeff = 0.08f;
        sRevMix.reset (0.4f); sDelayMix.reset (0.2f); sChorusMix.reset (0.3f);
        sShimmer.reset (0.0f); sMaster.reset (0.0f); sSize.reset (1.0f);
        shelf.reset();
    }

    void reset() { chorus.reset(); delay.reset(); reverb.reset(); shelf.reset(); dcL.reset(); dcR.reset(); }

    // main bus gets chorus + delay; nature bus (water / birds) only gets reverb.
    void process (const float* mainL, const float* mainR, const float* natL, const float* natR,
                  float* outL, float* outR, int n, const FxParams& p)
    {
        if (std::abs (p.shelfDb - curShelf) > 0.02f)
        {
            curShelf = p.shelfDb;
            shelf.setHighShelf (5200.0f, curShelf, sr);
        }
        const float size = sSize.next (p.revSize);
        reverb.update (p.revRt60, size, p.damping);
        const float revMix = sRevMix.next (p.revMix);
        const float dMix   = sDelayMix.next (p.delayMix);
        const float cMix   = sChorusMix.next (p.chorusMix);
        const float shim   = sShimmer.next (p.shimmer);
        const float master = sMaster.next (p.masterGain);

        for (int i = 0; i < n; ++i)
        {
            float L = mainL[i], R = mainR[i];
            chorus.process (L, R, cMix, p.chorusRate);
            delay.process (L, R, dMix, p.delayFb, p.delayTime);

            const float nL = natL[i], nR = natR[i];
            float wL, wR;
            reverb.process (L + 0.6f * nL, R + 0.6f * nR, wL, wR, shim, size);

            const float dry = 1.0f - 0.45f * revMix;
            float yL = (L + nL) * dry + wL * revMix * 0.9f;
            float yR = (R + nR) * dry + wR * revMix * 0.9f;

            yL = shelf.process (yL, 0);
            yR = shelf.process (yR, 1);
            yL = dcL.hp (yL);
            yR = dcR.hp (yR);

            outL[i] = softLimit (yL * master);
            outR[i] = softLimit (yR * master);
        }
    }
};

} // namespace atg
