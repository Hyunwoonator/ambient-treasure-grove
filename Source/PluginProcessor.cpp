#include "PluginProcessor.h"
#include "PluginEditor.h"

AmbientTreasureGroveProcessor::AmbientTreasureGroveProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "AmbientTreasureGrove", atg::createParameterLayout())
{
    using namespace atg;
    auto get = [this] (const juce::String& id) { return apvts.getRawParameterValue (id); };
    raw.key = get (ID::key);             raw.scale = get (ID::scale);
    raw.density = get (ID::density);     raw.gloss = get (ID::gloss);   raw.space = get (ID::space);
    raw.motion = get (ID::motion);       raw.water = get (ID::water);
    raw.padType = get (ID::padType);     raw.padLevel = get (ID::padLevel);
    raw.melodyType = get (ID::melodyType); raw.melodyLevel = get (ID::melodyLevel);
    raw.bells = get (ID::bells);         raw.chimes = get (ID::chimes);
    raw.meadow = get (ID::meadow);       raw.sparkle = get (ID::sparkle);
    raw.chorus = get (ID::chorus);       raw.delay = get (ID::delay);   raw.shimmer = get (ID::shimmer);
    raw.master = get (ID::master);       raw.freeRun = get (ID::freeRun);
    raw.progMode = get (ID::progMode);   raw.chordLength = get (ID::chordLength);
    for (int i = 0; i < 4; ++i) raw.steps[i] = get (ID::step[i]);
}

bool AmbientTreasureGroveProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void AmbientTreasureGroveProcessor::prepareToPlay (double sampleRate, int)
{
    monoScratch.assign (1024, 0.0f);
    engine.prepare (sampleRate);
}

void AmbientTreasureGroveProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    atg::EngineParams p;
    p.key         = (int) raw.key->load();
    p.scale       = (int) raw.scale->load();
    p.density     = raw.density->load();
    p.gloss       = raw.gloss->load();
    p.space       = raw.space->load();
    p.motion      = raw.motion->load();
    p.water       = raw.water->load();
    p.padType     = (int) raw.padType->load();
    p.padLevel    = raw.padLevel->load();
    p.melodyType  = (int) raw.melodyType->load();
    p.melodyLevel = raw.melodyLevel->load();
    p.bells       = raw.bells->load();
    p.chimes      = raw.chimes->load();
    p.meadow      = raw.meadow->load();
    p.sparkle     = raw.sparkle->load();
    p.chorus      = raw.chorus->load();
    p.delay       = raw.delay->load();
    p.shimmer     = raw.shimmer->load();
    p.masterDb    = raw.master->load();
    p.freeRun     = raw.freeRun->load() > 0.5f;
    p.progMode    = (int) raw.progMode->load();
    p.chordLength = (int) raw.chordLength->load();
    for (int i = 0; i < 4; ++i) p.steps[i] = (int) raw.steps[i]->load();

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm())
                p.bpm = *bpm;
            p.hostPlaying = pos->getIsPlaying();
            if (auto ppq = pos->getPpqPosition())
                p.ppq = *ppq;
            else
                p.hostPlaying = false;
        }

    engine.setParams (p);

    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn())                          engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff())                    engine.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    }

    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() >= 2)
    {
        engine.render (buffer.getWritePointer (0), buffer.getWritePointer (1), n);
    }
    else if (buffer.getNumChannels() == 1)
    {
        auto* left = buffer.getWritePointer (0);
        const int chunk = (int) monoScratch.size();
        for (int pos = 0; pos < n; pos += chunk)
        {
            const int len = std::min (chunk, n - pos);
            engine.render (left + pos, monoScratch.data(), len);
            for (int i = 0; i < len; ++i) left[pos + i] = 0.5f * (left[pos + i] + monoScratch[(size_t) i]);
        }
    }
}

//==============================================================================
int AmbientTreasureGroveProcessor::getNumPrograms() { return (int) atg::factoryPresets().size(); }

const juce::String AmbientTreasureGroveProcessor::getProgramName (int index)
{
    const auto& p = atg::factoryPresets();
    return juce::isPositiveAndBelow (index, (int) p.size()) ? juce::String (p[(size_t) index].name) : juce::String();
}

void AmbientTreasureGroveProcessor::setCurrentProgram (int index) { applyPreset (index); }

void AmbientTreasureGroveProcessor::setParam (const juce::String& id, float plainValue)
{
    if (auto* param = apvts.getParameter (id))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
        param->endChangeGesture();
    }
}

void AmbientTreasureGroveProcessor::applyPreset (int index)
{
    const auto& presets = atg::factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size())) return;
    currentProgram = index;
    diced = false;
    const auto& p = presets[(size_t) index];
    using namespace atg;
    setParam (ID::key, (float) p.key);
    setParam (ID::scale, (float) p.scale);
    setParam (ID::density, p.density);
    setParam (ID::gloss, p.gloss);
    setParam (ID::space, p.space);
    setParam (ID::motion, p.motion);
    setParam (ID::water, p.water);
    setParam (ID::padType, (float) p.pad);
    setParam (ID::padLevel, p.padLevel);
    setParam (ID::melodyType, (float) p.melody);
    setParam (ID::melodyLevel, p.melodyLevel);
    setParam (ID::bells, p.bells);
    setParam (ID::chimes, p.chimes);
    setParam (ID::meadow, p.meadow);
    setParam (ID::sparkle, p.sparkle);
    setParam (ID::chorus, p.chorus);
    setParam (ID::delay, p.delay);
    setParam (ID::shimmer, p.shimmer);
    setParam (ID::progMode, (float) p.progMode);
    setParam (ID::chordLength, (float) p.chordLength);
    for (int i = 0; i < 4; ++i) setParam (ID::step[i], (float) p.steps[i]);
}

// Dice: new key, Major/Lydian only, new pad + melody voice, tasteful macro ranges.
void AmbientTreasureGroveProcessor::rollDice()
{
    using namespace atg;
    diced = true;
    auto r = [this] (float lo, float hi) { return lo + (hi - lo) * dice.nextFloat(); };
    setParam (ID::key, (float) dice.nextInt (12));
    setParam (ID::scale, (float) dice.nextInt (2));
    setParam (ID::padType, (float) dice.nextInt (NumPadTypes));
    setParam (ID::melodyType, (float) dice.nextInt (NumMelodyTypes));
    setParam (ID::density, r (0.2f, 0.65f));
    setParam (ID::gloss,   r (0.45f, 0.95f));
    setParam (ID::space,   r (0.45f, 0.9f));
    setParam (ID::motion,  r (0.2f, 0.65f));
    setParam (ID::water,   dice.nextFloat() < 0.4f ? r (0.0f, 0.15f) : r (0.2f, 0.85f));
    setParam (ID::bells,   r (0.2f, 0.7f));
    setParam (ID::chimes,  r (0.15f, 0.6f));
    setParam (ID::meadow,  dice.nextFloat() < 0.4f ? 0.0f : r (0.2f, 0.8f));
    setParam (ID::sparkle, r (0.2f, 0.7f));
    setParam (ID::shimmer, r (0.3f, 0.8f));

    // new chord path too: open on a tonic chord, then three different colours
    setParam (ID::step[0], (float) dice.nextInt (3));
    for (int i = 1; i < 4; ++i)
        setParam (ID::step[i], (float) (3 + dice.nextInt (6)));
}

//==============================================================================
void AmbientTreasureGroveProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("diced", diced.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void AmbientTreasureGroveProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = tree.getProperty ("program", 0);
            diced = (bool) tree.getProperty ("diced", false);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* AmbientTreasureGroveProcessor::createEditor()
{
    return new AmbientTreasureGroveEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AmbientTreasureGroveProcessor();
}
