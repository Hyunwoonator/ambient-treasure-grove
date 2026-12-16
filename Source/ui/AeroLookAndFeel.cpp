#include "AeroLookAndFeel.h"

namespace aero
{
using namespace juce;

Font font (float height, bool bold)
{
    return Font (FontOptions ("Avenir Next", height, bold ? Font::bold : Font::plain));
}

//==============================================================================
void drawOrb (Graphics& g, Rectangle<float> r, Colour tint, float halo, bool shadow)
{
    const auto c = r.getCentre();
    const float rad = r.getWidth() * 0.5f;

    if (halo > 0.0f)
    {
        g.setGradientFill (ColourGradient (tint.withAlpha (0.55f * halo), c.x, c.y,
                                           tint.withAlpha (0.0f), c.x + rad * 1.6f, c.y, true));
        g.fillEllipse (r.expanded (rad * 0.6f));
    }

    if (shadow)
    {
        Path circle;
        circle.addEllipse (r);
        DropShadow (Colour (0x55063355), jmax (2, (int) (rad * 0.3f)), { 0, jmax (1, (int) (rad * 0.12f)) }).drawForPath (g, circle);
    }

    // body: saturated top, bright refracted glow at the bottom
    g.setGradientFill (ColourGradient (tint.darker (0.45f), c.x, r.getY(), tint.brighter (0.25f), c.x, r.getBottom(), false));
    g.fillEllipse (r);

    g.setGradientFill (ColourGradient (tint.brighter (1.0f).withAlpha (0.9f), c.x, r.getBottom() - rad * 0.18f,
                                       tint.withAlpha (0.0f), c.x, r.getBottom() - rad * 1.25f, true));
    g.fillEllipse (r);

    // rim
    g.setColour (tint.darker (0.8f).withAlpha (0.55f));
    g.drawEllipse (r.reduced (0.5f), 1.0f);

    // specular cap
    const auto hl = Rectangle<float> (r.getX() + rad * 0.2f, r.getY() + rad * 0.05f, rad * 1.6f, rad * 0.95f);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.95f), c.x, hl.getY(),
                                       Colours::white.withAlpha (0.04f), c.x, hl.getBottom(), false));
    g.fillEllipse (hl);

    // tiny glint
    g.setColour (Colours::white.withAlpha (0.9f));
    g.fillEllipse (r.getX() + rad * 0.48f, r.getY() + rad * 0.3f, rad * 0.16f, rad * 0.1f);
}

void drawShadowedText (Graphics& g, const String& text, Rectangle<float> r, Font f, Colour colour,
                       Justification just, Colour shadow)
{
    g.setFont (f);
    g.setColour (shadow);
    g.drawText (text, r.translated (0.0f, 1.5f), just, true);
    g.setColour (colour);
    g.drawText (text, r, just, true);
}

void drawGlassPanel (Graphics& g, Rectangle<float> r, const String& title, float radius)
{
    Path p;
    p.addRoundedRectangle (r, radius);
    DropShadow (Colour (0x380a3d66), 20, { 0, 7 }).drawForPath (g, p);

    // frosted body
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.66f), r.getX(), r.getY(),
                                       Colours::white.withAlpha (0.30f), r.getX(), r.getBottom(), false));
    g.fillPath (p);
    g.setGradientFill (ColourGradient (Colour (0xff7fdcff).withAlpha (0.0f), r.getX(), r.getCentreY(),
                                       Colour (0xff7fdcff).withAlpha (0.25f), r.getX(), r.getBottom(), false));
    g.fillPath (p);

    // glossy top band
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (p);
        const auto top = r.withHeight (jmin (38.0f, r.getHeight() * 0.35f));
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.8f), r.getX(), top.getY(),
                                           Colours::white.withAlpha (0.05f), r.getX(), top.getBottom(), false));
        g.fillRect (top);
    }

    g.setColour (Colours::white.withAlpha (0.95f));
    g.strokePath (p, PathStrokeType (1.4f));
    Path inner;
    inner.addRoundedRectangle (r.reduced (1.6f), radius - 1.6f);
    g.setColour (Colour (0xff0a77b0).withAlpha (0.18f));
    g.strokePath (inner, PathStrokeType (1.0f));

    if (title.isNotEmpty())
    {
        drawOrb (g, { r.getX() + 14.0f, r.getY() + 12.0f, 12.0f, 12.0f }, Palette::aqua, 0.0f, false);
        g.setFont (font (14.5f, true));
        g.setColour (Palette::ink);
        g.drawText (title, Rectangle<float> (r.getX() + 32.0f, r.getY() + 6.0f, r.getWidth() - 44.0f, 24.0f),
                    Justification::centredLeft, true);
    }
}

//==============================================================================
LookAndFeel::LookAndFeel()
{
    setColour (ComboBox::textColourId, Palette::ink);
    setColour (ComboBox::outlineColourId, Palette::border);
    setColour (PopupMenu::backgroundColourId, Colour (0xf2f4fcff));
    setColour (PopupMenu::textColourId, Palette::ink);
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (ToggleButton::textColourId, Palette::deep);
    setColour (Label::textColourId, Palette::ink);
    setColour (BubbleComponent::backgroundColourId, Colours::white);
    setColour (TooltipWindow::textColourId, Palette::ink);
}

void LookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int width, int height, float sliderPos,
                                    float startAngle, float endAngle, Slider& s)
{
    const auto bounds = Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
    const float size = jmin (bounds.getWidth(), bounds.getHeight());
    const auto r = bounds.withSizeKeepingCentre (size, size);
    const auto c = r.getCentre();
    const float radius = size * 0.5f;
    const float trackW = jmax (3.5f, radius * 0.13f);
    const float arcR = radius - trackW * 0.5f;

    Colour tint = Palette::aqua;
    if (s.getProperties().contains ("tint"))
        tint = Colour ((uint32) (int) s.getProperties()["tint"]);

    // track
    Path bg;
    bg.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (Colour (0xff0a5a80).withAlpha (0.16f));
    g.strokePath (bg, PathStrokeType (trackW + 2.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (Colours::white.withAlpha (0.75f));
    g.strokePath (bg, PathStrokeType (trackW, PathStrokeType::curved, PathStrokeType::rounded));

    // value arc: aqua -> lime sweep with glow
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    if (sliderPos > 0.001f)
    {
        Path val;
        val.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, angle, true);
        g.setColour (tint.withAlpha (0.28f));
        g.strokePath (val, PathStrokeType (trackW * 2.2f, PathStrokeType::curved, PathStrokeType::rounded));
        ColourGradient grad (tint.brighter (0.2f), r.getX(), r.getBottom(), Palette::lime, r.getRight(), r.getY(), false);
        g.setGradientFill (grad);
        g.strokePath (val, PathStrokeType (trackW, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (Colours::white.withAlpha (0.6f));
        g.strokePath (val, PathStrokeType (trackW * 0.3f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // glossy orb
    const float orbR = radius - trackW * 2.1f;
    const float halo = s.isMouseOverOrDragging() ? 0.8f : 0.0f;
    drawOrb (g, { c.x - orbR, c.y - orbR, orbR * 2.0f, orbR * 2.0f }, tint, halo);

    // pointer pearl
    const auto pt = c.getPointOnCircumference (orbR * 0.7f, angle);
    const float dot = jmax (3.0f, orbR * 0.16f);
    g.setColour (Colours::white.withAlpha (0.45f));
    g.fillEllipse (pt.x - dot, pt.y - dot, dot * 2.0f, dot * 2.0f);
    g.setColour (Colours::white);
    g.fillEllipse (pt.x - dot * 0.6f, pt.y - dot * 0.6f, dot * 1.2f, dot * 1.2f);
}

//==============================================================================
void LookAndFeel::drawComboBox (Graphics& g, int width, int height, bool, int, int, int, int, ComboBox& box)
{
    const auto r = Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (1.0f);
    const float rad = r.getHeight() * 0.5f;
    const bool hot = box.isMouseOver (true);

    g.setGradientFill (ColourGradient (Colours::white, 0.0f, r.getY(), Colour (hot ? 0xffbfeaff : 0xffd2f1ff), 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, rad);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.9f), 0.0f, r.getY(), Colours::white.withAlpha (0.1f), 0.0f, r.getCentreY(), false));
    g.fillRoundedRectangle (r.withHeight (r.getHeight() * 0.5f).reduced (4.0f, 1.0f), rad * 0.5f);
    g.setColour (Palette::border);
    g.drawRoundedRectangle (r, rad, 1.2f);

    const auto b = Rectangle<float> (r.getRight() - r.getHeight(), r.getY(), r.getHeight(), r.getHeight()).reduced (3.0f);
    drawOrb (g, b, Palette::aqua, 0.0f, false);
    Path tri;
    const auto bc = b.getCentre();
    const float t = b.getWidth() * 0.2f;
    tri.addTriangle (bc.x - t, bc.y - t * 0.45f, bc.x + t, bc.y - t * 0.45f, bc.x, bc.y + t * 0.75f);
    g.setColour (Colours::white);
    g.fillPath (tri);
}

Font LookAndFeel::getComboBoxFont (ComboBox& box)
{
    const float h = box.getProperties().contains ("small") ? 13.0f : 15.0f;
    return font (jmin (h, (float) box.getHeight() * 0.5f), true);
}

void LookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (12, 1, box.getWidth() - box.getHeight() - 14, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

void LookAndFeel::drawPopupMenuBackground (Graphics& g, int width, int height)
{
    const auto r = Rectangle<float> (0.0f, 0.0f, (float) width, (float) height);
    g.setGradientFill (ColourGradient (Colour (0xfffbfeff), 0.0f, 0.0f, Colour (0xffdff5ff), 0.0f, (float) height, false));
    g.fillRect (r);
    g.setColour (Palette::border.withAlpha (0.7f));
    g.drawRect (r, 1.0f);
}

void LookAndFeel::drawPopupMenuItem (Graphics& g, const Rectangle<int>& area, bool isSeparator, bool isActive,
                                     bool isHighlighted, bool isTicked, bool, const String& text,
                                     const String&, const Drawable*, const Colour*)
{
    if (isSeparator)
    {
        g.setColour (Palette::border.withAlpha (0.4f));
        g.fillRect (area.reduced (8, area.getHeight() / 2).withHeight (1));
        return;
    }

    auto r = area.toFloat().reduced (3.0f, 1.5f);
    if (isHighlighted && isActive)
    {
        g.setGradientFill (ColourGradient (Colour (0xff5fd6f5), 0.0f, r.getY(), Colour (0xff0c97c9), 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (Colours::white.withAlpha (0.35f));
        g.fillRoundedRectangle (r.withHeight (r.getHeight() * 0.5f).reduced (4.0f, 1.0f), r.getHeight() * 0.25f);
    }

    if (isTicked)
        drawOrb (g, Rectangle<float> (r.getX() + 6.0f, r.getCentreY() - 5.0f, 10.0f, 10.0f), Palette::lime, 0.0f, false);

    g.setColour (isHighlighted ? Colours::white : Palette::ink.withAlpha (isActive ? 1.0f : 0.4f));
    g.setFont (getPopupMenuFont());
    g.drawText (text, r.withTrimmedLeft (22.0f), Justification::centredLeft, true);
}

Font LookAndFeel::getPopupMenuFont() { return font (15.0f, true); }

//==============================================================================
void LookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    auto track = r.removeFromLeft (r.getHeight() * 1.75f).reduced (2.0f);
    const float tr = track.getHeight() * 0.5f;
    const bool on = b.getToggleState();

    Path tp;
    tp.addRoundedRectangle (track, tr);
    DropShadow (Colour (0x44063355), 6, { 0, 2 }).drawForPath (g, tp);

    if (on) g.setGradientFill (ColourGradient (Colour (0xff3aa83f), 0.0f, track.getY(), Colour (0xffa6f06e), 0.0f, track.getBottom(), false));
    else    g.setGradientFill (ColourGradient (Colour (0xff9fb8c6), 0.0f, track.getY(), Colour (0xffe6f2f8), 0.0f, track.getBottom(), false));
    g.fillPath (tp);
    g.setColour (Colours::white.withAlpha (0.9f));
    g.strokePath (tp, PathStrokeType (1.2f));

    const float k = track.getHeight() - 4.0f;
    const auto knob = Rectangle<float> (on ? track.getRight() - k - 2.0f : track.getX() + 2.0f, track.getY() + 2.0f, k, k);
    drawOrb (g, knob, on ? Colour (0xffeafff0) : Colour (0xfff2f8fb), highlighted ? 0.6f : 0.0f, false);

    drawShadowedText (g, b.getButtonText(), r.withTrimmedLeft (8.0f), font (14.5f, true),
                      b.findColour (ToggleButton::textColourId), Justification::centredLeft,
                      Colours::white.withAlpha (0.7f));
}

//==============================================================================
// Segmented glossy pills (Chord Path mode switch)
void LookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f, 1.0f);
    const float rad = r.getHeight() * 0.5f;
    const bool cl = b.isConnectedOnLeft(), cr = b.isConnectedOnRight();
    Path p;
    p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), rad, rad, ! cl, ! cr, ! cl, ! cr);

    const bool on = b.getToggleState();
    if (on)
        g.setGradientFill (ColourGradient (Colour (0xff0a86bd), 0.0f, r.getY(), Colour (0xff5fe0ff), 0.0f, r.getBottom(), false));
    else
        g.setGradientFill (ColourGradient (Colours::white, 0.0f, r.getY(), Colour (over ? 0xffbfeaff : 0xffd2f1ff), 0.0f, r.getBottom(), false));
    g.fillPath (p);
    if (down) { g.setColour (Colours::black.withAlpha (0.08f)); g.fillPath (p); }

    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (p);
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (on ? 0.45f : 0.85f), 0.0f, r.getY(),
                                           Colours::white.withAlpha (0.05f), 0.0f, r.getCentreY(), false));
        g.fillRect (r.withHeight (r.getHeight() * 0.5f).reduced (2.0f, 1.0f));
    }
    g.setColour (Palette::border);
    g.strokePath (p, PathStrokeType (1.1f));
}

void LookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    const bool on = b.getToggleState();
    g.setFont (font (13.5f, true));
    if (on)
    {
        g.setColour (Colour (0x66053a55));
        g.drawText (b.getButtonText(), b.getLocalBounds().toFloat().translated (0.0f, 1.0f), Justification::centred);
    }
    g.setColour (on ? Colours::white : Palette::ink);
    g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred);
}

//==============================================================================
void LookAndFeel::drawBubble (Graphics& g, BubbleComponent&, const Point<float>&, const Rectangle<float>& body)
{
    g.setGradientFill (ColourGradient (Colours::white, 0.0f, body.getY(), Colour (0xffcfefff), 0.0f, body.getBottom(), false));
    g.fillRoundedRectangle (body, body.getHeight() * 0.5f);
    g.setColour (Palette::border);
    g.drawRoundedRectangle (body.reduced (0.5f), body.getHeight() * 0.5f, 1.0f);
}

Font LookAndFeel::getSliderPopupFont (Slider&) { return font (14.0f, true); }

} // namespace aero
