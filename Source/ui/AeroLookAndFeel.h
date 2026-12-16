// Ambient Treasure Grove — Frutiger Aero / Y2K look and feel.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace aero
{
namespace Palette
{
    const juce::Colour skyTop   { 0xff0b6fc4 };
    const juce::Colour skyMid   { 0xff48b4ee };
    const juce::Colour skyLow   { 0xffbdefff };
    const juce::Colour horizon  { 0xffeafcff };
    const juce::Colour aqua     { 0xff1fc8e8 };
    const juce::Colour teal     { 0xff0b8faf };
    const juce::Colour deep     { 0xff06405e };
    const juce::Colour ink      { 0xff0b3d5c };
    const juce::Colour lime     { 0xff8ee04a };
    const juce::Colour grass    { 0xff34b248 };
    const juce::Colour border   { 0xff4fb3e0 };
}

inline juce::String U (const char* utf8) { return juce::String::fromUTF8 (utf8); }

juce::Font font (float height, bool bold = false);

void drawOrb (juce::Graphics&, juce::Rectangle<float> r, juce::Colour tint, float halo = 0.0f, bool shadow = true);
void drawGlassPanel (juce::Graphics&, juce::Rectangle<float> r, const juce::String& title, float radius = 18.0f);
void drawShadowedText (juce::Graphics&, const juce::String& text, juce::Rectangle<float> r, juce::Font f,
                       juce::Colour colour, juce::Justification just, juce::Colour shadow = juce::Colour (0x660a3d66));

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown, int buttonX, int buttonY,
                       int buttonW, int buttonH, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;

    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>& area, bool isSeparator, bool isActive,
                            bool isHighlighted, bool isTicked, bool hasSubMenu, const juce::String& text,
                            const juce::String& shortcutKeyText, const juce::Drawable* icon,
                            const juce::Colour* textColour) override;
    juce::Font getPopupMenuFont() override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;

    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>& tip,
                     const juce::Rectangle<float>& body) override;
    juce::Font getSliderPopupFont (juce::Slider&) override;
};

} // namespace aero
