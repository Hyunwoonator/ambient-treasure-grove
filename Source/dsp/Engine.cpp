// Ambient Treasure Grove — generative engine implementation.
#include "Engine.h"

namespace atg
{
namespace
{
inline float noiseBi (uint32_t& s)
{
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return (float) (s >> 8) * (2.0f / 16777216.0f) - 1.0f;
}

inline void panGains (float pan, float amp, float& gL, float& gR)
{
    const float a = (std::clamp (pan, -1.0f, 1.0f) + 1.0f) * (kPi * 0.25f);
    gL = amp * std::cos (a);
    gR = amp * std::sin (a);
}

inline float hzToMidi (float hz) { return 69.0f + 12.0f * std::log2 (std::max (1.0f, hz) / 440.0f); }

struct ChordDef { int offset; int type; float weight; };

// Sunny chords only: maj7 / add9 / sus2 built on scale degrees that keep every tone diatonic.
constexpr ChordDef majorChords[] = {
    { 0, ChordMaj7, 3.0f }, { 0, ChordAdd9, 2.5f }, { 0, ChordSus2, 1.2f },
    { 5, ChordMaj7, 2.5f }, { 5, ChordAdd9, 2.0f }, { 7, ChordSus2, 1.5f },
    { 7, ChordAdd9, 1.2f }, { 2, ChordSus2, 1.0f }, { 9, ChordSus2, 1.0f },
};
constexpr ChordDef lydianChords[] = {
    { 0, ChordMaj7, 3.0f }, { 0, ChordAdd9, 2.5f }, { 0, ChordSus2, 1.0f },
    { 2, ChordAdd9, 2.5f }, { 2, ChordSus2, 1.2f }, { 7, ChordMaj7, 2.0f },
    { 7, ChordAdd9, 1.2f }, { 9, ChordSus2, 0.8f }, { 4, ChordSus2, 0.8f },
};
constexpr int kNumChordDefs = 9;
constexpr int chordIntervals[3][4] = { { 0, 4, 7, 11 }, { 0, 4, 7, 14 }, { 0, 2, 7, -1 } };

constexpr int majorScale[7]  = { 0, 2, 4, 5, 7, 9, 11 };
constexpr int lydianScale[7] = { 0, 2, 4, 6, 7, 9, 11 };

Inst melodyInst (int type)
{
    switch (type)
    {
        case MelAquaGlock:      return Inst::AquaGlock;
        case MelBambooMarimba:  return Inst::Marimba;
        case MelDewdropKalimba: return Inst::Kalimba;
        case MelCoralSteel:     return Inst::Steel;
        case MelBreezeHarp:     return Inst::Harp;
        default:                return Inst::AeroKeys;
    }
}

void melodyRange (int type, int& lo, int& hi)
{
    switch (type)
    {
        case MelAquaGlock:      lo = 79; hi = 98; break;
        case MelBambooMarimba:  lo = 48; hi = 76; break;
        case MelDewdropKalimba: lo = 62; hi = 86; break;
        case MelCoralSteel:     lo = 58; hi = 82; break;
        case MelBreezeHarp:     lo = 50; hi = 84; break;
        default:                lo = 52; hi = 79; break;
    }
}
} // namespace

//==============================================================================
Engine::Engine() { rng.seed (0xA17C0DEu); }

void Engine::prepare (double sampleRate)
{
    sr = (float) sampleRate;
    fx.prepare (sr);
    for (int ch = 0; ch < 2; ++ch)
    {
        rushLp[ch].setCutoff (900.0f, sr);
        breezeLp[ch].setCutoff (420.0f, sr);
        breezeLp2[ch].setCutoff (650.0f, sr);
        for (int b = 0; b < 3; ++b)
        {
            brookTarget[ch][b] = brookCur[ch][b] = rng.range (400.0f, 2400.0f);
            brookBp[ch][b].set (brookCur[ch][b], 9.0f, sr);
        }
    }
    for (auto* s : { &sPad, &sBrook, &sBreeze }) s->coeff = 0.03f;
    reset();
}

void Engine::reset()
{
    for (auto& v : voices) v.active = false;
    for (auto& p : pads)   p.active = false;
    for (auto& s : sched)  s.used = false;
    now = 0.0;
    curRoot = curScale = curPadType = -1;
    chordPending = true;
    wasActive = false;
    lastChordIndex = -1;
    seqStep = -1; lastMode = -1; curMelodyType = -1;
    wasHostPlaying = false;
    padNoteCount = 0;
    faucetNext[0] = 0.6; faucetNext[1] = 1.9;
    for (auto& row : brookBp) for (auto& f : row) f.reset();
    sPad.reset (0.0f); sBrook.reset (0.0f); sBreeze.reset (0.0f);
    fx.reset();
    allNotesOff();
}

//==============================================================================
void Engine::noteOn (int note, float velocity)
{
    if (note < 0 || note > 127) return;
    if (! held[note]) { held[note] = true; ++heldCount; }
    playInstrument (melodyInst (params.melodyType), (float) note, std::max (0.2f, velocity), 0.0f,
                    std::max (0.35f, params.melodyLevel), LayerMelody);
    pushVis (LayerMelody, (float) note, 0.0f, velocity);
}

void Engine::noteOff (int note)
{
    if (note < 0 || note > 127) return;
    if (held[note]) { held[note] = false; --heldCount; }
}

void Engine::allNotesOff()
{
    for (auto& h : held) h = false;
    heldCount = 0;
}

//==============================================================================
void Engine::render (float* outL, float* outR, int numSamples)
{
    int pos = 0;
    while (pos < numSamples)
    {
        const int n = std::min (kSub, numSamples - pos);
        subOffset = pos;
        controlTick (n);

        std::fill (mainL, mainL + n, 0.0f); std::fill (mainR, mainR + n, 0.0f);
        std::fill (natL, natL + n, 0.0f);   std::fill (natR, natR + n, 0.0f);

        renderPads (n);
        renderVoices (n);
        renderBeds (n);

        FxParams fp;
        const auto& p = params;
        fp.chorusMix  = p.chorus * 0.8f;
        fp.chorusRate = 0.15f + 0.6f * p.motion;
        fp.delayMix   = p.delay * 0.45f;
        fp.delayFb    = 0.25f + 0.45f * p.space;
        fp.delayTime  = (float) (60.0 / std::clamp (p.bpm, 40.0, 240.0) * 0.75); // dotted eighth
        if (fp.delayTime < 0.25f) fp.delayTime *= 2.0f;
        fp.revMix     = 0.2f + 0.55f * p.space;
        fp.revRt60    = 2.5f + 12.0f * p.space;
        fp.revSize    = 0.75f + 0.5f * p.space;
        fp.shimmer    = p.shimmer * (0.15f + 0.85f * p.gloss) * 0.42f;
        fp.damping    = 4000.0f + 9000.0f * p.gloss;
        fp.shelfDb    = p.gloss * 9.0f;
        fp.masterGain = dbToGain (p.masterDb);

        fx.process (mainL, mainR, natL, natR, outL + pos, outR + pos, n, fp);

        float peak = 0.0f;
        for (int i = 0; i < n; ++i)
            peak = std::max (peak, std::max (std::abs (outL[pos + i]), std::abs (outR[pos + i])));
        levelFollower = std::max (peak, levelFollower * 0.995f);
        pos += n;
    }
    outputLevel.store (levelFollower, std::memory_order_relaxed);
}

//==============================================================================
void Engine::controlTick (int n)
{
    const float dt = (float) n / sr;
    now += dt;
    const auto& p = params;

    const bool active = p.freeRun || heldCount > 0;
    int root = std::clamp (p.key, 0, 11);
    if (! p.freeRun && heldCount > 0)
        for (int i = 0; i < 128; ++i)
            if (held[i]) { root = i % 12; break; }

    if (root != curRoot || p.scale != curScale)
    {
        curRoot = root;
        curScale = std::clamp (p.scale, 0, 1);
        buildScale();
        chordPending = true;
    }

    if (active && ! wasActive) chordPending = true;
    if (! active && wasActive) releaseAllPads();
    wasActive = active;

    isGenerating.store (active, std::memory_order_relaxed);
    displayRoot.store (curRoot, std::memory_order_relaxed);
    displayScale.store (curScale, std::memory_order_relaxed);

    runScheduled();
    if (! active) return;

    if (p.padType != curPadType)
    {
        curPadType = std::clamp (p.padType, 0, NumPadTypes - 1);
        if (! chordPending && padNoteCount > 0) { releaseAllPads(); startPads(); }
    }

    updateProgression();

    if (p.melodyType != curMelodyType)
    {
        const bool first = curMelodyType < 0;
        curMelodyType = p.melodyType;
        if (! first) melodyPreview(); // audition the newly chosen voice straight away
    }

    spawnRandomEvents (dt);
}

void Engine::buildScale()
{
    const int* s = curScale == 1 ? lydianScale : majorScale;
    for (int i = 0; i < 7; ++i) scalePcs[i] = s[i];
}

int Engine::degreeToMidi (int degree) const
{
    degree = std::max (0, degree);
    return 12 + curRoot + 12 * (degree / 7) + scalePcs[degree % 7];
}

int Engine::midiToNearestDegree (int midi) const
{
    int best = 0, bestDist = 1000;
    for (int d = 0; d < 70; ++d)
    {
        const int dist = std::abs (degreeToMidi (d) - midi);
        if (dist < bestDist) { bestDist = dist; best = d; }
    }
    return best;
}

bool Engine::isChordTone (int midi) const
{
    const int pc = midi % 12;
    for (int i = 0; i < chordSize; ++i)
        if (chordPcs[i] == pc) return true;
    return false;
}

int Engine::randomChordToneInRange (int lo, int hi)
{
    int found[40]; int count = 0;
    for (int m = lo; m <= hi && count < 40; ++m)
        if (isChordTone (m)) found[count++] = m;
    return count > 0 ? found[rng.integer (count)] : lo;
}

int Engine::randomScaleToneInRange (int lo, int hi, bool pentatonic)
{
    int found[48]; int count = 0;
    for (int d = 0; d < 70 && count < 48; ++d)
    {
        const int idx = d % 7;
        if (pentatonic && (idx == 3 || idx == 6)) continue;
        const int m = degreeToMidi (d);
        if (m >= lo && m <= hi) found[count++] = m;
    }
    return count > 0 ? found[rng.integer (count)] : lo;
}

//==============================================================================
void Engine::chordInfo (int scale, int index, int& offset, int& type)
{
    const ChordDef* defs = scale == 1 ? lydianChords : majorChords;
    const auto& d = defs[std::clamp (index, 0, kNumChordDefs - 1)];
    offset = d.offset;
    type = d.type;
}

const char* Engine::chordSuffix (int type)
{
    return type == ChordMaj7 ? "maj7" : type == ChordAdd9 ? "add9" : "sus2";
}

int Engine::pickDriftChord()
{
    const ChordDef* defs = curScale == 1 ? lydianChords : majorChords;
    float w[kNumChordDefs];
    float total = 0.0f;
    for (int i = 0; i < kNumChordDefs; ++i)
    {
        w[i] = defs[i].weight;
        if (i == lastChordIndex) w[i] = 0.0f;
        if (defs[i].offset == 0 && chordsSinceTonic >= 3) w[i] *= 4.0f;
        if (lastChordIndex < 0 && defs[i].offset != 0) w[i] = 0.0f; // always open on the tonic
        total += w[i];
    }
    float r = rng.uni() * total;
    for (int i = 0; i < kNumChordDefs; ++i) { r -= w[i]; if (r <= 0.0f) return i; }
    return 0;
}

void Engine::updateProgression()
{
    const auto& p = params;
    const int mode = std::clamp (p.progMode, 0, 2);
    if (mode != lastMode)
    {
        if (mode == ProgSequence) seqStep = -1; // restart the loop from step 1
        lastMode = mode;
    }

    if (mode == ProgDrift)
    {
        displayStep.store (-1, std::memory_order_relaxed);
        if (chordPending || now >= nextChordTime)
        {
            applyChord (pickDriftChord());
            nextChordTime = now + lerp (26.0f, 7.0f, p.motion) * rng.range (0.8f, 1.25f);
        }
        return;
    }

    if (mode == ProgHold)
    {
        displayStep.store (-1, std::memory_order_relaxed);
        if (chordPending) applyChord (lastChordIndex >= 0 ? lastChordIndex : 0);
        return;
    }

    // Sequence: loop the non-skipped steps
    int active[4];
    int na = 0;
    for (int i = 0; i < 4; ++i)
        if (p.steps[i] >= 0 && p.steps[i] < kNumChordChoices) active[na++] = i;

    if (na == 0)
    {
        displayStep.store (-1, std::memory_order_relaxed);
        if (chordPending) applyChord (0);
        return;
    }

    static constexpr double barsTable[] = { 1.0, 2.0, 4.0, 8.0, 16.0 };
    const double beats = 4.0 * barsTable[std::clamp (p.chordLength, 0, 4)];
    const double bpm = std::clamp (p.bpm, 30.0, 300.0);
    const double chordSeconds = beats * 60.0 / bpm;

    int idx;
    if (p.hostPlaying)
    {
        // lock to the song position so chords land on Logic's bar lines
        const double ppqNow = p.ppq + (double) subOffset / sr * bpm / 60.0;
        const long long slot = (long long) std::floor (ppqNow / beats);
        idx = (int) (((slot % na) + na) % na);
    }
    else
    {
        if (wasHostPlaying) nextChordTime = now + chordSeconds; // transport just stopped: keep the current chord a while
        if (seqStep < 0)                idx = 0;
        else if (now >= nextChordTime)  idx = (seqStep + 1) % na;
        else                            idx = seqStep % na;
    }
    wasHostPlaying = p.hostPlaying;

    const int chord = p.steps[active[idx]];
    if (idx != seqStep || chord != lastChordIndex || chordPending)
    {
        const bool stepChanged = idx != seqStep;
        seqStep = idx;
        applyChord (chord);
        if (stepChanged || ! p.hostPlaying) nextChordTime = now + chordSeconds;
    }
    displayStep.store (active[idx], std::memory_order_relaxed);
}

void Engine::applyChord (int index)
{
    index = std::clamp (index, 0, kNumChordDefs - 1);
    // the same chord again (e.g. repeated sequence step): let the pads sustain
    if (index == lastChordIndex && ! chordPending && padNoteCount > 0) return;

    const ChordDef* defs = curScale == 1 ? lydianChords : majorChords;
    lastChordIndex = index;
    chordRootOffset = defs[index].offset;
    chordType = defs[index].type;
    chordsSinceTonic = chordRootOffset == 0 ? 0 : chordsSinceTonic + 1;
    chordSize = chordType == ChordSus2 ? 3 : 4;

    const int chordRootPc = (curRoot + chordRootOffset) % 12;
    for (int i = 0; i < chordSize; ++i)
        chordPcs[i] = (chordRootPc + chordIntervals[chordType][i]) % 12;

    // Voicing: bass root, closed cluster in a fixed window (smooth voice-leading), optional top doubling.
    int bass = 48 + chordRootPc;
    if (bass > 55) bass -= 12;
    padNoteCount = 0;
    padNotes[padNoteCount++] = bass;
    for (int i = 1; i < chordSize; ++i)
    {
        const int pc = chordPcs[i];
        padNotes[padNoteCount++] = 57 + ((pc - 57 % 12) % 12 + 12) % 12;
    }
    if (chordType == ChordSus2)
        padNotes[padNoteCount++] = 57 + ((chordRootPc - 57 % 12) % 12 + 12) % 12;
    if (params.density > 0.55f)
        padNotes[padNoteCount++] = 69 + ((chordPcs[1] - 69 % 12) % 12 + 12) % 12;

    chordPending = false;

    displayChordRoot.store (chordRootPc, std::memory_order_relaxed);
    displayChordType.store (chordType, std::memory_order_relaxed);

    releaseAllPads();
    startPads();
    pushVis (LayerPad, (float) bass + 12.0f, 0.0f, 1.0f);

    if (params.chimes > 0.01f && rng.chance (0.15f + 0.45f * params.motion)) harpGliss();
    if (params.sparkle > 0.01f && rng.chance (params.sparkle * (0.15f + 0.6f * params.gloss)))
        playSwoosh (params.sparkle, rng.range (2.5f, 4.0f));
}

void Engine::startPads()
{
    const auto& p = params;
    const float attack = lerp (4.5f, 1.6f, p.motion);
    const float spread = 0.6f + 0.6f * p.motion;

    for (int k = 0; k < padNoteCount; ++k)
    {
        PadVoice* v = nullptr;
        for (auto& pv : pads) if (! pv.active) { v = &pv; break; }
        if (v == nullptr)
        {
            float lowest = 10.0f;
            for (auto& pv : pads)
                if (pv.releasing && pv.env < lowest) { lowest = pv.env; v = &pv; }
            if (v == nullptr) return;
        }

        *v = PadVoice();
        v->active = true;
        v->type = curPadType < 0 ? 0 : curPadType;
        v->midi = padNotes[k];
        v->freq = midiToHz ((float) v->midi);
        v->noise = rng.next() | 1u;
        v->attRate = 1.0f - std::exp (-1.0f / (attack * 0.33f * sr));
        v->lfoPh = rng.uni();
        v->lfoInc = rng.range (0.04f, 0.12f) * (0.5f + 1.5f * p.motion) / sr;
        v->vibPh = rng.uni();
        v->vibInc = rng.range (4.5f, 5.5f) / sr;

        const float pan = k == 0 ? 0.0f : (k % 2 == 1 ? -1.0f : 1.0f) * rng.range (0.15f, 0.45f) * spread;
        panGains (pan, 1.0f, v->gL, v->gR);

        const float f = v->freq;
        auto cents = [] (float c) { return std::pow (2.0f, c / 1200.0f); };
        float ratios[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
        switch (v->type)
        {
            case PadSkylineChoir:  ratios[0] = 1.0f; ratios[1] = cents (8.0f); ratios[2] = cents (-7.0f); ratios[3] = 1.0f; break;
            case PadAuroraGlass:   ratios[0] = 1.0f; ratios[1] = 1.0035f; ratios[2] = 2.0f * cents (2.0f); ratios[3] = 4.0f; break;
            case PadBubbleLounge:  ratios[0] = 1.0f; ratios[1] = 1.0f; ratios[2] = 0.5f; ratios[3] = 1.002f; break;
            case PadCirrusStrings: ratios[0] = cents (-11.0f); ratios[1] = cents (-4.0f); ratios[2] = cents (5.0f); ratios[3] = cents (12.0f); break;
            case PadVistaHaze:     ratios[0] = 1.0f; ratios[1] = 3.0f; ratios[2] = 1.0f; ratios[3] = 1.0f; break;
            case PadLagoonSwell:   ratios[0] = 1.0f; ratios[1] = cents (7.0f); ratios[2] = 0.5f; ratios[3] = 1.0f; break;
            default: break;
        }
        for (int i = 0; i < 4; ++i)
        {
            v->inc[i] = std::min (0.45f, f * ratios[i] / sr);
            v->ph[i] = rng.uni();
        }
        if (v->type == PadVistaHaze)
        {
            v->f1.set (f, 30.0f, sr);
            v->f2.set (f * 2.0f, 30.0f, sr);
        }
    }
}

void Engine::releaseAllPads()
{
    const float relSec = lerp (7.0f, 3.5f, params.motion);
    const float relMul = std::exp (std::log (0.0001f) / (relSec * sr));
    for (auto& v : pads)
        if (v.active && ! v.releasing) { v.releasing = true; v.relMul = relMul; }
}

//==============================================================================
Voice* Engine::allocVoice()
{
    Voice* best = nullptr;
    for (auto& v : voices) if (! v.active) { best = &v; break; }
    if (best == nullptr)
    {
        int oldest = -1;
        for (auto& v : voices) if (v.age > oldest) { oldest = v.age; best = &v; }
    }
    if (best != nullptr) *best = Voice();
    return best;
}

void Engine::playInstrument (Inst inst, float midi, float vel, float pan, float level, uint8_t layer)
{
    if (level <= 0.0001f) return;
    const float f = midiToHz (midi);
    if (f > sr * 0.42f) return;

    PartialSpec ps[Voice::MaxPartials];
    int np = 0;
    float attack = 0.002f, base = 0.15f;
    bool fm = false;
    float fmRatio = 1.0f, fmIdxRad = 0.0f, fmTau = 0.1f;
    // character: noise transient (ratio of f, Q, gain, decay), strike pitch-drop, auto-pan tremolo
    float clickRatio = 0.0f, clickQ = 1.0f, clickGain = 0.0f, clickTau = 0.005f;
    float pitchDrop = 0.0f, pitchDropTau = 0.03f;
    float tremRate = 0.0f, tremDepth = 0.0f;
    auto add = [&] (float r, float g, float t) { if (np < Voice::MaxPartials) ps[np++] = { r, g, t }; };

    switch (inst)
    {
        case Inst::AeroKeys:   // DX7-style FM electric piano: velocity "bark", warm body, stereo auto-pan tremolo
            add (1.0f, 1.0f, 3.0f); add (1.0025f, 0.5f, 2.6f); add (2.0f, 0.16f, 1.2f); add (3.0f, 0.05f, 0.6f); add (14.0f, 0.035f, 0.03f);
            fm = true; fmRatio = 1.0f; fmIdxRad = 2.0f * (0.4f + 0.8f * vel); fmTau = 0.45f;
            tremRate = 4.2f; tremDepth = 0.45f;
            attack = 0.003f; base = 0.72f; break;
        case Inst::AquaGlock:  // bright metal bar with a hard tick, long ring
            add (1.0f, 1.0f, 2.6f); add (2.76f, 0.38f, 1.0f); add (5.4f, 0.16f, 0.35f); add (8.93f, 0.05f, 0.12f);
            clickRatio = 8.0f; clickQ = 1.5f; clickGain = 0.12f; clickTau = 0.004f;
            attack = 0.0008f; base = 0.62f; break;
        case Inst::Marimba:    // short, woody: mallet thunk, quick 4th-partial decay
            add (1.0f, 1.0f, 0.6f); add (4.0f, 0.22f, 0.09f); add (10.0f, 0.04f, 0.025f);
            clickRatio = 2.5f; clickQ = 2.0f; clickGain = 0.55f; clickTau = 0.012f;
            attack = 0.0008f; base = 0.9f; break;
        case Inst::Kalimba:    // thumb tine: buzzy pluck, slight pitch settle
            add (1.0f, 1.0f, 1.3f); add (5.9f, 0.28f, 0.09f); add (2.0f, 0.06f, 0.4f);
            fm = true; fmRatio = 1.0f; fmIdxRad = 1.1f; fmTau = 0.02f;
            clickRatio = 6.0f; clickQ = 4.0f; clickGain = 0.3f; clickTau = 0.02f;
            pitchDrop = 0.012f; pitchDropTau = 0.03f;
            attack = 0.001f; base = 0.68f; break;
        case Inst::Steel:      // steel pan: strong octave + 3rd harmonic, honky FM, pitch drop on the strike
            add (1.0f, 1.0f, 1.2f); add (2.0f, 0.75f, 0.9f); add (3.0f, 0.35f, 0.5f); add (4.95f, 0.1f, 0.2f);
            fm = true; fmRatio = 2.0f; fmIdxRad = 1.4f; fmTau = 0.12f;
            clickRatio = 4.0f; clickQ = 2.0f; clickGain = 0.15f; clickTau = 0.006f;
            pitchDrop = 0.035f; pitchDropTau = 0.04f;
            attack = 0.001f; base = 0.82f; break;
        case Inst::Harp:       // plucked string: full harmonic series, bright pluck noise
            add (1.0f, 1.0f, 2.6f); add (2.0f, 0.5f, 1.6f); add (3.0f, 0.3f, 1.0f); add (4.0f, 0.18f, 0.6f); add (5.0f, 0.1f, 0.4f); add (6.0f, 0.06f, 0.25f);
            clickRatio = 6.0f; clickQ = 1.0f; clickGain = 0.2f; clickTau = 0.003f;
            attack = 0.002f; base = 0.62f; break;
        case Inst::CrystalBell:
            add (1.0f, 1.0f, 4.0f); add (2.0f, 0.22f, 2.4f); add (4.07f, 0.12f, 1.0f); add (6.8f, 0.05f, 0.45f);
            fm = true; fmRatio = 3.5f; fmIdxRad = 1.0f + 1.4f * params.gloss; fmTau = 0.5f;
            attack = 0.002f; base = 0.3f; break;
        case Inst::WindChime:
            add (1.0f, 1.0f, 5.0f); add (2.76f, 0.5f, 3.0f); add (5.40f, 0.25f, 1.6f); add (8.93f, 0.12f, 0.9f);
            attack = 0.0015f; base = 0.22f; break;
        case Inst::Twinkle:
            add (1.0f, 1.0f, 0.45f); add (2.0f, 0.18f, 0.18f);
            fm = true; fmRatio = 1.5f; fmIdxRad = 0.9f; fmTau = 0.04f;
            attack = 0.001f; base = 0.17f; break;
    }

    Voice* v = allocVoice();
    if (v == nullptr) return;

    const float pitchTau = std::clamp (std::pow (440.0f / f, 0.3f), 0.45f, 1.6f);
    float sumG = 0.0f;
    for (int k = 0; k < np; ++k) sumG += ps[k].gain;

    float maxTau = 0.0f;
    int used = 0;
    for (int k = 0; k < np; ++k)
    {
        if (ps[k].ratio * f > sr * 0.45f) continue;
        const float tau = ps[k].tau * pitchTau;
        v->ph[used]   = 0.0f;
        v->inc[used]  = ps[k].ratio * f / sr;
        v->gain[used] = ps[k].gain / sumG;
        v->env[used]  = 1.0f;
        v->dec[used]  = std::exp (-1.0f / (tau * sr));
        maxTau = std::max (maxTau, tau);
        ++used;
    }
    v->np = used;
    v->fm = fm;
    if (fm)
    {
        v->fmPh = 0.0f;
        v->fmInc = fmRatio * f / sr;
        v->fmIdx = fmIdxRad / kTwoPi;
        v->fmDec = std::exp (-1.0f / (fmTau * sr));
    }
    if (clickGain > 0.0f)
    {
        v->clickSvf.set (std::min (f * clickRatio, sr * 0.4f), clickQ, sr);
        v->clickGain = clickGain * (0.6f + 0.6f * vel);
        v->clickEnv = 1.0f;
        v->clickDec = std::exp (-1.0f / (clickTau * sr));
        v->noise = rng.next() | 1u;
    }
    if (pitchDrop > 0.0f) { v->pitchOff = pitchDrop; v->pitchDec = std::exp (-1.0f / (pitchDropTau * sr)); }
    if (tremDepth > 0.0f) { v->tremDepth = tremDepth; v->tremInc = tremRate / sr; v->tremPh = rng.uni(); }
    v->att = 0.0f;
    v->attInc = 1.0f / std::max (1.0f, attack * sr);
    v->maxAge = (int) ((maxTau * 6.9f + attack) * sr);
    v->layer = layer;
    panGains (pan, base * level * vel, v->gL, v->gR);
    v->active = true;
}

void Engine::playWaterDrop (float f0, float tau, float glideOct, float level, float pan, uint8_t layer)
{
    Voice* v = allocVoice();
    if (v == nullptr) return;
    v->np = 2;
    v->inc[0] = f0 / sr;            v->gain[0] = 0.9f;  v->env[0] = 1.0f; v->dec[0] = std::exp (-1.0f / (tau * sr));
    v->inc[1] = 2.0f * f0 / sr;     v->gain[1] = 0.1f;  v->env[1] = 1.0f; v->dec[1] = std::exp (-1.0f / (tau * 0.5f * sr));
    v->glide = std::pow (2.0f, glideOct / (tau * 3.0f * sr));
    v->att = 0.0f;
    v->attInc = 1.0f / (0.0015f * sr);
    v->maxAge = (int) (tau * 7.0f * sr);
    v->layer = layer;
    panGains (pan, 0.55f * level, v->gL, v->gR);
    v->active = true;
}

void Engine::playChirp (float f0, float tau, float glideOct, float attack, float vibDepth, float level, float pan)
{
    Voice* v = allocVoice();
    if (v == nullptr) return;
    v->np = 2;
    v->inc[0] = f0 / sr;        v->gain[0] = 0.92f; v->env[0] = 1.0f; v->dec[0] = std::exp (-1.0f / (tau * sr));
    v->inc[1] = 2.0f * f0 / sr; v->gain[1] = 0.08f; v->env[1] = 1.0f; v->dec[1] = std::exp (-1.0f / (tau * 0.6f * sr));
    v->glide = std::pow (2.0f, glideOct / (tau * 2.5f * sr));
    v->vibDepth = vibDepth;
    v->vibInc = rng.range (6.0f, 28.0f) / sr;
    v->att = 0.0f;
    v->attInc = 1.0f / std::max (1.0f, attack * sr);
    v->maxAge = (int) ((tau * 7.0f + attack) * sr);
    v->layer = LayerMeadow;
    panGains (pan, 0.3f * level, v->gL, v->gR);
    v->active = true;
}

void Engine::playSwoosh (float level, float durSec)
{
    Voice* v = allocVoice();
    if (v == nullptr) return;
    v->noiseSweep = true;
    v->noise = rng.next() | 1u;
    v->riseSamples = std::max (1, (int) (durSec * 0.6f * sr));
    v->cutoff = 350.0f;
    v->cutoffMul = std::pow (9000.0f / 350.0f, 1.0f / (float) v->riseSamples);
    v->nEnv = 1.0f;
    const float tau = durSec * 0.22f;
    v->nDec = std::exp (-1.0f / (tau * sr));
    v->maxAge = v->riseSamples + (int) (tau * 7.0f * sr);
    v->layer = LayerSparkle;
    panGains (rng.range (-0.5f, 0.5f), 0.09f * level, v->gL, v->gR);
    v->active = true;

    // a flurry of twinkles as the flare peaks
    const double peak = now + durSec * 0.6;
    const int count = 3 + rng.integer (4);
    for (int i = 0; i < count; ++i)
    {
        Scheduled s;
        s.time = peak + i * rng.range (0.05f, 0.12f);
        s.kind = 0; s.inst = Inst::Twinkle; s.layer = LayerSparkle;
        s.midi = (float) randomScaleToneInRange (98, 112);
        s.vel = rng.range (0.4f, 0.9f); s.pan = rng.bi(); s.level = level * (0.5f + 0.5f * params.gloss);
        schedule (s);
    }
    pushVis (LayerSparkle, 100.0f, 0.0f, 1.0f);
}

void Engine::schedule (const Scheduled& s)
{
    for (auto& slot : sched)
        if (! slot.used) { slot = s; slot.used = true; return; }
}

void Engine::pushVis (uint8_t layer, float midi, float pan, float vel)
{
    VisEvent e;
    e.layer = layer;
    e.pitch01 = std::clamp ((midi - 36.0f) / 80.0f, 0.0f, 1.0f);
    e.pan = std::clamp (pan, -1.0f, 1.0f);
    e.vel = vel;
    visEvents.push (e);
}

void Engine::runScheduled()
{
    for (auto& s : sched)
    {
        if (! s.used || s.time > now) continue;
        s.used = false;
        switch (s.kind)
        {
            case 0:
                playInstrument (s.inst, s.midi, s.vel, s.pan, s.level, s.layer);
                pushVis (s.layer, s.midi, s.pan, s.vel);
                break;
            case 1:
            case 2:
                playWaterDrop (s.f0, s.tau, s.glideOct, s.level, s.pan, LayerWater);
                if (s.kind == 1 || rng.chance (0.3f)) pushVis (LayerWater, hzToMidi (s.f0), s.pan, s.level);
                break;
            case 3:
                playChirp (s.f0, s.tau, s.glideOct, s.attack, s.vibDepth, s.level, s.pan);
                pushVis (LayerMeadow, hzToMidi (s.f0) - 12.0f, s.pan, 0.7f);
                break;
            default: break;
        }
    }
}

//==============================================================================
void Engine::spawnRandomEvents (float dt)
{
    const auto& p = params;
    const float d = p.density;

    if (p.melodyLevel > 0.001f)
    {
        const float rate = 0.25f + 0.6f * d + 1.0f * d * d;
        if (rng.chance (rate * dt)) melodyEvent();
    }

    if (p.bells > 0.001f)
    {
        const float rate = (0.03f + 0.4f * d) * (0.5f + 0.8f * p.gloss);
        if (rng.chance (rate * dt))
        {
            const int m = randomChordToneInRange (84, 100);
            const float pan = rng.range (-0.6f, 0.6f);
            playInstrument (Inst::CrystalBell, (float) m, rng.range (0.5f, 1.0f), pan,
                            p.bells * (0.25f + 0.95f * p.gloss), LayerBells);
            pushVis (LayerBells, (float) m, pan, 1.0f);
        }
    }

    if (p.chimes > 0.001f)
    {
        if (rng.chance ((0.015f + 0.1f * p.motion) * dt)) chimeGust();
        if (rng.chance (0.05f * (0.5f + d) * dt))
        {
            const int m = randomScaleToneInRange (84, 101, true);
            const float pan = rng.range (-0.8f, 0.8f);
            playInstrument (Inst::WindChime, (float) m, rng.range (0.4f, 0.9f), pan, p.chimes, LayerChimes);
            pushVis (LayerChimes, (float) m, pan, 0.7f);
        }
    }

    if (p.sparkle > 0.001f)
    {
        const float rate = 0.12f + 1.4f * d;
        if (rng.chance (rate * dt))
        {
            if (rng.chance (0.1f)) twinkleRun();
            else
            {
                const int m = randomScaleToneInRange (96, 113);
                const float pan = rng.bi();
                playInstrument (Inst::Twinkle, (float) m, rng.range (0.4f, 1.0f), pan,
                                p.sparkle * (0.4f + 0.6f * p.gloss), LayerSparkle);
                pushVis (LayerSparkle, (float) m, pan, 0.8f);
            }
        }
    }

    if (p.water > 0.02f)
    {
        for (int f = 0; f < 2; ++f)
        {
            if (f == 1 && p.water < 0.45f) continue;
            if (now < faucetNext[f]) continue;
            Scheduled s;
            s.time = now; s.kind = 1;
            s.f0 = faucetPitch[f] * rng.range (0.97f, 1.03f);
            s.tau = rng.range (0.035f, 0.07f);
            s.glideOct = rng.range (0.6f, 1.2f);
            s.level = p.water * rng.range (0.6f, 1.0f);
            s.pan = f == 0 ? -0.35f : 0.45f;
            schedule (s);
            faucetNext[f] = now + faucetPeriod[f] * rng.range (0.85f, 1.2f) * lerp (1.6f, 0.7f, p.water);
            if (rng.chance (0.05f))
            {
                faucetPeriod[f] = rng.range (0.7f, 2.4f);
                faucetPitch[f]  = rng.range (700.0f, 1600.0f);
            }
        }
        if (rng.chance (p.water * 0.6f * dt))
        {
            Scheduled s;
            s.time = now; s.kind = 1;
            s.f0 = rng.range (650.0f, 1700.0f); s.tau = rng.range (0.03f, 0.08f);
            s.glideOct = rng.range (0.5f, 1.3f); s.level = p.water * rng.range (0.4f, 0.9f); s.pan = rng.range (-0.8f, 0.8f);
            schedule (s);
        }
        if (rng.chance (p.water * p.water * 0.3f * dt)) bubbleBurst();
    }

    if (p.meadow > 0.01f && rng.chance ((0.05f + 0.2f * p.meadow) * dt)) birdPhrase();
}

void Engine::melodyPreview()
{
    // a short rising phrase on chord tones so a newly picked Melody Spring voice is heard at once
    int lo, hi;
    melodyRange (params.melodyType, lo, hi);
    const int mid = (lo + hi) / 2;
    const Inst inst = melodyInst (params.melodyType);
    int m = randomChordToneInRange (mid - 5, mid + 2);
    for (int i = 0; i < 3; ++i)
    {
        Scheduled s;
        s.time = now + 0.05 + 0.18 * i;
        s.kind = 0; s.inst = inst; s.layer = LayerMelody;
        s.midi = (float) m;
        s.vel = 0.85f; s.pan = -0.2f + 0.2f * (float) i;
        s.level = std::max (0.5f, params.melodyLevel);
        schedule (s);
        int next = m + 1;
        while (next < m + 12 && ! isChordTone (next)) ++next;
        m = next;
    }
}

void Engine::melodyEvent()
{
    const auto& p = params;
    int lo, hi;
    melodyRange (p.melodyType, lo, hi);
    const int loD = midiToNearestDegree (lo), hiD = midiToNearestDegree (hi);
    if (melodyDegree < loD || melodyDegree > hiD) melodyDegree = (loD + hiD) / 2;

    static constexpr int steps[] = { -3, -2, -1, -1, 1, 1, 2, 2, 3, 4, -4, 0 };
    int d = melodyDegree + steps[rng.integer ((int) (sizeof (steps) / sizeof (steps[0])))];
    if (d < loD) d = loD + (loD - d);
    if (d > hiD) d = hiD - (d - hiD);
    d = std::clamp (d, loD, hiD);

    int m = degreeToMidi (d);
    if (! isChordTone (m) && rng.chance (0.55f))
    {
        if (d + 1 <= hiD && isChordTone (degreeToMidi (d + 1)))      ++d;
        else if (d - 1 >= loD && isChordTone (degreeToMidi (d - 1))) --d;
        m = degreeToMidi (d);
    }
    melodyDegree = d;

    const Inst inst = melodyInst (p.melodyType);
    const float vel = rng.range (0.45f, 0.95f);
    const float pan = rng.bi() * 0.35f * (0.6f + p.motion);
    playInstrument (inst, (float) m, vel, pan, p.melodyLevel, LayerMelody);
    pushVis (LayerMelody, (float) m, pan, vel);

    if (rng.chance (0.12f + 0.2f * p.density))
    {
        Scheduled s;
        s.time = now + rng.range (0.0f, 0.03f);
        s.kind = 0; s.inst = inst; s.layer = LayerMelody;
        s.midi = (float) degreeToMidi (std::max (loD, d - 2));
        s.vel = vel * 0.7f; s.pan = -pan; s.level = p.melodyLevel;
        schedule (s);
    }

    if (p.melodyType == MelBreezeHarp && rng.chance (0.25f))
    {
        const int extra = 2 + rng.integer (2);
        for (int i = 1; i <= extra; ++i)
        {
            Scheduled s;
            s.time = now + i * rng.range (0.09f, 0.14f);
            s.kind = 0; s.inst = inst; s.layer = LayerMelody;
            s.midi = (float) degreeToMidi (std::min (hiD + 4, d + 2 * i));
            s.vel = vel * (1.0f - 0.15f * (float) i); s.pan = pan + 0.1f * (float) i; s.level = p.melodyLevel;
            schedule (s);
        }
    }
}

void Engine::chimeGust()
{
    const int count = 4 + rng.integer (9);
    const float dur = rng.range (1.2f, 3.2f);
    for (int i = 0; i < count; ++i)
    {
        const float u = std::pow (rng.uni(), 1.6f);
        Scheduled s;
        s.time = now + u * dur;
        s.kind = 0; s.inst = Inst::WindChime; s.layer = LayerChimes;
        s.midi = (float) randomScaleToneInRange (84, 101, true);
        s.vel = rng.range (0.3f, 1.0f) * (1.0f - 0.5f * u);
        s.pan = rng.range (-0.8f, 0.8f);
        s.level = params.chimes;
        schedule (s);
    }
}

void Engine::harpGliss()
{
    const int startMidi = randomChordToneInRange (55, 62);
    int deg = midiToNearestDegree (startMidi);
    const int count = 7 + rng.integer (6);
    const float spacing = rng.range (0.045f, 0.085f);
    for (int i = 0; i < count; ++i)
    {
        Scheduled s;
        s.time = now + 0.2 + i * spacing;
        s.kind = 0; s.inst = Inst::Harp; s.layer = LayerChimes;
        s.midi = (float) degreeToMidi (deg + i);
        s.vel = 0.45f + 0.5f * std::sin (kPi * (float) (i + 1) / (float) (count + 1));
        s.pan = -0.5f + (float) i / (float) count;
        s.level = params.chimes * 0.6f;
        schedule (s);
    }
}

void Engine::twinkleRun()
{
    int deg = midiToNearestDegree (randomScaleToneInRange (96, 104));
    const int count = 3 + rng.integer (3);
    const float spacing = rng.range (0.06f, 0.1f);
    const float pan0 = rng.bi();
    for (int i = 0; i < count; ++i)
    {
        Scheduled s;
        s.time = now + i * spacing;
        s.kind = 0; s.inst = Inst::Twinkle; s.layer = LayerSparkle;
        s.midi = (float) std::min (115, degreeToMidi (deg + i));
        s.vel = rng.range (0.5f, 0.9f);
        s.pan = std::clamp (pan0 + 0.3f * (float) i * (pan0 > 0 ? -1.0f : 1.0f), -1.0f, 1.0f);
        s.level = params.sparkle * (0.4f + 0.6f * params.gloss);
        schedule (s);
    }
}

void Engine::bubbleBurst()
{
    const int count = 4 + rng.integer (13);
    const float dur = rng.range (0.25f, 0.9f);
    const float basePan = rng.range (-0.6f, 0.6f);
    const float baseF = rng.range (1000.0f, 2000.0f);
    for (int i = 0; i < count; ++i)
    {
        Scheduled s;
        s.time = now + rng.uni() * dur;
        s.kind = 2;
        s.f0 = baseF * rng.range (0.75f, 1.35f);
        s.tau = rng.range (0.012f, 0.03f);
        s.glideOct = rng.range (1.0f, 2.0f);
        s.level = params.water * 0.6f * rng.range (0.4f, 1.0f);
        s.pan = std::clamp (basePan + rng.range (-0.2f, 0.2f), -1.0f, 1.0f);
        schedule (s);
    }
}

void Engine::birdPhrase()
{
    const int species = rng.integer (3);
    const float pan = rng.range (-0.8f, 0.8f);
    const float level = params.meadow;
    double t = now;

    auto chirp = [&] (float f0, float tau, float glide, float attack, float vib)
    {
        Scheduled s;
        s.time = t; s.kind = 3; s.f0 = f0; s.tau = tau; s.glideOct = glide;
        s.attack = attack; s.vibDepth = vib; s.level = level; s.pan = pan;
        schedule (s);
    };

    if (species == 0) // "tweet tweet"
    {
        const int n = 2 + rng.integer (4);
        const float base = rng.range (3000.0f, 4200.0f);
        const float gap = rng.range (0.11f, 0.18f);
        for (int i = 0; i < n; ++i, t += gap) chirp (base * rng.range (0.97f, 1.03f), 0.045f, -0.5f, 0.006f, 0.0f);
    }
    else if (species == 1) // trill
    {
        const int n = 6 + rng.integer (9);
        const float base = rng.range (4300.0f, 5600.0f);
        const float gap = rng.range (0.045f, 0.06f);
        for (int i = 0; i < n; ++i, t += gap) chirp (base * rng.range (0.98f, 1.02f), 0.014f, 0.35f, 0.002f, 0.0f);
    }
    else // slow whistle
    {
        const int n = 2 + rng.integer (2);
        const float base = rng.range (2100.0f, 2900.0f);
        for (int i = 0; i < n; ++i)
        {
            chirp (base * (i % 2 == 0 ? 1.0f : 1.12f), 0.16f, i % 2 == 0 ? 0.3f : -0.25f, 0.03f, 0.012f);
            t += rng.range (0.35f, 0.5f);
        }
    }
}

//==============================================================================
void Engine::renderVoices (int n)
{
    const auto& s = sine();
    for (auto& v : voices)
    {
        if (! v.active) continue;
        const bool nature = v.layer == LayerWater || v.layer == LayerMeadow;
        float* L = nature ? natL : mainL;
        float* R = nature ? natR : mainR;

        if (v.noiseSweep)
        {
            v.svf.set (v.cutoff, 4.0f, sr);
            for (int i = 0; i < n; ++i)
            {
                float a;
                if (v.age < v.riseSamples) { a = (float) v.age / (float) v.riseSamples; a *= a; }
                else { v.nEnv *= v.nDec; a = v.nEnv; }
                const float x = v.svf.bandpass (noiseBi (v.noise)) * a;
                L[i] += x * v.gL;
                R[i] += x * v.gR;
                ++v.age;
            }
            if (v.age < v.riseSamples) v.cutoff *= std::pow (v.cutoffMul, (float) n);
            if (v.age >= v.maxAge) v.active = false;
            continue;
        }

        for (int i = 0; i < n; ++i)
        {
            float vib = 1.0f;
            if (v.vibDepth > 0.0f)
            {
                vib = 1.0f + v.vibDepth * s (v.vibPh);
                v.vibPh += v.vibInc;
                if (v.vibPh >= 1.0f) v.vibPh -= 1.0f;
            }
            if (v.pitchOff > 1.0e-5f) { vib *= 1.0f + v.pitchOff; v.pitchOff *= v.pitchDec; }

            float out = 0.0f;
            for (int k = 0; k < v.np; ++k)
            {
                float val;
                if (k == 0 && v.fm)
                {
                    val = s (v.ph[0] + v.fmIdx * s (v.fmPh));
                    v.fmPh += v.fmInc;
                    if (v.fmPh >= 1.0f) v.fmPh -= 1.0f;
                    v.fmIdx *= v.fmDec;
                }
                else
                    val = s (v.ph[k]);

                out += v.gain[k] * v.env[k] * val;
                v.ph[k] += v.inc[k] * vib;
                if (v.ph[k] >= 1.0f) v.ph[k] -= 1.0f;
                v.env[k] *= v.dec[k];
            }
            if (v.glide != 1.0f)
                for (int k = 0; k < v.np; ++k) v.inc[k] = std::min (v.inc[k] * v.glide, 0.45f);

            if (v.att < 1.0f) { v.att += v.attInc; if (v.att > 1.0f) v.att = 1.0f; }
            out *= v.att;
            if (v.clickEnv > 1.0e-4f)
            {
                out += v.clickGain * v.clickEnv * v.clickSvf.bandpass (noiseBi (v.noise));
                v.clickEnv *= v.clickDec;
            }
            if (v.tremDepth > 0.0f)
            {
                const float t = 0.5f + 0.5f * s (v.tremPh);
                v.tremPh += v.tremInc;
                if (v.tremPh >= 1.0f) v.tremPh -= 1.0f;
                L[i] += out * v.gL * (1.0f - v.tremDepth * t);
                R[i] += out * v.gR * (1.0f - v.tremDepth * (1.0f - t));
            }
            else
            {
                L[i] += out * v.gL;
                R[i] += out * v.gR;
            }
        }
        v.age += n;
        if (v.age >= v.maxAge) v.active = false;
    }
}

void Engine::renderPads (int n)
{
    const auto& s = sine();
    const float padGain = sPad.next (params.padLevel);
    const float motion = params.motion;

    for (auto& v : pads)
    {
        if (! v.active) continue;

        v.lfoPh += v.lfoInc * (float) n;
        if (v.lfoPh >= 1.0f) v.lfoPh -= 1.0f;
        const float lfo = s (v.lfoPh);

        switch (v.type)
        {
            case PadSkylineChoir:
            {
                const float morph = 0.5f + 0.5f * lfo * (0.3f + 0.7f * motion);
                v.f1.set (lerp (800.0f, 480.0f, morph), 6.0f, sr);
                v.f2.set (lerp (1150.0f, 850.0f, morph), 7.0f, sr);
                v.f3.set (2800.0f, 9.0f, sr);
                v.f4.set (1400.0f, 0.7f, sr);
                break;
            }
            case PadCirrusStrings:
                v.f1.set (std::min (700.0f + v.freq * 2.5f + 1800.0f * (0.5f + 0.5f * lfo) * (0.3f + 0.7f * motion), 9000.0f), 0.75f, sr);
                break;
            case PadLagoonSwell:
            {
                const float sw = 0.5f + 0.5f * lfo;
                v.f1.set (220.0f + 1500.0f * sw * sw + v.freq * 0.5f, 2.2f, sr);
                break;
            }
            default: break;
        }

        const float swellAmp = 0.65f + 0.35f * lfo;
        const float twinkle = 0.4f + 0.6f * (0.5f + 0.5f * s (v.lfoPh * 3.0f + 0.3f));
        const float loungeIdx = (0.9f + 0.6f * lfo) / kTwoPi;

        for (int i = 0; i < n; ++i)
        {
            if (! v.releasing) { v.env += v.attRate * (1.02f - v.env); if (v.env > 1.0f) v.env = 1.0f; }
            else v.env *= v.relMul;

            float x = 0.0f;
            switch (v.type)
            {
                case PadSkylineChoir:
                {
                    const float vib = 1.0f + 0.0035f * s (v.vibPh);
                    v.vibPh += v.vibInc; if (v.vibPh >= 1.0f) v.vibPh -= 1.0f;
                    float saw = 0.0f;
                    for (int k = 0; k < 3; ++k)
                    {
                        const float inc = v.inc[k] * vib;
                        saw += blepSaw ((float) v.ph[k], inc);
                        v.ph[k] += inc; if (v.ph[k] >= 1.0) v.ph[k] -= 1.0;
                    }
                    saw *= 0.333f;
                    const float src = saw + noiseBi (v.noise) * 0.08f;
                    x = (v.f1.bandpass (src) + 0.55f * v.f2.bandpass (src) + 0.25f * v.f3.bandpass (src)
                         + 0.18f * v.f4.lowpass (saw)) * 4.8f;
                    break;
                }
                case PadAuroraGlass:
                {
                    x = 0.5f * s ((float) v.ph[0]) + 0.42f * s ((float) v.ph[1]) + 0.2f * s ((float) v.ph[2])
                      + 0.09f * twinkle * s ((float) v.ph[3]);
                    for (int k = 0; k < 4; ++k) { v.ph[k] += v.inc[k]; if (v.ph[k] >= 1.0) v.ph[k] -= 1.0; }
                    x *= 1.3f;
                    break;
                }
                case PadBubbleLounge:
                {
                    x = 0.62f * s ((float) v.ph[0] + loungeIdx * s ((float) v.ph[1]))
                      + 0.3f * s ((float) v.ph[2]) + 0.28f * s ((float) v.ph[3]);
                    for (int k = 0; k < 4; ++k) { v.ph[k] += v.inc[k]; if (v.ph[k] >= 1.0) v.ph[k] -= 1.0; }
                    x *= 1.2f;
                    break;
                }
                case PadCirrusStrings:
                {
                    float saw = 0.0f;
                    for (int k = 0; k < 4; ++k)
                    {
                        saw += blepSaw ((float) v.ph[k], v.inc[k]);
                        v.ph[k] += v.inc[k]; if (v.ph[k] >= 1.0) v.ph[k] -= 1.0;
                    }
                    x = v.f1.lowpass (saw * 0.25f) * 2.3f;
                    break;
                }
                case PadVistaHaze:
                {
                    const float nz = noiseBi (v.noise);
                    x = 0.5f * v.f1.bandpassRaw (nz) + 0.3f * v.f2.bandpassRaw (nz)
                      + 0.22f * s ((float) v.ph[0]) + 0.05f * s ((float) v.ph[1]);
                    v.ph[0] += v.inc[0]; if (v.ph[0] >= 1.0) v.ph[0] -= 1.0;
                    v.ph[1] += v.inc[1]; if (v.ph[1] >= 1.0) v.ph[1] -= 1.0;
                    x *= 2.0f;
                    break;
                }
                case PadLagoonSwell:
                {
                    const float saw = 0.5f * (blepSaw ((float) v.ph[0], v.inc[0]) + blepSaw ((float) v.ph[1], v.inc[1]));
                    const float sub = 0.35f * s ((float) v.ph[2]);
                    for (int k = 0; k < 3; ++k) { v.ph[k] += v.inc[k]; if (v.ph[k] >= 1.0) v.ph[k] -= 1.0; }
                    x = v.f1.lowpass (saw + sub) * swellAmp * 1.7f;
                    break;
                }
                default: break;
            }

            x *= v.env * padGain * 0.16f;
            mainL[i] += x * v.gL;
            mainR[i] += x * v.gR;
        }

        v.age += n;
        if (v.releasing && v.env < 0.0001f) v.active = false;
    }
}

void Engine::renderBeds (int n)
{
    const float water = params.water;
    const float on = wasActive ? 1.0f : 0.0f; // beds fade out when the grove is not generating
    const float brookG  = sBrook.next (on * (water > 0.02f ? 0.8f * std::pow (water, 1.3f) : 0.0f));
    const float breezeG = sBreeze.next (on * params.meadow * 0.6f * (0.5f + params.motion));
    if (brookG < 1.0e-5f && breezeG < 1.0e-5f) return;

    for (int ch = 0; ch < 2; ++ch)
    {
        for (int b = 0; b < 3; ++b)
        {
            if (rng.chance (0.08f)) brookTarget[ch][b] = rng.range (350.0f, 2600.0f);
            brookCur[ch][b] += 0.15f * (brookTarget[ch][b] - brookCur[ch][b]);
            brookBp[ch][b].set (brookCur[ch][b], 9.0f, sr);
        }
        brookGurgle[ch] += 0.3f * (rng.range (0.4f, 1.0f) - brookGurgle[ch]);
    }

    breezeLfo += (float) n / sr * 0.07f;
    if (breezeLfo >= 1.0f) breezeLfo -= 1.0f;
    if (rng.chance (0.002f)) breezeGustTarget = rng.range (0.2f, 1.0f);
    breezeGust += 0.002f * (breezeGustTarget - breezeGust);
    const float bz = breezeG * (0.4f + 0.6f * breezeGust) * (0.7f + 0.3f * sine() (breezeLfo));

    float* outs[2] = { natL, natR };
    for (int ch = 0; ch < 2; ++ch)
    {
        auto* out = outs[ch];
        auto& bp = brookBp[ch];
        const float gurgle = brookGurgle[ch];
        for (int i = 0; i < n; ++i)
        {
            const float nz = noiseBi (bedNoise[ch]);
            const float brook = (bp[0].bandpass (nz) + 0.8f * bp[1].bandpass (nz) + 0.6f * bp[2].bandpass (nz)) * gurgle
                              + 0.25f * rushLp[ch].lp (nz);
            const float breeze = breezeLp2[ch].lp (breezeLp[ch].lp (nz)) * 3.0f;
            out[i] += brook * brookG + breeze * bz;
        }
    }
}

} // namespace atg
