// Renders the Ambient Treasure Grove app icon (1024x1024 PNG) with the plugin's own Aero drawing code.
// Build with -DATG_BUILD_TOOLS=ON, then: IconRender resources/icon.png
#include <juce_gui_basics/juce_gui_basics.h>
#include "ui/AeroLookAndFeel.h"

using namespace juce;

static void drawIcon (Graphics& g, float S)
{
    using namespace aero::Palette;
    const float unit = S / 1024.0f;
    const Rectangle<float> tile (100.0f * unit, 100.0f * unit, 824.0f * unit, 824.0f * unit);
    const float corner = 185.0f * unit;

    Path tilePath;
    tilePath.addRoundedRectangle (tile, corner);
    DropShadow (Colour (0x55052a44), (int) (28 * unit), { 0, (int) (14 * unit) }).drawForPath (g, tilePath);

    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (tilePath);

        // sky
        ColourGradient sky (skyTop, 0.0f, tile.getY(), horizon, 0.0f, tile.getBottom(), false);
        sky.addColour (0.45, skyMid);
        sky.addColour (0.75, skyLow);
        g.setGradientFill (sky);
        g.fillRect (tile);

        // sun, rays
        const Point<float> sun (tile.getRight() - 150.0f * unit, tile.getY() + 120.0f * unit);
        for (int i = 0; i < 8; ++i)
        {
            const float a = 1.9f + (float) i * 0.19f;
            Path ray;
            ray.addTriangle (sun.x, sun.y,
                             sun.x + 1400.0f * unit * std::cos (a - 0.03f), sun.y + 1400.0f * unit * std::sin (a - 0.03f),
                             sun.x + 1400.0f * unit * std::cos (a + 0.03f), sun.y + 1400.0f * unit * std::sin (a + 0.03f));
            g.setColour (Colours::white.withAlpha (i % 2 == 0 ? 0.1f : 0.05f));
            g.fillPath (ray);
        }
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.95f), sun.x, sun.y, Colours::white.withAlpha (0.0f),
                                           sun.x + 330.0f * unit, sun.y, true));
        g.fillEllipse (sun.x - 330.0f * unit, sun.y - 330.0f * unit, 660.0f * unit, 660.0f * unit);

        // hills
        const float w = tile.getWidth(), x0 = tile.getX(), b = tile.getBottom();
        Path back;
        back.startNewSubPath (x0, b - 230.0f * unit);
        back.cubicTo (x0 + w * 0.3f, b - 360.0f * unit, x0 + w * 0.6f, b - 150.0f * unit, x0 + w, b - 280.0f * unit);
        back.lineTo (x0 + w, b); back.lineTo (x0, b); back.closeSubPath();
        g.setGradientFill (ColourGradient (Colour (0xffb4ef7a), 0.0f, b - 340.0f * unit, Colour (0xff3ea84a), 0.0f, b, false));
        g.fillPath (back);
        Path front;
        front.startNewSubPath (x0, b - 110.0f * unit);
        front.cubicTo (x0 + w * 0.35f, b - 240.0f * unit, x0 + w * 0.7f, b - 40.0f * unit, x0 + w, b - 170.0f * unit);
        front.lineTo (x0 + w, b); front.lineTo (x0, b); front.closeSubPath();
        g.setGradientFill (ColourGradient (Colour (0xff92e05c), 0.0f, b - 230.0f * unit, Colour (0xff23893a), 0.0f, b, false));
        g.fillPath (front);

        // the orb with its leaf
        const float R = 235.0f * unit;
        const Point<float> c (tile.getCentreX() - 10.0f * unit, tile.getCentreY() - 30.0f * unit);
        const Rectangle<float> orb (c.x - R, c.y - R, R * 2.0f, R * 2.0f);
        aero::drawOrb (g, orb, aqua, 0.7f);

        const float k = R / 26.0f;
        Path leaf;
        leaf.startNewSubPath (c.x - 11.0f * k, c.y + 11.0f * k);
        leaf.cubicTo (c.x - 13.0f * k, c.y - 8.0f * k, c.x + 4.0f * k, c.y - 15.0f * k, c.x + 13.0f * k, c.y - 13.0f * k);
        leaf.cubicTo (c.x + 13.0f * k, c.y + 2.0f * k, c.x + 2.0f * k, c.y + 13.0f * k, c.x - 11.0f * k, c.y + 11.0f * k);
        leaf.closeSubPath();
        DropShadow (Colour (0x44063355), (int) (10 * unit), { 0, (int) (6 * unit) }).drawForPath (g, leaf);
        g.setGradientFill (ColourGradient (Colour (0xffd8ff9a), c.x, c.y - 12.0f * k, Colour (0xff2f9e3a), c.x, c.y + 12.0f * k, false));
        g.fillPath (leaf);
        g.setColour (Colours::white.withAlpha (0.8f));
        g.drawLine (c.x - 10.0f * k, c.y + 10.0f * k, c.x + 9.0f * k, c.y - 9.0f * k, 1.3f * k);

        // glass cap over the leaf
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.65f), c.x, orb.getY() + 8.0f * unit,
                                           Colours::white.withAlpha (0.0f), c.x, c.y, false));
        g.fillEllipse (orb.getX() + R * 0.3f, orb.getY() + R * 0.08f, R * 1.4f, R * 0.85f);

        // sparkle star
        auto star = [&] (Point<float> p, float size, float alpha)
        {
            Path s;
            s.startNewSubPath (p.x, p.y - size);
            s.quadraticTo (p.x, p.y, p.x + size, p.y);
            s.quadraticTo (p.x, p.y, p.x, p.y + size);
            s.quadraticTo (p.x, p.y, p.x - size, p.y);
            s.quadraticTo (p.x, p.y, p.x, p.y - size);
            s.closeSubPath();
            g.setColour (Colours::white.withAlpha (alpha));
            g.fillPath (s);
        };
        star ({ c.x + R * 0.82f, c.y - R * 0.78f }, 62.0f * unit, 0.95f);
        star ({ c.x + R * 1.12f, c.y - R * 0.38f }, 26.0f * unit, 0.8f);

        // bubbles
        const struct { float x, y, r; } bubbles[] = { { 230, 700, 46 }, { 300, 610, 24 }, { 790, 660, 34 }, { 760, 760, 18 }, { 205, 300, 20 } };
        for (const auto& bb : bubbles)
        {
            const float bx = bb.x * unit, by = bb.y * unit, br = bb.r * unit;
            const Rectangle<float> r (bx - br, by - br, br * 2.0f, br * 2.0f);
            g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.05f), bx, by, Colours::white.withAlpha (0.6f), bx + br, by, true));
            g.fillEllipse (r);
            g.setGradientFill (ColourGradient (Colour (0xff9ff6ff).withAlpha (0.8f), r.getX(), r.getY(),
                                               Colour (0xffffb8f0).withAlpha (0.6f), r.getRight(), r.getBottom(), false));
            g.drawEllipse (r, 2.5f * unit);
            g.setColour (Colours::white.withAlpha (0.9f));
            g.fillEllipse (bx - br * 0.58f, by - br * 0.64f, br * 0.58f, br * 0.32f);
        }

        // glossy top sheen across the whole tile
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.42f), 0.0f, tile.getY(),
                                           Colours::white.withAlpha (0.0f), 0.0f, tile.getY() + tile.getHeight() * 0.42f, false));
        g.fillRoundedRectangle (tile.reduced (10.0f * unit).withHeight (tile.getHeight() * 0.42f), corner - 10.0f * unit);
    }

    g.setColour (Colours::white.withAlpha (0.9f));
    g.strokePath (tilePath, PathStrokeType (6.0f * unit));
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const String path = argc > 1 ? String (argv[1]) : String ("icon.png");
    const int S = 1024;
    Image img (Image::ARGB, S, S, true);
    {
        Graphics g (img);
        drawIcon (g, (float) S);
    }
    File out = File::getCurrentWorkingDirectory().getChildFile (path);
    out.deleteFile();
    FileOutputStream os (out);
    if (! os.openedOk() || ! PNGImageFormat().writeImageToStream (img, os))
    {
        std::fprintf (stderr, "could not write %s\n", out.getFullPathName().toRawUTF8());
        return 1;
    }
    std::printf ("wrote %s\n", out.getFullPathName().toRawUTF8());
    return 0;
}
