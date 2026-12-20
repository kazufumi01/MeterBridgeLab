// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#include "PluginEditor.h"

using namespace jpk::flat;

namespace
{
juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
const juce::String kMinus = juce::String::fromUTF8 ("\xe2\x88\x92");
const juce::String kDash = juce::String::fromUTF8 ("\xe2\x80\x94");
juce::String num (double v, int d = 1, bool plus = false)
{
    if (v <= -150 || ! std::isfinite (v)) return kDash;
    const double r = std::round (v * std::pow (10, d)) / std::pow (10, d);
    return (r < 0 ? kMinus : (plus && r > 0 ? "+" : "")) + juce::String (std::abs (r), d);
}
float fracDb (double db) { return (float) juce::jlimit (0.0, 1.0, (db + 60.0) / 60.0); }
const char* levelShort (int l) { static const char* n[3] { "BEG", "INT", "ADV" }; return n[juce::jlimit (0, 2, l)]; }
}

//==============================================================================
MeterBridgeView::MeterBridgeView (MeterBridgeProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);
    for (auto* b : std::initializer_list<juce::Component*> { &picker, &prevBtn, &nextBtn, &retryBtn, &newBtn, &langBtn, &modeLessonBtn, &modeMyBtn, &levelBtn[0], &levelBtn[1], &levelBtn[2],
                                                              &stopBtn, &demoBtn, &trackBtn, &sampleBtn, &songBtn, &hintBtn, &judgeBtn, &revealBtn, &liveBtn, &resetBtn, &suggestBtn, &basisBtn[0], &basisBtn[1], &basisBtn[2], &basisBtn[3], &sceneBtn, &targetVal,
                                                              &refBtns[0], &refBtns[1], &refBtns[2], &optBtns[0], &optBtns[1], &optBtns[2], &zoom, &credit })
        addAndMakeVisible (b);
    addAndMakeVisible (help);

    prevBtn.setIcon (FB::Icon::Prev); nextBtn.setIcon (FB::Icon::Next); retryBtn.setIcon (FB::Icon::Retry);
    picker.onSelect = [this] (int i) { if (i != proc.getMission()) { proc.setMission (i); refreshTexts(); } };
    retryBtn.onClick = [this] { proc.retry(); refreshTexts(); };
    newBtn.onClick   = [this] { proc.newChallenge(); refreshTexts(); };
    prevBtn.onClick  = [this] { if (proc.getMission() > 0) { proc.setMission (proc.getMission() - 1); refreshTexts(); } };
    nextBtn.onClick  = [this] { proc.setMission ((proc.getMission() + 1) % ms10::numLessons()); refreshTexts(); };
    langBtn.onClick  = [this] { proc.setJapanese (! proc.isJapanese()); refreshTexts(); };
    for (int i = 0; i < 3; ++i) levelBtn[i].onClick = [this, i] { proc.setLevel (i); refreshTexts(); };
    revealBtn.setClickingTogglesState (true);
    revealBtn.onClick = [this] { proc.revealed = revealBtn.getToggleState(); refreshTexts(); };
    hintBtn.onClick = [this]
    {
        if (proc.hints.opened < 2) proc.getProgress().noteHints (mission().code, proc.hints.openNext());
        refreshTexts();
    };
    judgeBtn.setToggleState (true, juce::dontSendNotification);
    judgeBtn.onClick = [this] { judge(); };
    liveBtn.setClickingTogglesState (true);
    liveBtn.onClick = [this] { proc.setLiveScore (liveBtn.getToggleState()); refreshTexts(); };
    modeMyBtn.onClick = [this] { proc.setMode (jpk::lab::Mode::MyMix); refreshTexts(); };
    modeLessonBtn.onClick = [this] { proc.setMode (jpk::lab::Mode::Lessons); refreshTexts(); };
    suggestBtn.onClick = [this] { const float g = proc.suggestedGain(); if (std::isfinite (g)) setParam (mid::gain, g); };
    resetBtn.onClick = [this] { proc.requestReset(); for (int c = 0; c < 2; ++c) hPeak[c] = hTP[c] = dPeak[c] = dTP[c] = -200; };
    for (int i = 0; i < 4; ++i)
    {
        basisBtn[i].setTracking (0.04f); basisBtn[i].setShowDot (false);
        basisBtn[i].onClick = [this, i] { if (proc.targetBasis() != i) proc.setTarget (i, ms10::basisDefault (i)); };
    }
    sceneBtn.setTracking (0.04f); sceneBtn.setShowDot (false);
    sceneBtn.onClick = [this] { showSceneMenu(); };
    targetVal.onBegin = [this] { if (auto* p = proc.apvts.getParameter (mid::tvalue)) p->beginChangeGesture(); };
    targetVal.onEnd   = [this] { if (auto* p = proc.apvts.getParameter (mid::tvalue)) p->endChangeGesture(); };
    targetVal.onChange = [this] (float v)
    {
        const int b = proc.targetBasis();
        if (auto* p = proc.apvts.getParameter (mid::tvalue)) p->setValueNotifyingHost (p->convertTo0to1 (ms10::clampTarget (b, v)));
    };
    targetVal.onReset = [this] { const int b = proc.targetBasis(); proc.setTarget (b, ms10::basisDefault (b)); };
    for (int i = 0; i < 3; ++i)
    {
        refBtns[i].setTracking (0.04f);
        refBtns[i].onClick = [this, i] { setParam (mid::vuRef, (float) i); };
        optBtns[i].onClick = [this, i] { proc.quizChoice = i; if (proc.hasJudged) proc.judgedStale = true; refreshTexts(); };
    }
    stopBtn.onClick = [this] { if (proc.internalSource()) proc.setPlaying (! proc.isPlaying()); };
    demoBtn.onClick = [this] { setParam (mid::source, 1.0f); refreshTexts(); };
    trackBtn.onClick = [this] { proc.setPlaying (false); setParam (mid::source, 0.0f); refreshTexts(); };
    sampleBtn.onClick = [this] { setParam (mid::source, 2.0f); refreshTexts(); };
    songBtn.setTracking (0.02f);
    songBtn.onClick = [this]
    {
        if ((int) param (mid::source) != 2) return;
        refreshSampleMenu();
        juce::PopupMenu m;
        for (int i = 0; i < sampleFiles.size(); ++i) m.addItem (i + 1, sampleFiles[i].getFileNameWithoutExtension(), true, sampleFiles[i].getFileNameWithoutExtension() == proc.getSamples().name());
        m.addSeparator();
        m.addItem (1000, tr ("素材フォルダを開く…", "Open the sample folder..."));
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&songBtn), [this] (int r)
        {
            if (r >= 1 && r <= sampleFiles.size()) { proc.loadSample (sampleFiles[r - 1]); refreshTexts(); }
            else if (r == 1000) { jpk::SampleSource::defaultFolder().createDirectory(); jpk::SampleSource::defaultFolder().startAsProcess(); }
        });
    };
    judgeBtn.setTracking (0.08f);

    gainKnob = std::make_unique<AK> (AK::Size::Large);
    gainKnob->setCaption ("INPUT GAIN", "dB");
    gainKnob->setBipolar (true);
    gainKnob->setDoubleClickReturnValue (true, 0.0);
    addAndMakeVisible (*gainKnob);
    gainAtt = std::make_unique<SA> (proc.apvts, mid::gain, *gainKnob);

    lastGain = param (mid::gain);
    refreshSampleMenu();
    setupHelp();
    help.toFront (false);
    refreshTexts();
    startTimerHz (30);
}

MeterBridgeView::~MeterBridgeView() { stopTimer(); setLookAndFeel (nullptr); }

void MeterBridgeView::refreshSampleMenu() { sampleFiles = jpk::SampleSource::listFiles(); }

void MeterBridgeView::refreshPicker()
{
    std::vector<LessonPicker::Item> items;
    for (int i = 0; i < ms10::numLessons(); ++i)
    {
        const auto& m = ms10::missionAt (i);
        items.push_back ({ m.code, m.title.get (ja()), proc.getProgress().isPassed (m.code) });
    }
    picker.set (std::move (items), juce::jmin (proc.getMission(), ms10::numLessons() - 1));
}

void MeterBridgeView::refreshTexts()
{
    const bool j = ja();
    const auto& m = mission();
    refreshPicker();
    for (int i = 0; i < 3; ++i) levelBtn[i].setToggleState (i == proc.getLevel(), juce::dontSendNotification);
    prevBtn.setEnabled (proc.getMission() > 0);
    revealBtn.setToggleState (proc.revealed, juce::dontSendNotification);
    langBtn.setButtonText (j ? "JA" : "EN");
    hintBtn.setButtonText ("HINT " + juce::String (juce::jmin (2, proc.hints.opened)) + " / 2");
    hintBtn.setEnabled (proc.hints.opened < 2);
    liveBtn.setToggleState (proc.isLiveScore(), juce::dontSendNotification);
    suggestBtn.setShowDot (false);
    const bool quiz = m.kind == ms10::Kind::Quiz, gainM = m.kind == ms10::Kind::Gain;
    for (int i = 0; i < 3; ++i)
    {
        auto& b = optBtns[i];
        const bool has = quiz && ! proc.isMyMix() && i < (int) m.options.size();
        b.setVisible (has);
        if (has) b.setLabel (juce::String::charToString ((juce::juce_wchar) ('A' + i)), m.options[(size_t) i].get (j));
        b.setToggleState (proc.quizChoice == i, juce::dontSendNotification);
    }
    newBtn.setEnabled (gainM);
    lastSeed = proc.getChallenge().seed;
    stepList.setSteps (missionSteps());
    applyMode();
    resized();
    repaint();
}

void MeterBridgeView::applyMode()
{
    const bool mm = proc.isMyMix();
    const auto& m = mission();
    lastMode = mm ? 0 : 1;
    modeMyBtn.setToggleState (mm, juce::dontSendNotification);
    modeLessonBtn.setToggleState (! mm, juce::dontSendNotification);
    for (auto* c : std::initializer_list<juce::Component*> { &prevBtn, &picker, &nextBtn, &levelBtn[0], &levelBtn[1], &levelBtn[2], &retryBtn, &newBtn, &stopBtn, &demoBtn, &trackBtn, &sampleBtn, &songBtn, &hintBtn })
        c->setVisible (! mm);
    revealBtn.setVisible (! mm && m.kind != ms10::Kind::Free);
    judgeBtn.setVisible (! mm && (m.kind == ms10::Kind::Quiz || (m.kind == ms10::Kind::Gain && ! proc.isLiveScore())));
    liveBtn.setVisible (! mm && m.kind == ms10::Kind::Gain);
    suggestBtn.setVisible (mm);
    gainKnob->setVisible (mm || m.kind != ms10::Kind::Quiz);
    resized(); repaint();
}

bool MeterBridgeView::badgeActive (int n) const
{
    const auto& b = mission().badges;
    return std::find (b.begin(), b.end(), n) != b.end();
}

juce::String MeterBridgeView::gainText (float db) const
{
    if (! std::isfinite (db)) return kDash;
    return num (std::round (db * 2.0f) * 0.5f, 1, true) + " dB";
}

std::vector<juce::String> MeterBridgeView::missionSteps() const
{
    std::vector<juce::String> out;
    if (proc.isMyMix()) return out;
    const bool j = ja();
    const auto& m = mission();
    const juce::StringArray terms { "Input Gain", "JUDGE", "SUGGEST GAIN", "RESET", juce::String::fromUTF8 ("\xe2\x96\xb6") };
    out.push_back (m.goal.get (j));                                   // 1: what to do
    for (auto& s : jpk::flat::splitSteps (m.how.get (j), 2)) out.push_back (s);   // 2-3: how
    if (m.kind == ms10::Kind::Quiz) out.push_back (j ? juce::String::fromUTF8 ("予想を選び、**JUDGE** を押す") : juce::String ("Pick your answer, press **JUDGE**"));
    else if (m.kind == ms10::Kind::Gain) out.push_back (j ? juce::String::fromUTF8 ("**JUDGE** を押す") : juce::String ("Press **JUDGE**"));
    while (out.size() > 4) { out[out.size() - 2] += " " + out.back(); out.pop_back(); }
    for (auto& s : out) s = jpk::flat::boldTerms (s, terms);
    return out;
}

juce::String MeterBridgeView::criteriaText() const { return {}; }

void MeterBridgeView::judge()
{
    const auto& m = mission();
    if (m.kind == ms10::Kind::Quiz)
    {
        if (proc.quizChoice < 0) { proc.hasJudged = false; repaint(); return; }
        jpk::lab::ScoreResult r; r.valid = true; r.passed = proc.quizChoice == m.correct; r.score = r.passed ? 100.0f : 0.0f;
        proc.judged = r; proc.hasJudged = true; proc.judgedStale = false;
        refreshTexts();
        return;
    }
    const double now = juce::Time::getMillisecondCounterHiRes(), ready = proc.lastToolChange + proc.scoreWindowSec() * 1000.0 + 200.0;
    if (now < ready) { proc.judgePendingAt = ready; repaint(); return; }
    proc.judgePendingAt = 0.0;
    const auto sc = proc.currentScore();
    if (! sc.valid) { proc.hasJudged = false; repaint(); return; }
    proc.judged = sc; proc.hasJudged = true; proc.judgedStale = false;
    repaint();
}

void MeterBridgeView::timerCallback()
{
    if (lastMode != (proc.isMyMix() ? 0 : 1)) refreshTexts();
    if (proc.isMyMix()) guide = proc.guideItems();
    proc.copySnapshot (s);
    const double dt = 1.0 / 30.0;
    for (int c = 0; c < 2; ++c)
    {
        auto ball = [dt] (double in, double& disp, double& hold, double& tHold)
        {
            disp = in >= disp ? in : std::max (in, disp - 12.0 * dt);
            if (in >= hold) { hold = in; tHold = 0; }
            else if ((tHold += dt) > 1.5) hold = std::max (in, hold - 12.0 * dt);
        };
        ball (s.peak[c], dPeak[c], hPeak[c], tPeak[c]);
        ball (s.tp[c], dTP[c], hTP[c], tTP[c]);
    }
    pre = proc.problemReading(); post = proc.yourReading();
    score = proc.currentScore();
    const auto& m = mission();
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float gNow = param (mid::gain);
    if (gNow != lastGain) { lastGain = gNow; proc.lastToolChange = now; if (proc.hasJudged && m.kind == ms10::Kind::Gain) proc.judgedStale = true; }
    if (proc.judgePendingAt > 0.0 && now >= proc.judgePendingAt) judge();
    const bool passedNow = m.kind == ms10::Kind::Gain ? (proc.isLiveScore() ? (score.valid && score.passed) : (proc.hasJudged && ! proc.judgedStale && proc.judged.passed))
                                                      : (proc.hasJudged && ! proc.judgedStale && proc.judged.passed);
    if (! proc.isMyMix() && passedNow && ! proc.getProgress().isPassed (m.code)) { proc.getProgress().markPassed (m.code); refreshPicker(); }
    judgeBtn.setEnabled (proc.judgePendingAt <= 0.0 && m.kind != ms10::Kind::Free);
    if (proc.getMission() != lastMission || proc.getChallenge().seed != lastSeed) { lastMission = proc.getMission(); refreshTexts(); }

    const int ref = (int) param (mid::vuRef);
    for (int i = 0; i < 3; ++i) refBtns[i].setToggleState (ref == i, juce::dontSendNotification);
    {
        const int tb = proc.targetBasis();
        for (int i = 0; i < 4; ++i) basisBtn[i].setToggleState (tb == i, juce::dontSendNotification);
        targetVal.set (proc.targetValue(), ms10::basisUnit (tb));
        const double vdb = std::max (s.vu[0], s.vu[1]) > 1e-6 ? 20.0 * std::log10 (std::max (s.vu[0], s.vu[1])) : -200.0;
        vuAvg = vdb < -150 ? -200.0 : (vuAvg < -150 ? vdb : vuAvg + 0.03 * (vdb - vuAvg));
    }
    suggestBtn.setEnabled (std::isfinite (proc.suggestedGain()));
    if (proc.isMyMix())
    {
        const float sg = proc.suggestedGain();
        suggestBtn.setButtonText (std::isfinite (sg) ? "SUGGEST " + gainText (sg) : "SUGGEST GAIN");
    }
    // SOURCE: the selected source is the white (hot) one; STOP / PLAY is for the built-in material only
    const int src = (int) param (mid::source);
    const bool quiz = m.kind == ms10::Kind::Quiz, internal = proc.internalSource(), pl = proc.isPlaying() && internal;
    demoBtn.setSkin (! quiz && src == 1 ? FB::Skin::Hot : FB::Skin::Panel);
    trackBtn.setSkin (! quiz && src == 0 ? FB::Skin::Hot : FB::Skin::Panel);
    sampleBtn.setSkin (! quiz && src == 2 ? FB::Skin::Hot : FB::Skin::Panel);
    demoBtn.setToggleState (! quiz && src == 1, juce::dontSendNotification);
    trackBtn.setToggleState (! quiz && src == 0, juce::dontSendNotification);
    sampleBtn.setToggleState (! quiz && src == 2, juce::dontSendNotification);
    for (auto* b : { &demoBtn, &trackBtn, &sampleBtn }) { b->setEnabled (! quiz); b->setShowDot (false); }
    stopBtn.setIcon (pl ? FB::Icon::Stop : FB::Icon::Play); stopBtn.setSmallCaption (pl ? "STOP" : "PLAY"); stopBtn.setEnabled (internal);
    {
        juce::String nm;
        if (quiz)
        {
            static const char* se[] { "SINE 1 kHz", "TONE BURSTS", "PINK NOISE", "BEAT", "INTER-SAMPLE" };
            nm = juce::String ("TEST ") + u8 ("\xc2\xb7 ") + se[juce::jlimit (0, 4, m.signal)];
        }
        else if (src == 1) { const int st = proc.getChallenge().stem; nm = "DEMO " + u8 ("\xc2\xb7 ") + juce::String (ms10::stemName (st, false)).toUpperCase(); }
        else if (src == 2) nm = proc.getSamples().name().isNotEmpty() ? proc.getSamples().name() : juce::String ("CHOOSE SAMPLE");
        else nm = "DAW TRACK INPUT";
        songBtn.setButtonText ((pl ? u8 ("\xe2\x96\xb6 ") : juce::String()) + nm);
        songBtn.setEnabled (src == 2 && ! quiz);
    }
    if (++sampleTick % 60 == 0 && src == 2) refreshSampleMenu();
    repaint();
}

//==============================================================================
void MeterBridgeView::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    drawTopBar (g, barArea);
    {
        auto b = barArea.reduced (12, 0).withWidth (224);
        g.setColour (col::text); g.setFont (caps (14.0f, 0.08f));
        g.drawText ("MSN010 GAIN & METER", b.removeFromTop (barArea.getHeight() / 2 + 4).withTrimmedTop (4), juce::Justification::bottomLeft, false);
        g.setColour (col::sub); g.setFont (sans (11.0f));
        g.drawText (u8 ("Mix Study Note \xc2\xb7 Meters \xc2\xb7 v" JucePlugin_VersionString), b, juce::Justification::topLeft, false);
    }
    for (int i = 0; i < 4; ++i) if (sepX[i] > 0) drawBarSeparator (g, sepX[i], barArea);
    drawPanel (g, cardArea);
    if (proc.isMyMix()) paintLeftMyMix (g); else paintLeftLesson (g);
    paintLevels (g); paintHistory (g); paintTools (g);
    paintVU (g); paintReadout (g);
    if (proc.isMyMix()) paintGuide (g); else paintJudge (g);
}

void MeterBridgeView::paintLeftLesson (juce::Graphics& g)
{
    const auto& m = mission();
    const bool j = ja();
    g.setColour (col::target); g.setFont (mono (13.0f, true));
    g.drawText (juce::String (m.code) + u8 (" \xc2\xb7 ") + levelShort (proc.getLevel()), codeR, juce::Justification::centredLeft, false);
    drawLines (g, m.title.get (j), titleR, sans (18.0f, true), col::text, 2, 1.4f);
    drawCaps (g, "MISSION", missionLabelR);
    stepList.paint (g, stepsR);
    {   // PASS CRITERIA: amber rule at the left, name over mono numbers
        g.setColour (col::target); g.fillRect (critR.getX(), critR.getY(), 3, critR.getHeight());
        auto c = critR.withTrimmedLeft (13);
        drawCaps (g, "PASS CRITERIA", c.removeFromTop (18), col::target);
        if (m.kind == ms10::Kind::Gain)
        {
            const float k = m.fixedTolerance ? 1.0f : jpk::lab::toleranceScale (proc.getLevel());
            const float tol = m.tolerance * k;
            g.setColour (col::target); g.setFont (sans (13.0f));
            g.drawText (ms10::metricName (m.metric, false), c.removeFromTop (18), juce::Justification::centredLeft, false);
            g.setColour (col::text); g.setFont (mono (13.0f));
            if (m.metric == ms10::Metric::TruePeak)
                g.drawText (num (m.target - tol, 1) + u8 (" to ") + num (m.target + tol, 1) + " dBTP", c.removeFromTop (20), juce::Justification::centredLeft, false);
            else
                g.drawText (num (m.target, 1) + u8 (" \xc2\xb1 ") + juce::String (tol, 1) + " " + ms10::metricUnit (m.metric), c.removeFromTop (20), juce::Justification::centredLeft, false);
        }
        else
            drawLines (g, m.kind == ms10::Kind::Quiz ? tr ("予想ボタンで正しい答えを選び、JUDGE を押す", "Choose the right answer, then press JUDGE")
                                                     : tr ("判定はありません。メーターを自由に見比べます", "No judging: compare the meters freely"),
                       c, sans (13.0f), col::text, 3, 1.4f);
    }
    drawCaps (g, "SOURCE", sourceLabelR);
    {
        auto a = autoR; auto box = a.removeFromLeft (14).withSizeKeepingCentre (11, 11).toFloat();
        if (proc.isAutoSource()) { g.setColour (col::text); g.fillRect (box); } else { g.setColour (col::sub); g.drawRect (box, 1.0f); }
        g.setColour (col::sub); g.setFont (sans (11.0f));
        g.drawText (u8 ("AUTO \xc2\xb7 DAW PLAY \xe2\x86\x92 TRACK"), a.withTrimmedLeft (6), juce::Justification::centredLeft, false);
    }
    drawCaps (g, "METER SETUP", setupLabelR);
    g.setColour (col::sub); g.setFont (sans (11.0f));
    g.drawText ("VU 0 dBFS", juce::Rectangle<int> (refBtns[0].getX() - 74, refBtns[0].getY(), 72, refBtns[0].getHeight()), juce::Justification::centredLeft, false);
    if (proc.hints.opened > 0)
    {
        auto r = hintTextR;
        juce::String h;
        const float need = proc.neededGain();
        for (int i = 0; i < std::min (proc.hints.opened, (int) m.hints.size()); ++i)
        {
            auto t = m.hints[(size_t) i].get (j).replace ("{v}", std::isfinite (need) ? gainText (need) : tr ("（再生すると計算します）", "(shown once the material plays)"));
            h << t << "\n";
        }
        drawCaps (g, "HINT " + juce::String (juce::jmin (2, proc.hints.opened)), r.removeFromTop (14), col::target);
        r.removeFromTop (4);
        drawLines (g, h.trimEnd(), r, sans (12.0f), col::text, juce::jmax (1, r.getHeight() / 17), 1.4f);
    }
    {
        const int total = ms10::numLessons();
        int passed = 0;
        for (int i = 0; i < total; ++i) if (proc.getProgress().isPassed (ms10::missionAt (i).code)) ++passed;
        g.setColour (col::ring); g.fillRect (progBarR);
        g.setColour (col::sub); g.fillRect (progBarR.withWidth (progBarR.getWidth() * passed / juce::jmax (1, total)));
        g.setFont (sans (11.0f)); g.drawText ("COURSE " + juce::String (passed) + " / " + juce::String (total), progLabelR, juce::Justification::centredLeft, false);
    }
}

void MeterBridgeView::paintLeftMyMix (juce::Graphics& g)
{
    const bool j = ja();
    g.setColour (col::target); g.setFont (mono (13.0f, true)); g.drawText ("MY MIX", codeR, juce::Justification::centredLeft, false);
    drawLines (g, tr ("自分の曲の入力レベル", "Input level of your track"), titleR, sans (18.0f, true), col::text, 2, 1.4f);
    drawLines (g, tr ("DAW の入力をメーターで測り、INPUT GAIN で整えます。点数や判定はありません。最初に挿して、ここでレベルを決めます。",
                      "Meters the DAW input and trims it with INPUT GAIN. No score, no judging. Insert it first and set the level here."),
               descR, sans (13.0f), col::text, 7, 1.4f);
    drawCaps (g, "CHECKPOINTS", checkR.withHeight (14));
    auto r = checkR.withTrimmedTop (22);
    for (const auto& it : guide)
    {
        auto row = r.removeFromTop (28);
        if (row.getHeight() < 28) break;
        const auto dot = row.removeFromLeft (20).toFloat();
        drawDot (g, dot.getCentreX(), dot.getCentreY(), 10.0f, jpk::lab::lampColour (it.lamp));
        auto vr = row.removeFromRight (128);
        g.setColour (col::text); g.setFont (sans (13.0f)); g.drawText (it.name.get (false), row, juce::Justification::centredLeft, false);
        g.setColour (col::sub); g.setFont (mono (11.0f)); g.drawText (it.value.isEmpty() ? kDash : it.value, vr, juce::Justification::centredRight, false);
    }
    drawCaps (g, "SOURCE", sourceLabelR);
    g.setColour (col::sub); g.setFont (sans (12.0f));
    g.drawText (tr ("入力は DAW のトラックに固定です。", "The input is the DAW track."), autoR.withHeight (18), juce::Justification::centredLeft, false);
    drawCaps (g, "METER SETUP", setupLabelR);
    g.setColour (col::sub); g.setFont (sans (11.0f));
    g.drawText ("VU 0 dBFS", juce::Rectangle<int> (refBtns[0].getX() - 74, refBtns[0].getY(), 72, refBtns[0].getHeight()), juce::Justification::centredLeft, false);
}

void MeterBridgeView::paintLevels (juce::Graphics& g)
{
    const auto r = levelsArea;
    drawPanel (g, r);
    drawCaps (g, "LEVELS (dBFS)", { r.getX() + 16, r.getY() + 16, 200, 14 });
    if (s.burst >= 0)
    {
        static const char* b[] { "5 ms", "10 ms", "50 ms", "300 ms", "1000 ms" };
        drawCaps (g, "BURST " + juce::String (b[juce::jlimit (0, 4, s.burst)]), { r.getX() + 150, r.getY() + 16, 200, 14 }, col::target, juce::Justification::centredLeft);
    }
    paintTargetInfo (g, { r.getX() + 596, r.getY() + 56, r.getWidth() - 596 - 16, r.getHeight() - 56 - 66 });
    const float top = (float) r.getY() + 58.0f, bottom = (float) r.getBottom() - 66.0f;
    const float ax = (float) r.getX() + 52.0f, x0 = ax + 22.0f;
    auto yOf = [&] (double db) { return bottom - (bottom - top) * fracDb (db); };
    const float pair = (float) (dim::meterPitch + dim::meterBarW), gapG = 22.0f;
    const float xEnd = x0 + 4.0f * (pair + gapG) + 16.0f + pair;
    for (int db = -60; db <= 0; db += 12)
    {
        g.setColour (col::ring); g.fillRect (ax, yOf (db) - 0.5f, xEnd - ax, 1.0f);
        g.setColour (col::sub); g.setFont (sans (11.0f));
        g.drawText (db == 0 ? "0" : kMinus + juce::String (-db), juce::Rectangle<float> (ax - 46.0f, yOf (db) - 7.0f, 40.0f, 14.0f).toNearestInt(), juce::Justification::centredRight, false);
    }
    {   // -1 dBTP ceiling (amber dashed): the line a master must stay under
        juce::Path dash, tl; const float pat[] { 6.0f, 4.0f };
        tl.startNewSubPath (ax, yOf (-1.0)); tl.lineTo (x0 + 4.0f * (pair + gapG) - gapG + 6.0f, yOf (-1.0));
        juce::PathStrokeType (1.2f).createDashedStroke (dash, tl, pat, 2);
        g.setColour (col::target.withAlpha (0.7f)); g.fillPath (dash);
    }
    struct Grp { const char* name; const char* unit; const double* v; const double* hold; bool hot; int badge; };
    const Grp grp[] { { "PEAK", "dBFS", dPeak, hPeak, true, 2 }, { "TRUE PEAK", "dBTP", dTP, hTP, true, 2 }, { "RMS", "dBFS", s.rms, nullptr, false, 0 }, { "PPM", "dBFS", s.ppm, nullptr, false, 0 } };
    float x = x0;
    for (const auto& gr_ : grp)
    {
        std::vector<VBar> bars;
        for (int c = 0; c < 2; ++c)
        {
            const double v = gr_.v[c], shown = gr_.hold != nullptr ? gr_.hold[c] : v;
            const bool over = gr_.hot && shown > -1.0;
            bars.push_back ({ num (shown), c == 0 ? "L" : "R", "", fracDb (v), false, over ? col::gr : col::text });
        }
        drawVBars (g, x, top, bottom, bars);
        if (gr_.hold != nullptr)
            for (int c = 0; c < 2; ++c) if (gr_.hold[c] > -60)
            { g.setColour (gr_.hold[c] > -1.0 ? col::gr : col::text); g.fillRect (x + (float) c * (float) dim::meterPitch - 3.0f, yOf (gr_.hold[c]) - 1.0f, (float) dim::meterBarW + 6.0f, 2.0f); }
        {   // TARGET line on the bars that carry the chosen basis (RMS: RMS; PEAK: peak and true peak)
            const int tb = proc.targetBasis();
            if ((tb == ms10::BRms && juce::String (gr_.name) == "RMS") || (tb == ms10::BPeak && gr_.hot))
            { g.setColour (col::target); g.fillRect (x - 6.0f, yOf (proc.targetValue()) - 1.0f, pair + 12.0f, 2.0f); }
        }
        const bool on = gr_.badge > 0 && badgeActive (gr_.badge);
        drawCaps (g, gr_.name, juce::Rectangle<int> ((int) x - 10, (int) bottom + 36, (int) pair + 20, 14), on ? col::target : col::sub, juce::Justification::centred);
        g.setColour (col::sub); g.setFont (sans (11.0f));
        g.drawText (gr_.unit, juce::Rectangle<int> ((int) x - 10, (int) bottom + 20, (int) pair + 20, 14), juce::Justification::centred, false);
        x += pair + gapG;
    }
    x += 16.0f - gapG + gapG;   // LUFS group
    {
        const double tgt = proc.targetValue();
        const bool lufsT = proc.targetBasis() == ms10::BLufs;
        std::vector<VBar> bars;
        bars.push_back ({ num (s.M), "M", "", fracDb (s.M), false, col::text });
        bars.push_back ({ num (s.S), "S", "", fracDb (s.S), false, col::text });
        drawVBars (g, x, top, bottom, bars);
        if (lufsT)
        {
            g.setColour (col::target); g.fillRect (x - 6.0f, yOf (tgt) - 1.0f, pair + 12.0f, 2.0f);
            g.setFont (sans (11.0f)); g.drawText ("TARGET", juce::Rectangle<float> (x + pair + 8.0f, yOf (tgt) - 7.0f, 56.0f, 14.0f).toNearestInt(), juce::Justification::centredLeft, false);
        }
        const bool on = badgeActive (3);
        drawCaps (g, "LOUDNESS", juce::Rectangle<int> ((int) x - 10, (int) bottom + 36, (int) pair + 20, 14), on ? col::target : col::sub, juce::Justification::centred);
        g.setColour (col::sub); g.setFont (sans (11.0f)); g.drawText ("LUFS", juce::Rectangle<int> ((int) x - 10, (int) bottom + 20, (int) pair + 20, 14), juce::Justification::centred, false);
    }
}

void MeterBridgeView::paintHistory (juce::Graphics& g)
{
    const auto r = histArea;
    drawPanel (g, r);
    drawCaps (g, u8 ("SHORT-TERM HISTORY (LUFS) \xc2\xb7 10 S"), { r.getX() + 16, r.getY() + 16, 320, 14 });
    g.setFont (sans (11.0f));
    drawDot (g, (float) r.getRight() - 120.0f, (float) r.getY() + 23.0f, 7.0f, col::data); g.setColour (col::sub); g.drawText ("S 3 s", r.getRight() - 112, r.getY() + 16, 40, 14, juce::Justification::centredLeft, false);
    drawDot (g, (float) r.getRight() - 62.0f, (float) r.getY() + 23.0f, 7.0f, col::sub); g.setColour (col::sub); g.drawText ("M 400 ms", r.getRight() - 54, r.getY() + 16, 40, 14, juce::Justification::centredLeft, false);
    const juce::Rectangle<float> w ((float) r.getX() + 52.0f, (float) r.getY() + 46.0f, (float) r.getWidth() - 52.0f - 20.0f, (float) r.getHeight() - 46.0f - 22.0f);
    auto yOf = [&] (double l) { return juce::jmap ((float) juce::jlimit (-40.0, -4.0, l), -40.0f, -4.0f, w.getBottom(), w.getY()); };
    for (int l : { -36, -24, -12 })
    {
        g.setColour (col::ring); g.fillRect (w.getX(), yOf (l) - 0.5f, w.getWidth(), 1.0f);
        g.setColour (col::sub); g.drawText (kMinus + juce::String (-l), juce::Rectangle<float> (w.getX() - 46.0f, yOf (l) - 7.0f, 40.0f, 14.0f).toNearestInt(), juce::Justification::centredRight, false);
    }
    auto build = [&] (const std::vector<float>& h, juce::Path& line, juce::Path* fill)
    {
        bool on = false; float lastX = 0;
        for (size_t i = 0; i < h.size(); ++i)
        {
            if (h[i] < -150) { if (on && fill) { fill->lineTo (lastX, w.getBottom()); fill->closeSubPath(); } on = false; continue; }
            const float x = w.getX() + w.getWidth() * (float) i / (float) (h.size() - 1);
            if (! on) { line.startNewSubPath (x, yOf (h[i])); if (fill) { fill->startNewSubPath (x, w.getBottom()); fill->lineTo (x, yOf (h[i])); } on = true; }
            else { line.lineTo (x, yOf (h[i])); if (fill) fill->lineTo (x, yOf (h[i])); }
            lastX = x;
        }
        if (on && fill) { fill->lineTo (lastX, w.getBottom()); fill->closeSubPath(); }
    };
    if (s.histS.size() > 1)
    {
        juce::Path m, sl, sf; build (s.histM, m, nullptr); build (s.histS, sl, &sf);
        g.setColour (col::sub.withAlpha (0.7f)); g.strokePath (m, juce::PathStrokeType (1.0f));
        g.setColour (col::data.withAlpha (0.22f)); g.fillPath (sf);
        g.setColour (col::data); g.strokePath (sl, juce::PathStrokeType (1.8f));
    }
    const double tgt = proc.targetValue();
    if (proc.targetBasis() == ms10::BLufs)
    {
        juce::Path dash, tl; const float pat[] { 6.0f, 4.0f };
        tl.startNewSubPath (w.getX(), yOf (tgt)); tl.lineTo (w.getRight(), yOf (tgt));
        juce::PathStrokeType (1.2f).createDashedStroke (dash, tl, pat, 2);
        g.setColour (col::target); g.fillPath (dash);
        g.setFont (sans (11.0f)); g.setColour (col::panel.withAlpha (0.8f)); g.fillRect (w.getRight() - 100.0f, yOf (tgt) - 18.0f, 98.0f, 15.0f);
        g.setColour (col::target); g.drawText ("Target " + num (tgt, 0), juce::Rectangle<float> (w.getRight() - 140.0f, yOf (tgt) - 17.0f, 136.0f, 14.0f).toNearestInt(), juce::Justification::centredRight, false);
    }
}

void MeterBridgeView::paintTools (juce::Graphics& g)
{
    const auto r = toolsArea;
    drawPanel (g, r);
    const auto& m = mission();
    const bool j = ja(), mm = proc.isMyMix();
    const int tx = r.getX() + 176;
    if (m.kind == ms10::Kind::Quiz && ! mm)
    {
        drawCaps (g, "PREDICT", { r.getX() + 16, r.getY() + 16, 200, 14 });
        drawLines (g, m.question.get (j), { r.getX() + 16, r.getY() + 44, r.getWidth() - 32, 56 }, sans (17.0f, true), col::target, 2, 1.4f);
        return;
    }
    drawCaps (g, "GAIN TOOL", { r.getX() + 16, r.getY() + 16, 200, 14 });
    auto info = juce::Rectangle<int> (tx, r.getY() + 16, r.getRight() - 16 - tx, r.getHeight() - 32);
    if (mm)
    {
        auto row = [&] (const juce::String& name, float v, juce::Colour c)
        {
            auto line = info.removeFromTop (44);
            g.setColour (col::sub); g.setFont (sans (11.0f)); g.drawText (name, line.removeFromTop (16), juce::Justification::centredLeft, false);
            g.setColour (c); g.setFont (mono (22.0f));
            g.drawText (v > -150.0f ? num (v, 1, true) + " VU" : kDash, line, juce::Justification::centredLeft, false);
        };
        info.removeFromTop (22);
        row (tr ("入力の平均 VU（ゲイン前）", "Input average VU (before gain)"), pre.vu > -150.0f && pre.valid ? pre.vu : -200.0f, col::sub);
        row (tr ("出力の平均 VU（ゲイン後）", "Output average VU (after gain)"), post.vu > -150.0f && post.valid ? post.vu : -200.0f, col::text);
        g.setColour (col::sub); g.setFont (sans (12.0f));
        g.drawFittedText (tr ("平均は直近3秒。VU の基準は左の VU 0 dBFS で切り替えます。", "Average over the last 3 s. Switch the VU reference at left (VU 0 dBFS)."), info.removeFromTop (40), juce::Justification::topLeft, 2);
        return;
    }
    if (m.kind == ms10::Kind::Free)
    {
        info.removeFromTop (22);
        drawLines (g, tr ("INPUT GAIN はメーターの前に入るゲイン（トリム）です。0 dB なら音は変わりません。トラックに挿してゲイン調整に、マスターに挿してラウドネスの確認に使えます。",
                          "INPUT GAIN is a trim in front of the meters. At 0 dB the sound is unchanged. Use it as a gain trim on tracks, or for loudness checks on the master."),
                   info, sans (13.0f), col::text, 6, 1.4f);
        return;
    }
    // table: target / problem (before gain) / yours (after gain)
    const int c0 = 150, cw = (info.getWidth() - c0) / 3;
    auto head = info.removeFromTop (22);
    head.removeFromLeft (c0);
    drawCaps (g, "TARGET", head.removeFromLeft (cw), col::target, juce::Justification::centredRight);
    drawCaps (g, "BEFORE", head.removeFromLeft (cw), col::sub, juce::Justification::centredRight);
    drawCaps (g, "AFTER", head.removeFromLeft (cw), col::text, juce::Justification::centredRight);
    struct Row { const char* name; ms10::Metric k; };
    const Row rows[] { { "VU AVG", ms10::Metric::VU }, { "PEAK MAX", ms10::Metric::Peak }, { "LUFS S", ms10::Metric::LufsS }, { "TRUE PEAK MAX", ms10::Metric::TruePeak } };
    for (const auto& row : rows)
    {
        const bool focus = row.k == m.metric;
        auto line = info.removeFromTop (34);
        g.setColour (col::ring); g.fillRect (line.getX(), line.getBottom() - 1, line.getWidth(), 1);
        drawCaps (g, row.name, line.removeFromLeft (c0), focus ? col::target : col::sub);
        const juce::Colour cols[3] { col::target, col::sub, col::text };
        const float vals[3] { focus ? m.target : -999.0f, MeterBridgeProcessor::metricValue (pre, row.k), MeterBridgeProcessor::metricValue (post, row.k) };
        for (int k = 0; k < 3; ++k)
        {
            auto cell = line.removeFromLeft (cw);
            g.setColour (focus ? cols[k] : cols[k].withAlpha (0.6f)); g.setFont (mono (focus ? 16.0f : 14.0f, focus));
            g.drawText (vals[k] < -900.0f ? kDash : num (vals[k], 1), cell, juce::Justification::centredRight, false);
        }
    }
    info.removeFromTop (8);
    g.setColour (col::sub); g.setFont (sans (12.0f));
    g.drawFittedText (tr ("値は計測窓の平均（VU・LUFS）と最大（Peak・True Peak）。窓は Demo ならループ1周、それ以外は3秒。ゲインを回したら窓の長さだけ待って読みます。",
                          "Average (VU, LUFS) and maximum (Peak, true peak) over the window: one Demo loop, otherwise 3 s. After turning the gain, wait that long.")
                      + juce::String ("  ") + juce::String (proc.scoreWindowSec(), 1) + " s", info, juce::Justification::topLeft, 3, 0.95f);
}

void MeterBridgeView::paintVU (juce::Graphics& g)
{
    drawPanel (g, vuArea);
    drawCaps (g, "VU METER", { vuArea.getX() + 16, vuArea.getY() + 16, 100, 14 }, badgeActive (1) ? col::target : col::sub);
    drawCaps (g, "0 VU = " + num (vuRefDb ((int) param (mid::vuRef)), 0) + " dBFS", { vuArea.getRight() - 16 - 130, vuArea.getY() + 16, 130, 14 }, col::sub, juce::Justification::centredRight);
    auto frac = [] (double db) { return (float) (100.0 * std::pow (10.0, db / 20.0) / 141.25); };
    for (int c = 0; c < 2; ++c)
    {
        VUSpec sp;
        for (int d : { -20, -10, -5, 0, 3 }) sp.ticks.push_back ({ frac (d), d > 0 ? "+" + juce::String (d) : (d == 0 ? juce::String ("0") : kMinus + juce::String (-d)), d >= 0 });
        sp.hotFrom = frac (0.0); sp.hotTo = 1.0f;
        sp.needle = juce::jlimit (0.0f, 1.0f, (float) (100.0 * s.vu[c] / 141.25));
        const double db = s.vu[c] > 1e-6 ? 20.0 * std::log10 (s.vu[c]) : -200.0;
        sp.valueText = db > -40.0 ? num (db, 1, true) + " VU" : kDash;
        auto a = juce::Rectangle<int> (vuArea.getX() + 16, vuArea.getY() + 40 + c * 136, vuArea.getWidth() - 32, 128);
        drawFlatVU (g, a, sp);
        if (proc.targetBasis() == ms10::BVu)
        {   // TARGET tick on the dial (same geometry as drawFlatVU)
            const float half = 1.20f, W = (float) a.getWidth();
            const float Rr = juce::jmax (20.0f, juce::jmin (W * 0.5f - 24.0f, (float) a.getHeight() - 66.0f));
            const juce::Point<float> pivot ((float) a.getCentreX(), (float) a.getY() + 24.0f + Rr);
            const float pos = juce::jlimit (0.0f, 1.0f, frac (proc.targetValue()));
            const float ang = (pos * 2.0f - 1.0f) * half;
            auto pt = [&] (float rad) { return juce::Point<float> (pivot.x + rad * std::sin (ang), pivot.y - rad * std::cos (ang)); };
            g.setColour (col::target); g.drawLine ({ pt (Rr - 6.0f), pt (Rr + 12.0f) }, 3.0f);
        }
        drawCaps (g, c == 0 ? "L" : "R", { a.getX(), a.getY() + 4, 20, 14 }, col::sub);
    }
}

void MeterBridgeView::paintReadout (juce::Graphics& g)
{
    drawPanel (g, readoutArea);
    drawCaps (g, "READOUT", { readoutArea.getX() + 16, readoutArea.getY() + 16, 100, 14 });
    helpCells.clear();
    const double peakNow = std::max (hPeak[0], hPeak[1]), rmsNow = std::max (s.rms[0], s.rms[1]);
    const double plr = (s.I > -150 && s.maxTP > -150) ? s.maxTP - s.I : -200;
    const double crest = (peakNow > -150 && rmsNow > -150) ? peakNow - rmsNow : -200;
    struct Cell { const char* name; juce::String v; const char* unit; int badge; bool hot; };
    const Cell cells[] {
        { "Integrated", num (s.I), "LUFS", 3, false }, { "Short-term", num (s.S), "LUFS", 3, false },
        { "TP max", num (s.maxTP), "dBTP", 2, s.maxTP > -1.0 }, { "LRA", s.LRA > 0 ? num (s.LRA) : kDash, "LU", 3, false },
        { "PLR", num (plr), "dB", 4, false }, { "Crest", num (crest), "dB", 4, false } };
    for (int i = 0; i < 6; ++i)
    {
        const auto& c = cells[i];
        juce::Rectangle<int> a (readoutArea.getX() + 16 + (i % 2) * 124, readoutArea.getY() + 48 + (i / 2) * 44, 124, 40);
        helpCells.push_back ({ a, c.name });
        g.setColour (badgeActive (c.badge) ? col::target : col::sub); g.setFont (sans (11.0f)); g.drawText (c.name, a.removeFromTop (15), juce::Justification::centredLeft, false);
        g.setColour (c.hot ? col::gr : col::text); g.setFont (mono (22.0f));
        const int w = (int) std::ceil (textWidth (mono (22.0f), c.v));
        g.drawText (c.v, a, juce::Justification::centredLeft, false);
        g.setColour (col::sub); g.setFont (sans (11.0f));
        g.drawText (c.unit, a.withTrimmedLeft (w + 6).withTrimmedTop (6), juce::Justification::centredLeft, false);
    }
}

juce::String MeterBridgeView::helpTextFor (const juce::String& k) const
{
    if (k == "Integrated") return tr ("曲全体の平均ラウドネス（LUFS）。リセットで測り直します。", "Loudness of everything since the last reset (LUFS). RESET starts over.");
    if (k == "Short-term")  return tr ("直近3秒のラウドネス（LUFS）。ゲインを回すとすぐ動きます。", "Loudness of the last 3 s (LUFS). It reacts quickly to the gain.");
    if (k == "TP max")      return tr ("これまでの True Peak の最大値（dBTP）。−1 を超えると赤。", "Highest true peak so far (dBTP). Red above −1.");
    if (k == "LRA")         return tr ("ラウドネスの幅（LU）。大きいほど大小の差が大きい曲です。", "Loudness range (LU). Larger = a bigger swing between soft and loud.");
    if (k == "PLR")         return tr ("ピーク対ラウドネス（True Peak 最大 − Integrated, dB）。小さいほど潰れた音です。", "Peak to loudness ratio (max true peak minus Integrated, dB). Smaller = more squashed.");
    if (k == "Crest")       return tr ("ピーク − RMS（dB）。波形の「とがり」の目安です。", "Peak minus RMS (dB): how spiky the waveform is.");
    return {};
}

void MeterBridgeView::mouseMove (const juce::MouseEvent& e)
{
    const auto p = e.getEventRelativeTo (this).getPosition();
    if (! proc.isMyMix() && autoR.contains (p))
    {
        help.showAt (autoR, "AUTO", tr ("オンにすると、DAW が再生を始めたとき内蔵素材を自動で止めて TRACK に切り替えます。", "On: when the DAW starts playing, the built-in material stops and the input switches to TRACK."));
        return;
    }
    for (const auto& hc : helpCells)
        if (hc.first.contains (p)) { help.showAt (hc.first, hc.second, helpTextFor (hc.second)); return; }
    help.hide();
}
void MeterBridgeView::mouseExit (const juce::MouseEvent&) { help.hide(); }
void MeterBridgeView::mouseDown (const juce::MouseEvent& e)
{
    if (! proc.isMyMix() && autoR.contains (e.getPosition())) { proc.setAutoSource (! proc.isAutoSource()); repaint (autoR); }
}

void MeterBridgeView::showSceneMenu()
{
    juce::PopupMenu m;
    const auto& p = ms10::targetPresets();
    const int cur = ms10::findPreset (proc.targetBasis(), proc.targetValue());
    int lastBasis = -1;
    for (int i = 0; i < (int) p.size(); ++i)
    {
        const auto& t = p[(size_t) i];
        if (t.basis != lastBasis) { if (lastBasis >= 0) m.addSeparator(); m.addSectionHeader (ms10::basisName (t.basis)); lastBasis = t.basis; }
        m.addItem (i + 1, num (t.value, 1, true) + " " + ms10::basisUnit (t.basis) + "   " + t.name.get (ja()), true, i == cur);
    }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&sceneBtn), [this] (int r)
    {
        const auto& pr = ms10::targetPresets();
        if (r >= 1 && r <= (int) pr.size()) proc.setTarget (pr[(size_t) (r - 1)].basis, pr[(size_t) (r - 1)].value);
    });
}

/** Right column of LEVELS: which scene the target is for, how far the meter is from it, and when to pick it. */
void MeterBridgeView::paintTargetInfo (juce::Graphics& g, juce::Rectangle<int> r)
{
    const int b = proc.targetBasis(); const float t = proc.targetValue();
    const int pi = ms10::findPreset (b, t);
    double now = -200.0;
    switch (b)
    {
        case ms10::BLufs: now = s.S; break;
        case ms10::BRms:  now = std::max (s.rms[0], s.rms[1]); break;
        case ms10::BPeak: now = std::max (hPeak[0], hPeak[1]); break;
        default:          now = vuAvg; break;
    }
    const char* nm[4] { "S (3 s)", "RMS", "PEAK hold", "VU average" };
    drawCaps (g, u8 ("TARGET \xc2\xb7 ") + ms10::basisName (b), r.removeFromTop (14), col::target);
    r.removeFromTop (6);
    g.setColour (col::text); g.setFont (sans (13.0f, true));
    const auto scene = pi >= 0 ? ms10::targetPresets()[(size_t) pi].name.get (ja()) : tr ("自分の値", "Custom");
    drawLines (g, scene, r.removeFromTop (36), sans (13.0f, true), col::text, 2, 1.3f);
    r.removeFromTop (6);
    g.setColour (col::sub); g.setFont (sans (11.0f));
    g.drawText (juce::String (nm[b]) + " " + (now > -150 ? num (now, 1, true) : kDash) + " " + ms10::basisUnit (b), r.removeFromTop (15), juce::Justification::centredLeft, false);
    const bool have = now > -150; const double diff = now - t;
    g.setColour (! have ? col::sub : (std::abs (diff) <= 0.5 ? col::text : col::target)); g.setFont (mono (20.0f, true));
    g.drawText (have ? juce::String ("DIFF ") + num (diff, 1, true) + " dB" : juce::String ("DIFF ") + kDash, r.removeFromTop (26), juce::Justification::centredLeft, false);
    r.removeFromTop (6);
    const auto use = pi >= 0 ? ms10::targetPresets()[(size_t) pi].use.get (ja()) : ms10::customUse().get (ja());
    drawLines (g, use, r, sans (12.0f), col::sub, juce::jmax (1, r.getHeight() / 17), 1.4f);
}

void MeterBridgeView::setupHelp()
{
    help.isOn = [this] { return helpOn; };
    help.isJa = [this] { return ja(); };
    CommonControls c;
    c.help = nullptr;
    c.live = &liveBtn; c.stop = &stopBtn; c.demo = &demoBtn; c.track = &trackBtn; c.judge = &judgeBtn; c.answer = &revealBtn; c.retry = &retryBtn; c.lang = &langBtn;
    c.lesson = &modeLessonBtn; c.myMix = &modeMyBtn; c.prev = &prevBtn; c.next = &nextBtn; c.hint = &hintBtn; c.picker = &picker; c.zoom = &zoom;
    for (int i = 0; i < 3; ++i) c.level[i] = &levelBtn[i];
    c.stopTitle = [this] { return proc.isPlaying() ? juce::String ("STOP") : juce::String ("PLAY"); };
    c.hintTitle = [this] { return "HINT " + juce::String (juce::jmin (2, proc.hints.opened)) + " / 2"; };
    c.langTitle = [this] { return ja() ? juce::String ("JA") : juce::String ("EN"); };
    attachCommonHelp (help, c);
    help.attach (newBtn, "NEW", u8 ("同じミッションで、別の素材・別のずれの課題に替えます。"), u8 ("Same mission, a different material and a different hidden offset."));
    help.attach (sampleBtn, "SAMPLE", u8 ("自分の音声ファイル（素材フォルダ）を入力にします。"), u8 ("Use your own audio file from the sample folder as the input."));
    help.attach (songBtn, "SOURCE", u8 ("いま入力になっている素材。SAMPLE のときはクリックで素材を選びます。"), u8 ("The material now used as the input. With SAMPLE, click to choose a file."));
    help.attach (resetBtn, "RESET", u8 ("Integrated（全体）と最大値を測り直します。"), u8 ("Restart Integrated and the maximum values."));
    {
        const char* bj[4] { "目標を LUFS（聴感の大きさ、Short-term）で決めます。配信・放送の基準はこれ。LOUDNESS の棒と履歴グラフに目標線が出ます。",
                            "目標を RMS（平均の大きさ、300 ms）で決めます。ミックスの平均を揃えるとき。RMS の棒に目標線が出ます。",
                            "目標を PEAK（瞬間の最大）で決めます。余白・クリップ対策に。PEAK と TRUE PEAK の棒に目標線が出ます。",
                            "目標を VU（針の平均）で決めます。−3〜+1 が MIX の出発点。VU の目盛りに金色の印が出ます。" };
        const char* be[4] { "Set the target in LUFS (perceived loudness, short-term). The streaming and broadcast standard. A line appears on the LOUDNESS bars and the history.",
                            "Set the target in RMS (average level, 300 ms). For levelling the average of a mix. A line appears on the RMS bars.",
                            "Set the target in PEAK (instant maximum). For headroom and clipping. A line appears on the PEAK and TRUE PEAK bars.",
                            "Set the target in VU (average needle). −3 to +1 is the MIX start range. A gold mark appears on the VU dial." };
        for (int i = 0; i < 4; ++i) help.attach (basisBtn[i], juce::String ("TARGET · ") + ms10::basisName (i), u8 (bj[i]), u8 (be[i]));
    }
    help.attach (targetVal, "TARGET VALUE", u8 ("目標の数値。上下（または左右）にドラッグで 0.5 刻み、Shift で 0.1 刻み。ダブルクリック／Option+クリックで基準の値に戻ります。"),
                 u8 ("The target number. Drag up/down (or left/right) in 0.5 steps, Shift for 0.1. Double-click or Option+click returns to the basis default."));
    help.attach (sceneBtn, u8 ("SCENE \xc2\xb7 START LEVELS"),
                 u8 ("場面から目標を選びます。MIX START は、MIX を始める出発点です。\n"
                     "Peak  −12〜−6 dBFS（上限 −6）\nVU  0 VU 前後（−3〜+1）\nRMS  −21〜−18 dBFS 前後（−18 が基準）\nLUFS-M  −21〜−18（参考）\n\n"
                     "・唯一の正解ではありません。学習を安全に始める出発点です。\n"
                     "・打楽器は Peak 優先。Peak −10〜−6 で VU/RMS が −24〜−30 まで低くても正常。持続音は Peak −12 以下でも VU/RMS が 0 VU を超えることがあります。\n"
                     "・最後は耳。メーターから目を離して決めます。\n\n"
                     "0 VU = −18 dBFS は JAPRS のマルチトラック録音向け推奨。−20 を使う環境もあります。"),
                 u8 ("Pick a target by scene. MIX START is where a mix begins.\n"
                     "Peak  -12 to -6 dBFS (ceiling -6)\nVU  around 0 VU (-3 to +1)\nRMS  about -21 to -18 dBFS (-18 is the reference)\nLUFS-M  -21 to -18 (a guide)\n\n"
                     "- Not the one right answer: a safe place to start learning.\n"
                     "- Drums: Peak first. At Peak -10 to -6 the VU/RMS may read as low as -24 to -30 and that is normal. Sustained sounds can pass 0 VU even with Peak under -12.\n"
                     "- Decide by ear in the end: look away from the meters.\n\n"
                     "0 VU = -18 dBFS is the JAPRS recommendation for multitrack recording. Some places use -20."));
    help.attach (suggestBtn, "SUGGEST GAIN", u8 ("SCENE / TARGET で選んだ指標（LUFS・RMS・PEAK・VU）の直近3秒を目標値に合わせるゲインを 0.5 dB 刻みで入れます。ただし Peak は −6 dBFS を超えないよう上限をかけます（ドラムなど打楽器は Peak が優先）。"), u8 ("Sets the gain that brings the last 3 s of the TARGET basis (LUFS, RMS, PEAK or VU) to its value, in 0.5 dB steps. Peak is capped at -6 dBFS, so drums and other percussive sounds are limited by peak first."));
    const char* rj[3] { "−18 dBFS RMS を 0 VU にします（標準）。", "−14 dBFS RMS を 0 VU にします。", "−20 dBFS RMS を 0 VU にします。" };
    const char* re[3] { "Make -18 dBFS RMS read 0 VU (standard).", "Make -14 dBFS RMS read 0 VU.", "Make -20 dBFS RMS read 0 VU." };
    const char* rt[3] { "VU 0 = -18", "VU 0 = -14", "VU 0 = -20" };
    for (int i = 0; i < 3; ++i) help.attach (refBtns[i], rt[i], u8 (rj[i]), u8 (re[i]));
    const char* oj[3] { "答え A。", "答え B。", "答え C。" };
    for (int i = 0; i < 3; ++i) help.attach (optBtns[i], juce::String ("ANSWER ") + juce::String::charToString ((juce::juce_wchar) ('A' + i)), u8 ("この答えを選びます。選んだら JUDGE を押します。"), u8 ("Pick this answer, then press JUDGE."));
    juce::ignoreUnused (oj);
    help.attach (*gainKnob, "INPUT GAIN", u8 ("メーターの前に入るゲイン（−24〜+24 dB）。ダブルクリックで 0 dB に戻ります。"), u8 ("Gain in front of the meters (-24 to +24 dB). Double-click returns to 0 dB."));
}

void MeterBridgeView::paintGuide (juce::Graphics& g)
{
    drawPanel (g, judgeArea);
    drawCaps (g, "GUIDE", { judgeArea.getX() + 16, judgeArea.getY() + 16, 100, 14 });
    auto r = judgeArea.reduced (16, 0).withTrimmedTop (48).withTrimmedBottom (16);
    g.setColour (col::sub); g.setFont (sans (12.0f));
    g.drawFittedText (tr ("目安です。点数ではありません。", "A rule of thumb, not a score."), r.removeFromTop (18), juce::Justification::topLeft, 1);
    r.removeFromTop (8);
    bool any = false;
    for (const auto& it : guide)
    {
        if (it.lamp != jpk::lab::Lamp::Yellow && it.lamp != jpk::lab::Lamp::Red) continue;
        any = true;
        auto row = r.removeFromTop (62);
        const auto dot = row.removeFromLeft (22).removeFromTop (22).toFloat();
        drawDot (g, dot.getCentreX(), dot.getCentreY(), 10.0f, jpk::lab::lampColour (it.lamp));
        g.setColour (col::text); g.setFont (sans (13.0f, true));
        g.drawText (it.name.get (false) + "  " + it.value, row.removeFromTop (20), juce::Justification::centredLeft, false);
        g.setColour (col::sub); g.setFont (sans (12.0f));
        g.drawFittedText (it.reason.get (ja()), row, juce::Justification::topLeft, 2);
    }
    if (! any)
    {
        const bool haveSignal = ! guide.empty() && guide[0].lamp != jpk::lab::Lamp::Off;
        g.setColour (haveSignal ? col::text : col::sub); g.setFont (sans (14.0f));
        g.drawFittedText (haveSignal ? tr ("気になる点はありません。", "Nothing stands out.") : tr ("再生すると表示されます（約3秒で安定）。", "Play to see the guide (settles in ~3 s)."), r.removeFromTop (44), juce::Justification::topLeft, 2);
    }
}

juce::String MeterBridgeView::coachText (const jpk::lab::ScoreResult& sc) const
{
    const auto& m = mission();
    if (! sc.valid) return {};
    if (sc.passed) return tr ("合格！ 解説：", "Passed! Why: ") + m.explain.get (ja());
    if (sc.items.empty()) return {};
    const auto& it = sc.items.front();
    const float e = it.error();
    if (m.metric == ms10::Metric::TruePeak && e > 0.0f && it.yours > -1.0f)
        return tr ("−1 dBTP を超えています。INPUT GAIN を少し下げて。", "Over −1 dBTP. Bring INPUT GAIN down a little.");
    return e > 0.0f ? tr ("目標より大きいです。INPUT GAIN を下げます。", "Above the target. Turn INPUT GAIN down.")
                    : tr ("目標より小さいです。INPUT GAIN を上げます。", "Below the target. Turn INPUT GAIN up.");
}

void MeterBridgeView::paintJudge (juce::Graphics& g)
{
    drawPanel (g, judgeArea);
    drawCaps (g, "JUDGE", { judgeArea.getX() + 16, judgeArea.getY() + 16, 100, 14 });
    const auto& m = mission();
    const bool j = ja();
    const bool hasBtn = judgeBtn.isVisible();
    auto r = judgeArea.reduced (16, 0).withTrimmedTop (48).withTrimmedBottom (16 + (hasBtn || revealBtn.isVisible() ? dim::btnH + 12 : 0));
    // a note shares the panel with the ANSWER text: give it the top part only, so the two never draw over each other
    auto note = [&] (const juce::String& t, juce::Colour c = col::text)
    {
        auto area = proc.revealed && m.kind != ms10::Kind::Free ? r.removeFromTop (juce::jmin (r.getHeight() / 2, 96)) : r;
        g.saveState(); g.reduceClipRegion (area);
        drawLines (g, t, area, sans (proc.revealed ? 12.0f : 14.0f), c, 9, 1.4f);
        g.restoreState();
    };
    if (m.kind == ms10::Kind::Free) { note (m.explain.get (j) + "\n\n" + m.hints[0].get (j) + "\n" + m.hints[1].get (j)); return; }
    auto reveal = [&] (const juce::String& t)
    {
        g.saveState(); g.reduceClipRegion (r);   // never spill over the buttons below
        drawLines (g, t, r, sans (12.0f), col::sub, 9, 1.4f);
        g.restoreState();
    };
    if (m.kind == ms10::Kind::Quiz)
    {
        if (proc.hasJudged && ! proc.judgedStale)
        {
            const bool ok = proc.judged.passed;
            g.setColour (ok ? col::text : col::target); g.setFont (mono (26.0f, true));
            g.drawText (ok ? u8 ("\xe2\x9c\x93 CORRECT") : juce::String ("RETRY"), r.removeFromTop (34), juce::Justification::centredLeft, false);
            auto body = r.removeFromTop (proc.revealed ? 0 : r.getHeight());   // with ANSWER open, the answer text below already carries the explanation
            if (! proc.revealed) drawLines (g, ok ? tr ("解説：", "Why: ") + m.explain.get (j)
                             : tr ("もう一度テスト信号を流して、光っているメーターをよく見ましょう。別の答えを選んで、もう一度 JUDGE。",
                                  "Play the test signal again and watch the highlighted meters. Choose another answer and press JUDGE again."),
                       body, sans (13.0f), col::text, 9, 1.4f);
        }
        else
            note (proc.quizChoice < 0 ? tr ("テスト信号を流してメーターを見たら、予想を1つ選んで JUDGE を押してください。", "Play the test signal, watch the meters, choose one answer, then press JUDGE.")
                                      : tr ("選んだ答え：", "Your answer: ") + juce::String::charToString ((juce::juce_wchar) ('A' + proc.quizChoice)) + tr ("。JUDGE を押してください。", ". Press JUDGE."), col::sub);
        if (proc.revealed) reveal (tr ("答え合わせ：", "Answer: ") + juce::String::charToString ((juce::juce_wchar) ('A' + m.correct)) + "  " + m.options[(size_t) m.correct].get (j) + "\n" + m.explain.get (j));
        return;
    }
    const bool live = proc.isLiveScore();
    if (! live && proc.judgePendingAt > 0.0) { note (tr ("判定中…（計測窓が落ち着くまでお待ちください）", "Judging... (waiting for the window to settle)"), col::target); return; }
    if (! score.valid)
    {
        const bool sounding = proc.internalSource() ? proc.isPlaying() : (pre.peak > -150.0f);
        note (sounding ? tr ("計測中…（", "Measuring... (") + juce::String (proc.scoreWindowSec(), 1) + tr (" 秒の窓がたまると判定できます）", " s window filling up)")
                       : (proc.internalSource() ? tr ("PLAY を押すと判定できます。", "Press PLAY: judging needs sound.")
                                                : tr ("DAW を再生すると判定できます（約3秒で安定）。", "Play the DAW: judging needs sound (settles in ~3 s).")), col::sub);
    }
    else if (! live && ! proc.hasJudged) { note (tr ("メーターを見て INPUT GAIN を合わせたら JUDGE を押します。いつも点数を見たいときは LIVE SCORE をオンに。", "When the meter is on target, press JUDGE. To keep the score visible, switch on LIVE SCORE.")); }
    else
    {
        const auto& sc = shownScore();
        if (! live && proc.judgedStale)
        {
            g.setColour (col::target); g.setFont (sans (12.0f));
            g.drawFittedText (tr ("ゲインを変えました。もう一度 JUDGE を押してください（下は前回）。", "Gain changed. Press JUDGE again (below: the last one)."), r.removeFromTop (34), juce::Justification::topLeft, 2);
        }
        g.setColour (sc.passed ? col::text : col::target); g.setFont (mono (26.0f, true));
        g.drawText ((sc.passed ? u8 ("\xe2\x9c\x93 PASS ") : juce::String ("RETRY ")) + juce::String (juce::roundToInt (sc.score)) + " / 100", r.removeFromTop (34), juce::Justification::centredLeft, false);
        for (const auto& it : sc.items)
        {
            auto row = r.removeFromTop (40);
            g.setColour (col::text); g.setFont (sans (12.0f));
            g.drawFittedText (it.name.get (false), row.removeFromTop (16), juce::Justification::centredLeft, 1, 0.9f);
            auto bar = row.removeFromTop (8).toFloat();
            g.setColour (col::ring); g.fillRect (bar);
            const float cx = bar.getCentreX(), half = bar.getWidth() * 0.5f;
            const float e = juce::jlimit (-2.5f, 2.5f, it.error() / it.tolerance);
            g.setColour (it.ok() ? col::data : col::target);
            g.fillRect (juce::Rectangle<float>::leftTopRightBottom (std::min (cx, cx + e / 2.5f * half), bar.getY(), std::max (cx, cx + e / 2.5f * half) + 1.0f, bar.getBottom()));
            g.setColour (col::target);
            g.fillRect (cx - half / 2.5f, bar.getY() - 2.0f, 1.0f, bar.getHeight() + 4.0f); g.fillRect (cx + half / 2.5f, bar.getY() - 2.0f, 1.0f, bar.getHeight() + 4.0f);
            g.setColour (col::text); g.fillRect (cx - 0.5f, bar.getY() - 3.0f, 1.0f, bar.getHeight() + 6.0f);
            g.setColour (col::sub); g.setFont (mono (11.0f));
            g.drawText ("TARGET " + juce::String (it.reference, 1) + "  YOURS " + juce::String (it.yours, 1) + u8 ("  TOL \xc2\xb1") + juce::String (it.tolerance, 1), row, juce::Justification::centredLeft, false);
        }
        r.removeFromTop (6);
        if (! proc.revealed) drawLines (g, coachText (sc), r.removeFromTop (juce::jmin (r.getHeight(), 110)), sans (12.0f), sc.passed ? col::text : col::sub, 5, 1.4f);
    }
    if (proc.revealed)
    {
        const float need = proc.neededGain();
        reveal (tr ("答え合わせ：素材は ", "Answer: the material came in ") + num (proc.getChallenge().hiddenDb, 1, true) + tr (" dB ずれて入っていました。\n目標に合う INPUT GAIN：", " dB off.\nINPUT GAIN that hits the target: ") + gainText (need)
                + (r.getHeight() >= 84 ? tr ("\n（素材の音量は場所によって違うので、メーターで最後に確かめます）", "\n(The material varies over time, so confirm on the meter.)") : juce::String()));
    }
}

//==============================================================================
void MeterBridgeView::resized()
{
    const int W = getWidth(), H = getHeight();
    barArea = { dim::outerX, dim::outerTop, W - 2 * dim::outerX, dim::barH };
    const int top = barArea.getBottom() + dim::panelGap, bottom = H - 24;
    cardArea = { dim::outerX, top, dim::leftW, bottom - top };
    const int rx = W - dim::outerX - dim::rightW;
    vuArea = { rx, top, dim::rightW, 40 + 2 * 136 };
    readoutArea = { rx, vuArea.getBottom() + dim::panelGap, dim::rightW, 48 + 3 * 44 + 8 };
    judgeArea = { rx, readoutArea.getBottom() + dim::panelGap, dim::rightW, bottom - (readoutArea.getBottom() + dim::panelGap) };
    const int cx = cardArea.getRight() + dim::panelGap, cw = rx - dim::panelGap - cx;
    const int levelsH = 334, histH = 168;
    levelsArea = { cx, top, cw, levelsH };
    histArea = { cx, levelsArea.getBottom() + dim::panelGap, cw, histH };
    toolsArea = { cx, histArea.getBottom() + dim::panelGap, cw, bottom - (histArea.getBottom() + dim::panelGap) };
    credit.setBounds (W - dim::outerX - 240, H - 22, 240, 16);
    help.setBounds (getLocalBounds()); help.toFront (false);

    // ---- top bar
    for (auto& sx : sepX) sx = 0;
    {
        const bool mm = proc.isMyMix();
        auto h = barArea.reduced (12, 6);
        h.removeFromLeft (224); sepX[0] = h.getX(); h.removeFromLeft (13);
        modeLessonBtn.setBounds (h.removeFromLeft (84)); h.removeFromLeft (dim::btnGap); modeMyBtn.setBounds (h.removeFromLeft (84));
        langBtn.setBounds (h.removeFromRight (44)); h.removeFromRight (dim::btnGap);
        zoom.setBounds (h.removeFromRight (62)); h.removeFromRight (dim::btnGap);
        if (! mm) { retryBtn.setBounds (h.removeFromRight (96)); h.removeFromRight (dim::btnGap); newBtn.setBounds (h.removeFromRight (60)); h.removeFromRight (dim::groupGap); }
        else h.removeFromRight (dim::groupGap);
        sepX[3] = h.getRight() + 6;
        if (! mm)
        {
            h.removeFromLeft (dim::groupGap); sepX[1] = h.getX(); h.removeFromLeft (13);
            prevBtn.setBounds (h.removeFromLeft (32)); h.removeFromLeft (dim::btnGap);
            picker.setBounds (h.removeFromLeft (340)); h.removeFromLeft (dim::btnGap);
            nextBtn.setBounds (h.removeFromLeft (32));
            h.removeFromLeft (dim::groupGap); sepX[2] = h.getX(); h.removeFromLeft (13);
            for (int i = 0; i < 3; ++i) { levelBtn[i].setBounds (h.removeFromLeft (52)); h.removeFromLeft (dim::btnGap); }
        }
    }

    // ---- TARGET strip (top right of LEVELS)
    {
        auto st = juce::Rectangle<int> (levelsArea.getRight() - 16 - 404, levelsArea.getY() + 7, 404, 28);
        for (int i = 0; i < 4; ++i) { basisBtn[i].setBounds (st.removeFromLeft (50)); st.removeFromLeft (dim::btnGap); }
        st.removeFromLeft (6); targetVal.setBounds (st.removeFromLeft (108)); st.removeFromLeft (dim::btnGap); sceneBtn.setBounds (st);
    }
    // ---- tools
    {
        const int kx = toolsArea.getX() + 24, ky = toolsArea.getY() + 40;
        gainKnob->setBounds (kx, ky, 132, AK::kHeight);
        suggestBtn.setBounds (toolsArea.getX() + 176, toolsArea.getBottom() - 16 - dim::btnH, 220, dim::btnH);
        const int n = juce::jmax (1, (int) mission().options.size());
        const int ow = (toolsArea.getWidth() - 32 - (n - 1) * 8) / n;
        for (int i = 0; i < 3; ++i) optBtns[i].setBounds (toolsArea.getX() + 16 + i * (ow + 8), toolsArea.getY() + 112, ow, 88);
    }
    // ---- right panels
    liveBtn.setBounds (judgeArea.getRight() - 16 - 120, judgeArea.getY() + 11, 120, 24);
    {
        auto row = juce::Rectangle<int> (judgeArea.getX() + 16, judgeArea.getBottom() - 16 - dim::btnH, judgeArea.getWidth() - 32, dim::btnH);
        const int hw = (row.getWidth() - dim::btnGap) / 2;
        if (judgeBtn.isVisible()) { judgeBtn.setBounds (row.removeFromLeft (hw)); row.removeFromLeft (dim::btnGap); revealBtn.setBounds (row); }
        else revealBtn.setBounds (row);
    }

    // ---- left card
    auto r = cardArea.reduced (dim::panelPad);
    for (auto* rr : { &codeR, &titleR, &missionLabelR, &critR, &sourceLabelR, &autoR, &setupLabelR, &hintTextR, &progLabelR, &progBarR, &descR, &checkR }) *rr = {};
    stepsR = {};
    auto srcRow = [&]
    {
        sourceLabelR = r.removeFromTop (14); r.removeFromTop (8);
        auto src = r.removeFromTop (dim::hotBox);
        stopBtn.setBounds (src.removeFromLeft (dim::hotBox)); src.removeFromLeft (8);
        auto seg = src.removeFromTop (28);
        demoBtn.setBounds (seg.removeFromLeft (52)); seg.removeFromLeft (dim::btnGap); trackBtn.setBounds (seg.removeFromLeft (58)); seg.removeFromLeft (dim::btnGap); sampleBtn.setBounds (seg);
        src.removeFromTop (dim::btnGap); songBtn.setBounds (src.removeFromTop (22));
        r.removeFromTop (8); autoR = r.removeFromTop (16); r.removeFromTop (14);
    };
    auto setup = [&]
    {
        setupLabelR = r.removeFromTop (14); r.removeFromTop (8);
        auto ref = r.removeFromTop (dim::btnH);
        ref.removeFromLeft (80);
        const int w3 = (ref.getWidth() - 2 * dim::btnGap) / 3;
        for (int i = 0; i < 3; ++i) { refBtns[i].setBounds (ref.removeFromLeft (w3)); ref.removeFromLeft (dim::btnGap); }
        r.removeFromTop (dim::btnGap);
        auto t = r.removeFromTop (dim::btnH);
        resetBtn.setBounds (t);
    };
    if (proc.isMyMix())
    {
        codeR = r.removeFromTop (18); r.removeFromTop (4); titleR = r.removeFromTop (52); r.removeFromTop (8);
        descR = r.removeFromTop (130); r.removeFromTop (14);
        {   // bottom up: meter setup, source note, source label
            auto saved = r;
            r = saved.removeFromBottom (14 + 8 + 2 * dim::btnH + dim::btnGap); setup();
            r = saved; r.removeFromBottom (14);
            autoR = r.removeFromBottom (18); r.removeFromBottom (6);
            sourceLabelR = r.removeFromBottom (14); r.removeFromBottom (14);
            checkR = r;
        }
    }
    else
    {
        codeR = r.removeFromTop (18); r.removeFromTop (4);
        titleR = r.removeFromTop (50); r.removeFromTop (6);
        missionLabelR = r.removeFromTop (14); r.removeFromTop (6);
        stepsR = r.removeFromTop (stepList.height (r.getWidth()));
        r.removeFromTop (6);
        {
            const auto& m = mission();
            int h = 18 + (m.kind == ms10::Kind::Gain ? 38 : 20 + 18 * juce::jmin (2, (int) wrapLines (sans (13.0f), tr ("予想ボタンで正しい答えを選び、JUDGE を押す", "Choose the right answer, then press JUDGE"), (float) (r.getWidth() - 13)).size())) + 4;
            critR = r.removeFromTop (h); r.removeFromTop (14);
        }
        srcRow();
        setup();
        r.removeFromTop (12);
        progLabelR = r.removeFromBottom (14); r.removeFromBottom (6);
        progBarR = r.removeFromBottom (3); r.removeFromBottom (10);
        hintBtn.setBounds (r.removeFromBottom (dim::btnH)); r.removeFromBottom (6);
        hintTextR = r;
    }
}

