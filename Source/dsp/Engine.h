// Ambient Treasure Grove — generative engine (pure C++, no JUCE dependency).
#pragma once

#include "DspCore.h"
#include "Effects.h"

namespace atg
{
//==============================================================================
enum PadType    { PadSkylineChoir, PadAuroraGlass, PadBubbleLounge, PadCirrusStrings, PadVistaHaze, PadLagoonSwell, NumPadTypes };
enum MelodyType { MelAeroKeys, MelAquaGlock, MelBambooMarimba, MelDewdropKalimba, MelCoralSteel, MelBreezeHarp, NumMelodyTypes };
enum ChordType  { ChordMaj7, ChordAdd9, ChordSus2 };
enum Layer      { LayerPad, LayerMelody, LayerBells, LayerChimes, LayerSparkle, LayerWater, LayerMeadow, NumLayers };

enum class Inst { AeroKeys, AquaGlock, Marimba, Kalimba, Steel, Harp, CrystalBell, WindChime, Twinkle };

struct EngineParams
{
    int   key = 4, scale = 0;               // scale: 0 major, 1 lydian
    float density = 0.45f, gloss = 0.6f, space = 0.6f, motion = 0.4f, water = 0.3f;
    int   padType = PadSkylineChoir;
    float padLevel = 0.7f;
    int   melodyType = MelAeroKeys;
    float melodyLevel = 0.6f;
    float bells = 0.5f, chimes = 0.4f, meadow = 0.3f, sparkle = 0.5f;
    float chorus = 0.35f, delay = 0.3f, shimmer = 0.5f;
    float masterDb = -3.0f;
    bool  freeRun = true;
    double bpm = 90.0;
    // chord path
    int   progMode = 0;              // 0 drift, 1 sequence, 2 hold
    int   steps[4] { 0, 3, 1, 5 };   // chord-menu index (0..8), 9 = skip
    int   chordLength = 2;           // 0..4 -> 1, 2, 4, 8, 16 bars
    bool  hostPlaying = false;
    double ppq = 0.0;
};

enum ProgMode { ProgDrift, ProgSequence, ProgHold };
constexpr int kNumChordChoices = 9;  // per-scale chord menu
constexpr int kChordSkip = 9;

struct VisEvent
{
    uint8_t layer = 0;
    float pitch01 = 0.5f;  // 0 low .. 1 high
    float pan = 0.0f;      // -1 .. 1
    float vel = 1.0f;
};

//==============================================================================
struct PartialSpec { float ratio, gain, tau; };

struct Voice
{
    static constexpr int MaxPartials = 6;
    bool active = false;
    bool noiseSweep = false;
    uint8_t layer = 0;
    int np = 0;
    float ph[MaxPartials] {}, inc[MaxPartials] {}, gain[MaxPartials] {}, env[MaxPartials] {}, dec[MaxPartials] {};
    bool  fm = false;
    float fmPh = 0, fmInc = 0, fmIdx = 0, fmDec = 1;
    float glide = 1.0f;
    float vibPh = 0, vibInc = 0, vibDepth = 0;
    float pitchOff = 0, pitchDec = 1;           // pitch-drop at the strike
    float tremPh = 0, tremInc = 0, tremDepth = 0; // stereo auto-pan tremolo
    float clickEnv = 0, clickDec = 0, clickGain = 0; // mallet / pluck noise transient
    Svf   clickSvf;
    float att = 1.0f, attInc = 1.0f;
    float gL = 0, gR = 0;
    int   age = 0, maxAge = 0;
    // noise sweep (lens-flare swoosh)
    Svf   svf;
    float cutoff = 300, cutoffMul = 1, nEnv = 0, nDec = 1;
    int   riseSamples = 1;
    uint32_t noise = 1;
};

struct PadVoice
{
    bool active = false, releasing = false;
    int type = 0, midi = 60;
    float freq = 220.0f;
    double ph[4] {};
    float inc[4] {};
    float env = 0.0f, attRate = 0.0001f, relMul = 0.9999f;
    float gL = 0.5f, gR = 0.5f;
    Svf f1, f2, f3, f4;
    float lfoPh = 0.0f, lfoInc = 0.0f, vibPh = 0.0f, vibInc = 0.0f;
    uint32_t noise = 12345u;
    int age = 0;
};

struct Scheduled
{
    double time = 0.0;
    bool used = false;
    uint8_t kind = 0;      // 0 instrument, 1 drip, 2 bubble, 3 chirp
    Inst inst = Inst::Twinkle;
    float midi = 60, vel = 1, pan = 0, level = 1;
    float f0 = 1000, tau = 0.05f, glideOct = 1.0f, attack = 0.002f, vibDepth = 0.0f;
    uint8_t layer = 0;
};

//==============================================================================
class Engine
{
public:
    Engine();

    void prepare (double sampleRate);
    void reset();
    void setParams (const EngineParams& p) { params = p; }
    void noteOn (int note, float velocity);
    void noteOff (int note);
    void allNotesOff();
    void render (float* outL, float* outR, int numSamples);

    // UI-facing state
    SpscRing<VisEvent, 512> visEvents;
    std::atomic<int> displayRoot { 4 }, displayChordRoot { 4 }, displayChordType { 0 }, displayScale { 0 };
    std::atomic<float> outputLevel { 0.0f };
    std::atomic<int>   displayStep { -1 };   // current Chord Path step (0..3) in Sequence mode

    // chord menu shared with the UI: root offset (semitones) and ChordType for a scale + menu index
    static void chordInfo (int scale, int index, int& offset, int& type);
    static const char* chordSuffix (int type);
    std::atomic<bool>  isGenerating { false };

    static constexpr int kSub = 32;

private:
    // control
    void controlTick (int n);
    void buildScale();
    void updateProgression();
    int  pickDriftChord();
    void applyChord (int index);
    void melodyPreview();
    void startPads();
    void releaseAllPads();
    void runScheduled();
    void spawnRandomEvents (float dt);

    // harmony helpers
    int  degreeToMidi (int degree) const;
    int  midiToNearestDegree (int midi) const;
    bool isChordTone (int midi) const;
    int  randomChordToneInRange (int lo, int hi);
    int  randomScaleToneInRange (int lo, int hi, bool pentatonic = false);

    // triggers
    Voice* allocVoice();
    void   playInstrument (Inst inst, float midi, float vel, float pan, float level, uint8_t layer);
    void   playWaterDrop (float f0, float tau, float glideOct, float level, float pan, uint8_t layer);
    void   playChirp (float f0, float tau, float glideOct, float attack, float vibDepth, float level, float pan);
    void   playSwoosh (float level, float durSec);
    void   schedule (const Scheduled& s);
    void   pushVis (uint8_t layer, float midi, float pan, float vel);
    void   melodyEvent();
    void   birdPhrase();
    void   bubbleBurst();
    void   chimeGust();
    void   harpGliss();
    void   twinkleRun();

    // rendering
    void renderVoices (int n);
    void renderPads (int n);
    void renderBeds (int n);

    EngineParams params;
    float sr = 48000.0f;
    double now = 0.0;
    Rng rng;
    FxChain fx;

    static constexpr int kVoices = 96, kPads = 20, kSched = 256;
    Voice voices[kVoices];
    PadVoice pads[kPads];
    Scheduled sched[kSched];

    float mainL[kSub] {}, mainR[kSub] {}, natL[kSub] {}, natR[kSub] {};

    // harmony state
    int curRoot = -1, curScale = -1, curPadType = -1;
    int scalePcs[7] { 0, 2, 4, 5, 7, 9, 11 };
    int chordRootOffset = 0, chordType = ChordMaj7, lastChordIndex = -1, chordsSinceTonic = 0;
    int chordPcs[4] {};
    int chordSize = 4;
    int padNotes[6] {};
    int padNoteCount = 0;
    double nextChordTime = 0.0;
    int seqStep = -1, lastMode = -1, curMelodyType = -1;
    bool wasHostPlaying = false;
    int subOffset = 0;
    bool wasActive = false, chordPending = true;
    int melodyDegree = 14;

    // water faucets
    double faucetNext[2] { 0.0, 0.0 };
    float  faucetPeriod[2] { 1.3f, 2.1f }, faucetPitch[2] { 950.0f, 1350.0f };

    // beds
    Svf brookBp[2][3];
    float brookTarget[2][3] {}, brookCur[2][3] {};
    float brookGurgle[2] {};
    OnePole breezeLp[2], breezeLp2[2], rushLp[2];
    float breezeLfo = 0.0f, breezeGust = 0.5f, breezeGustTarget = 0.5f;
    uint32_t bedNoise[2] { 0x1234567u, 0x7654321u };
    Smoothed sPad, sBrook, sBreeze;

    // MIDI
    bool held[128] {};
    int heldCount = 0;
    float levelFollower = 0.0f;
};

} // namespace atg
