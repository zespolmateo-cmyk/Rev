#include "Theme.h"
#include <map>

namespace mrp
{
    using namespace juce;

    Colour Pal::scale (float t)
    {
        static const Colour c[] = { Colour (0xff1f6bff), Colour (0xff00b4d8), Colour (0xff10c07a), Colour (0xff7ad11c),
                                    Colour (0xfff58b0f), Colour (0xffef3b3b), Colour (0xffc026d3) };
        t = jlimit (0.0f, 1.0f, t) * 6.0f;
        const int i = jmin (5, (int) t);
        return c[i].interpolatedWith (c[i + 1], t - (float) i);
    }

    Colour Pal::group (int g)
    {
        static const Colour c[kNumGroups] = { Colour (0xff1f6bff), Colour (0xffef3b3b), Colour (0xff8b5cf6), Colour (0xff00b4d8),
                                              Colour (0xff10c07a), Colour (0xfff58b0f), Colour (0xffec4899), Colour (0xff22d3ee), Colour (0xffa3e635) };
        return c[jlimit (0, kNumGroups - 1, g)];
    }

    Font uiFont (float h, bool bold) { return Font (FontOptions (h, bold ? Font::bold : Font::plain)); }
    Point<float> angleDir (float a) { return { std::sin (a), -std::cos (a) }; }

    void fillAngularMetal (Graphics& g, Point<float> c, float r, float base, float amp, Colour tint)
    {
        constexpr int segments = 72;
        const float step = MathConstants<float>::twoPi / (float) segments;
        for (int i = 0; i < segments; ++i)
        {
            const float a = (float) i * step, mid = a + step * 0.5f;
            float b = base + amp * (0.60f * std::cos (2.0f * (mid - 0.65f)) + 0.22f * std::cos (6.0f * mid + 1.1f) + 0.18f * std::cos (4.0f * (mid + 0.3f)));
            b = jlimit (0.0f, 1.0f, b);
            Path w; w.addPieSegment (c.x - r, c.y - r, 2 * r, 2 * r, a, a + step + 0.015f, 0.0f);
            g.setColour (Colour::fromFloatRGBA (b * tint.getFloatRed(), b * tint.getFloatGreen(), jmin (1.0f, (b * 1.02f + 0.01f) * tint.getFloatBlue()), 1.0f));
            g.fillPath (w);
        }
    }

    void drawMLogo (Graphics& g, Rectangle<float> area, float shine)
    {
        auto r = area.withSizeKeepingCentre (jmin (area.getWidth(), area.getHeight()), jmin (area.getWidth(), area.getHeight()));
        const auto c = r.getCentre();
        const float R = r.getWidth() * 0.5f;
        g.setColour (Colours::black.withAlpha (0.4f));
        g.fillEllipse (r.translated (0.0f, R * 0.09f));
        fillAngularMetal (g, c, R, 0.78f, 0.2f);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawEllipse (r.reduced (0.5f), jmax (0.8f, R * 0.04f));
        auto inner = r.reduced (R * 0.16f);
        ColourGradient bg (Colour (0xff15161c), c.x, c.y - R * 0.6f, Colour (0xff050507), c.x, c.y + R * 0.8f, false);
        g.setGradientFill (bg);
        g.fillEllipse (inner);
        ColourGradient glow (Pal::yellow.withAlpha (0.55f), c.x, c.y, Pal::yellow.withAlpha (0.0f), c.x + R * 0.85f, c.y, true);
        g.setGradientFill (glow);
        g.fillEllipse (inner);
        g.setColour (Pal::yellowHi.withAlpha (0.8f));
        g.drawEllipse (inner, jmax (0.6f, R * 0.035f));
        g.setFont (uiFont (R * 1.12f, true));
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawText ("M", inner.translated (0.0f, R * 0.05f), Justification::centred, false);
        g.setColour (Pal::yellowHi);
        g.drawText ("M", inner, Justification::centred, false);
        if (shine > 0.0f && shine < 1.0f)
        {
            Graphics::ScopedSaveState ss (g);
            Path clip; clip.addEllipse (inner);
            g.reduceClipRegion (clip);
            const float x = inner.getX() - R + shine * (inner.getWidth() + 2.0f * R);
            ColourGradient sweep (Colours::white.withAlpha (0.0f), x - R * 0.4f, 0.0f, Colours::white.withAlpha (0.0f), x + R * 0.4f, 0.0f, false);
            sweep.addColour (0.5, Colours::white.withAlpha (0.5f));
            g.setGradientFill (sweep);
            g.fillRect (inner);
        }
        ColourGradient gloss (Colours::white.withAlpha (0.25f), c.x, c.y - R, Colours::white.withAlpha (0.0f), c.x, c.y, false);
        g.setGradientFill (gloss);
        g.fillEllipse (inner.withHeight (inner.getHeight() * 0.55f));
    }

    void drawScrew (Graphics& g, Point<float> c, float r, float angle)
    {
        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillEllipse (c.x - r + 0.6f, c.y - r + 1.0f, 2 * r, 2 * r);
        ColourGradient grad (Colour (0xffeeeeee), c.x - r * 0.5f, c.y - r * 0.7f, Colour (0xff6f6f73), c.x + r * 0.6f, c.y + r, true);
        g.setGradientFill (grad);
        g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 0.7f);
        const auto d = angleDir (angle);
        const Point<float> p (-d.y, d.x);
        g.setColour (Colour (0xff3a3a3e));
        g.drawLine ({ c - d * (r * 0.65f), c + d * (r * 0.65f) }, r * 0.28f);
        g.drawLine ({ c - p * (r * 0.65f), c + p * (r * 0.65f) }, r * 0.28f);
    }

    namespace
    {
        void woodStrip (Graphics& g, Rectangle<float> r, bool horizontal, Random& rng)
        {
            ColourGradient wood (Colour (0xff6e3b1f), horizontal ? 0.0f : r.getX(), horizontal ? r.getY() : 0.0f,
                                 Colour (0xff3f200f), horizontal ? 0.0f : r.getRight(), horizontal ? r.getBottom() : 0.0f, false);
            wood.addColour (0.45, Colour (0xff8f5530));
            wood.addColour (0.7, Colour (0xff7a4524));
            g.setGradientFill (wood);
            g.fillRect (r);
            const float len = horizontal ? r.getWidth() : r.getHeight(), thick = horizontal ? r.getHeight() : r.getWidth();
            for (int i = 0; i < 60; ++i)
            {
                const float o0 = rng.nextFloat() * thick, amp = 0.5f + rng.nextFloat() * 2.4f, freq = 0.005f + rng.nextFloat() * 0.02f, ph = rng.nextFloat() * 6.28f;
                Path p; bool first = true;
                for (float t = 0.0f; t <= len; t += 5.0f)
                {
                    const float o = jlimit (0.0f, thick, o0 + amp * std::sin (t * freq + ph) + 0.6f * std::sin (t * freq * 3.7f));
                    const Point<float> pt = horizontal ? Point<float> (r.getX() + t, r.getY() + o) : Point<float> (r.getX() + o, r.getY() + t);
                    if (first) p.startNewSubPath (pt); else p.lineTo (pt);
                    first = false;
                }
                g.setColour ((rng.nextBool() ? Colour (0xff2a1206) : Colour (0xffd09460)).withAlpha (0.08f + rng.nextFloat() * 0.16f));
                g.strokePath (p, PathStrokeType (0.4f + rng.nextFloat() * 1.3f));
            }
            ColourGradient lac (Colours::white.withAlpha (0.14f), horizontal ? 0.0f : r.getX(), horizontal ? r.getY() : 0.0f,
                                Colours::white.withAlpha (0.0f), horizontal ? 0.0f : r.getX() + thick * 0.6f, horizontal ? r.getY() + thick * 0.6f : 0.0f, false);
            g.setGradientFill (lac);
            g.fillRect (r);
        }
    }

    void drawWoodFrame (Graphics& g, Rectangle<float> o, float t)
    {
        Random rng (4321);
        auto strip = [&] (Rectangle<float> r, bool horizontal, Path clip)
        {
            Graphics::ScopedSaveState s2 (g);
            g.reduceClipRegion (clip);
            woodStrip (g, r, horizontal, rng);
        };
        Path top, bottom, left, right;
        top.addQuadrilateral (o.getX(), o.getY(), o.getRight(), o.getY(), o.getRight() - t, o.getY() + t, o.getX() + t, o.getY() + t);
        bottom.addQuadrilateral (o.getX() + t, o.getBottom() - t, o.getRight() - t, o.getBottom() - t, o.getRight(), o.getBottom(), o.getX(), o.getBottom());
        left.addQuadrilateral (o.getX(), o.getY(), o.getX() + t, o.getY() + t, o.getX() + t, o.getBottom() - t, o.getX(), o.getBottom());
        right.addQuadrilateral (o.getRight() - t, o.getY() + t, o.getRight(), o.getY(), o.getRight(), o.getBottom(), o.getRight() - t, o.getBottom() - t);
        strip ({ o.getX(), o.getY(), o.getWidth(), t }, true, top);
        strip ({ o.getX(), o.getBottom() - t, o.getWidth(), t }, true, bottom);
        strip ({ o.getX(), o.getY(), t, o.getHeight() }, false, left);
        strip ({ o.getRight() - t, o.getY(), t, o.getHeight() }, false, right);
        g.setColour (Colours::black.withAlpha (0.45f));
        g.drawLine (o.getX(), o.getY(), o.getX() + t, o.getY() + t, 1.0f);
        g.drawLine (o.getRight(), o.getY(), o.getRight() - t, o.getY() + t, 1.0f);
        g.drawLine (o.getX(), o.getBottom(), o.getX() + t, o.getBottom() - t, 1.0f);
        g.drawLine (o.getRight(), o.getBottom(), o.getRight() - t, o.getBottom() - t, 1.0f);
        g.setColour (Colours::black.withAlpha (0.8f));
        g.drawRect (o.reduced (t - 1.0f), 2.0f);
        for (int i = 0; i < 6; ++i)
        {
            g.setColour (Colours::black.withAlpha (0.13f - (float) i * 0.02f));
            g.drawRect (o.reduced (t + (float) i), 1.0f);
        }
        const float sr = t * 0.22f;
        drawScrew (g, { o.getX() + t * 0.5f, o.getY() + t * 0.5f }, sr, 0.3f);
        drawScrew (g, { o.getRight() - t * 0.5f, o.getY() + t * 0.5f }, sr, 1.1f);
        drawScrew (g, { o.getX() + t * 0.5f, o.getBottom() - t * 0.5f }, sr, 0.7f);
        drawScrew (g, { o.getRight() - t * 0.5f, o.getBottom() - t * 0.5f }, sr, 2.1f);
    }

    void drawYellowPanel (Graphics& g, Rectangle<float> r)
    {
        ColourGradient bg (Pal::yellowHi, r.getX(), r.getY(), Pal::yellowLo, r.getX(), r.getBottom(), false);
        bg.addColour (0.35, Pal::yellow);
        g.setGradientFill (bg);
        g.fillRect (r);
        // szczotkowany lakier
        Random rng (77);
        for (int i = 0; i < 520; ++i)
        {
            const float y = r.getY() + rng.nextFloat() * r.getHeight();
            g.setColour ((rng.nextBool() ? Colours::white : Colour (0xff7a5600)).withAlpha (0.025f + rng.nextFloat() * 0.035f));
            const float x0 = r.getX() + rng.nextFloat() * r.getWidth() * 0.6f;
            g.drawHorizontalLine ((int) y, x0, jmin (r.getRight(), x0 + 80.0f + rng.nextFloat() * r.getWidth() * 0.5f));
        }
        // odblask
        ColourGradient sheen (Colours::white.withAlpha (0.16f), r.getX(), r.getY(), Colours::white.withAlpha (0.0f), r.getX() + r.getWidth() * 0.4f, r.getY() + r.getHeight() * 0.5f, false);
        g.setGradientFill (sheen);
        g.fillRect (r);
    }

    void drawEngraved (Graphics& g, const String& text, Rectangle<float> r, float size, Justification j, bool bold)
    {
        g.setFont (uiFont (size, bold).withExtraKerningFactor (0.08f));
        g.setColour (Colours::white.withAlpha (0.45f));
        g.drawText (text, r.translated (0.0f, 1.0f), j, false);
        g.setColour (Pal::ink);
        g.drawText (text, r, j, false);
    }

    void drawSection (Graphics& g, Rectangle<float> r, const String& title)
    {
        // wypukła sekcja (głęboko tłoczona blacha)
        g.setColour (Colours::black.withAlpha (0.22f));
        g.fillRoundedRectangle (r.translated (0.0f, 2.5f), 9.0f);
        ColourGradient bg (Pal::yellowHi.brighter (0.05f), r.getX(), r.getY(), Pal::yellowLo, r.getX(), r.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (r, 9.0f);
        g.setColour (Colours::white.withAlpha (0.5f));
        g.drawLine (r.getX() + 9.0f, r.getY() + 1.0f, r.getRight() - 9.0f, r.getY() + 1.0f, 1.2f);
        g.setColour (Pal::yellowDeep.withAlpha (0.9f));
        g.drawRoundedRectangle (r.reduced (0.5f), 9.0f, 1.0f);
        if (title.isNotEmpty())
        {
            auto tr = r.withHeight (20.0f).reduced (10.0f, 0.0f);
            drawEngraved (g, title, tr.translated (0.0f, 3.0f), 12.5f, Justification::centredLeft);
            g.setColour (Pal::inkSoft.withAlpha (0.35f));
            const float tw = GlyphArrangement::getStringWidth (uiFont (12.5f, true).withExtraKerningFactor (0.08f), title);
            g.drawLine (tr.getX() + tw + 10.0f, tr.getCentreY() + 3.0f, tr.getRight(), tr.getCentreY() + 3.0f, 1.0f);
        }
    }

    void drawScreen (Graphics& g, Rectangle<float> r, float corner)
    {
        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r.expanded (2.0f).translated (0.0f, 1.5f), corner + 2.0f);
        ColourGradient bezel (Colour (0xff3b3d46), r.getX(), r.getY(), Colour (0xff111216), r.getX(), r.getBottom(), false);
        g.setGradientFill (bezel);
        g.fillRoundedRectangle (r.expanded (2.0f), corner + 2.0f);
        ColourGradient bg (Colour (0xff12141b), r.getX(), r.getY(), Pal::screen, r.getX(), r.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (r, corner);
        g.setColour (Colours::white.withAlpha (0.06f));
        g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
    }

    void drawGlow (Graphics& g, Rectangle<float> r, Colour c, float radius)
    {
        for (int i = 4; i >= 1; --i)
        {
            const float k = radius * (float) i / 4.0f;
            g.setColour (c.withMultipliedAlpha (0.10f));
            g.fillRoundedRectangle (r.expanded (k), k + 2.0f);
        }
    }

    // ---- srebrne pokrętło 3D (korpus z pamięci podręcznej) ------------------------------------------------
    namespace
    {
        Image renderSilverKnob (int px)
        {
            Image img (Image::ARGB, px, px, true);
            Graphics g (img);
            const float R = (float) px * 0.5f / 1.2f;
            const Point<float> c ((float) px * 0.5f, (float) px * 0.5f - R * 0.05f);
            for (int i = 0; i < 9; ++i)
            {
                const float k = 1.0f + (float) i * 0.045f;
                g.setColour (Colour (0xff4a3500).withAlpha (0.08f));
                g.fillEllipse (c.x - R * k + R * 0.06f, c.y - R * k + R * 0.24f, 2.0f * R * k, 2.0f * R * k);
            }
            // radełkowana spódnica srebrna
            fillAngularMetal (g, c, R, 0.62f, 0.25f);
            for (int i = 0; i < 48; ++i)
            {
                const float a = (float) i * MathConstants<float>::twoPi / 48.0f;
                const auto d = angleDir (a);
                g.setColour ((i % 2) ? Colours::black.withAlpha (0.35f) : Colours::white.withAlpha (0.35f));
                g.drawLine ({ c + d * (R * 0.84f), c + d * (R * 0.985f) }, jmax (0.6f, R * 0.035f));
            }
            g.setColour (Colour (0xff3a3a40));
            g.drawEllipse (c.x - R, c.y - R, 2 * R, 2 * R, jmax (0.8f, R * 0.03f));
            // stożek boczny
            const float rb = R * 0.82f;
            ColourGradient side (Colour (0xfff2f3f6), c.x - rb, c.y - rb, Colour (0xff6c6e76), c.x + rb * 0.6f, c.y + rb, false);
            g.setGradientFill (side);
            g.fillEllipse (c.x - rb, c.y - rb, 2 * rb, 2 * rb);
            // szczotkowany wierzch
            const float rc = R * 0.66f;
            fillAngularMetal (g, c, rc, 0.8f, 0.18f);
            ColourGradient cap (Colours::white.withAlpha (0.0f), c.x, c.y - rc, Colours::black.withAlpha (0.18f), c.x, c.y + rc, false);
            g.setGradientFill (cap);
            g.fillEllipse (c.x - rc, c.y - rc, 2 * rc, 2 * rc);
            g.setColour (Colours::white.withAlpha (0.7f));
            g.drawEllipse (c.x - rc, c.y - rc, 2 * rc, 2 * rc, jmax (0.6f, R * 0.025f));
            ColourGradient spec (Colours::white.withAlpha (0.55f), c.x - rc * 0.45f, c.y - rc * 0.7f, Colours::white.withAlpha (0.0f), c.x, c.y, true);
            g.setGradientFill (spec);
            g.fillEllipse (c.x - rc, c.y - rc, 2 * rc, 2 * rc);
            return img;
        }
    }

    void drawSilverKnob (Graphics& g, Point<float> c, float R, float angle, bool hover, Colour pointer)
    {
        static std::map<int, Image> cache;
        const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
        const int px = jlimit (8, 1400, roundToInt (R * 2.0f * 1.2f * scale));
        auto it = cache.find (px);
        if (it == cache.end())
        {
            if (cache.size() > 64) cache.clear();
            it = cache.emplace (px, renderSilverKnob (px)).first;
        }
        const float size = R * 2.0f * 1.2f;
        g.setOpacity (1.0f);
        g.drawImage (it->second, Rectangle<float> (c.x - size * 0.5f, c.y - size * 0.5f + R * 0.05f, size, size));
        if (hover)
        {
            g.setColour (Colours::white.withAlpha (0.18f));
            g.fillEllipse (c.x - R * 0.66f, c.y - R * 0.66f, R * 1.32f, R * 1.32f);
        }
        // wskaźnik: grawerowana linia + kolorowa kropka
        const auto d = angleDir (angle);
        const auto p1 = c + d * (R * 0.18f), p2 = c + d * (R * 0.78f);
        g.setColour (Colours::white.withAlpha (0.6f));
        g.drawLine ({ p1.translated (0.0f, 1.0f), p2.translated (0.0f, 1.0f) }, R * 0.09f);
        g.setColour (Colour (0xff1b1c22));
        g.drawLine ({ p1, p2 }, R * 0.08f);
        const auto p3 = c + d * (R * 0.9f);
        g.setColour (pointer.withAlpha (0.45f));
        g.fillEllipse (p3.x - R * 0.13f, p3.y - R * 0.13f, R * 0.26f, R * 0.26f);
        g.setColour (pointer);
        g.fillEllipse (p3.x - R * 0.075f, p3.y - R * 0.075f, R * 0.15f, R * 0.15f);
    }
}
