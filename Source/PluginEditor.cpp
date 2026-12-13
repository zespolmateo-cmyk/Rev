#include "PluginEditor.h"

using namespace mrp;
using namespace juce;

namespace
{
    constexpr int kWood = 22;
    const Rectangle<int> rHeader { 30, 28, 1220, 58 };
    const Rectangle<int> rEngine { 30, 92, 296, 298 };
    const Rectangle<int> rView   { 332, 92, 616, 196 };
    const Rectangle<int> rEnv    { 332, 294, 616, 96 };
    const Rectangle<int> rUnmask { 954, 92, 296, 298 };
    const Rectangle<int> rEarly  { 30, 396, 260, 164 };
    const Rectangle<int> rTail   { 298, 396, 436, 164 };
    const Rectangle<int> rTone   { 742, 396, 250, 164 };
    const Rectangle<int> rMotion { 1000, 396, 250, 164 };
    const Rectangle<int> rFreeze { 30, 566, 120, 142 };
    const Rectangle<int> rChorus { 158, 566, 262, 142 };
    const Rectangle<int> rGate   { 428, 566, 262, 142 };
    const Rectangle<int> rTailS  { 698, 566, 182, 142 };
    const Rectangle<int> rDyn    { 888, 566, 362, 142 };
    const Rectangle<int> rBal    { 30, 714, 900, 104 };
    const Rectangle<int> rOut    { 938, 714, 312, 104 };
    const Rectangle<int> rHelp   { 30, 822, 1220, 15 };
    const float kScales[] = { 0.8f, 1.0f, 1.25f, 1.5f, 2.0f };

    void placeRow (Rectangle<int> area, std::initializer_list<Component*> comps)
    {
        const int w = area.getWidth() / (int) comps.size();
        int i = 0;
        for (auto* c : comps) c->setBounds (area.withX (area.getX() + w * i++).withWidth (w));
    }
}

void MateoReverbProAudioProcessorEditor::FreezeButton::paintButton (Graphics& g, bool over, bool down)
{
    getLookAndFeel().drawButtonBackground (g, *this, {}, over, down);
    auto r = getLocalBounds().toFloat().reduced (6.0f);
    const bool on = getToggleState();
    const auto c = r.getCentre().translated (0.0f, -8.0f);
    const float R = jmin (r.getWidth(), r.getHeight()) * 0.28f;
    if (on)
    {
        const float p = 0.6f + 0.4f * std::sin (ctx.time * 3.0f);
        ColourGradient gl (Pal::ice.withAlpha (0.7f * p), c.x, c.y, Pal::ice.withAlpha (0.0f), c.x + R * 2.2f, c.y, true);
        g.setGradientFill (gl);
        g.fillEllipse (c.x - R * 2.2f, c.y - R * 2.2f, R * 4.4f, R * 4.4f);
    }
    // płatek śniegu
    g.setColour (on ? Colour (0xff0a6a8a) : Pal::inkSoft);
    for (int k = 0; k < 6; ++k)
    {
        const float a = (float) k * MathConstants<float>::pi / 3.0f + (on ? ctx.time * 0.3f : 0.0f);
        const auto d = angleDir (a);
        g.drawLine ({ c, c + d * R }, 2.2f);
        const auto m = c + d * (R * 0.6f);
        g.drawLine ({ m, m + angleDir (a + 0.6f) * (R * 0.3f) }, 1.6f);
        g.drawLine ({ m, m + angleDir (a - 0.6f) * (R * 0.3f) }, 1.6f);
    }
    g.setFont (uiFont (15.0f, true));
    g.setColour (Pal::ink);
    g.drawText ("FREEZE", r.removeFromBottom (22.0f), Justification::centred, false);
}

MateoReverbProAudioProcessorEditor::MateoReverbProAudioProcessorEditor (MateoReverbProAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), ctx (p),
      engineSel (ctx, pEngine, 2, { PL ("PRISM: precyzyjny, czytelny pogłos z pełną kontrolą ataku, odbić i ogona"), PL ("AURA: bujny, gęsty, muzyczny pogłos z głęboką modulacją") }),
      typeSel (ctx, pType, 4),
      predelay (ctx, pPredelay, "PREDELAY"), time (ctx, pTime, "CZAS", true), size (ctx, pSize, "ROZMIAR"), attack (ctx, pAttack, "ATAK"),
      pdSync (ctx, pPdSync, "SYNC"), timeSync (ctx, pTimeSync, "SYNC"), pdNote (ctx, pPdNote), timeNote (ctx, pTimeNote),
      speakers (ctx), envelope (ctx), unmaskView (ctx),
      unmaskOn (ctx, pUnmaskOn, "ON"),
      unmaskAmount (ctx, pUnmaskAmount, PL ("ILOŚĆ")), unmaskSens (ctx, pUnmaskSens, PL ("CZUŁOŚĆ")), unmaskSpeed (ctx, pUnmaskSpeed, PL ("SZYBKOŚĆ")), unmaskSpread (ctx, pUnmaskSpread, "SURROUND"),
      unmaskKey (ctx, pUnmaskKey),
      erLevel (ctx, pErLevel, "POZIOM"), erSize (ctx, pErSize, "ROZSTAW"), diffusion (ctx, pDiffusion, "DYFUZJA"),
      tailLevel (ctx, pTailLevel, "POZIOM"), density (ctx, pDensity, PL ("GĘSTOŚĆ")), lowMult (ctx, pLowMult, "BAS x"), lowX (ctx, pLowXover, "BAS Hz"),
      highMult (ctx, pHighMult, PL ("GÓRA x")), highX (ctx, pHighXover, PL ("GÓRA Hz")),
      tilt (ctx, pTilt, "TILT EQ", true), lowCut (ctx, pLowCut, "LOW CUT"), highCut (ctx, pHighCut, "HIGH CUT"),
      modDepth (ctx, pModDepth, "MODULACJA"), modRate (ctx, pModRate, "TEMPO MOD."), width (ctx, pWidth, PL ("SZEROKOŚĆ")),
      freeze (ctx), chorusOn (ctx, pChorusOn, "CHORUS"), gateOn (ctx, pGateOn, "GATE"),
      chorusRate (ctx, pChorusRate, "RATE"), chorusDepth (ctx, pChorusDepth, PL ("GŁĘBIA")), chorusMix (ctx, pChorusMix, "MIX"),
      gateThresh (ctx, pGateThresh, PL ("PRÓG")), gateHold (ctx, pGateHold, "HOLD"), gateRelease (ctx, pGateRelease, "RELEASE"),
      tailSup (ctx, pTailSup, PL ("TŁUMIENIE")), tailSupRel (ctx, pTailSupRelease, PL ("POWRÓT")),
      drive (ctx, pDrive, "PRZESTER"), comp (ctx, pCompAmount, "KOMPRESOR"), compAtt (ctx, pCompAttack, "ATAK"), compRel (ctx, pCompRelease, PL ("POWRÓT")),
      balance (ctx), mix (ctx, pMix, "MIX", true), output (ctx, pOutput, PL ("WYJŚCIE")), bypass (ctx, pBypass, "BYPASS", Pal::ledRed),
      browser (ctx), aiPanel (ctx)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (root);
    root.setBounds (0, 0, baseW, baseH);

    for (auto* c : std::initializer_list<Component*> {
            &presetName, &presetPrev, &presetNext, &browse, &undoB, &redoB, &abA, &abB, &abCopy, &aiB, &learnB, &helpB, &sizeB,
            &engineSel, &typeSel, &predelay, &time, &size, &attack, &pdSync, &timeSync, &pdNote, &timeNote,
            &speakers, &envelope, &unmaskView, &unmaskOn, &unmaskAmount, &unmaskSens, &unmaskSpeed, &unmaskSpread, &unmaskKey,
            &erLevel, &erSize, &diffusion, &tailLevel, &density, &lowMult, &lowX, &highMult, &highX, &tilt, &lowCut, &highCut,
            &modDepth, &modRate, &width, &freeze, &chorusOn, &gateOn, &chorusRate, &chorusDepth, &chorusMix, &gateThresh, &gateHold,
            &gateRelease, &tailSup, &tailSupRel, &drive, &comp, &compAtt, &compRel, &balance, &mix, &output, &bypass })
        root.addAndMakeVisible (c);

    // podpowiedzi
    predelay.setHelp (PL ("Predelay: opóźnienie początku pogłosu (oddziela go od źródła). SYNC = wartość nutowa z tempa."));
    time.setHelp (PL ("Czas pogłosu RT60 (0.1-30 s). SYNC = długość w taktach / nutach z tempa projektu."));
    size.setHelp (PL ("Rozmiar przestrzeni - długości linii i odbić."));
    attack.setHelp (PL ("Atak: jak szybko narasta ogon (0 = natychmiast, 100 = powolne narastanie)."));
    erLevel.setHelp (PL ("Poziom wczesnych odbić (kierunkowych, rozłożonych na głośniki)."));
    erSize.setHelp (PL ("Rozstaw wczesnych odbić w czasie."));
    diffusion.setHelp (PL ("Dyfuzja wczesnych odbić - od wyraźnych ech do gładkiej chmury."));
    tailLevel.setHelp (PL ("Poziom ogona pogłosu."));
    density.setHelp (PL ("Gęstość ogona - dyfuzja wejściowa."));
    lowMult.setHelp (PL ("Mnożnik czasu dla basu (x1 = jak środek, x2 = bas brzmi 2x dłużej)."));
    lowX.setHelp (PL ("Częstotliwość podziału basu."));
    highMult.setHelp (PL ("Mnożnik czasu dla góry (< 1 = naturalne tłumienie wysokich)."));
    highX.setHelp (PL ("Częstotliwość podziału góry."));
    tilt.setHelp (PL ("Globalny Tilt EQ pogłosu: w lewo ciemniej, w prawo jaśniej (oś 900 Hz)."));
    lowCut.setHelp (PL ("Filtr dolnoprzepustowy wejścia pogłosu (usuwa zamulenie)."));
    highCut.setHelp (PL ("Filtr górnoprzepustowy wejścia pogłosu."));
    modDepth.setHelp (PL ("Modulacja ogona - usuwa metaliczność, dodaje życia (AURA głębiej)."));
    modRate.setHelp (PL ("Szybkość modulacji ogona."));
    width.setHelp (PL ("Szerokość / obwiednia: jak bardzo pogłos otacza słuchacza w stereo i surround."));
    unmaskAmount.setHelp (PL ("Odmaskowywanie: ile pogłosu usuwać tam, gdzie gra wokal/dialog/lead."));
    unmaskSens.setHelp (PL ("Czułość odmaskowywania."));
    unmaskSpeed.setHelp (PL ("Szybkość reakcji odmaskowywania."));
    unmaskSpread.setHelp (PL ("Surround: jak mocno odmaskowywać kanały boczne, tylne i górne (przód/centrum zawsze 100%)."));
    unmaskOn.setHelp (PL ("Dynamiczne, adaptacyjne odmaskowywanie - utrzymuje dialog, wokal i instrumenty prowadzące wolne od pogłosu."));
    unmaskKey.setTooltip (PL ("Sygnał kluczowy: wejście, przód/centrum wejścia surround lub zewnętrzny sidechain."));
    freeze.setHelp (PL ("FREEZE: zatrzymuje pogłos w nieskończoność (nowe dźwięki nie wchodzą)."));
    chorusOn.setHelp (PL ("Chorus na pogłosie (kreatywny)."));
    gateOn.setHelp (PL ("Gate: ucina ogon po czasie HOLD (gated reverb). Otwiera się sygnałem wejściowym."));
    gateThresh.setHelp (PL ("Próg otwarcia bramki (poziom wejścia)."));
    tailSup.setHelp (PL ("Tłumienie ogona: przycisza pogłos, gdy gra źródło - pogłos wraca w przerwach."));
    tailSupRel.setHelp (PL ("Czas powrotu ogona po tłumieniu."));
    drive.setHelp (PL ("Przester pogłosu (saturacja)."));
    comp.setHelp (PL ("Kompresor na pogłosie (ilość: próg + ratio)."));
    mix.setHelp (PL ("Mix sucho/mokro. Na szynie efektowej ustaw 100%."));
    output.setHelp (PL ("Poziom wyjścia."));
    bypass.setHelp (PL ("Bypass (płynny)."));
    pdSync.setHelp (PL ("Predelay zsynchronizowany z tempem"));
    timeSync.setHelp (PL ("Czas pogłosu zsynchronizowany z tempem"));

    predelay.setValueOverride ([this] { return proc.getValue (pPdSync) > 0.5f ? pdNoteNames()[roundToInt (proc.getValue (pPdNote))] : valueText (pPredelay, proc.getValue (pPredelay)); });
    time.setValueOverride ([this] { return proc.getValue (pTimeSync) > 0.5f ? timeNoteNames()[roundToInt (proc.getValue (pTimeNote))] : valueText (pTime, proc.getValue (pTime)); });

    // nagłówek
    presetName.onClick = [this] { browser.open(); };
    browse.onClick = [this] { browser.open(); };
    presetPrev.onClick = [this] { proc.stepPreset (-1, browser.getOrder()); };
    presetNext.onClick = [this] { proc.stepPreset (1, browser.getOrder()); };
    undoB.onClick = [this] { proc.undoManager.undo(); };
    redoB.onClick = [this] { proc.undoManager.redo(); };
    for (auto* b : { &abA, &abB }) { b->setClickingTogglesState (true); b->setRadioGroupId (11); b->getProperties().set ("noLed", true); }
    abA.setToggleState (true, dontSendNotification);
    abA.onClick = [this] { if (abA.getToggleState()) proc.selectAB (0); };
    abB.onClick = [this] { if (abB.getToggleState()) proc.selectAB (1); };
    abCopy.onClick = [this] { proc.copyAB(); };
    aiB.onClick = [this] { aiPanel.open(); };
    learnB.setClickingTogglesState (true);
    learnB.onClick = [this] { proc.midiLearnMode = learnB.getToggleState(); if (! learnB.getToggleState()) proc.setLearnTarget (-1); };
    helpB.setClickingTogglesState (true);
    helpB.getProperties().set ("noLed", true);
    helpB.onClick = [this] { if (helpB.getToggleState()) tooltips = std::make_unique<TooltipWindow> (this, 500); else tooltips.reset(); };
    sizeB.onClick = [this] { showSizeMenu(); };
    presetName.setTooltip (PL ("Kliknij: przeglądarka 1250+ presetów z wyszukiwaniem i tagami"));
    aiB.setTooltip (PL ("AI REVERB ASSIST - sztuczna inteligencja dobiera pogłos i efekty"));
    learnB.setTooltip (PL ("MIDI Learn / kontroler sprzętowy: kliknij pokrętło i porusz kontrolerem"));
    sizeB.setTooltip (PL ("Rozmiar okna (do 4K), pełny ekran, akceleracja GPU"));

    addChildComponent (browser);
    addChildComponent (aiPanel);

    constrainer.setFixedAspectRatio ((double) baseW / baseH);
    constrainer.setSizeLimits (baseW * 6 / 10, baseH * 6 / 10, baseW * 3, baseH * 3);
    setConstrainer (&constrainer);
    setResizable (true, true);
    setScale (kScales[jlimit (0, 4, proc.getUiSize())]);
    if (proc.getGpu()) gl.attachTo (*this);
    setWantsKeyboardFocus (true);
    lastTime = Time::getMillisecondCounterHiRes();
    startTimerHz (60);
}

MateoReverbProAudioProcessorEditor::~MateoReverbProAudioProcessorEditor()
{
    stopTimer();
    gl.detach();
    setLookAndFeel (nullptr);
}

void MateoReverbProAudioProcessorEditor::setScale (float s)
{
    s = jlimit (0.6f, 3.0f, s);
    setSize (roundToInt (baseW * s), roundToInt (baseH * s));
}

void MateoReverbProAudioProcessorEditor::resized()
{
    const float s = (float) getWidth() / (float) baseW;
    root.setTransform (AffineTransform::scale (s));
    browser.setBounds (getLocalBounds());
    aiPanel.setBounds (getLocalBounds());

    // nagłówek
    auto h = rHeader;
    h.removeFromLeft (290);
    auto right = h.removeFromRight (520);
    auto pr = h.withSizeKeepingCentre (jmin (h.getWidth(), 400), 32);
    presetPrev.setBounds (pr.removeFromLeft (30));
    browse.setBounds (pr.removeFromRight (84));
    presetNext.setBounds (pr.removeFromRight (30));
    presetName.setBounds (pr.reduced (3, 0));
    auto rr = right.withSizeKeepingCentre (right.getWidth(), 32);
    sizeB.setBounds (rr.removeFromRight (52)); rr.removeFromRight (4);
    helpB.setBounds (rr.removeFromRight (32)); rr.removeFromRight (6);
    aiB.setBounds (rr.removeFromRight (64)); rr.removeFromRight (6);
    learnB.setBounds (rr.removeFromRight (110)); rr.removeFromRight (6);
    abCopy.setBounds (rr.removeFromRight (54));
    abB.setBounds (rr.removeFromRight (32));
    abA.setBounds (rr.removeFromRight (32)); rr.removeFromRight (6);
    redoB.setBounds (rr.removeFromRight (58));
    undoB.setBounds (rr.removeFromRight (58));

    // silnik i czas
    auto e = rEngine.reduced (10).withTrimmedTop (18);
    engineSel.setBounds (e.removeFromTop (38));
    e.removeFromTop (4);
    typeSel.setBounds (e.removeFromTop (64));
    e.removeFromTop (6);
    auto syncRow = e.removeFromBottom (26);
    placeRow (e, { &predelay, &time, &size, &attack });
    auto s1 = syncRow.withWidth (syncRow.getWidth() / 2);
    pdSync.setBounds (s1.removeFromLeft (58).reduced (1));
    pdNote.setBounds (s1.reduced (2, 2));
    auto s2 = syncRow.withTrimmedLeft (syncRow.getWidth() / 2);
    timeSync.setBounds (s2.removeFromLeft (58).reduced (1));
    timeNote.setBounds (s2.reduced (2, 2));

    speakers.setBounds (rView);
    envelope.setBounds (rEnv);

    auto u = rUnmask.reduced (10).withTrimmedTop (18);
    auto ur = u.removeFromTop (26);
    unmaskOn.setBounds (ur.removeFromLeft (64));
    ur.removeFromLeft (6);
    unmaskKey.setBounds (ur);
    u.removeFromTop (6);
    unmaskView.setBounds (u.removeFromTop (118));
    u.removeFromTop (4);
    placeRow (u, { &unmaskAmount, &unmaskSens, &unmaskSpeed, &unmaskSpread });

    auto inner = [] (Rectangle<int> r) { return r.reduced (8, 6).withTrimmedTop (16); };
    placeRow (inner (rEarly), { &erLevel, &erSize, &diffusion });
    placeRow (inner (rTail), { &tailLevel, &density, &lowMult, &lowX, &highMult, &highX });
    {
        auto t = inner (rTone);
        tilt.setBounds (t.removeFromLeft (t.getWidth() * 44 / 100));
        placeRow (t.withTrimmedTop (22), { &lowCut, &highCut });
    }
    placeRow (inner (rMotion), { &modDepth, &modRate, &width });

    freeze.setBounds (rFreeze.reduced (10, 12));
    {
        auto c = inner (rChorus);
        chorusOn.setBounds (c.removeFromTop (22).withWidth (104));
        placeRow (c, { &chorusRate, &chorusDepth, &chorusMix });
        auto gt = inner (rGate);
        gateOn.setBounds (gt.removeFromTop (22).withWidth (90));
        placeRow (gt, { &gateThresh, &gateHold, &gateRelease });
    }
    placeRow (inner (rTailS).withTrimmedTop (10), { &tailSup, &tailSupRel });
    placeRow (inner (rDyn).withTrimmedTop (10), { &drive, &comp, &compAtt, &compRel });

    balance.setBounds (rBal);
    {
        auto o = rOut.reduced (10, 4).withTrimmedTop (14);
        bypass.setBounds (o.removeFromRight (92).withSizeKeepingCentre (92, 30));
        placeRow (o, { &mix, &output });
    }
}

void MateoReverbProAudioProcessorEditor::paint (Graphics& g) { g.fillAll (Pal::yellowLo); }

void MateoReverbProAudioProcessorEditor::paintRoot (Graphics& g)
{
    const auto all = Rectangle<float> (0.0f, 0.0f, (float) baseW, (float) baseH);
    drawYellowPanel (g, all);
    drawWoodFrame (g, all, (float) kWood);

    // logo i tytuł
    const auto logo = Rectangle<float> ((float) rHeader.getX() + 2.0f, (float) rHeader.getY() + 3.0f, 52.0f, 52.0f);
    drawMLogo (g, logo, logoShine);
    drawEngraved (g, "MATEO", Rectangle<float> (logo.getRight() + 10.0f, logo.getY() + 3.0f, 200.0f, 14.0f), 12.0f, Justification::left);
    g.setFont (uiFont (25.0f, true).withExtraKerningFactor (0.05f));
    g.setColour (Colours::white.withAlpha (0.5f));
    g.drawText ("REVERB PRO", Rectangle<float> (logo.getRight() + 9.0f, logo.getY() + 19.0f, 220.0f, 30.0f), Justification::left, false);
    g.setColour (Pal::ink);
    g.drawText ("REVERB PRO", Rectangle<float> (logo.getRight() + 9.0f, logo.getY() + 18.0f, 220.0f, 30.0f), Justification::left, false);
    drawEngraved (g, "SURROUND  3D  9.1.6", Rectangle<float> (logo.getRight() + 150.0f, logo.getY() + 3.0f, 120.0f, 14.0f), 9.5f, Justification::left);

    drawSection (g, rEngine.toFloat(), PL ("SILNIK, PRZESTRZEŃ I CZAS"));
    drawSection (g, rUnmask.toFloat(), PL ("ODMASKOWYWANIE (WOKAL / DIALOG)"));
    drawSection (g, rEarly.toFloat(), PL ("WCZESNE ODBICIA"));
    drawSection (g, rTail.toFloat(), PL ("OGON POGŁOSU"));
    drawSection (g, rTone.toFloat(), PL ("BARWA"));
    drawSection (g, rMotion.toFloat(), PL ("RUCH I PRZESTRZEŃ"));
    drawSection (g, rFreeze.toFloat(), "");
    drawSection (g, rChorus.toFloat(), "");
    drawSection (g, rGate.toFloat(), "");
    drawSection (g, rTailS.toFloat(), PL ("TŁUMIENIE OGONA"));
    drawSection (g, rDyn.toFloat(), PL ("PRZESTER I KOMPRESOR"));
    drawSection (g, rOut.toFloat(), PL ("WYJŚCIE"));

    if (aiGlow > 0.01f) drawGlow (g, aiB.getBounds().toFloat(), Pal::scale (0.15f).withAlpha (aiGlow), 8.0f);

    // linia pomocy
    g.setColour (Colours::black.withAlpha (0.75f));
    g.fillRoundedRectangle (rHelp.toFloat(), 4.0f);
    g.setFont (uiFont (11.0f));
    g.setColour (Pal::yellow);
    g.drawText (helpText, rHelp.toFloat().reduced (10.0f, 0.0f), Justification::centredLeft, true);
    g.setColour (Pal::textDim);
    g.drawText (String (proc.library.size()) + PL (" presetów  |  ") + (proc.getHostBpm() > 0 ? String (roundToInt (proc.getHostBpm())) + " BPM" : String()),
                rHelp.toFloat().reduced (10.0f, 0.0f), Justification::centredRight, false);

    if (proc.getValue (pBypass) > 0.5f)
    {
        g.setColour (Colours::black.withAlpha (0.12f));
        g.fillRect (all.reduced ((float) kWood));
    }
}

void MateoReverbProAudioProcessorEditor::updateHelp()
{
    auto* c = Desktop::getInstance().getMainMouseSource().getComponentUnderMouse();
    String t;
    while (c != nullptr && t.isEmpty())
    {
        if (! isParentOf (c)) break;
        if (auto* tc = dynamic_cast<TooltipClient*> (c)) t = tc->getTooltip();
        c = c->getParentComponent();
    }
    if (t.isEmpty()) t = PL ("Mateo Reverb Pro - pogłos surround i 3D z dwoma silnikami (PRISM / AURA). Najedź na element, aby zobaczyć opis.");
    t = t.replaceCharacter ('\n', ' ');
    if (t != helpText) { helpText = t; root.repaint (rHelp); }
}

void MateoReverbProAudioProcessorEditor::timerCallback()
{
    const double now = Time::getMillisecondCounterHiRes();
    const float dt = jlimit (0.001f, 0.1f, (float) ((now - lastTime) * 0.001));
    lastTime = now;
    ctx.time += dt;
    for (size_t i = 0; i < ctx.animated.size(); ++i) ctx.animated[i]->tick (dt);

    nextShine -= dt;
    if (nextShine <= 0.0f) { logoShine = 0.0f; nextShine = 7.0f; }
    if (logoShine >= 0.0f) { logoShine += dt * 0.9f; if (logoShine > 1.0f) logoShine = -1.0f; root.repaint (rHeader.withWidth (70)); }

    const float target = proc.isAIThinking() || proc.analyzer.isRunning() ? 0.5f + 0.4f * std::sin (ctx.time * 6.0f) : 0.2f + 0.1f * std::sin (ctx.time * 1.5f);
    if (std::abs (target - aiGlow) > 0.005f) { aiGlow = target; root.repaint (aiB.getBounds().expanded (12)); }

    undoB.setEnabled (proc.undoManager.canUndo());
    redoB.setEnabled (proc.undoManager.canRedo());
    if (presetName.getButtonText() != proc.getPresetName()) presetName.setButtonText (proc.getPresetName());
    if (learnB.getToggleState() != proc.midiLearnMode.load()) learnB.setToggleState (proc.midiLearnMode.load(), dontSendNotification);

    static int counter = 0;
    if (++counter % 6 == 0) { updateHelp(); root.repaint (rHelp); }
}

bool MateoReverbProAudioProcessorEditor::keyPressed (const KeyPress& k)
{
    if (k == KeyPress ('z', ModifierKeys::commandModifier, 0)) { proc.undoManager.undo(); return true; }
    if (k == KeyPress ('z', ModifierKeys::commandModifier | ModifierKeys::shiftModifier, 0) || k == KeyPress ('y', ModifierKeys::commandModifier, 0)) { proc.undoManager.redo(); return true; }
    return false;
}

void MateoReverbProAudioProcessorEditor::showSizeMenu()
{
    PopupMenu m;
    m.addSectionHeader (PL ("Rozmiar okna"));
    const StringArray names { "S (80%)", "M (100%)", "L (125%)", "XL (150%)", PL ("4K (200%)") };
    for (int i = 0; i < 5; ++i) m.addItem (1 + i, names[i], true, proc.getUiSize() == i);
    m.addItem (10, PL ("Pełny ekran / przywróć"));
    m.addSeparator();
    m.addItem (20, PL ("Akceleracja GPU (OpenGL)"), true, proc.getGpu());
    SafePointer<MateoReverbProAudioProcessorEditor> safe (this);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&sizeB), [safe] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& e = *safe;
        if (r >= 1 && r <= 5) { e.proc.setUiSize (r - 1); e.setScale (kScales[r - 1]); }
        if (r == 10)
        {
            if (! e.preFull.isEmpty()) { e.setSize (e.preFull.getWidth(), e.preFull.getHeight()); e.preFull = {}; return; }
            e.preFull = e.getBounds();
            if (auto* d = Desktop::getInstance().getDisplays().getDisplayForRect (e.getScreenBounds()))
            {
                const auto a = d->userArea;
                e.setScale (jmin ((float) a.getWidth() / baseW, (float) (a.getHeight() - 40) / baseH));
                if (auto* top = e.getTopLevelComponent()) top->setTopLeftPosition (a.getX(), a.getY());
            }
        }
        if (r == 20)
        {
            const bool on = ! e.proc.getGpu();
            e.proc.setGpu (on);
            if (on) e.gl.attachTo (e); else e.gl.detach();
        }
    });
}

void MateoReverbProAudioProcessorEditor::browserSearchForTest (const String& q)
{
    if (auto* te = dynamic_cast<TextEditor*> (browser.getChildComponent (0))) te->setText (q, true);
    browser.refresh();
}
