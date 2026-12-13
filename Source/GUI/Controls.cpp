#include "Controls.h"
#include "PluginProcessor.h"

namespace mrp
{
    using namespace juce;
    static constexpr float kA0 = -2.4f, kA1 = 2.4f;

    // =========================================================================================
    ScaleKnob::ScaleKnob (UIContext& c, int p, const String& l, bool b) : ctx (c), param (p), label (l), big (b)
    {
        setSliderStyle (Slider::RotaryVerticalDrag);
        setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        setRotaryParameters (kA0, kA1, true);
        setMouseDragSensitivity (big ? 280 : 220);
        setVelocityModeParameters (0.6, 1, 0.0, true, ModifierKeys::shiftModifier);
        att = std::make_unique<SliderParameterAttachment> (*ctx.proc.param (param), *this, &ctx.proc.undoManager);
        setDoubleClickReturnValue (true, paramDefs()[(size_t) param].def);
        ctx.addAnimated (this);
    }

    ScaleKnob::~ScaleKnob() { ctx.removeAnimated (this); }

    void ScaleKnob::tick (float)
    {
        const bool learn = ctx.proc.midiLearnMode.load();
        if (learn || learn != lastLearn) repaint();
        lastLearn = learn;
    }

    void ScaleKnob::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat();
        const bool hover = isMouseOverOrDragging();
        drawEngraved (g, label, r.removeFromTop (15.0f), big ? 13.0f : 11.5f);
        auto vr = r.removeFromBottom (16.0f);
        const float s = jmin (r.getWidth(), r.getHeight());
        auto ka = r.withSizeKeepingCentre (s, s);
        const auto c = ka.getCentre();
        const float R = s * 0.5f * 0.66f;
        const float norm = (float) valueToProportionOfLength (getValue());
        const float ang = kA0 + norm * (kA1 - kA0);
        const auto& d = paramDefs()[(size_t) param];
        const bool bipolar = d.min < 0.0f && d.max > 0.0f && d.unit != Unit::Db ? true : (d.min < 0.0f && d.max > 0.0f && std::abs (d.min + d.max) < 0.01f);
        const float zeroN = bipolar ? rangeFor (d).convertTo0to1 (0.0f) : 0.0f;

        // ciemny pierścień toru
        const float tr = R * 1.3f;
        Path ring;
        ring.addCentredArc (c.x, c.y, tr, tr, 0.0f, kA0, kA1, true);
        g.setColour (Colour (0xff1a1404).withAlpha (0.85f));
        g.strokePath (ring, PathStrokeType (R * 0.22f, PathStrokeType::curved, PathStrokeType::rounded));

        // kolorowa skala: łuk wartości w gradiencie
        const float a0 = kA0 + zeroN * (kA1 - kA0);
        const int segs = 40;
        for (int i = 0; i < segs; ++i)
        {
            const float t0 = (float) i / (float) segs, t1 = (float) (i + 1) / (float) segs;
            const float sa = kA0 + t0 * (kA1 - kA0), sb = kA0 + t1 * (kA1 - kA0);
            const float lo = jmin (a0, ang), hi = jmax (a0, ang);
            if (sb < lo || sa > hi) continue;
            Path seg;
            seg.addCentredArc (c.x, c.y, tr, tr, 0.0f, jmax (sa, lo), jmin (sb, hi), true);
            g.setColour (Pal::scale (0.5f * (t0 + t1)));
            g.strokePath (seg, PathStrokeType (R * 0.13f, PathStrokeType::curved, PathStrokeType::butt));
        }
        // znaczniki skali (kolorowe kreski na zewnątrz)
        const int ticks = big ? 31 : 21;
        for (int i = 0; i < ticks; ++i)
        {
            const float t = (float) i / (float) (ticks - 1);
            const float a = kA0 + t * (kA1 - kA0);
            const auto dd = angleDir (a);
            const bool major = i % 5 == 0;
            const float r1 = tr + R * 0.2f, r2 = tr + R * (major ? 0.42f : 0.32f);
            g.setColour (Colours::black.withAlpha (0.35f));
            g.drawLine ({ c + dd * r1 + Point<float> (0.0f, 0.8f), c + dd * r2 + Point<float> (0.0f, 0.8f) }, major ? 2.4f : 1.6f);
            g.setColour (Pal::scale (t).withAlpha (t <= norm + 0.001f ? 1.0f : 0.55f));
            g.drawLine ({ c + dd * r1, c + dd * r2 }, major ? 2.0f : 1.3f);
        }

        drawSilverKnob (g, c, R, ang, hover, Pal::scale (norm));

        if (ctx.proc.midiLearnMode.load())
        {
            const int cc = ctx.proc.getCCFor (param);
            const bool target = ctx.proc.getLearnTarget() == param;
            const float blink = 0.5f + 0.5f * std::sin (ctx.time * 10.0f);
            g.setColour (Pal::ledGreen.withAlpha (target ? 0.25f + 0.35f * blink : 0.15f));
            g.fillEllipse (ka.reduced (2.0f));
            if (cc >= 0)
            {
                auto b = Rectangle<float> (c.x - 20.0f, c.y - 8.0f, 40.0f, 16.0f);
                g.setColour (Colours::black.withAlpha (0.75f));
                g.fillRoundedRectangle (b, 4.0f);
                g.setColour (Pal::ledGreen);
                g.setFont (uiFont (11.0f, true));
                g.drawText ("CC " + String (cc), b, Justification::centred, false);
            }
        }

        // wartość w małym okienku
        const String txt = valueOverride ? valueOverride() : valueText (param, (float) getValue());
        const float tw = jmin (vr.getWidth(), GlyphArrangement::getStringWidth (uiFont (11.5f, true), txt) + 12.0f);
        auto box = vr.withSizeKeepingCentre (tw, 15.0f);
        g.setColour (Colour (0xff15120a).withAlpha (hover ? 0.95f : 0.85f));
        g.fillRoundedRectangle (box, 4.0f);
        g.setColour (hover ? Pal::yellowHi : Pal::yellow);
        g.setFont (uiFont (11.5f, true));
        g.drawText (txt, box, Justification::centred, false);
    }

    void ScaleKnob::mouseDown (const MouseEvent& e)
    {
        if (e.mods.isPopupMenu()) { showMenu(); return; }
        if (ctx.proc.midiLearnMode.load()) { ctx.proc.setLearnTarget (param); repaint(); return; }
        Slider::mouseDown (e);
    }

    void ScaleKnob::showMenu()
    {
        PopupMenu m;
        m.addSectionHeader (PL (paramDefs()[(size_t) param].name));
        const int cc = ctx.proc.getCCFor (param);
        m.addItem (1, PL ("MIDI Learn (kontroler sprzętowy)"));
        if (cc >= 0) m.addItem (2, PL ("Usuń przypisanie CC ") + String (cc));
        m.addSeparator();
        m.addItem (3, PL ("Wartość domyślna"));
        SafePointer<ScaleKnob> safe (this);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe] (int r)
        {
            if (safe == nullptr) return;
            if (r == 1) { safe->ctx.proc.midiLearnMode = true; safe->ctx.proc.setLearnTarget (safe->param); }
            if (r == 2) safe->ctx.proc.clearLearn (safe->param);
            if (r == 3) safe->ctx.proc.setValue (safe->param, paramDefs()[(size_t) safe->param].def);
        });
    }

    String ScaleKnob::getTooltip()
    {
        return (help.isNotEmpty() ? help : PL (paramDefs()[(size_t) param].name)) + PL ("  (Shift: precyzyjnie, dwuklik: domyślna, prawy klik: MIDI Learn)");
    }

    // =========================================================================================
    ParamButton::ParamButton (UIContext& c, int p, const String& text, Colour led) : TextButton (text)
    {
        setClickingTogglesState (true);
        setColour (TextButton::buttonOnColourId, led);
        att = std::make_unique<ButtonParameterAttachment> (*c.proc.param (p), *this, &c.proc.undoManager);
    }

    // =========================================================================================
    ChoiceButtons::ChoiceButtons (UIContext& c, int p, int cols, const StringArray& helps) : ctx (c), param (p), columns (cols)
    {
        const auto names = StringArray::fromTokens (PL (paramDefs()[(size_t) param].choices), "|", "");
        for (int i = 0; i < names.size(); ++i)
        {
            auto* b = buttons.add (new TextButton (names[i]));
            b->setClickingTogglesState (false);
            b->getProperties().set ("noLed", false);
            b->setColour (TextButton::buttonOnColourId, Pal::ledGreen);
            if (i < helps.size()) b->setTooltip (helps[i]);
            b->onClick = [this, i] { ctx.proc.setValue (param, (float) i); };
            addAndMakeVisible (b);
        }
        ctx.proc.param (param)->addListener (this);
        handleAsyncUpdate();
    }

    ChoiceButtons::~ChoiceButtons() { ctx.proc.param (param)->removeListener (this); }

    void ChoiceButtons::handleAsyncUpdate()
    {
        const int cur = roundToInt (ctx.proc.getValue (param));
        for (int i = 0; i < buttons.size(); ++i) buttons[i]->setToggleState (i == cur, dontSendNotification);
    }

    void ChoiceButtons::resized()
    {
        const int rows = (buttons.size() + columns - 1) / columns;
        const float w = (float) getWidth() / (float) columns, h = (float) getHeight() / (float) rows;
        for (int i = 0; i < buttons.size(); ++i)
            buttons[i]->setBounds (Rectangle<float> ((float) (i % columns) * w, (float) (i / columns) * h, w, h).reduced (2.0f).toNearestInt());
    }

    // =========================================================================================
    ParamCombo::ParamCombo (UIContext& c, int p)
    {
        addItemList (StringArray::fromTokens (PL (paramDefs()[(size_t) p].choices), "|", ""), 1);
        att = std::make_unique<ComboBoxParameterAttachment> (*c.proc.param (p), *this, &c.proc.undoManager);
    }
}
