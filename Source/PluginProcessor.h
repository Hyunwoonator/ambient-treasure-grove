#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "dsp/Engine.h"

class AmbientTreasureGroveProcessor : public juce::AudioProcessor
{
public:
    AmbientTreasureGroveProcessor();
    ~AmbientTreasureGroveProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // UI helpers (message thread)
    void applyPreset (int index);
    void rollDice();
    std::atomic<bool> diced { false }; // settings came from Dice rather than a factory preset

    juce::AudioProcessorValueTreeState apvts;
    atg::Engine engine;

    void setParam (const juce::String& id, float plainValue);

private:

    struct Raw
    {
        std::atomic<float>* key; std::atomic<float>* scale;
        std::atomic<float>* density; std::atomic<float>* gloss; std::atomic<float>* space;
        std::atomic<float>* motion; std::atomic<float>* water;
        std::atomic<float>* padType; std::atomic<float>* padLevel;
        std::atomic<float>* melodyType; std::atomic<float>* melodyLevel;
        std::atomic<float>* bells; std::atomic<float>* chimes; std::atomic<float>* meadow; std::atomic<float>* sparkle;
        std::atomic<float>* chorus; std::atomic<float>* delay; std::atomic<float>* shimmer;
        std::atomic<float>* master; std::atomic<float>* freeRun;
        std::atomic<float>* progMode; std::atomic<float>* chordLength; std::atomic<float>* steps[4];
    } raw {};

    int currentProgram = 0;
    std::vector<float> monoScratch = std::vector<float> (1024, 0.0f);
    juce::Random dice;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AmbientTreasureGroveProcessor)
};
