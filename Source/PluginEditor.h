#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ui/AeroLookAndFeel.h"

//==============================================================================
class OrbKnob : public juce::Component
{
public:
    OrbKnob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId,
             const juce::String& caption, const juce::String& subCaption, juce::Colour tint, float captionSize = 14.0f);

    void resized() override;
    void paint (juce::Graphics&) override;
    void parentHierarchyChanged() override;

    juce::Slider slider;

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    juce::String caption, sub;
    float captionSize;
};

//==============================================================================
class DiceButton : public juce::Button
{
public:
    DiceButton() : juce::Button ("Dice") {}
    void spinUp() { spin = 1.0f; }
    bool tickAnimation();
    void paintButton (juce::Graphics&, bool over, bool down) override;

private:
    float spin = 0.0f;
};

//==============================================================================
class AquaDisplay : public juce::Component
{
public:
    explicit AquaDisplay (AmbientTreasureGroveProcessor&);
    void tick (float dt);
    void paint (juce::Graphics&) override;

private:
    struct Ripple { float x, y, age, life, size; juce::Colour colour; };
    AmbientTreasureGroveProcessor& proc;
    std::vector<Ripple> ripples;
    float layerGlow[atg::NumLayers] {};
    float sweep = 0.0f, level = 0.0f;
};

//==============================================================================
class AmbientTreasureGroveEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit AmbientTreasureGroveEditor (AmbientTreasureGroveProcessor&);
    ~AmbientTreasureGroveEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuildCaches (float scale);
    void paintSky (juce::Graphics&);
    void paintPanels (juce::Graphics&);
    void paintAurora (juce::Graphics&);
    void paintBubbles (juce::Graphics&);
    void syncPresetBox();

    AmbientTreasureGroveProcessor& proc;
    aero::LookAndFeel lnf;

    AquaDisplay display;
    OrbKnob density, gloss, space, motion, water;
    OrbKnob padLevel, melodyLevel;
    OrbKnob bells, chimes, meadow, sparkle;
    OrbKnob chorus, delay, shimmer, volume;

    juce::ComboBox presetBox, padBox, melodyBox, keyBox, scaleBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> padAtt, melodyAtt, keyAtt, scaleAtt;
    DiceButton diceButton;
    juce::ToggleButton freeRunButton { "Free Run" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freeRunAtt;

    // Chord Path
    juce::TextButton modeButtons[3];
    juce::ComboBox stepBoxes[4], lengthBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> stepAtts[4], lengthAtt;
    int labelRoot = -1, labelScale = -1;
    void refreshChordPath();

    juce::TooltipWindow tooltips { this, 500 };
    juce::Rectangle<int> displayArea, macroArea, padArea, melodyArea, harmonyArea, chordArea, layerArea, fxArea;

    juce::Image skyCache, panelCache;
    float cacheScale = 0.0f;

    struct Bubble { float x, y, r, speed, wobble, phase; };
    std::vector<Bubble> bubbles;
    juce::Random rand;
    float time = 0.0f;

    static constexpr int W = 960, H = 764;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AmbientTreasureGroveEditor)
};
