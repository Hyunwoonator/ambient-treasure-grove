#include "PluginEditor.h"

using namespace juce;
using aero::Palette::ink;

namespace
{
Colour layerColour (int layer)
{
    switch (layer)
    {
        case atg::LayerPad:     return Colour (0xffc3b5ff);
        case atg::LayerMelody:  return Colour (0xff5ff0ff);
        case atg::LayerBells:   return Colour (0xffffffff);
        case atg::LayerChimes:  return Colour (0xffffe066);
        case atg::LayerSparkle: return Colour (0xffffb3e6);
        case atg::LayerWater:   return Colour (0xff4fc3ff);
        case atg::LayerMeadow:  return Colour (0xff9cf06a);
        default:                return Colours::white;
    }
}

const char* layerLabel (int layer)
{
    static const char* names[] = { "Pads", "Melody", "Bells", "Chimes", "Sparkle", "Water", "Meadow" };
    return names[jlimit (0, 6, layer)];
}

const char* chordSuffix (int type)
{
    return type == atg::ChordMaj7 ? "maj7" : type == atg::ChordAdd9 ? "add9" : "sus2";
}
} // namespace

//==============================================================================
OrbKnob::OrbKnob (AudioProcessorValueTreeState& state, const String& paramId, const String& cap,
                  const String& subCaption, Colour tint, float capSize)
    : caption (cap), sub (subCaption), captionSize (capSize)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setMouseDragSensitivity (220);
    slider.setRepaintsOnMouseActivity (true);
    slider.getProperties().set ("tint", (int) tint.getARGB());
    addAndMakeVisible (slider);

    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
    if (auto* p = state.getParameter (paramId))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));

    slider.setPopupDisplayEnabled (true, true, nullptr);
    setBufferedToImage (true);
}

void OrbKnob::parentHierarchyChanged()
{
    // keep the value bubble inside the plugin window rather than on the desktop
    if (auto* editor = findParentComponentOfClass<AudioProcessorEditor>())
        slider.setPopupDisplayEnabled (true, true, editor);
}

void OrbKnob::resized()
{
    auto r = getLocalBounds();
    const int textH = sub.isEmpty() ? (int) captionSize + 6 : (int) captionSize + 22;
    const int knob = jmax (24, jmin (r.getWidth(), r.getHeight() - textH));
    slider.setBounds (r.removeFromTop (knob).withSizeKeepingCentre (knob, knob));
}

void OrbKnob::paint (Graphics& g)
{
    auto r = getLocalBounds().withTop (slider.getBottom());
    g.setColour (ink);
    g.setFont (aero::font (captionSize, true));
    g.drawFittedText (caption, r.removeFromTop ((int) captionSize + 4), Justification::centred, 1, 0.8f);
    if (sub.isNotEmpty())
    {
        g.setColour (ink.withAlpha (0.6f));
        g.setFont (aero::font (11.5f));
        g.drawFittedText (sub, r.removeFromTop (16), Justification::centred, 1, 0.75f);
    }
}

//==============================================================================
bool DiceButton::tickAnimation()
{
    if (spin <= 0.0f) return false;
    spin = jmax (0.0f, spin - 0.05f);
    repaint();
    return true;
}

void DiceButton::paintButton (Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat().reduced (2.0f);
    const float rad = r.getHeight() * 0.5f;

    Path pill;
    pill.addRoundedRectangle (r, rad);
    DropShadow (Colour (0x55063355), 8, { 0, 3 }).drawForPath (g, pill);

    Colour top (0xff9ef06a), bot (0xff2a9a38);
    if (over) { top = top.brighter (0.15f); bot = bot.brighter (0.15f); }
    if (down) { top = top.darker (0.15f);   bot = bot.darker (0.15f); }
    g.setGradientFill (ColourGradient (bot, 0.0f, r.getY(), top, 0.0f, r.getBottom(), false));
    g.fillPath (pill);
    g.setGradientFill (ColourGradient (Colour (0xffd6ff9a).withAlpha (0.8f), r.getCentreX(), r.getBottom(),
                                       Colour (0x00d6ff9a), r.getCentreX(), r.getY(), true));
    g.fillPath (pill);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.85f), 0.0f, r.getY(), Colours::white.withAlpha (0.1f), 0.0f, r.getCentreY(), false));
    g.fillRoundedRectangle (r.withHeight (r.getHeight() * 0.5f).reduced (5.0f, 1.5f), rad * 0.5f);
    g.setColour (Colour (0xff1f7a2c).withAlpha (0.85f));
    g.strokePath (pill, PathStrokeType (1.2f));

    // little die, spins when rolled
    const auto die = Rectangle<float> (r.getX() + 11.0f, r.getCentreY() - 9.0f, 18.0f, 18.0f);
    {
        Graphics::ScopedSaveState ss (g);
        g.addTransform (AffineTransform::rotation (spin * spin * MathConstants<float>::twoPi * 1.5f, die.getCentreX(), die.getCentreY()));
        g.setColour (Colours::white);
        g.fillRoundedRectangle (die, 4.0f);
        g.setColour (Colour (0xff1f7a2c));
        g.drawRoundedRectangle (die, 4.0f, 1.0f);
        const float pip = 3.2f;
        const auto c = die.getCentre();
        for (auto p : { Point<float> (0, 0), Point<float> (-4.5f, -4.5f), Point<float> (4.5f, 4.5f), Point<float> (4.5f, -4.5f), Point<float> (-4.5f, 4.5f) })
            g.fillEllipse (c.x + p.x - pip * 0.5f, c.y + p.y - pip * 0.5f, pip, pip);
    }

    aero::drawShadowedText (g, "Dice", r.withTrimmedLeft (34.0f), aero::font (15.0f, true), Colours::white,
                            Justification::centredLeft, Colour (0x88146b22));
}

//==============================================================================
AquaDisplay::AquaDisplay (AmbientTreasureGroveProcessor& p) : proc (p)
{
    ripples.reserve (160);
}

void AquaDisplay::tick (float dt)
{
    const auto r = getLocalBounds().toFloat();
    atg::VisEvent e;
    int guard = 0;
    while (guard++ < 128 && proc.engine.visEvents.pop (e))
    {
        const int layer = jlimit (0, atg::NumLayers - 1, (int) e.layer);
        static const float life[] = { 3.2f, 1.6f, 2.4f, 2.0f, 1.0f, 1.2f, 1.1f };
        static const float size[] = { 80.0f, 34.0f, 42.0f, 28.0f, 16.0f, 22.0f, 18.0f };
        Ripple rp;
        rp.x = 24.0f + (e.pan * 0.5f + 0.5f) * (r.getWidth() - 48.0f);
        rp.y = (r.getHeight() - 62.0f) - e.pitch01 * (r.getHeight() - 120.0f);
        rp.age = 0.0f;
        rp.life = life[layer];
        rp.size = size[layer] * (0.6f + 0.4f * e.vel);
        rp.colour = layerColour (layer);
        ripples.push_back (rp);
        layerGlow[layer] = 1.0f;
    }

    for (auto& rp : ripples) rp.age += dt;
    ripples.erase (std::remove_if (ripples.begin(), ripples.end(), [] (const Ripple& rp) { return rp.age >= rp.life; }), ripples.end());
    if (ripples.size() > 140) ripples.erase (ripples.begin(), ripples.begin() + (long) (ripples.size() - 140));

    const float decay = std::pow (0.15f, dt);
    for (auto& gl : layerGlow) gl *= decay;
    sweep += dt * 0.22f;
    if (sweep > 1.0f) sweep -= 1.0f;
    level += 0.2f * (jlimit (0.0f, 1.0f, proc.engine.outputLevel.load() * 2.0f) - level);
    repaint();
}

void AquaDisplay::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (1.0f);
    Path p;
    p.addRoundedRectangle (r, 18.0f);
    DropShadow (Colour (0x55063355), 20, { 0, 7 }).drawForPath (g, p);

    g.setGradientFill (ColourGradient (Colour (0xff1396c6), 0.0f, r.getY(), Colour (0xff04304a), 0.0f, r.getBottom(), false));
    g.fillPath (p);

    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (p);

        g.setGradientFill (ColourGradient (Colour (0xff4fe0ff).withAlpha (0.25f + 0.3f * level), r.getCentreX(), r.getBottom(),
                                           Colour (0x0000aaff), r.getCentreX(), r.getY() - 20.0f, true));
        g.fillRect (r);

        // Y2K HUD grid
        g.setColour (Colours::white.withAlpha (0.05f));
        for (float y = r.getY() + 8.0f; y < r.getBottom(); y += 14.0f) g.fillRect (r.getX(), y, r.getWidth(), 1.0f);
        g.setColour (Colours::white.withAlpha (0.03f));
        for (float x = r.getX() + 8.0f; x < r.getRight(); x += 28.0f) g.fillRect (x, r.getY(), 1.0f, r.getHeight());

        // radar rings + sweep
        const Point<float> rc (r.getRight() - 78.0f, r.getY() + 78.0f);
        g.setColour (Colours::white.withAlpha (0.09f));
        for (int i = 1; i <= 3; ++i)
            g.drawEllipse (rc.x - 21.0f * (float) i, rc.y - 21.0f * (float) i, 42.0f * (float) i, 42.0f * (float) i, 1.0f);
        Path wedge;
        const float a = sweep * MathConstants<float>::twoPi;
        wedge.addPieSegment (rc.x - 63.0f, rc.y - 63.0f, 126.0f, 126.0f, a - 0.7f, a, 0.0f);
        g.setColour (Colour (0xff7ff3ff).withAlpha (0.1f));
        g.fillPath (wedge);

        // event ripples
        for (const auto& rp : ripples)
        {
            const float t = rp.age / rp.life;
            const float fade = 1.0f - t;
            const float rad = rp.size * (0.25f + 1.2f * t);
            g.setGradientFill (ColourGradient (rp.colour.withAlpha (0.3f * fade), rp.x, rp.y, rp.colour.withAlpha (0.0f), rp.x + rad * 0.8f, rp.y, true));
            g.fillEllipse (rp.x - rad, rp.y - rad * 0.6f, rad * 2.0f, rad * 1.2f);
            g.setColour (rp.colour.withAlpha (0.75f * fade));
            g.drawEllipse (rp.x - rad, rp.y - rad * 0.6f, rad * 2.0f, rad * 1.2f, 1.5f);
            const float d = 2.0f + 3.0f * fade;
            g.setColour (Colours::white.withAlpha (fade));
            g.fillEllipse (rp.x - d, rp.y - d, d * 2.0f, d * 2.0f);
        }

        // text
        const auto& keys = atg::keyNames();
        const int chordRoot = jlimit (0, 11, proc.engine.displayChordRoot.load());
        const int chordType = proc.engine.displayChordType.load();
        const int keyRoot   = jlimit (0, 11, proc.engine.displayRoot.load());
        const int scale     = jlimit (0, 1, proc.engine.displayScale.load());
        const bool growing  = proc.engine.isGenerating.load();
        const int padIdx    = jlimit (0, atg::NumPadTypes - 1, (int) proc.apvts.getRawParameterValue (atg::ID::padType)->load());
        const int melIdx    = jlimit (0, atg::NumMelodyTypes - 1, (int) proc.apvts.getRawParameterValue (atg::ID::melodyType)->load());

        g.setColour (Colours::white.withAlpha (0.65f));
        g.setFont (aero::font (11.0f, true));
        g.drawText ("NOW BLOOMING", Rectangle<float> (r.getX() + 18.0f, r.getY() + 12.0f, 200.0f, 16.0f), Justification::centredLeft);

        const String chord = keys[chordRoot] + chordSuffix (chordType);
        const auto chordRect = Rectangle<float> (r.getX() + 16.0f, r.getY() + 26.0f, r.getWidth() - 150.0f, 56.0f);
        g.setFont (aero::font (46.0f, true));
        g.setColour (Colour (0xff6ff0ff).withAlpha (0.35f));
        for (auto o : { Point<float> (-1.5f, 0), Point<float> (1.5f, 0), Point<float> (0, -1.5f), Point<float> (0, 1.5f) })
            g.drawText (chord, chordRect.translated (o.x, o.y), Justification::centredLeft);
        g.setColour (Colours::white);
        g.drawText (chord, chordRect, Justification::centredLeft);

        g.setColour (Colours::white.withAlpha (0.88f));
        g.setFont (aero::font (13.5f, true));
        g.drawText (keys[keyRoot] + " " + atg::scaleNames()[scale] + "   |   " + atg::padNames()[padIdx] + "  +  " + atg::melodyNames()[melIdx],
                    Rectangle<float> (r.getX() + 18.0f, r.getY() + 84.0f, r.getWidth() - 36.0f, 20.0f), Justification::centredLeft, true);

        aero::drawOrb (g, { r.getX() + 18.0f, r.getY() + 110.0f, 10.0f, 10.0f }, growing ? aero::Palette::lime : Colour (0xff9fb8c6), 0.0f, false);
        g.setColour (Colours::white.withAlpha (0.7f));
        g.setFont (aero::font (12.0f));
        const int mode = jlimit (0, 2, (int) proc.apvts.getRawParameterValue (atg::ID::progMode)->load());
        const int step = proc.engine.displayStep.load();
        String status = growing ? "growing  |  " + atg::progModeNames()[mode] : String ("resting  -  hold a MIDI note to grow the grove");
        if (growing && step >= 0) status << "  step " << (step + 1);
        g.drawText (status,
                    Rectangle<float> (r.getX() + 34.0f, r.getY() + 106.0f, r.getWidth() - 50.0f, 18.0f), Justification::centredLeft, true);

        // layer lights
        auto lights = r.withTop (r.getBottom() - 38.0f).reduced (12.0f, 8.0f);
        g.setColour (Colours::black.withAlpha (0.18f));
        g.fillRoundedRectangle (lights.expanded (4.0f, 3.0f), 11.0f);
        const float w = lights.getWidth() / (float) atg::NumLayers;
        for (int i = 0; i < atg::NumLayers; ++i)
        {
            auto cell = lights.removeFromLeft (w);
            const auto col = layerColour (i);
            const auto orb = Rectangle<float> (cell.getX() + 3.0f, cell.getCentreY() - 5.0f, 10.0f, 10.0f);
            aero::drawOrb (g, orb, col.interpolatedWith (Colour (0xff3a6a82), 0.55f * (1.0f - layerGlow[i])), layerGlow[i], false);
            g.setColour (Colours::white.withAlpha (0.55f + 0.45f * layerGlow[i]));
            g.setFont (aero::font (10.5f, true));
            g.drawText (layerLabel (i), cell.withTrimmedLeft (16.0f), Justification::centredLeft, true);
        }

        // glossy sheen
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.3f), 0.0f, r.getY(), Colours::white.withAlpha (0.0f), 0.0f, r.getY() + r.getHeight() * 0.4f, false));
        g.fillRoundedRectangle (r.reduced (3.0f).withHeight (r.getHeight() * 0.4f), 15.0f);
    }

    g.setColour (Colours::white.withAlpha (0.85f));
    g.strokePath (p, PathStrokeType (1.5f));
}

//==============================================================================
AmbientTreasureGroveEditor::AmbientTreasureGroveEditor (AmbientTreasureGroveProcessor& p)
    : AudioProcessorEditor (p), proc (p), display (p),
      density     (p.apvts, atg::ID::density,     "Density",        "how much grows",      Colour (0xff1fc8e8), 15.0f),
      gloss       (p.apvts, atg::ID::gloss,       "Gloss",          "shine & shimmer",     Colour (0xff7ee6ff), 15.0f),
      space       (p.apvts, atg::ID::space,       "Space",          "reverb & echo",       Colour (0xff3a8df0), 15.0f),
      motion      (p.apvts, atg::ID::motion,      "Motion",         "drift & change",      Colour (0xff6fd33a), 15.0f),
      water       (p.apvts, atg::ID::water,       "Water",          "drips & bubbles",     Colour (0xff139fc6), 15.0f),
      padLevel    (p.apvts, atg::ID::padLevel,    "Level",          "",                    Colour (0xff9c8cff), 13.0f),
      melodyLevel (p.apvts, atg::ID::melodyLevel, "Level",          "",                    Colour (0xff26c6da), 13.0f),
      bells       (p.apvts, atg::ID::bells,       "Crystal Bells",  "glass bell tones",    Colour (0xff9fdcff), 13.5f),
      chimes      (p.apvts, atg::ID::chimes,      "Breeze Chimes",  "chimes & harp gliss", Colour (0xfff7c843), 13.5f),
      meadow      (p.apvts, atg::ID::meadow,      "Morning Meadow", "birdsong & breeze",   Colour (0xff5ccb4a), 13.5f),
      sparkle     (p.apvts, atg::ID::sparkle,     "Lens Flare",     "twinkles & swooshes", Colour (0xffff8fd0), 13.5f),
      chorus      (p.apvts, atg::ID::chorus,      "Chorus",         "glassy width",        Colour (0xff8fa8ff), 13.5f),
      delay       (p.apvts, atg::ID::delay,       "Ping-Pong",      "echo bounce",         Colour (0xff5ec8ff), 13.5f),
      shimmer     (p.apvts, atg::ID::shimmer,     "Shimmer",        "octave-up halo",      Colour (0xffc0a8ff), 13.5f),
      volume      (p.apvts, atg::ID::master,      "Volume",         "output",              Colour (0xff2aa7dc), 13.5f)
{
    setLookAndFeel (&lnf);

    addAndMakeVisible (display);
    for (auto* k : { &density, &gloss, &space, &motion, &water, &padLevel, &melodyLevel,
                     &bells, &chimes, &meadow, &sparkle, &chorus, &delay, &shimmer, &volume })
        addAndMakeVisible (k);

    padBox.addItemList (atg::padNames(), 1);
    melodyBox.addItemList (atg::melodyNames(), 1);
    keyBox.addItemList (atg::keyNames(), 1);
    scaleBox.addItemList (atg::scaleNames(), 1);
    for (auto* b : { &presetBox, &padBox, &melodyBox, &keyBox, &scaleBox })
        addAndMakeVisible (b);

    using CA = AudioProcessorValueTreeState::ComboBoxAttachment;
    padAtt    = std::make_unique<CA> (p.apvts, atg::ID::padType, padBox);
    melodyAtt = std::make_unique<CA> (p.apvts, atg::ID::melodyType, melodyBox);
    keyAtt    = std::make_unique<CA> (p.apvts, atg::ID::key, keyBox);
    scaleAtt  = std::make_unique<CA> (p.apvts, atg::ID::scale, scaleBox);

    const auto& presets = atg::factoryPresets();
    for (int i = 0; i < (int) presets.size(); ++i)
        presetBox.addItem (presets[(size_t) i].name, i + 1);
    presetBox.setTextWhenNothingSelected ("Presets");
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0) proc.applyPreset (id - 1);
    };
    syncPresetBox();

    addAndMakeVisible (diceButton);
    diceButton.setTooltip ("Roll a new grove (Major / Lydian only)");
    diceButton.onClick = [this]
    {
        proc.rollDice();
        diceButton.spinUp();
        presetBox.setText ("Dice Roll", dontSendNotification);
    };

    addAndMakeVisible (freeRunButton);
    freeRunAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, atg::ID::freeRun, freeRunButton);

    // Chord Path: mode switch, four steps, chord length
    for (int i = 0; i < 3; ++i)
    {
        auto& b = modeButtons[i];
        b.setButtonText (atg::progModeNames()[i]);
        b.setRadioGroupId (4711);
        b.setClickingTogglesState (false);
        b.setConnectedEdges ((i > 0 ? Button::ConnectedOnLeft : 0) | (i < 2 ? Button::ConnectedOnRight : 0));
        b.onClick = [this, i] { proc.setParam (atg::ID::progMode, (float) i); refreshChordPath(); };
        addAndMakeVisible (b);
    }
    modeButtons[0].setTooltip ("Chords wander on their own; Motion sets the pace");
    modeButtons[1].setTooltip ("Loop the four steps; locks to Logic's bars while playing");
    modeButtons[2].setTooltip ("Freeze the current chord");

    for (int i = 0; i < 4; ++i)
    {
        auto& box = stepBoxes[i];
        box.getProperties().set ("small", true);
        box.addItemList (atg::chordMenuNames(), 1);
        addAndMakeVisible (box);
        stepAtts[i] = std::make_unique<CA> (p.apvts, atg::ID::step[i], box);
    }
    lengthBox.getProperties().set ("small", true);
    lengthBox.addItemList (atg::chordLengthNames(), 1);
    addAndMakeVisible (lengthBox);
    lengthAtt = std::make_unique<CA> (p.apvts, atg::ID::chordLength, lengthBox);
    refreshChordPath();

    for (int i = 0; i < 22; ++i)
    {
        Bubble b;
        b.x = rand.nextFloat() * (float) W;
        b.y = rand.nextFloat() * (float) H;
        b.r = 5.0f + std::pow (rand.nextFloat(), 1.8f) * 22.0f;
        b.speed = 10.0f + rand.nextFloat() * 24.0f;
        b.wobble = 3.0f + rand.nextFloat() * 7.0f;
        b.phase = rand.nextFloat() * MathConstants<float>::twoPi;
        bubbles.push_back (b);
    }

    setSize (W, H);
    startTimerHz (30);
}

AmbientTreasureGroveEditor::~AmbientTreasureGroveEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void AmbientTreasureGroveEditor::syncPresetBox()
{
    if (proc.diced.load())
    {
        if (presetBox.getSelectedId() != 0) presetBox.setText ("Dice Roll", dontSendNotification);
        return;
    }
    const int id = proc.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != id)
        presetBox.setSelectedId (id, dontSendNotification);
}

void AmbientTreasureGroveEditor::refreshChordPath()
{
    const int mode = jlimit (0, 2, (int) proc.apvts.getRawParameterValue (atg::ID::progMode)->load());
    for (int i = 0; i < 3; ++i)
        modeButtons[i].setToggleState (i == mode, dontSendNotification);

    const float alpha = mode == atg::ProgSequence ? 1.0f : 0.55f;
    for (auto& box : stepBoxes) box.setAlpha (alpha);
    lengthBox.setAlpha (alpha);

    // relabel the chord menu with real chord names for the current key + scale
    const int root  = jlimit (0, 11, proc.engine.displayRoot.load());
    const int scale = jlimit (0, 1, proc.engine.displayScale.load());
    if (root == labelRoot && scale == labelScale) return;
    labelRoot = root;
    labelScale = scale;
    for (int i = 0; i < 4; ++i)
    {
        auto& box = stepBoxes[i];
        const int id = 1 + jlimit (0, atg::kChordSkip, (int) proc.apvts.getRawParameterValue (atg::ID::step[i])->load());
        for (int c = 0; c < atg::kNumChordChoices; ++c)
        {
            int offset, type;
            atg::Engine::chordInfo (scale, c, offset, type);
            const String name = atg::keyNames()[(root + offset) % 12] + atg::Engine::chordSuffix (type)
                              + "  " + atg::chordRoman (scale, c);
            box.changeItemText (c + 1, name);
        }
        box.changeItemText (atg::kChordSkip + 1, "Skip");
        box.setSelectedId (0, dontSendNotification);   // refresh the shown text
        box.setSelectedId (id, dontSendNotification);
    }
}

//==============================================================================
void AmbientTreasureGroveEditor::resized()
{
    displayArea = { 16, 92, 400, 226 };
    macroArea   = { 428, 92, 516, 226 };
    padArea     = { 16, 330, 300, 132 };
    melodyArea  = { 328, 330, 300, 132 };
    harmonyArea = { 640, 330, 304, 132 };
    chordArea   = { 16, 474, 928, 112 };
    layerArea   = { 16, 598, 464, 150 };
    fxArea      = { 492, 598, 452, 150 };

    for (int i = 0; i < 3; ++i)
        modeButtons[i].setBounds (32 + i * 72, chordArea.getY() + 50, 72, 30);
    for (int i = 0; i < 4; ++i)
        stepBoxes[i].setBounds (266 + i * 144, chordArea.getY() + 50, 126, 30);
    lengthBox.setBounds (840, chordArea.getY() + 50, 88, 30);

    freeRunButton.setBounds (W - 16 - 116, 26, 116, 32);
    diceButton.setBounds (freeRunButton.getX() - 10 - 100, 26, 100, 32);
    presetBox.setBounds (diceButton.getX() - 10 - 230, 26, 230, 32);

    display.setBounds (displayArea);

    {
        auto r = macroArea.reduced (12, 0).withTrimmedTop (40).withTrimmedBottom (10);
        const int w = r.getWidth() / 5;
        for (auto* k : { &density, &gloss, &space, &motion, &water })
            k->setBounds (r.removeFromLeft (w).reduced (3, 0));
    }

    padBox.setBounds (padArea.getX() + 16, padArea.getY() + 40, 184, 30);
    padLevel.setBounds (padArea.getRight() - 94, padArea.getY() + 30, 84, 96);
    melodyBox.setBounds (melodyArea.getX() + 16, melodyArea.getY() + 40, 184, 30);
    melodyLevel.setBounds (melodyArea.getRight() - 94, melodyArea.getY() + 30, 84, 96);

    keyBox.setBounds (harmonyArea.getX() + 16, harmonyArea.getY() + 40, 110, 30);
    scaleBox.setBounds (harmonyArea.getX() + 136, harmonyArea.getY() + 40, 152, 30);

    {
        auto r = layerArea.reduced (8, 0).withTrimmedTop (36).withTrimmedBottom (6);
        const int w = r.getWidth() / 4;
        for (auto* k : { &bells, &chimes, &meadow, &sparkle })
            k->setBounds (r.removeFromLeft (w).reduced (2, 0));
    }
    {
        auto r = fxArea.reduced (8, 0).withTrimmedTop (36).withTrimmedBottom (6);
        const int w = r.getWidth() / 4;
        for (auto* k : { &chorus, &delay, &shimmer, &volume })
            k->setBounds (r.removeFromLeft (w).reduced (2, 0));
    }

    cacheScale = 0.0f; // force cache rebuild
}

//==============================================================================
void AmbientTreasureGroveEditor::timerCallback()
{
    const float dt = 1.0f / 30.0f;
    time += dt;
    for (auto& b : bubbles)
    {
        b.y -= b.speed * dt;
        if (b.y < -b.r * 2.0f)
        {
            b.y = (float) H + b.r + rand.nextFloat() * 40.0f;
            b.x = rand.nextFloat() * (float) W;
        }
    }
    display.tick (dt);
    diceButton.tickAnimation();
    syncPresetBox();
    refreshChordPath();
    repaint();
}

void AmbientTreasureGroveEditor::rebuildCaches (float scale)
{
    cacheScale = scale;
    const int pw = roundToInt ((float) W * scale), ph = roundToInt ((float) H * scale);

    skyCache = Image (Image::RGB, pw, ph, true);
    {
        Graphics g (skyCache);
        g.addTransform (AffineTransform::scale (scale));
        paintSky (g);
    }
    panelCache = Image (Image::ARGB, pw, ph, true);
    {
        Graphics g (panelCache);
        g.addTransform (AffineTransform::scale (scale));
        paintPanels (g);
    }
}

void AmbientTreasureGroveEditor::paint (Graphics& g)
{
    const float scale = jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (std::abs (scale - cacheScale) > 0.01f || skyCache.isNull())
        rebuildCaches (scale);

    const auto t = AffineTransform::scale (1.0f / cacheScale);
    g.drawImageTransformed (skyCache, t);
    paintAurora (g);
    paintBubbles (g);
    g.drawImageTransformed (panelCache, t);

    // glow behind the Chord Path step that is playing
    const int step = proc.engine.displayStep.load();
    if (step >= 0 && step < 4)
    {
        const auto r = stepBoxes[step].getBounds().toFloat().expanded (5.0f, 5.0f);
        const float pulse = 0.55f + 0.25f * std::sin (time * 4.0f);
        g.setColour (aero::Palette::aqua.withAlpha (0.35f * pulse));
        g.fillRoundedRectangle (r.expanded (3.0f), r.getHeight() * 0.5f + 3.0f);
        g.setColour (Colour (0xff8ee04a).withAlpha (pulse));
        g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 2.0f);
    }

    // live blurbs for the selected pad + melody voice
    const int padIdx = jlimit (0, atg::NumPadTypes - 1, (int) proc.apvts.getRawParameterValue (atg::ID::padType)->load());
    const int melIdx = jlimit (0, atg::NumMelodyTypes - 1, (int) proc.apvts.getRawParameterValue (atg::ID::melodyType)->load());
    g.setColour (ink.withAlpha (0.66f));
    g.setFont (aero::font (12.5f));
    g.drawFittedText (atg::padBlurbs()[padIdx], padArea.getX() + 18, padArea.getY() + 78, 182, 42, Justification::topLeft, 2, 0.9f);
    g.drawFittedText (atg::melodyBlurbs()[melIdx], melodyArea.getX() + 18, melodyArea.getY() + 78, 182, 42, Justification::topLeft, 2, 0.9f);
}

void AmbientTreasureGroveEditor::paintSky (Graphics& g)
{
    using namespace aero::Palette;
    const float w = (float) W, h = (float) H;

    ColourGradient sky (skyTop, 0.0f, 0.0f, horizon, 0.0f, h, false);
    sky.addColour (0.42, skyMid);
    sky.addColour (0.72, skyLow);
    g.setGradientFill (sky);
    g.fillAll();

    // sun + rays + lens flare
    const Point<float> sun (w * 0.86f, 30.0f);
    for (int i = 0; i < 9; ++i)
    {
        const float a = 1.75f + (float) i * 0.17f;
        Path ray;
        ray.addTriangle (sun.x, sun.y,
                         sun.x + 1100.0f * std::cos (a - 0.025f), sun.y + 1100.0f * std::sin (a - 0.025f),
                         sun.x + 1100.0f * std::cos (a + 0.025f), sun.y + 1100.0f * std::sin (a + 0.025f));
        g.setColour (Colours::white.withAlpha (i % 2 == 0 ? 0.07f : 0.04f));
        g.fillPath (ray);
    }
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.95f), sun.x, sun.y, Colours::white.withAlpha (0.0f), sun.x + 280.0f, sun.y, true));
    g.fillEllipse (sun.x - 280.0f, sun.y - 280.0f, 560.0f, 560.0f);

    const Point<float> flareEnd (w * 0.25f, h * 0.62f);
    const struct { float t, r; uint32 c; float a; } flares[] = {
        { 0.22f, 22.0f, 0xffffffff, 0.18f }, { 0.36f, 38.0f, 0xff8ee04a, 0.12f },
        { 0.5f, 14.0f, 0xff7fe6ff, 0.22f },  { 0.68f, 52.0f, 0xff4fc3ff, 0.08f }, { 0.8f, 18.0f, 0xffffc0f0, 0.14f } };
    for (const auto& f : flares)
    {
        const auto pt = sun + (flareEnd - sun) * f.t;
        g.setGradientFill (ColourGradient (Colour (f.c).withAlpha (f.a * 0.4f), pt.x, pt.y, Colour (f.c).withAlpha (f.a), pt.x + f.r, pt.y, true));
        g.fillEllipse (pt.x - f.r, pt.y - f.r, f.r * 2.0f, f.r * 2.0f);
    }

    // soft clouds near the horizon
    Random cr (7);
    for (int i = 0; i < 14; ++i)
    {
        const float cx = cr.nextFloat() * w, cy = h * 0.58f + cr.nextFloat() * 50.0f, rr = 50.0f + cr.nextFloat() * 70.0f;
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.45f), cx, cy, Colours::white.withAlpha (0.0f), cx + rr, cy, true));
        g.fillEllipse (cx - rr, cy - rr * 0.45f, rr * 2.0f, rr * 0.9f);
    }

    // rolling hills
    Path back;
    back.startNewSubPath (0.0f, h * 0.80f);
    back.cubicTo (w * 0.3f, h * 0.64f, w * 0.55f, h * 0.88f, w, h * 0.72f);
    back.lineTo (w, h); back.lineTo (0.0f, h); back.closeSubPath();
    g.setGradientFill (ColourGradient (Colour (0xffb4ef7a), 0.0f, h * 0.68f, Colour (0xff3ea84a), 0.0f, h, false));
    g.fillPath (back);

    Path front;
    front.startNewSubPath (0.0f, h * 0.92f);
    front.cubicTo (w * 0.35f, h * 0.78f, w * 0.65f, h * 0.99f, w, h * 0.84f);
    front.lineTo (w, h); front.lineTo (0.0f, h); front.closeSubPath();
    g.setGradientFill (ColourGradient (Colour (0xff92e05c), 0.0f, h * 0.8f, Colour (0xff23893a), 0.0f, h, false));
    g.fillPath (front);

    Path ridge;
    ridge.startNewSubPath (0.0f, h * 0.80f);
    ridge.cubicTo (w * 0.3f, h * 0.64f, w * 0.55f, h * 0.88f, w, h * 0.72f);
    g.setColour (Colours::white.withAlpha (0.45f));
    g.strokePath (ridge, PathStrokeType (2.0f));
}

void AmbientTreasureGroveEditor::paintAurora (Graphics& g)
{
    const float w = (float) W;
    for (int k = 0; k < 3; ++k)
    {
        const float fk = (float) k;
        const float baseY = 150.0f + fk * 75.0f, amp = 26.0f + 10.0f * fk;
        constexpr int steps = 28;
        Path band;
        float tops[steps + 1];
        for (int i = 0; i <= steps; ++i)
        {
            const float x = w * (float) i / (float) steps;
            tops[i] = baseY + amp * std::sin (x * 0.006f + time * (0.25f + 0.08f * fk) + fk * 1.7f)
                            + 10.0f * std::sin (x * 0.013f - time * 0.3f + fk);
            if (i == 0) band.startNewSubPath (x, tops[i]); else band.lineTo (x, tops[i]);
        }
        for (int i = steps; i >= 0; --i)
        {
            const float x = w * (float) i / (float) steps;
            band.lineTo (x, tops[i] + (34.0f - 7.0f * fk) * (0.55f + 0.45f * std::sin (x * 0.01f + time * 0.4f + fk)));
        }
        band.closeSubPath();

        ColourGradient grad (Colours::white.withAlpha (0.0f), 0.0f, 0.0f, Colours::white.withAlpha (0.0f), w, 0.0f, false);
        grad.addColour (0.4, (k == 1 ? Colour (0xffc8ff8a) : Colours::white).withAlpha (0.3f));
        grad.addColour (0.75, Colour (0xff8ff0ff).withAlpha (0.2f));
        g.setGradientFill (grad);
        g.fillPath (band);
    }
}

void AmbientTreasureGroveEditor::paintBubbles (Graphics& g)
{
    for (const auto& b : bubbles)
    {
        const float x = b.x + b.wobble * std::sin (b.phase + time * 1.3f);
        const float y = b.y;
        const Rectangle<float> r (x - b.r, y - b.r, b.r * 2.0f, b.r * 2.0f);
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.02f), x, y, Colours::white.withAlpha (0.45f), x + b.r, y, true));
        g.fillEllipse (r);
        g.setGradientFill (ColourGradient (Colour (0xff9ff6ff).withAlpha (0.6f), r.getX(), r.getY(),
                                           Colour (0xffffb8f0).withAlpha (0.45f), r.getRight(), r.getBottom(), false));
        g.drawEllipse (r, 1.0f);
        g.setColour (Colours::white.withAlpha (0.85f));
        g.fillEllipse (x - b.r * 0.58f, y - b.r * 0.64f, b.r * 0.58f, b.r * 0.32f);
    }
}

void AmbientTreasureGroveEditor::paintPanels (Graphics& g)
{
    using namespace aero;

    // logo: glossy aqua orb with a leaf
    const Rectangle<float> logo (20.0f, 16.0f, 52.0f, 52.0f);
    drawOrb (g, logo, Palette::aqua, 0.5f);
    {
        const auto c = logo.getCentre();
        Path leaf;
        leaf.startNewSubPath (c.x - 11.0f, c.y + 11.0f);
        leaf.cubicTo (c.x - 13.0f, c.y - 8.0f, c.x + 4.0f, c.y - 15.0f, c.x + 13.0f, c.y - 13.0f);
        leaf.cubicTo (c.x + 13.0f, c.y + 2.0f, c.x + 2.0f, c.y + 13.0f, c.x - 11.0f, c.y + 11.0f);
        leaf.closeSubPath();
        g.setGradientFill (ColourGradient (Colour (0xffd8ff9a), c.x, c.y - 12.0f, Colour (0xff2f9e3a), c.x, c.y + 12.0f, false));
        g.fillPath (leaf);
        g.setColour (Colours::white.withAlpha (0.75f));
        g.drawLine (c.x - 10.0f, c.y + 10.0f, c.x + 9.0f, c.y - 9.0f, 1.2f);
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.6f), c.x, logo.getY() + 3.0f, Colours::white.withAlpha (0.0f), c.x, c.y, false));
        g.fillEllipse (logo.getX() + 9.0f, logo.getY() + 3.0f, 34.0f, 20.0f);
    }

    drawShadowedText (g, "Ambient Treasure Grove", { 84.0f, 13.0f, 440.0f, 38.0f }, font (31.0f, true), Colours::white,
                      Justification::centredLeft, Colour (0x770a3d66));
    drawShadowedText (g, "frutiger aero soundscape generator", { 86.0f, 49.0f, 400.0f, 18.0f }, font (13.5f, true),
                      Colours::white.withAlpha (0.92f), Justification::centredLeft, Colour (0x550a3d66));

    drawGlassPanel (g, macroArea.toFloat(),   "Macros");
    drawGlassPanel (g, padArea.toFloat(),     "Pad Garden");
    drawGlassPanel (g, melodyArea.toFloat(),  "Melody Spring");
    drawGlassPanel (g, harmonyArea.toFloat(), "Harmony");
    drawGlassPanel (g, chordArea.toFloat(),   "Chord Path");
    drawGlassPanel (g, layerArea.toFloat(),   "Nature Layers");
    {
        const float capY = (float) chordArea.getY() + 32.0f;
        g.setColour (Palette::ink.withAlpha (0.6f));
        g.setFont (font (11.5f, true));
        g.drawText ("MODE", Rectangle<float> (34.0f, capY, 120.0f, 16.0f), Justification::centredLeft);
        for (int i = 0; i < 4; ++i)
            g.drawText ("STEP " + String (i + 1), Rectangle<float> (268.0f + (float) i * 144.0f, capY, 120.0f, 16.0f), Justification::centredLeft);
        g.drawText ("LENGTH", Rectangle<float> (842.0f, capY, 86.0f, 16.0f), Justification::centredLeft);

        // chevrons between steps
        g.setColour (Palette::teal.withAlpha (0.7f));
        for (int i = 0; i < 3; ++i)
        {
            const float cx = 266.0f + (float) i * 144.0f + 126.0f + 9.0f, cy = (float) chordArea.getY() + 65.0f;
            Path chev;
            chev.startNewSubPath (cx - 3.0f, cy - 5.0f);
            chev.lineTo (cx + 3.0f, cy);
            chev.lineTo (cx - 3.0f, cy + 5.0f);
            g.strokePath (chev, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded));
        }

        g.setColour (Palette::ink.withAlpha (0.62f));
        g.setFont (font (12.0f));
        g.drawText ("Drift wanders on its own (Motion sets the pace).   Sequence loops your steps and locks to Logic's bars "
                    "while playing.   Hold freezes the chord.",
                    Rectangle<float> (34.0f, (float) chordArea.getY() + 86.0f, 890.0f, 18.0f), Justification::centredLeft, true);
    }
    drawGlassPanel (g, fxArea.toFloat(),      "Glass FX");

    g.setColour (Palette::ink.withAlpha (0.66f));
    g.setFont (font (12.0f));
    g.drawFittedText ("Sunny chords only: maj7, add9, sus2.\nMIDI notes play the melody voice. With Free Run off, "
                      "hold a note to grow the grove in that key.",
                      harmonyArea.getX() + 16, harmonyArea.getY() + 78, harmonyArea.getWidth() - 30, 48,
                      Justification::topLeft, 3, 0.9f);
}
