// Ambient Treasure Grove — small, dependency-free DSP building blocks.
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace atg
{
constexpr float kPi    = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float midiToHz (float midi) { return 440.0f * std::pow (2.0f, (midi - 69.0f) / 12.0f); }
inline float dbToGain (float db)   { return std::pow (10.0f, db / 20.0f); }
inline float lerp (float a, float b, float t) { return a + (b - a) * t; }

//==============================================================================
struct Rng
{
    uint32_t s = 0x9E3779B9u;
    void seed (uint32_t v)            { s = v != 0 ? v : 0x9E3779B9u; }
    uint32_t next()                   { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni()                       { return (float) (next() >> 8) * (1.0f / 16777216.0f); } // [0,1)
    float range (float a, float b)    { return a + (b - a) * uni(); }
    float bi()                        { return uni() * 2.0f - 1.0f; }
    int   integer (int n)             { return n <= 1 ? 0 : (int) (next() % (uint32_t) n); }   // [0,n)
    bool  chance (float p)            { return uni() < p; }
};

//==============================================================================
struct SineTable
{
    static constexpr int N = 4096;
    float t[N + 1];
    SineTable() { for (int i = 0; i <= N; ++i) t[i] = std::sin (kTwoPi * (float) i / (float) N); }

    // phase in cycles (any real value)
    inline float operator() (float phase) const
    {
        const float p = phase - std::floor (phase);
        const float x = p * (float) N;
        const int   i = ((int) x) & (N - 1);
        const float f = x - (float) (int) x;
        return t[i] + (t[i + 1] - t[i]) * f;
    }
};

inline const SineTable& sine()
{
    static const SineTable table;
    return table;
}

//==============================================================================
// Topology-preserving state variable filter (Cytomic / Simper)
struct Svf
{
    float k = 1.0f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
    float ic1 = 0.0f, ic2 = 0.0f;

    void set (float fc, float q, float sr)
    {
        fc = std::clamp (fc, 10.0f, sr * 0.45f);
        const float g = std::tan (kPi * fc / sr);
        k  = 1.0f / std::max (0.05f, q);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    inline void tick (float v0, float& lp, float& bp)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        lp = v2;
        bp = v1;
    }

    inline float lowpass (float x)  { float l, b; tick (x, l, b); return l; }
    inline float bandpass (float x) { float l, b; tick (x, l, b); return b * k; } // unity peak gain
    inline float bandpassRaw (float x) { float l, b; tick (x, l, b); return b; }  // peak gain = Q
    inline float highpass (float x) { float l, b; tick (x, l, b); return x - k * b - l; }
    void reset() { ic1 = ic2 = 0.0f; }
};

//==============================================================================
struct OnePole
{
    float a = 1.0f, y = 0.0f;
    void setCutoff (float fc, float sr) { a = 1.0f - std::exp (-kTwoPi * fc / sr); }
    inline float lp (float x) { y += a * (x - y); return y; }
    inline float hp (float x) { y += a * (x - y); return x - y; }
    void reset() { y = 0.0f; }
};

//==============================================================================
struct Smoothed
{
    float current = 0.0f, coeff = 0.05f;
    void reset (float v) { current = v; }
    inline float next (float target) { current += coeff * (target - current); return current; }
};

//==============================================================================
inline float polyBlep (float t, float dt)
{
    if (t < dt)        { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

inline float blepSaw (float phase, float inc) { return 2.0f * phase - 1.0f - polyBlep (phase, inc); }

//==============================================================================
struct DelayLine
{
    std::vector<float> buf;
    int mask = 0, w = 0;

    void init (int minSize)
    {
        int n = 1;
        while (n < minSize) n <<= 1;
        buf.assign ((size_t) n, 0.0f);
        mask = n - 1;
        w = 0;
    }

    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    int size() const { return mask + 1; }

    inline void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }

    // d = samples ago (>= 1)
    inline float read (float d) const
    {
        float rp = (float) w - d;
        if (rp < 0.0f) rp += (float) (mask + 1);
        const int i = (int) rp;
        const float f = rp - (float) i;
        const float a = buf[(size_t) (i & mask)];
        const float b = buf[(size_t) ((i + 1) & mask)];
        return a + (b - a) * f;
    }

    inline float readInt (int d) const { return buf[(size_t) ((w - d) & mask)]; }
};

//==============================================================================
// Lock-free single-producer / single-consumer ring (audio -> UI)
template <typename T, int N>
struct SpscRing
{
    std::array<T, N> data {};
    std::atomic<int> readIdx { 0 }, writeIdx { 0 };

    bool push (const T& v)
    {
        const int wi = writeIdx.load (std::memory_order_relaxed);
        const int nw = (wi + 1) % N;
        if (nw == readIdx.load (std::memory_order_acquire)) return false;
        data[(size_t) wi] = v;
        writeIdx.store (nw, std::memory_order_release);
        return true;
    }

    bool pop (T& v)
    {
        const int ri = readIdx.load (std::memory_order_relaxed);
        if (ri == writeIdx.load (std::memory_order_acquire)) return false;
        v = data[(size_t) ri];
        readIdx.store ((ri + 1) % N, std::memory_order_release);
        return true;
    }
};

} // namespace atg
