#include "Displays.h"
#include "PluginProcessor.h"

namespace mrp
{
    using namespace juce;
    namespace { constexpr float kDeg = 3.14159265f / 180.0f; }

    // =================================================================================================
    SpeakerView::SpeakerView (UIContext& c) : ctx (c)
    {
        ctx.addAnimated (this);
        setTooltip (PL ("Widok 3D: format wyjścia i energia pogłosu w każdym głośniku. Kliknij głośnik, aby wybrać grupę; przeciągnij w pionie - balans grupy."));
    }
    SpeakerView::~SpeakerView() { ctx.removeAnimated (this); }

    Point<float> SpeakerView::project (float x, float y, float z, float* depth) const
    {
        // obrót kamery (yaw) i perspektywa z góry/z tyłu
        const float cy = std::cos (yaw), sy = std::sin (yaw);
        const float rx = x * cy - y * sy, ry = x * sy + y * cy;
        const float pitch = 0.62f;
        const float fy = std::cos (pitch), fz = -std::sin (pitch);
        const float camY = -2.75f * fy, camZ = -2.75f * fz + 0.15f;
        const float px = rx, py = ry - camY, pz = z - camZ;
        const float xr = px;
        const float yu = py * std::sin (pitch) + pz * std::cos (pitch);
        const float zf = py * fy + pz * fz;
        if (depth) *depth = zf;
        const auto b = getLocalBounds().toFloat();
        const float focal = b.getHeight() * 1.08f;
        return { b.getCentreX() + xr / std::max (0.2f, zf) * focal, b.getCentreY() - 6.0f - yu / std::max (0.2f, zf) * focal };
    }

    void SpeakerView::tick (float dt)
    {
        layout = ctx.proc.getOutputLayout();
        yaw = 0.28f * std::sin (ctx.time * 0.25f);
        for (int s = 0; s < layout.num; ++s)
        {
            const float m = ctx.proc.engine.meter[s].load();
            const float l = jlimit (0.0f, 1.0f, (20.0f * std::log10 (m + 1.0e-6f) + 60.0f) / 54.0f);
            level[s] += (l - level[s]) * jmin (1.0f, dt * 10.0f);
            ripple[s] = std::fmod (ripple[s] + dt * (0.4f + level[s]), 1.0f);
        }
        if (isShowing()) repaint();
    }

    void SpeakerView::paint (Graphics& g)
    {
        auto b = getLocalBounds().toFloat();
        drawScreen (g, b);
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (b.reduced (2.0f).toNearestInt());
        const float freeze = ctx.proc.engine.freezeAmount.load();

        // poświata tła
        ColourGradient glow (Pal::yellow.withAlpha (0.10f), b.getCentreX(), b.getCentreY() + 20.0f, Colours::transparentBlack, b.getCentreX(), b.getY(), true);
        g.setGradientFill (glow);
        g.fillRect (b);

        // podłoga: okręgi i promienie
        const float floorZ = -0.28f;
        for (int ring = 1; ring <= 4; ++ring)
        {
            Path p; const float rr = 0.4f * (float) ring;
            for (int k = 0; k <= 64; ++k)
            {
                const float a = (float) k / 64.0f * MathConstants<float>::twoPi;
                const auto pt = project (rr * std::sin (a), rr * std::cos (a), floorZ);
                if (k == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            g.setColour (Pal::yellow.withAlpha (ring == 3 ? 0.22f : 0.1f));
            g.strokePath (p, PathStrokeType (ring == 3 ? 1.2f : 0.8f));
        }
        for (int k = 0; k < 12; ++k)
        {
            const float a = (float) k / 12.0f * MathConstants<float>::twoPi;
            g.setColour (Pal::yellow.withAlpha (0.07f));
            g.drawLine ({ project (0, 0, floorZ), project (1.6f * std::sin (a), 1.6f * std::cos (a), floorZ) }, 0.8f);
        }

        // energia pogłosu: fale od głośników
        struct Item { float depth; int s; };
        std::vector<Item> order;
        for (int s = 0; s < layout.num; ++s)
        {
            const auto& sp = layout.s[s];
            const float x = std::sin (sp.az * kDeg) * std::cos (sp.el * kDeg), y = std::cos (sp.az * kDeg) * std::cos (sp.el * kDeg);
            const float z = sp.lfe ? floorZ + 0.05f : std::sin (sp.el * kDeg) * 0.9f;
            float depth = 0.0f;
            screenPos[s] = project (sp.lfe ? 0.25f : x, sp.lfe ? 0.85f : y, z, &depth);
            order.push_back ({ depth, s });
        }
        std::sort (order.begin(), order.end(), [] (const Item& a, const Item& b2) { return a.depth > b2.depth; });

        const auto head = project (0, 0, 0);
        // promienie dźwięku do słuchacza
        for (auto& it : order)
        {
            const int s = it.s;
            if (layout.s[s].lfe) continue;
            const auto col = Pal::group (layout.s[s].group);
            g.setColour (col.withAlpha (0.08f + 0.35f * level[s]));
            g.drawLine ({ screenPos[s], head }, 1.0f + 2.0f * level[s]);
        }

        // słuchacz
        {
            const float r = 13.0f;
            ColourGradient hg (Colour (0xffe8e9ef), head.x - r * 0.4f, head.y - r * 0.5f, Colour (0xff50525a), head.x + r * 0.5f, head.y + r, true);
            g.setGradientFill (hg);
            g.fillEllipse (head.x - r, head.y - r, 2 * r, 2 * r);
            g.setColour (Colour (0xff9fa2ab));
            g.fillEllipse (head.x - r - 4.0f, head.y - 4.0f, 6.0f, 8.0f);
            g.fillEllipse (head.x + r - 2.0f, head.y - 4.0f, 6.0f, 8.0f);
            const auto nose = project (0, 0.18f, 0);
            g.setColour (Pal::yellow);
            g.drawLine ({ head, nose }, 2.0f);
        }

        for (auto& it : order)
        {
            const int s = it.s;
            const auto& sp = layout.s[s];
            const auto p = screenPos[s];
            const auto col = freeze > 0.5f ? Pal::ice : Pal::group (sp.group);
            const float sz = jlimit (8.0f, 22.0f, 26.0f / std::max (0.6f, it.depth * 0.5f));
            const bool sel = sp.group == ctx.selectedGroup;
            // fale
            for (int w = 0; w < 2; ++w)
            {
                const float t = std::fmod (ripple[s] + 0.5f * (float) w, 1.0f);
                const float rr = sz * (0.8f + 2.2f * t);
                g.setColour (col.withAlpha ((1.0f - t) * 0.5f * level[s]));
                g.drawEllipse (p.x - rr, p.y - rr * 0.6f, 2 * rr, 1.2f * rr, 1.5f);
            }
            // poświata
            ColourGradient gl (col.withAlpha (0.2f + 0.6f * level[s]), p.x, p.y, col.withAlpha (0.0f), p.x + sz * 2.2f, p.y, true);
            g.setGradientFill (gl);
            g.fillEllipse (p.x - sz * 2.2f, p.y - sz * 2.2f, sz * 4.4f, sz * 4.4f);
            // obudowa głośnika (bryła 3D)
            auto box = Rectangle<float> (p.x - sz * 0.55f, p.y - sz * 0.75f, sz * 1.1f, sz * 1.5f);
            if (sp.lfe) box = Rectangle<float> (p.x - sz * 0.8f, p.y - sz * 0.55f, sz * 1.6f, sz * 1.1f);
            g.setColour (Colours::black.withAlpha (0.5f));
            g.fillRoundedRectangle (box.translated (2.0f, 3.0f), 3.0f);
            ColourGradient bg (Colour (0xff3d3f48), box.getX(), box.getY(), Colour (0xff121318), box.getRight(), box.getBottom(), false);
            g.setGradientFill (bg);
            g.fillRoundedRectangle (box, 3.0f);
            g.setColour (sel ? Pal::yellow : col.withAlpha (0.8f));
            g.drawRoundedRectangle (box, 3.0f, sel ? 2.0f : 1.2f);
            const float cr = jmin (box.getWidth(), box.getHeight()) * 0.33f;
            const auto cc = box.getCentre().translated (0.0f, sp.lfe ? 0.0f : sz * 0.15f);
            g.setColour (col.withAlpha (0.35f + 0.65f * level[s]));
            g.fillEllipse (cc.x - cr, cc.y - cr, 2 * cr, 2 * cr);
            g.setColour (Colours::white.withAlpha (0.5f));
            g.fillEllipse (cc.x - cr * 0.3f, cc.y - cr * 0.3f, cr * 0.6f, cr * 0.6f);
            g.setFont (uiFont (10.0f, true));
            g.setColour (Pal::text.withAlpha (0.9f));
            g.drawText (sp.label, Rectangle<float> (p.x - 20.0f, box.getBottom() + 1.0f, 40.0f, 12.0f), Justification::centred, false);
        }

        // opis formatu
        g.setFont (uiFont (13.0f, true));
        g.setColour (Pal::yellow);
        g.drawText (layout.name + (layout.num > 2 ? " SURROUND / 3D" : ""), b.reduced (10.0f, 6.0f), Justification::topLeft, false);
        g.setFont (uiFont (11.0f));
        g.setColour (Pal::textDim);
        g.drawText (String (layout.num) + PL (" kanałów") + (ctx.proc.isSidechainActive() ? "  |  SC" : ""), b.reduced (10.0f, 6.0f), Justification::topRight, false);
        if (freeze > 0.01f)
        {
            g.setFont (uiFont (16.0f, true));
            g.setColour (Pal::ice.withAlpha (freeze * (0.6f + 0.4f * std::sin (ctx.time * 4.0f))));
            g.drawText ("FREEZE", b.reduced (10.0f, 8.0f), Justification::bottomRight, false);
        }
    }

    int SpeakerView::speakerAt (Point<float> p) const
    {
        for (int s = 0; s < layout.num; ++s) if (p.getDistanceFrom (screenPos[s]) < 16.0f) return s;
        return -1;
    }

    void SpeakerView::mouseDown (const MouseEvent& e)
    {
        const int s = speakerAt (e.position);
        dragGroup = -1;
        if (s < 0) return;
        ctx.selectedGroup = layout.s[s].group;
        ctx.groupChanged.sendChangeMessage();
        dragGroup = ctx.selectedGroup;
        dragStart = ctx.proc.getValue (pBalFront + dragGroup);
        dragY = e.position.y;
        ctx.proc.param (pBalFront + dragGroup)->beginChangeGesture();
    }

    void SpeakerView::mouseDrag (const MouseEvent& e)
    {
        if (dragGroup < 0) return;
        const float v = jlimit (-60.0f, 6.0f, dragStart + (dragY - e.position.y) * 0.25f);
        auto* p = ctx.proc.param (pBalFront + dragGroup);
        p->setValueNotifyingHost (p->convertTo0to1 (v));
    }

    void SpeakerView::mouseUp (const MouseEvent&)
    {
        if (dragGroup >= 0) ctx.proc.param (pBalFront + dragGroup)->endChangeGesture();
        dragGroup = -1;
    }

    // =================================================================================================
    EnvelopeView::EnvelopeView (UIContext& c) : ctx (c) { ctx.addAnimated (this); }
    EnvelopeView::~EnvelopeView() { ctx.removeAnimated (this); }

    void EnvelopeView::tick (float dt)
    {
        pulse = std::fmod (pulse + dt * 0.35f, 1.0f);
        if (isShowing()) repaint();
    }

    void EnvelopeView::paint (Graphics& g)
    {
        auto b = getLocalBounds().toFloat();
        drawScreen (g, b);
        auto& p = ctx.proc;
        const auto v = p.currentValues();
        const auto d = DerivedParams::from (v, 1000.0, p.getHostBpm());     // fs = 1000 -> predelay w ms
        const float pd = d.predelaySamples;                                     // ms
        const float T = d.timeSec * 1000.0f;                                    // ms
        const float span = jlimit (300.0f, 40000.0f, pd + T * 0.75f + 60.0f);
        auto area = b.reduced (12.0f, 10.0f).withTrimmedTop (14.0f).withTrimmedBottom (12.0f);
        auto X = [&] (float ms) { return area.getX() + area.getWidth() * jlimit (0.0f, 1.0f, ms / span); };
        auto Y = [&] (float db) { return jmap (jlimit (-60.0f, 0.0f, db), -60.0f, 0.0f, area.getBottom(), area.getY()); };

        // siatka
        g.setColour (Colours::white.withAlpha (0.06f));
        for (int db = -48; db <= 0; db += 12) g.drawHorizontalLine ((int) Y ((float) db), area.getX(), area.getRight());
        // predelay
        g.setColour (Pal::yellow.withAlpha (0.08f));
        g.fillRect (Rectangle<float> (area.getX(), area.getY(), X (pd) - area.getX(), area.getHeight()));
        g.setColour (Pal::yellow);
        g.drawLine (area.getX(), area.getBottom(), area.getX(), Y (0.0f), 2.0f);   // sygnał bezpośredni

        // wczesne odbicia (wizualizacja wzorca typu)
        const float erWin = std::vector<float> { 90, 55, 30, 12, 140, 22, 38, 180 }[(size_t) d.type] * (0.4f + 1.4f * d.erSize01) * (0.6f + 0.6f * d.size01);
        Random rng (d.type * 31 + 7);
        const float erDb = 20.0f * std::log10 (d.erGain + 1.0e-4f);
        for (int k = 0; k < 24; ++k)
        {
            const float t = pd + erWin * std::pow ((float) (k + 1) / 24.0f, 1.35f) * (0.85f + 0.3f * rng.nextFloat());
            const float lvl = erDb - 4.0f - 18.0f * (float) k / 24.0f - 6.0f * rng.nextFloat();
            g.setColour (Pal::scale (0.15f + 0.3f * (float) k / 24.0f).withAlpha (0.9f));
            g.drawLine (X (t), area.getBottom(), X (t), Y (lvl), 1.6f);
        }

        // ogon: narastanie + wykładniczy zanik
        Path tail, fill;
        const float attackMs = (10.0f + 220.0f * d.attack01) * (0.6f + 0.8f * d.size01);
        const float tailDb = 20.0f * std::log10 (d.tailGain + 1.0e-4f) - 3.0f;
        const bool freeze = v[pFreeze] > 0.5f;
        const bool gate = v[pGateOn] > 0.5f;
        const float gateEnd = pd + v[pGateHold] + 20.0f;
        bool first = true;
        for (int i = 0; i <= 200; ++i)
        {
            const float t = pd + (span - pd) * (float) i / 200.0f;
            const float rel = t - pd;
            float db = tailDb + 20.0f * std::log10 (jlimit (0.02f, 1.0f, rel / std::max (1.0f, attackMs)) + 1.0e-3f) * 0.6f;
            if (! freeze) db -= 60.0f * std::max (0.0f, rel - attackMs) / std::max (1.0f, T);
            if (gate && t > gateEnd) db -= (t - gateEnd) / std::max (5.0f, v[pGateRelease]) * 40.0f;
            const auto pt = Point<float> (X (t), Y (db));
            if (first) { tail.startNewSubPath (pt); fill.startNewSubPath (X (pd), area.getBottom()); fill.lineTo (pt); first = false; }
            else { tail.lineTo (pt); fill.lineTo (pt); }
        }
        fill.lineTo (area.getRight(), area.getBottom());
        fill.closeSubPath();
        ColourGradient fg (freeze ? Pal::ice.withAlpha (0.45f) : Pal::scale (0.3f).withAlpha (0.45f), area.getX(), area.getY(),
                           freeze ? Pal::ice.withAlpha (0.05f) : Pal::scale (0.85f).withAlpha (0.08f), area.getRight(), area.getBottom(), false);
        fg.addColour (0.5, (freeze ? Pal::ice : Pal::scale (0.55f)).withAlpha (0.25f));
        g.setGradientFill (fg);
        g.fillPath (fill);
        g.setColour (freeze ? Pal::ice : Colours::white.withAlpha (0.85f));
        g.strokePath (tail, PathStrokeType (1.8f));

        // animowany impuls biegnący po krzywej
        {
            PathFlatteningIterator it (tail);
            const float len = tail.getLength();
            const auto pt = tail.getPointAlongPath (pulse * len);
            ignoreUnused (it);
            g.setColour (Pal::yellow.withAlpha (0.35f));
            g.fillEllipse (pt.x - 7.0f, pt.y - 7.0f, 14.0f, 14.0f);
            g.setColour (Colours::white);
            g.fillEllipse (pt.x - 3.0f, pt.y - 3.0f, 6.0f, 6.0f);
        }

        g.setFont (uiFont (11.0f, true));
        g.setColour (Pal::yellow);
        const String pdTxt = v[pPdSync] > 0.5f ? pdNoteNames()[roundToInt (v[pPdNote])] + " (" + String (roundToInt (pd)) + " ms)" : String (roundToInt (pd)) + " ms";
        const String tTxt = v[pTimeSync] > 0.5f ? timeNoteNames()[roundToInt (v[pTimeNote])] + " (" + String (T / 1000.0f, 2) + " s)" : String (T / 1000.0f, 2) + " s";
        g.drawText ("PREDELAY " + pdTxt + "    RT60 " + (freeze ? String ("FREEZE") : tTxt) + "    " + engineNames()[d.engine] + " / " + typeNames()[d.type],
                    b.reduced (12.0f, 4.0f), Justification::topLeft, false);
        g.setColour (Pal::textDim);
        g.setFont (uiFont (10.0f));
        g.drawText (String (span / 1000.0f, 1) + " s", b.reduced (12.0f, 2.0f), Justification::bottomRight, false);
        g.drawText ("0", b.reduced (12.0f, 2.0f), Justification::bottomLeft, false);
    }

    // =================================================================================================
    UnmaskView::UnmaskView (UIContext& c) : ctx (c) { ctx.addAnimated (this); }
    UnmaskView::~UnmaskView() { ctx.removeAnimated (this); }

    void UnmaskView::tick (float dt)
    {
        for (int b = 0; b < 8; ++b)
        {
            const float v = -ctx.proc.engine.unmaskDb[b].load();
            shown[b] += (v - shown[b]) * jmin (1.0f, dt * 14.0f);
            peak[b] = std::max (shown[b], peak[b] - dt * 6.0f);
        }
        const float k = jlimit (0.0f, 1.0f, (20.0f * std::log10 (ctx.proc.engine.keyLevel.load() + 1.0e-6f) + 60.0f) / 60.0f);
        key += (k - key) * jmin (1.0f, dt * 12.0f);
        if (isShowing()) repaint();
    }

    void UnmaskView::paint (Graphics& g)
    {
        auto b = getLocalBounds().toFloat();
        drawScreen (g, b);
        const bool on = ctx.proc.getValue (pUnmaskOn) > 0.5f;
        auto area = b.reduced (10.0f, 8.0f);
        auto top = area.removeFromTop (14.0f);
        g.setFont (uiFont (11.0f, true));
        g.setColour (on ? Pal::ledGreen : Pal::textDim);
        g.drawText (on ? PL ("ODMASKOWYWANIE AKTYWNE") : PL ("ODMASKOWYWANIE WYŁ."), top, Justification::centredLeft, false);
        auto keyBar = area.removeFromRight (16.0f);
        area.removeFromRight (6.0f);
        auto labels = area.removeFromBottom (12.0f);
        const float w = area.getWidth() / 8.0f;
        const char* names[8] = { "125", "250", "500", "1k", "2k", "4k", "7k", "11k" };
        for (int i = 0; i < 8; ++i)
        {
            auto col = area.withX (area.getX() + w * (float) i).withWidth (w).reduced (3.0f, 0.0f);
            g.setColour (Colours::white.withAlpha (0.05f));
            g.fillRoundedRectangle (col, 3.0f);
            // tłumienie rośnie w dół od góry (0 .. 18 dB)
            const float h = col.getHeight() * jlimit (0.0f, 1.0f, shown[i] / 18.0f);
            const int segs = 12;
            for (int s = 0; s < segs; ++s)
            {
                const float y0 = col.getY() + col.getHeight() * (float) s / (float) segs;
                if (y0 - col.getY() > h) break;
                g.setColour (Pal::scale (0.2f + 0.8f * (float) s / (float) segs).withAlpha (on ? 0.95f : 0.3f));
                g.fillRoundedRectangle (Rectangle<float> (col.getX() + 1.0f, y0 + 1.0f, col.getWidth() - 2.0f, col.getHeight() / (float) segs - 2.0f), 1.5f);
            }
            const float py = col.getY() + col.getHeight() * jlimit (0.0f, 1.0f, peak[i] / 18.0f);
            g.setColour (Colours::white.withAlpha (0.7f));
            g.drawHorizontalLine ((int) py, col.getX(), col.getRight());
            g.setFont (uiFont (9.5f));
            g.setColour (Pal::textDim);
            g.drawText (names[i], labels.withX (col.getX() - 4.0f).withWidth (col.getWidth() + 8.0f), Justification::centred, false);
        }
        // poziom klucza
        g.setColour (Colours::white.withAlpha (0.05f));
        g.fillRoundedRectangle (keyBar, 3.0f);
        const float kh = keyBar.getHeight() * key;
        ColourGradient kg (Pal::scale (0.9f), 0.0f, keyBar.getY(), Pal::scale (0.15f), 0.0f, keyBar.getBottom(), false);
        g.setGradientFill (kg);
        g.fillRoundedRectangle (keyBar.withTrimmedTop (keyBar.getHeight() - kh), 3.0f);
        g.setFont (uiFont (9.0f, true));
        g.setColour (Pal::textDim);
        g.drawText ("KEY", keyBar.withY (labels.getY()).withHeight (12.0f).expanded (6.0f, 0.0f), Justification::centred, false);
    }

    // =================================================================================================
    BalancePanel::BalancePanel (UIContext& c) : ctx (c)
    {
        for (int gidx = 0; gidx < kNumGroups; ++gidx)
        {
            auto* f = faders.add (new Slider (Slider::LinearVertical, Slider::NoTextBox));
            f->setColour (Slider::thumbColourId, Pal::group (gidx));
            f->setMouseDragSensitivity (200);
            f->setVelocityModeParameters (0.6, 1, 0.0, true, ModifierKeys::shiftModifier);
            f->setDoubleClickReturnValue (true, paramDefs()[(size_t) (pBalFront + gidx)].def);
            f->setTooltip (PL ("Balans pogłosu: ") + groupName (gidx) + PL (" (automatyzowalny). Dwuklik: domyślnie."));
            atts.add (new SliderParameterAttachment (*ctx.proc.param (pBalFront + gidx), *f, &ctx.proc.undoManager));
            f->onDragStart = [this, gidx] { ctx.selectedGroup = gidx; ctx.groupChanged.sendChangeMessage(); };
            addAndMakeVisible (f);
        }
        ctx.addAnimated (this);
        ctx.groupChanged.addChangeListener (this);
    }

    BalancePanel::~BalancePanel()
    {
        ctx.groupChanged.removeChangeListener (this);
        ctx.removeAnimated (this);
    }

    void BalancePanel::tick (float dt)
    {
        const auto l = ctx.proc.getOutputLayout();
        if (l.num != layout.num || l.name != layout.name)
        {
            layout = l;
            for (int gidx = 0; gidx < kNumGroups; ++gidx) faders[gidx]->setEnabled (layout.hasGroup (gidx));
            resized();
        }
        for (int s = 0; s < layout.num; ++s)
        {
            const float m = ctx.proc.engine.outPeak[s].load();
            const float v = jlimit (0.0f, 1.0f, (20.0f * std::log10 (m + 1.0e-6f) + 60.0f) / 60.0f);
            meters[s] = v > meters[s] ? v : meters[s] - dt * 0.8f;
        }
        if (isShowing()) repaint (meterArea);
    }

    void BalancePanel::resized()
    {
        auto r = getLocalBounds().reduced (10, 4);
        r.removeFromTop (18);
        meterArea = r.removeFromRight (std::max (110, layout.num * 14 + 20));
        auto fr = r;
        const int w = fr.getWidth() / kNumGroups;
        for (int gidx = 0; gidx < kNumGroups; ++gidx)
            faders[gidx]->setBounds (fr.withX (fr.getX() + gidx * w).withWidth (w).withTrimmedBottom (14).withTrimmedTop (2).reduced (14, 0));
    }

    void BalancePanel::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat();
        drawSection (g, r, PL ("BALANS PRZESTRZENI - GRUPY GŁOŚNIKÓW"));
        for (int gidx = 0; gidx < kNumGroups; ++gidx)
        {
            auto fb = faders[gidx]->getBounds().toFloat();
            const bool on = layout.hasGroup (gidx);
            const bool sel = gidx == ctx.selectedGroup;
            if (sel && on)
            {
                g.setColour (Pal::group (gidx).withAlpha (0.18f));
                g.fillRoundedRectangle (fb.expanded (10.0f, 2.0f), 5.0f);
            }
            auto lr = Rectangle<float> (fb.getX() - 14.0f, fb.getBottom() + 1.0f, fb.getWidth() + 28.0f, 12.0f);
            g.setFont (uiFont (10.0f, true));
            g.setColour (on ? Pal::ink : Pal::inkSoft.withAlpha (0.4f));
            g.drawFittedText (groupName (gidx), lr.toNearestInt(), Justification::centred, 1, 0.7f);
            g.setColour (Pal::group (gidx).withAlpha (on ? 1.0f : 0.25f));
            g.fillEllipse (fb.getCentreX() - 3.0f, fb.getY() - 5.0f, 6.0f, 6.0f);
            if (on)
            {
                const float v = ctx.proc.getValue (pBalFront + gidx);
                g.setFont (uiFont (9.5f, true));
                g.setColour (Pal::inkSoft);
                g.drawText (v <= -59.9f ? String ("-inf") : String (v, 1), fb.withY (fb.getY() - 14.0f).withHeight (10.0f).expanded (14.0f, 0.0f), Justification::centred, false);
            }
        }
        // mierniki kanałów
        auto m = meterArea.toFloat().reduced (2.0f, 0.0f);
        drawScreen (g, m, 5.0f);
        auto inner = m.reduced (6.0f, 4.0f);
        auto lab = inner.removeFromBottom (11.0f);
        const float w = inner.getWidth() / (float) std::max (1, layout.num);
        for (int s = 0; s < layout.num; ++s)
        {
            auto bar = inner.withX (inner.getX() + w * (float) s).withWidth (w).reduced (1.5f, 0.0f);
            const int segs = 16;
            for (int k = 0; k < segs; ++k)
            {
                const float t = (float) k / (float) (segs - 1);
                const float y = bar.getBottom() - (float) (k + 1) * bar.getHeight() / (float) segs;
                g.setColour (Pal::scale (t).withAlpha (t <= meters[s] ? 1.0f : 0.12f));
                g.fillRect (Rectangle<float> (bar.getX(), y + 1.0f, bar.getWidth(), bar.getHeight() / (float) segs - 1.5f));
            }
            g.setFont (uiFont (8.5f));
            g.setColour (Pal::textDim);
            g.drawText (layout.s[s].label, lab.withX (bar.getX() - 4.0f).withWidth (bar.getWidth() + 8.0f), Justification::centred, false);
        }
    }
}
