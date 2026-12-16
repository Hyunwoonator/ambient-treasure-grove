// Ambient Treasure Grove — parameter IDs, display names and presets.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace atg
{
namespace ID
{
    inline const juce::String key         = "key";
    inline const juce::String scale       = "scale";
    inline const juce::String density     = "density";
    inline const juce::String gloss       = "gloss";
    inline const juce::String space       = "space";
    inline const juce::String motion      = "motion";
    inline const juce::String water       = "water";
    inline const juce::String padType     = "padType";
    inline const juce::String padLevel    = "padLevel";
    inline const juce::String melodyType  = "melodyType";
    inline const juce::String melodyLevel = "melodyLevel";
    inline const juce::String bells       = "bells";
    inline const juce::String chimes      = "chimes";
    inline const juce::String meadow      = "meadow";
    inline const juce::String sparkle     = "sparkle";
    inline const juce::String chorus      = "chorus";
    inline const juce::String delay       = "delay";
    inline const juce::String shimmer     = "shimmer";
    inline const juce::String master      = "master";
    inline const juce::String freeRun     = "freeRun";
    inline const juce::String progMode    = "progMode";
    inline const juce::String chordLength = "chordLength";
    inline const juce::String step[4]     = { "step1", "step2", "step3", "step4" };
}

inline const juce::StringArray& progModeNames()
{
    static const juce::StringArray s { "Drift", "Sequence", "Hold" };
    return s;
}

inline const juce::StringArray& chordLengthNames()
{
    static const juce::StringArray s { "1 bar", "2 bars", "4 bars", "8 bars", "16 bars" };
    return s;
}

// Chord menu: the same 9 slots in both scales (Major name | Lydian name), plus Skip.
inline const juce::StringArray& chordMenuNames()
{
    static const juce::StringArray s { "I maj7", "I add9", "I sus2", "IV maj7 | II add9", "IV add9 | II sus2",
                                       "V sus2 | V maj7", "V add9", "II sus2 | VI sus2", "VI sus2 | III sus2", "Skip" };
    return s;
}

inline const char* chordRoman (int scale, int index)
{
    static const char* major[]  = { "I", "I", "I", "IV", "IV", "V", "V", "II", "VI" };
    static const char* lydian[] = { "I", "I", "I", "II", "II", "V", "V", "VI", "III" };
    return (scale == 1 ? lydian : major)[juce::jlimit (0, 8, index)];
}

inline const juce::StringArray& keyNames()
{
    static const juce::StringArray s { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    return s;
}

inline const juce::StringArray& scaleNames()
{
    static const juce::StringArray s { "Major", "Lydian" };
    return s;
}

// Pad Garden — six evolving beds
inline const juce::StringArray& padNames()
{
    static const juce::StringArray s { "Skyline Choir", "Aurora Glass", "Bubble Lounge",
                                       "Cirrus Strings", "Vista Haze", "Lagoon Swell" };
    return s;
}

inline const juce::StringArray& padBlurbs()
{
    static const juce::StringArray s { "airy \"ahh\" voices drifting between vowels",
                                       "beating sine partials with a glassy top shimmer",
                                       "warm FM sine pad, very Wii-lounge",
                                       "soft detuned string ensemble, slow filter drift",
                                       "pitched breath and air, frosted and hazy",
                                       "underwater filtered swell, rising and falling" };
    return s;
}

// Melody Spring — plucked / struck voices
inline const juce::StringArray& melodyNames()
{
    static const juce::StringArray s { "Aero Keys", "Aqua Glock", "Bamboo Marimba",
                                       "Dewdrop Kalimba", "Coral Steel", "Breeze Harp" };
    return s;
}

inline const juce::StringArray& melodyBlurbs()
{
    static const juce::StringArray s { "DX7-style FM tine piano",
                                       "glassy glockenspiel \"ding\"",
                                       "soft wooden marimba",
                                       "thumb-piano plucks",
                                       "sunny steel-drum pings",
                                       "plucked harp with little arpeggios" };
    return s;
}

//==============================================================================
struct Preset
{
    const char* name;
    int key, scale;
    float density, gloss, space, motion, water;
    int pad; float padLevel;
    int melody; float melodyLevel;
    float bells, chimes, meadow, sparkle;
    float chorus, delay, shimmer;
    int progMode, steps[4], chordLength;
};

inline const std::vector<Preset>& factoryPresets()
{
    //                 name                  key sc  dens  gloss space motion water  pad padL  mel melL  bells chime mead  spark  chor  dly   shim   mode steps (chord menu)  length
    static const std::vector<Preset> p {
        { "Aqua Lobby",          4, 0, 0.45f, 0.65f, 0.60f, 0.35f, 0.40f, 2, 0.70f, 0, 0.60f, 0.45f, 0.30f, 0.00f, 0.45f, 0.45f, 0.35f, 0.45f, 1, { 0, 3, 1, 5 }, 2 },
        { "Vista Sunrise",       2, 1, 0.35f, 0.80f, 0.75f, 0.30f, 0.10f, 0, 0.75f, 1, 0.45f, 0.60f, 0.35f, 0.35f, 0.60f, 0.35f, 0.30f, 0.70f, 0, { 0, 3, 1, 5 }, 2 },
        { "Bubble Bath",         5, 0, 0.30f, 0.50f, 0.55f, 0.45f, 0.90f, 5, 0.65f, 4, 0.50f, 0.25f, 0.20f, 0.00f, 0.35f, 0.50f, 0.25f, 0.35f, 1, { 0, 7, 3, 2 }, 2 },
        { "Meadow Desktop",      7, 0, 0.40f, 0.55f, 0.50f, 0.50f, 0.30f, 3, 0.65f, 2, 0.55f, 0.30f, 0.45f, 0.80f, 0.30f, 0.30f, 0.30f, 0.35f, 1, { 0, 3, 6, 3 }, 1 },
        { "Glass Atrium",        9, 1, 0.50f, 0.90f, 0.85f, 0.25f, 0.20f, 1, 0.70f, 1, 0.50f, 0.70f, 0.50f, 0.10f, 0.55f, 0.40f, 0.40f, 0.80f, 0, { 0, 3, 1, 5 }, 2 },
        { "Aurora Screensaver",  0, 1, 0.25f, 0.70f, 0.90f, 0.60f, 0.15f, 4, 0.75f, 3, 0.45f, 0.40f, 0.35f, 0.15f, 0.50f, 0.40f, 0.35f, 0.60f, 1, { 0, 8, 1, 3 }, 3 },
    };
    return p;
}

//==============================================================================
inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float v, int) { return String (juce::roundToInt (v * 100.0f)) + "%"; });

    auto addFloat = [&] (const String& id, const String& name, float def)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 1.0f), def, pct));
    };

    const auto& init = factoryPresets().front();

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::key, 1 }, "Key", keyNames(), init.key));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::scale, 1 }, "Scale", scaleNames(), init.scale));

    addFloat (ID::density, "Density", init.density);
    addFloat (ID::gloss,   "Gloss",   init.gloss);
    addFloat (ID::space,   "Space",   init.space);
    addFloat (ID::motion,  "Motion",  init.motion);
    addFloat (ID::water,   "Water",   init.water);

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::padType, 1 }, "Pad", padNames(), init.pad));
    addFloat (ID::padLevel, "Pad Level", init.padLevel);
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::melodyType, 1 }, "Melody", melodyNames(), init.melody));
    addFloat (ID::melodyLevel, "Melody Level", init.melodyLevel);

    addFloat (ID::bells,   "Crystal Bells",  init.bells);
    addFloat (ID::chimes,  "Breeze Chimes",  init.chimes);
    addFloat (ID::meadow,  "Morning Meadow", init.meadow);
    addFloat (ID::sparkle, "Lens Flare",     init.sparkle);

    addFloat (ID::chorus,  "Chorus",  init.chorus);
    addFloat (ID::delay,   "Delay",   init.delay);
    addFloat (ID::shimmer, "Shimmer", init.shimmer);

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ID::master, 1 }, "Volume", NormalisableRange<float> (-36.0f, 6.0f, 0.1f), -3.0f,
        AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (
            [] (float v, int) { return String (v, 1) + " dB"; })));

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ID::freeRun, 1 }, "Free Run", true));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::progMode, 1 }, "Chord Mode", progModeNames(), init.progMode));
    for (int i = 0; i < 4; ++i)
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::step[i], 1 }, "Chord Step " + String (i + 1),
                                                            chordMenuNames(), init.steps[i]));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::chordLength, 1 }, "Chord Length", chordLengthNames(), init.chordLength));
    return layout;
}

} // namespace atg
