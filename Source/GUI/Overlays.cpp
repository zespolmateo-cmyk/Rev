#include "Overlays.h"
#include "PluginProcessor.h"

namespace mrp
{
    using namespace juce;

    static Rectangle<int> cardBounds (const Component& c, int w, int h) { return c.getLocalBounds().withSizeKeepingCentre (w, h); }

    static void paintCard (Graphics& g, Rectangle<float> card, float appear, const String& title, const String& subtitle, float time)
    {
        drawGlow (g, card, Pal::yellow.withAlpha (0.4f * appear), 14.0f);
        ColourGradient bg (Colour (0xff1c1d24), card.getX(), card.getY(), Colour (0xff0b0c10), card.getX(), card.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (card, 12.0f);
        g.setColour (Pal::yellow.withAlpha (0.85f));
        g.drawRoundedRectangle (card.reduced (0.5f), 12.0f, 1.5f);
        auto t = card.reduced (24.0f, 14.0f).removeFromTop (32.0f);
        const float sweep = std::fmod (time * 0.35f, 1.0f);
        ColourGradient tg (Pal::yellow, t.getX() + t.getWidth() * (sweep - 0.5f), 0.0f, Pal::scale (0.15f), t.getX() + t.getWidth() * (sweep + 0.5f), 0.0f, false);
        tg.addColour (0.5, Colours::white);
        g.setGradientFill (tg);
        g.setFont (uiFont (23.0f, true).withExtraKerningFactor (0.1f));
        g.drawText (title, t, Justification::centredLeft, false);
        g.setColour (Pal::textDim);
        g.setFont (uiFont (12.0f));
        g.drawText (subtitle, t.translated (0.0f, 24.0f), Justification::centredLeft, false);
    }

    // =================================================================================================
    PresetBrowser::PresetBrowser (UIContext& c) : ctx (c)
    {
        search.setTextToShowWhenEmpty (PL ("Szukaj: np. wokal plate jasny, hall duży, surround, perkusja..."), Pal::textDim);
        search.setFont (uiFont (15.0f));
        search.onTextChange = [this] { refresh(); };
        search.setColour (TextEditor::textColourId, Pal::text);
        addAndMakeVisible (search);
        list.setRowHeight (26);
        list.setColour (ListBox::backgroundColourId, Colour (0xff0d0e12));
        addAndMakeVisible (list);
        for (auto* b : { &load, &fav, &addTag, &delTag, &save, &import, &close, &clearTags }) addAndMakeVisible (b);

        load.onClick = [this] { if (selectedPreset() >= 0) ctx.proc.loadPreset (selectedPreset()); };
        fav.onClick = [this]
        {
            const int p = selectedPreset(); if (p < 0) return;
            ctx.proc.library.setFavourite (p, ! ctx.proc.library.isFavourite (p));
            list.repaint();
        };
        addTag.onClick = [this]
        {
            const int p = selectedPreset(); if (p < 0) return;
            askText (PL ("Dodaj tag do: ") + ctx.proc.library[p].name, {}, [this, p] (const String& t)
            {
                for (auto& tag : StringArray::fromTokens (t, ",", "")) ctx.proc.library.addUserTag (p, tag);
                rebuildTags(); list.repaint();
            });
        };
        delTag.onClick = [this]
        {
            const int p = selectedPreset(); if (p < 0) return;
            PopupMenu m;
            const auto tags = ctx.proc.library.tagsOf (p);
            for (int i = 0; i < tags.size(); ++i) m.addItem (i + 1, tags[i]);
            SafePointer<PresetBrowser> safe (this);
            m.showMenuAsync (PopupMenu::Options().withTargetComponent (&delTag), [safe, p, tags] (int r)
            {
                if (safe == nullptr || r == 0) return;
                safe->ctx.proc.library.removeUserTag (p, tags[r - 1]);
                safe->rebuildTags(); safe->list.repaint();
            });
        };
        save.onClick = [this]
        {
            askText (PL ("Nazwa presetu (tagi po przecinku po znaku |, np. Mój hall | wokal, jasny)"), ctx.proc.getPresetName(), [this] (const String& t)
            {
                const auto name = t.upToFirstOccurrenceOf ("|", false, false).trim();
                auto tags = StringArray::fromTokens (t.fromFirstOccurrenceOf ("|", false, false), ",", "");
                tags.trim(); tags.removeEmptyStrings();
                if (name.isEmpty()) return;
                ctx.proc.library.saveUser (name, ctx.proc.currentValues(), tags);
                ctx.proc.setPresetName (name);
                status = PL ("Zapisano: ") + name;
                rebuildTags(); refresh();
            });
        };
        import.onClick = [this]
        {
            chooser = std::make_unique<FileChooser> (PL ("Wybierz presety Stratus / Symphony (XML) lub folder"), File(), "*.xml;*.preset;*.xmp");
            chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::canSelectDirectories | FileBrowserComponent::canSelectMultipleItems,
                [this] (const FileChooser& fc)
                {
                    const auto res = ctx.proc.library.importFiles (fc.getResults());
                    status = PL ("Import: ") + String (res.imported) + PL (" presetów, pominięto ") + String (res.skipped);
                    selectedTags = { "import" };
                    rebuildTags(); refresh();
                });
        };
        clearTags.onClick = [this] { selectedTags.clear(); search.clear(); rebuildTags(); refresh(); };
        close.onClick = [this] { setVisible (false); if (onClose) onClose(); };

        load.setTooltip (PL ("Wczytaj zaznaczony preset (dwuklik też wczytuje i zamyka)"));
        fav.setTooltip (PL ("Dodaj / usuń z ulubionych"));
        addTag.setTooltip (PL ("Dodaj własne tagi (wielokrotne tagowanie, kilka po przecinku)"));
        delTag.setTooltip (PL ("Usuń tag z presetu"));
        import.setTooltip (PL ("Import presetów Exponential Audio Stratus / Symphony (pliki XML) - parametry rozpoznawane po nazwach i mapowane na Mateo Reverb Pro"));
        rebuildTags();
        refresh();
    }

    void PresetBrowser::open() { rebuildTags(); refresh(); setVisible (true); toFront (true); search.grabKeyboardFocus(); }

    void PresetBrowser::rebuildTags()
    {
        tagButtons.clear();
        for (auto& t : ctx.proc.library.allTags (40))
        {
            auto* b = tagButtons.add (new TextButton (t));
            b->setClickingTogglesState (true);
            b->getProperties().set ("noLed", true);
            b->setToggleState (selectedTags.contains (t), dontSendNotification);
            b->onClick = [this, b, t]
            {
                if (b->getToggleState()) selectedTags.addIfNotAlreadyThere (t); else selectedTags.removeString (t);
                refresh(); repaint();
            };
            addAndMakeVisible (b);
        }
        resized();
    }

    void PresetBrowser::refresh()
    {
        results = ctx.proc.library.search (search.getText(), selectedTags);
        list.updateContent();
        list.repaint();
        const int cur = ctx.proc.library.indexOf (ctx.proc.getPresetName());
        const int row = results.indexOf (cur);
        if (row >= 0) list.selectRow (row, true, true);
        repaint();
    }

    int PresetBrowser::selectedPreset() const
    {
        const int r = list.getSelectedRow();
        return isPositiveAndBelow (r, results.size()) ? results[r] : -1;
    }

    void PresetBrowser::askText (const String& title, const String& init, std::function<void (const String&)> done)
    {
        auto* w = new AlertWindow ("Mateo Reverb Pro", title, MessageBoxIconType::NoIcon);
        w->addTextEditor ("t", init);
        w->addButton ("OK", 1, KeyPress (KeyPress::returnKey));
        w->addButton ("Anuluj", 0, KeyPress (KeyPress::escapeKey));
        SafePointer<PresetBrowser> safe (this);
        w->enterModalState (true, ModalCallbackFunction::create ([safe, w, done] (int r)
        {
            if (safe != nullptr && r == 1) done (w->getTextEditorContents ("t"));
        }), true);
    }

    void PresetBrowser::paintListBoxItem (int row, Graphics& g, int w, int h, bool selected)
    {
        if (! isPositiveAndBelow (row, results.size())) return;
        const int idx = results[row];
        const auto& p = ctx.proc.library[idx];
        if (selected) { g.setColour (Pal::yellow.withAlpha (0.9f)); g.fillRect (0, 0, w, h); }
        else if (row % 2) { g.setColour (Colours::white.withAlpha (0.03f)); g.fillRect (0, 0, w, h); }
        const auto ink = selected ? Colours::black : Pal::text;
        const bool favd = ctx.proc.library.isFavourite (idx);
        g.setColour (favd ? (selected ? Colours::black : Pal::yellow) : ink.withAlpha (0.2f));
        Path star; star.addStar ({ 14.0f, (float) h * 0.5f }, 5, 3.0f, 7.0f);
        g.fillPath (star);
        g.setColour (ink);
        g.setFont (uiFont (14.0f, true));
        g.drawText (p.name, 28, 0, (int) (w * 0.42f), h, Justification::centredLeft, true);
        g.setFont (uiFont (12.5f));
        g.setColour (ink.withAlpha (0.75f));
        g.drawText (p.category, (int) (w * 0.44f), 0, (int) (w * 0.16f), h, Justification::centredLeft, true);
        g.setColour (selected ? Colours::black.withAlpha (0.7f) : Pal::textDim);
        g.drawText (ctx.proc.library.tagsOf (idx).joinIntoString (", "), (int) (w * 0.6f), 0, (int) (w * 0.4f) - 6, h, Justification::centredLeft, true);
    }

    void PresetBrowser::listBoxItemClicked (int row, const MouseEvent&)
    {
        if (isPositiveAndBelow (row, results.size())) ctx.proc.loadPreset (results[row]);   // odsłuch od razu
    }

    void PresetBrowser::listBoxItemDoubleClicked (int row, const MouseEvent&)
    {
        if (isPositiveAndBelow (row, results.size())) { ctx.proc.loadPreset (results[row]); setVisible (false); if (onClose) onClose(); }
    }

    void PresetBrowser::paint (Graphics& g)
    {
        g.setColour (Colours::black.withAlpha (0.6f));
        g.fillAll();
        auto card = cardBounds (*this, 980, 640).toFloat();
        paintCard (g, card, 1.0f, PL ("PRESETY"), String (results.size()) + " z " + String (ctx.proc.library.size()) + PL (" presetów  •  ")
                   + String (ctx.proc.library.numFactory()) + PL (" fabrycznych  •  ") + (status.isNotEmpty() ? status : PL ("klik = odsłuch, dwuklik = wczytaj i zamknij")), ctx.time);
        g.setFont (uiFont (11.0f, true));
        g.setColour (Pal::yellow);
        g.drawText (PL ("TAGI (wielokrotny wybór)"), card.reduced (24.0f).withTrimmedTop (98.0f).withHeight (14.0f), Justification::centredLeft, false);
    }

    void PresetBrowser::resized()
    {
        auto card = cardBounds (*this, 980, 640).reduced (24);
        card.removeFromTop (64);
        auto top = card.removeFromTop (30);
        clearTags.setBounds (top.removeFromRight (130).reduced (2, 0));
        search.setBounds (top.reduced (0, 0).withTrimmedRight (6));
        card.removeFromTop (24);
        // przepływ tagów
        auto tagArea = card.removeFromTop (86);
        int x = tagArea.getX(), y = tagArea.getY();
        for (auto* b : tagButtons)
        {
            const int w = (int) GlyphArrangement::getStringWidth (uiFont (12.0f, true), b->getButtonText()) + 22;
            if (x + w > tagArea.getRight()) { x = tagArea.getX(); y += 28; }
            b->setVisible (y + 26 <= tagArea.getBottom());
            b->setBounds (x, y, w, 25);
            x += w + 4;
        }
        card.removeFromTop (6);
        auto bottom = card.removeFromBottom (36);
        close.setBounds (bottom.removeFromRight (110).reduced (2));
        import.setBounds (bottom.removeFromRight (230).reduced (2));
        save.setBounds (bottom.removeFromRight (130).reduced (2));
        load.setBounds (bottom.removeFromLeft (110).reduced (2));
        fav.setBounds (bottom.removeFromLeft (100).reduced (2));
        addTag.setBounds (bottom.removeFromLeft (80).reduced (2));
        delTag.setBounds (bottom.removeFromLeft (80).reduced (2));
        card.removeFromBottom (6);
        list.setBounds (card);
    }

    // =================================================================================================
    AIPanel::AIPanel (UIContext& c) : ctx (c)
    {
        const auto tn = ReverbAI::targetNames();
        for (int i = 0; i < tn.size(); ++i)
        {
            auto* b = targetButtons.add (new TextButton (tn[i]));
            b->setClickingTogglesState (true); b->setRadioGroupId (201);
            b->getProperties().set ("noLed", true);
            b->setToggleState (i == target, dontSendNotification);
            b->onClick = [this, i] { target = i; };
            addAndMakeVisible (b);
        }
        const auto cn = ReverbAI::characterNames();
        for (int i = 0; i < cn.size(); ++i)
        {
            auto* b = charButtons.add (new TextButton (cn[i]));
            b->setClickingTogglesState (true); b->setRadioGroupId (202);
            b->getProperties().set ("noLed", true);
            b->setToggleState (i == character, dontSendNotification);
            b->onClick = [this, i] { character = i; };
            addAndMakeVisible (b);
        }
        listen.setButtonText (PL ("SŁUCHAJ I DOPASUJ POGŁOS"));
        listen.onClick = [this] { start(); };
        listen.setTooltip (PL ("Odtwórz materiał w DAW (ok. 6 s). AI przeanalizuje widmo, dynamikę i tempo, dobierze silnik, przestrzeń, czas, barwę, odmaskowanie i efekty, a poziom pogłosu wyliczy z symulacji na Twoim nagraniu."));
        undo.onClick = [this] { if (ctx.proc.canUndoAI()) { ctx.proc.undoAI(); undo.setButtonText (PL ("Cofnięto")); undo.setEnabled (false); } };
        close.onClick = [this] { if (stage == Stage::Listening) ctx.proc.analyzer.cancel(); setVisible (false); if (onClose) onClose(); };
        explanation.setMultiLine (true); explanation.setReadOnly (true); explanation.setScrollbarsShown (true);
        explanation.setFont (uiFont (13.0f));
        for (auto* comp : std::initializer_list<Component*> { &listen, &undo, &close, &explanation }) addAndMakeVisible (comp);
        ctx.addAnimated (this);
        setStage (Stage::Choose);
    }

    AIPanel::~AIPanel() { ctx.removeAnimated (this); }

    void AIPanel::open()
    {
        appear = 0.0f;
        if (stage != Stage::Listening && stage != Stage::Thinking) setStage (Stage::Choose);
        setVisible (true); toFront (true);
    }

    void AIPanel::start() { ctx.proc.analyzer.start(); setStage (Stage::Listening); }

    void AIPanel::setStage (Stage s)
    {
        stage = s; stageTime = 0.0f;
        const bool choose = s == Stage::Choose || s == Stage::NoSignal;
        for (auto* b : targetButtons) b->setVisible (choose);
        for (auto* b : charButtons) b->setVisible (choose);
        listen.setVisible (choose);
        explanation.setVisible (s == Stage::Done);
        undo.setVisible (s == Stage::Done);
        if (s == Stage::Done) { undo.setButtonText (PL ("Cofnij zmiany AI")); undo.setEnabled (true); }
        resized(); repaint();
    }

    void AIPanel::tick (float dt)
    {
        if (! isVisible()) return;
        stageTime += dt;
        appear = jmin (1.0f, appear + dt * 4.0f);
        auto& an = ctx.proc.analyzer;
        if (stage == Stage::Listening)
        {
            if (an.hasResult()) { ctx.proc.launchAI (an.takeResult(), target, character); setStage (Stage::Thinking); }
            else if (stageTime > 20.0f && an.getProgress() < 0.05f) { an.cancel(); setStage (Stage::NoSignal); }
        }
        else if (stage == Stage::Thinking)
        {
            ReverbAI::Suggestion s;
            if (ctx.proc.takeAISuggestion (s))
            {
                ctx.proc.applyAI (s);
                resultName = s.name;
                explanation.setText (s.explanation, false);
                setStage (Stage::Done);
            }
        }
        repaint();
    }

    void AIPanel::paint (Graphics& g)
    {
        g.setColour (Colours::black.withAlpha (0.55f * appear));
        g.fillAll();
        auto card = cardBounds (*this, 720, 500).toFloat().translated (0.0f, (1.0f - appear) * 30.0f);
        paintCard (g, card, appear, "AI REVERB ASSIST", PL ("sztuczna inteligencja dobiera pogłos i efekty do Twojego materiału (lokalnie)"), ctx.time);

        // animowane fale "przestrzeni"
        const bool active = stage == Stage::Listening || stage == Stage::Thinking;
        const auto c = card.getCentre().translated (0.0f, 30.0f);
        for (int k = 0; k < 6; ++k)
        {
            const float t = std::fmod (ctx.time * (active ? 0.5f : 0.15f) + (float) k / 6.0f, 1.0f);
            const float rr = 30.0f + t * 260.0f;
            g.setColour (Pal::scale ((float) k / 6.0f).withAlpha ((1.0f - t) * (active ? 0.35f : 0.08f)));
            g.drawEllipse (c.x - rr, c.y - rr * 0.45f, rr * 2.0f, rr * 0.9f, 1.5f);
        }

        auto body = card.reduced (24.0f).withTrimmedTop (64.0f);
        g.setFont (uiFont (12.5f, true).withExtraKerningFactor (0.1f));
        if (stage == Stage::Choose || stage == Stage::NoSignal)
        {
            g.setColour (Pal::yellow);
            g.drawText (PL ("1. CO PRZETWARZASZ?"), body.removeFromTop (18.0f), Justification::centredLeft, false);
            body.removeFromTop (114.0f);
            g.drawText (PL ("2. JAKI CHARAKTER POGŁOSU?"), body.removeFromTop (18.0f), Justification::centredLeft, false);
            if (stage == Stage::NoSignal)
            {
                g.setColour (Pal::ledRed);
                g.drawText (PL ("Brak sygnału - włącz odtwarzanie w DAW i spróbuj ponownie."), card.reduced (24.0f).removeFromBottom (80.0f).removeFromTop (20.0f), Justification::centred, false);
            }
        }
        else if (active)
        {
            const float prog = stage == Stage::Listening ? ctx.proc.analyzer.getProgress() : ctx.proc.getAIProgress();
            const float R = 64.0f;
            g.setColour (Colours::black.withAlpha (0.6f));
            g.drawEllipse (c.x - R, c.y - R, 2 * R, 2 * R, 8.0f);
            const int segs = 48;
            for (int i = 0; i < segs; ++i)
            {
                const float t0 = (float) i / (float) segs;
                if (t0 > prog) break;
                Path p; p.addCentredArc (c.x, c.y, R, R, 0.0f, t0 * MathConstants<float>::twoPi, (t0 + 1.0f / segs) * MathConstants<float>::twoPi, true);
                g.setColour (Pal::scale (t0));
                g.strokePath (p, PathStrokeType (8.0f));
            }
            g.setColour (Colours::white);
            g.setFont (uiFont (26.0f, true));
            g.drawText (String (roundToInt (prog * 100.0f)) + "%", Rectangle<float> (c.x - 60, c.y - 16, 120, 32), Justification::centred, false);
            g.setFont (uiFont (15.0f, true));
            g.setColour (Pal::text);
            g.drawText (stage == Stage::Listening ? PL ("AI słucha... odtwarzaj materiał") : PL ("AI symuluje pogłos na Twoim nagraniu..."),
                        Rectangle<float> (card.getX(), c.y + R + 18.0f, card.getWidth(), 22.0f), Justification::centred, false);
        }
        else if (stage == Stage::Done)
        {
            g.setColour (Pal::ledGreen);
            g.drawText (PL ("GOTOWE: ") + resultName.toUpperCase(), body.removeFromTop (18.0f), Justification::centredLeft, false);
        }
    }

    void AIPanel::resized()
    {
        auto card = cardBounds (*this, 720, 500).reduced (24);
        card.removeFromTop (64);
        auto body = card;
        body.removeFromTop (22);
        auto t1 = body.removeFromTop (36), t2 = body.removeFromTop (36), t3 = body.removeFromTop (36);
        const int w = card.getWidth() / 3;
        for (int i = 0; i < targetButtons.size(); ++i)
            targetButtons[i]->setBounds ((i < 3 ? t1 : i < 6 ? t2 : t3).withX (card.getX() + (i % 3) * w).withWidth (w).reduced (3));
        body.removeFromTop (6 + 22);
        auto c1 = body.removeFromTop (36), c2 = body.removeFromTop (36);
        for (int i = 0; i < charButtons.size(); ++i)
            charButtons[i]->setBounds ((i < 3 ? c1 : c2).withX (card.getX() + (i % 3) * w).withWidth (w).reduced (3));
        auto bottom = card.removeFromBottom (40);
        close.setBounds (bottom.removeFromRight (110).reduced (3));
        listen.setBounds (bottom.removeFromLeft (300).reduced (3));
        undo.setBounds (listen.getBounds());
        explanation.setBounds (card.withTrimmedTop (24).withTrimmedBottom (8));
    }
}
