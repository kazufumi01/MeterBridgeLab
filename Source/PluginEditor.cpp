#include "PluginEditor.h"

using namespace ui;

namespace
{
juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
juce::String minus() { return juce::String::fromUTF8 ("\xe2\x88\x92"); }
juce::String num (double v, int d = 1, bool plus = false)
{
    if (v <= -150 || ! std::isfinite (v)) return juce::String::fromUTF8 ("\xe2\x80\x94");
    const double r = std::round (v * std::pow (10, d)) / std::pow (10, d);
    return (r < 0 ? minus() : (plus && r > 0 ? "+" : "")) + juce::String (std::abs (r), d);
}

void drawPanelSurface (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour fill = ui::kPanel, juce::Colour accent = ui::kAccent)
{
    if (r.isEmpty()) return;
    g.setColour (fill); g.fillRoundedRectangle (r, 9.0f);
    g.setColour (ui::kLine.brighter (0.12f)); g.drawRoundedRectangle (r.reduced (0.5f), 9.0f, 1.0f);
    g.setColour (accent.withAlpha (0.85f));
    g.fillRoundedRectangle (juce::Rectangle<float> (r.getX() + 1.0f, r.getY() + 10.0f, 3.0f, r.getHeight() - 20.0f), 1.5f);
}

void drawPill (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& text, juce::Colour colour, const juce::Font& font)
{
    if (r.isEmpty()) return;
    g.setColour (colour.withAlpha (0.14f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (colour.withAlpha (0.75f)); g.drawRoundedRectangle (r.reduced (0.5f), r.getHeight() * 0.5f, 1.0f);
    g.setColour (colour); g.setFont (font);
    g.drawFittedText (text, r.toNearestInt().reduced (8, 1), juce::Justification::centred, 1);
}

void drawEyebrow (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& text)
{
    g.setColour (ui::kMuted); g.setFont (ui::uiFont (10.5f, true));
    g.drawText (text.toUpperCase(), r, juce::Justification::centredLeft);
}
}

//==============================================================================
LabLookAndFeel::LabLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, ui::kText);
    setColour (juce::Slider::textBoxOutlineColourId, ui::kLine.brighter (0.3f));
    setColour (juce::Slider::textBoxBackgroundColourId, ui::kBg);
    setColour (juce::TextButton::textColourOffId, ui::kText);
    setColour (juce::TextButton::textColourOnId, ui::kAccent);
    setColour (juce::ComboBox::textColourId, ui::kText);
    setColour (juce::PopupMenu::backgroundColourId, ui::kPanel);
    setColour (juce::PopupMenu::textColourId, ui::kText);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, ui::kAccent.withAlpha (0.25f));
    setColour (juce::Label::textColourId, ui::kText);
}

juce::Label* LabLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (ui::uiFont (11.0f, true));
    l->setJustificationType (juce::Justification::centred);
    return l;
}

void LabLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos, float start, float end, juce::Slider& s)
{
    const float side = (float) juce::jmin (width, height) - 17.0f;
    const float radius = juce::jmax (9.0f, side * 0.5f);
    const float cx = x + width * 0.5f, cy = y + height * 0.5f - 3.0f;
    const float angle = start + pos * (end - start);
    const bool bipolar = (bool) s.getProperties().getWithDefault ("bipolar", false);
    const float mid = 0.5f * (start + end);

    g.setColour (ui::kLine.brighter (0.25f)); g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
    g.setColour (ui::kBg); g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.2f);
    juce::Path track; track.addCentredArc (cx, cy, radius - 3.0f, radius - 3.0f, 0.0f, start, end, true);
    g.setColour (ui::kLine.brighter (0.45f));
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path value; value.addCentredArc (cx, cy, radius - 3.0f, radius - 3.0f, 0.0f, bipolar ? mid : start, angle, true);
    g.setColour (ui::kAccent);
    g.strokePath (value, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (bipolar)
    {
        const bool atCentre = std::abs (pos - 0.5f) < 0.006f;
        g.setColour (atCentre ? ui::kAccent : ui::kMuted);
        g.drawLine (cx, cy - radius - 7.0f, cx, cy - radius + 1.0f, 2.0f);
    }
    const float pointer = radius - 8.0f;
    juce::Path needle;
    needle.startNewSubPath (cx + std::sin (angle) * 4.0f, cy - std::cos (angle) * 4.0f);
    needle.lineTo (cx + std::sin (angle) * pointer, cy - std::cos (angle) * pointer);
    g.setColour (ui::kText);
    g.strokePath (needle, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (ui::kAccent); g.fillEllipse (cx - 2.5f, cy - 2.5f, 5.0f, 5.0f);
}

void LabLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool active = b.getToggleState();
    const auto fill = active ? ui::kAccent.withAlpha (0.19f) : (down ? ui::kLine.brighter (0.35f) : ui::kPanel.brighter (over ? 0.16f : 0.04f));
    g.setColour (fill); g.fillRoundedRectangle (r, 6.0f);
    g.setColour (active ? ui::kAccent.withAlpha (0.85f) : ui::kLine.brighter (0.3f));
    g.drawRoundedRectangle (r, 6.0f, active ? 1.3f : 0.9f);
}

void LabLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool down, int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0.5f, 0.5f, (float) width - 1.0f, (float) height - 1.0f);
    g.setColour (ui::kPanel.brighter (0.05f)); g.fillRoundedRectangle (r, 6.0f);
    g.setColour (down ? ui::kAccent : ui::kLine.brighter (0.35f)); g.drawRoundedRectangle (r, 6.0f, 1.0f);
    juce::Path arrow; const float cx = width - 15.0f, cy = height * 0.5f;
    arrow.startNewSubPath (cx - 4.0f, cy - 2.0f); arrow.lineTo (cx, cy + 2.5f); arrow.lineTo (cx + 4.0f, cy - 2.0f);
    g.setColour (ui::kMuted);
    g.strokePath (arrow, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void LabLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool down)
{
    auto box = juce::Rectangle<float> (2.0f, (float) b.getHeight() * 0.5f - 7.0f, 14.0f, 14.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? ui::kAccent : ui::kLine.brighter (0.35f)); g.fillRoundedRectangle (box, 3.0f);
    g.setColour (on ? ui::kAccent : ui::kMuted.withAlpha (0.65f)); g.drawRoundedRectangle (box, 3.0f, 1.0f);
    if (on)
    {
        juce::Path tick;
        tick.startNewSubPath (box.getX() + 3.0f, box.getCentreY()); tick.lineTo (box.getX() + 6.0f, box.getBottom() - 3.0f); tick.lineTo (box.getRight() - 2.5f, box.getY() + 3.0f);
        g.setColour (ui::kBg); g.strokePath (tick, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (on ? ui::kAccent : ui::kText.withAlpha (over || down ? 1.0f : 0.82f));
    g.setFont (ui::uiFont (11.0f, on));
    g.drawText (b.getButtonText(), 22, 0, b.getWidth() - 24, b.getHeight(), juce::Justification::centredLeft);
}

//==============================================================================
MeterBridgeView::MeterBridgeView (MeterBridgeProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);
    auto& st = proc.apvts;

    addAndMakeVisible (missionBox);
    missionBox.onChange = [this] { const int i = missionBox.getSelectedId() - 1; if (i >= 0 && i != proc.getMission()) { proc.setMission (i); refreshTexts(); } };
    addAndMakeVisible (levelBox);
    levelBox.onChange = [this] { proc.setLevel (levelBox.getSelectedId() - 1); refreshTexts(); };
    retryBtn.onClick = [this] { proc.retry(); refreshTexts(); };
    newBtn.onClick   = [this] { proc.newChallenge(); refreshTexts(); };
    prevBtn.onClick  = [this] { if (proc.getMission() > 0) { proc.setMission (proc.getMission() - 1); refreshTexts(); } };
    nextBtn.onClick  = [this] { proc.setMission ((proc.getMission() + 1) % ms10::numLessons()); refreshTexts(); };
    revealBtn.setClickingTogglesState (true);
    revealBtn.onClick = [this] { proc.revealed = revealBtn.getToggleState(); refreshTexts(); };
    langBtn.onClick  = [this] { proc.setJapanese (! proc.isJapanese()); refreshTexts(); };
    hintBtn.onClick  = [this]
    {
        if (proc.hints.opened < 2) proc.getProgress().noteHints (mission().code, proc.hints.openNext());
        refreshTexts();
    };
    judgeBtn.onClick = [this] { judge(); };
    liveBtn.onClick = [this] { proc.setLiveScore (liveBtn.getToggleState()); refreshTexts(); };
    playBtn.onClick = [this] { proc.setPlaying (! proc.isPlaying()); };
    resetBtn.onClick = [this] { proc.requestReset(); for (int c = 0; c < 2; ++c) hPeak[c] = hTP[c] = dPeak[c] = dTP[c] = -200; };
    targetBtn.onClick = [this] { setParam (mid::target, (float) (((int) param (mid::target) + 1) % 3)); };
    for (int i = 0; i < 3; ++i)
    {
        refBtns[(size_t) i].onClick = [this, i] { setParam (mid::vuRef, (float) i); };
        optBtns[(size_t) i].onClick = [this, i] { proc.quizChoice = i; if (proc.hasJudged) proc.judgedStale = true; refreshTexts(); };
    }
    for (auto* b : { &prevBtn, &retryBtn, &newBtn, &nextBtn, &revealBtn, &langBtn, &hintBtn, &judgeBtn, &playBtn, &resetBtn, &targetBtn,
                     &refBtns[0], &refBtns[1], &refBtns[2], &optBtns[0], &optBtns[1], &optBtns[2] })
    { b->setWantsKeyboardFocus (false); addAndMakeVisible (b); }
    liveBtn.setWantsKeyboardFocus (false);
    addAndMakeVisible (liveBtn);
    addAndMakeVisible (zoom);
    for (auto* b : { &modeMyBtn, &modeLessonBtn, &suggestBtn }) { b->setWantsKeyboardFocus (false); addAndMakeVisible (b); }
    modeMyBtn.onClick = [this] { proc.setMode (jpk::lab::Mode::MyMix); applyMode(); };
    modeLessonBtn.onClick = [this] { proc.setMode (jpk::lab::Mode::Lessons); applyMode(); };
    suggestBtn.onClick = [this] { const float g = proc.suggestedGain(); if (std::isfinite (g)) setParam (mid::gain, g); };

    sourceBox.addItemList ({ "Input", "Demo", "Sample" }, 1);
    addAndMakeVisible (sourceBox);
    aSource = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (st, mid::source, sourceBox);
    addChildComponent (sampleBox);
    sampleBox.onChange = [this]
    {
        const int i = sampleBox.getSelectedId() - 1;
        if (i >= 0 && i < sampleFiles.size()) proc.loadSample (sampleFiles[i]);
        else if (sampleBox.getSelectedId() == 1000) jpk::SampleSource::defaultFolder().createDirectory(), jpk::SampleSource::defaultFolder().startAsProcess();
    };

    gain.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    gain.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 24);
    gain.getProperties().set ("bipolar", true);
    gain.setWantsKeyboardFocus (false);
    gain.setDoubleClickReturnValue (true, 0.0);
    gain.setTextValueSuffix (" dB");
    gainL.setFont (uiFont (11.0f, true)); gainL.setJustificationType (juce::Justification::centred);
    gainL.setColour (juce::Label::textColourId, kMuted);
    addAndMakeVisible (gain); addAndMakeVisible (gainL);
    aGain = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, mid::gain, gain);

    lastGain = param (mid::gain);
    refreshSampleList();
    refreshTexts();
    startTimerHz (30);
}

MeterBridgeView::~MeterBridgeView() { stopTimer(); setLookAndFeel (nullptr); }

void MeterBridgeView::refreshMissionBox()
{
    missionBox.clear (juce::dontSendNotification);
    for (int i = 0; i < ms10::numLessons(); ++i)
    {
        const auto& m = ms10::missionAt (i);
        missionBox.addItem ((proc.getProgress().isPassed (m.code) ? u8 ("✓ ") : juce::String ("    ")) + m.code + "  " + m.title.get (ja()), i + 1);
    }
    missionBox.setSelectedId (proc.getMission() + 1, juce::dontSendNotification);
}

void MeterBridgeView::refreshSampleList()
{
    const auto files = jpk::SampleSource::listFiles();
    if (files == sampleFiles && sampleBox.getNumItems() > 0) return;
    sampleFiles = files;
    sampleBox.clear (juce::dontSendNotification);
    for (int i = 0; i < sampleFiles.size(); ++i) sampleBox.addItem (sampleFiles[i].getFileNameWithoutExtension(), i + 1);
    sampleBox.addItem (tr ("素材フォルダを開く…", "Open the sample folder…"), 1000);
    for (int i = 0; i < sampleFiles.size(); ++i)
        if (sampleFiles[i].getFileNameWithoutExtension() == proc.getSamples().name()) sampleBox.setSelectedId (i + 1, juce::dontSendNotification);
    sampleBox.setTextWhenNothingSelected (sampleFiles.isEmpty() ? tr ("素材フォルダが空です", "Sample folder is empty") : tr ("素材を選ぶ", "Choose material"));
}

void MeterBridgeView::refreshTexts()
{
    const bool j = ja();
    const auto& m = mission();
    refreshMissionBox();
    levelBox.clear (juce::dontSendNotification);
    for (int i = 0; i < 3; ++i) levelBox.addItem (u8 (jpk::lab::levelName (i, j)), i + 1);
    levelBox.setSelectedId (proc.getLevel() + 1, juce::dontSendNotification);
    retryBtn.setButtonText (tr ("やり直し", "Retry"));
    retryBtn.setTooltip (tr ("同じ課題のまま、Input Gain を 0 dB に戻す", "Same problem, Input Gain back to 0 dB"));
    newBtn.setButtonText (tr ("別の課題", "New problem"));
    nextBtn.setButtonText (tr ("次へ ▶", "Next ▶"));
    prevBtn.setButtonText (tr ("◀ 戻る", "◀ Prev"));
    prevBtn.setEnabled (proc.getMission() > 0);
    revealBtn.setButtonText (tr ("答え合わせ", "Reveal"));
    revealBtn.setToggleState (proc.revealed, juce::dontSendNotification);
    langBtn.setButtonText (j ? "EN" : u8 ("日本語"));
    hintBtn.setButtonText (tr ("ヒントを見る", "Show hint") + " (" + juce::String (std::min (2, proc.hints.opened)) + "/2)");
    hintBtn.setEnabled (proc.hints.opened < 2);
    resetBtn.setButtonText (tr ("リセット", "Reset"));
    resetBtn.setTooltip (tr ("I（全体）と最大値を測り直す", "Restart Integrated and the maximum values"));
    for (int i = 0; i < 3; ++i) refBtns[(size_t) i].setButtonText (minus() + juce::String ((int) -vuRefDb (i)));
    gainL.setText ("INPUT GAIN", juce::dontSendNotification);
    liveBtn.setButtonText (tr ("点数を常に表示", "Always show score"));
    liveBtn.setToggleState (proc.isLiveScore(), juce::dontSendNotification);
    judgeBtn.setButtonText (tr ("判定する", "Judge"));
    modeMyBtn.setButtonText (u8 (jpk::lab::modeName (jpk::lab::Mode::MyMix, j)));
    modeLessonBtn.setButtonText (u8 (jpk::lab::modeName (jpk::lab::Mode::Lessons, j)));
    modeMyBtn.setTooltip (tr ("自分の曲：DAW の入力にそのままかかります。判定・点数はありません", "My Mix: runs on the DAW input as a real processor. No judging, no score"));
    modeLessonBtn.setTooltip (tr ("練習：ミッションと判定。自分の曲の設定は退避され、戻ると元に戻ります", "Lessons: missions and judging. Your settings are kept and come back with My Mix"));
    suggestBtn.setTooltip (tr ("直近3秒の平均 VU を 0 VU に合わせるゲインを 0.5 dB 刻みで入れます", "Sets the gain that brings the last 3 s average to 0 VU (0.5 dB steps)"));

    const bool quiz = m.kind == ms10::Kind::Quiz, gainM = m.kind == ms10::Kind::Gain;
    for (int i = 0; i < 3; ++i)
    {
        auto& b = optBtns[(size_t) i];
        const bool has = quiz && i < (int) m.options.size();
        b.setVisible (has);
        if (has) b.setButtonText (juce::String::charToString ((juce::juce_wchar) ('A' + i)) + "   " + m.options[(size_t) i].get (j));
        b.setToggleState (proc.quizChoice == i, juce::dontSendNotification);
    }
    gain.setVisible (! quiz); gainL.setVisible (! quiz);
    liveBtn.setVisible (gainM);
    judgeBtn.setVisible (quiz || (gainM && ! proc.isLiveScore()));
    revealBtn.setVisible (m.kind != ms10::Kind::Free);
    newBtn.setEnabled (gainM);
    sourceBox.setEnabled (! quiz);
    lastSeed = proc.getChallenge().seed;
    applyMode();
    resized();
    repaint();
}

bool MeterBridgeView::badgeActive (int n) const
{
    const auto& b = mission().badges;
    return std::find (b.begin(), b.end(), n) != b.end();
}

juce::String MeterBridgeView::gainText (float db) const
{
    if (! std::isfinite (db)) return u8 ("—");
    return num (std::round (db * 2.0f) * 0.5f, 1, true) + " dB";
}

// Visibility of everything that belongs to one mode only.
void MeterBridgeView::applyMode()
{
    const bool mm = proc.isMyMix();
    lastMode = mm ? 0 : 1;
    modeMyBtn.setToggleState (mm, juce::dontSendNotification);
    modeLessonBtn.setToggleState (! mm, juce::dontSendNotification);
    for (auto* c : std::initializer_list<juce::Component*> { &prevBtn, &missionBox, &levelBox, &retryBtn, &newBtn, &nextBtn, &hintBtn, &sourceBox, &playBtn, &judgeBtn, &revealBtn, &liveBtn })
        if (mm) c->setVisible (false); else if (c == &prevBtn || c == &missionBox || c == &levelBox || c == &retryBtn || c == &newBtn || c == &nextBtn || c == &hintBtn || c == &sourceBox || c == &playBtn) c->setVisible (true);
    if (! mm) { const auto& m = mission(); revealBtn.setVisible (m.kind != ms10::Kind::Free); liveBtn.setVisible (m.kind == ms10::Kind::Gain);
                judgeBtn.setVisible (m.kind == ms10::Kind::Quiz || (m.kind == ms10::Kind::Gain && ! proc.isLiveScore())); }
    suggestBtn.setVisible (mm);
    if (mm) { sampleBox.setVisible (false); for (auto& b : optBtns) b.setVisible (false); gain.setVisible (true); gainL.setVisible (true); }
    resized(); repaint();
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
    if (passedNow && ! proc.getProgress().isPassed (m.code)) { proc.getProgress().markPassed (m.code); refreshMissionBox(); }
    judgeBtn.setEnabled (proc.judgePendingAt <= 0.0 && m.kind != ms10::Kind::Free);
    if (proc.getMission() != lastMission || proc.getChallenge().seed != lastSeed) { lastMission = proc.getMission(); refreshTexts(); }

    const int ref = (int) param (mid::vuRef);
    for (int i = 0; i < 3; ++i) refBtns[(size_t) i].setToggleState (ref == i, juce::dontSendNotification);
    targetBtn.setButtonText (tr ("目標 ", "Target ") + num (targetDb ((int) param (mid::target)), 0) + " LUFS");
    if (proc.isMyMix())
    {
        const float sg = proc.suggestedGain();
        suggestBtn.setEnabled (std::isfinite (sg));
        suggestBtn.setButtonText (std::isfinite (sg) ? tr ("ゲインを提案：", "Suggest gain: ") + gainText (sg) : tr ("ゲインを提案（音を流すと計算）", "Suggest gain (needs signal)"));
    }
    targetBtn.setTooltip (tr ("③ LUFS と履歴グラフの目標線（クリックで −14／−16／−23 を切り替え）", "Target line for ③ LUFS and the history (click: −14 / −16 / −23)"));
    const int src = (int) param (mid::source);
    const bool internal = proc.internalSource();
    playBtn.setEnabled (internal);
    playBtn.setButtonText (proc.isPlaying() && internal ? u8 ("■") : u8 ("▶"));
    playBtn.setToggleState (proc.isPlaying() && internal, juce::dontSendNotification);
    playBtn.setTooltip (tr ("内蔵素材の再生／停止（停止中は DAW の音がそのまま通ります）", "Play / stop the built-in material (while stopped the DAW audio passes through)"));
    sampleBox.setVisible (src == 2 && m.kind != ms10::Kind::Quiz && ! proc.isMyMix());
    if (++sampleTick % 60 == 0 && sampleBox.isVisible()) refreshSampleList();
    repaint();
}

// Judge. Quiz: right or wrong at once. Gain: taken once the 3 s window has settled after your last change.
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

//==============================================================================
void MeterBridgeView::paint (juce::Graphics& g)
{
    juce::ColourGradient bg (juce::Colour (0xff1a1e24), 0.0f, 0.0f, kBg, 0.0f, (float) getHeight(), false);
    g.setGradientFill (bg); g.fillAll();
    paintHeader (g);
    if (proc.isMyMix()) paintMyMixCard (g, cardArea); else paintCard (g, cardArea);
    drawVU (g, rVU1, s.vu[0], "L");
    drawVU (g, rVU2, s.vu[1], "R");
    drawLoudness (g, rLoud);
    drawStats (g, rStats);
    drawBars (g, rBars);
    drawHistory (g, rHist);
    paintTools (g, toolsArea);
    paintMeters (g, meterArea);
    if (proc.isMyMix()) paintGuide (g, resultArea); else paintResult (g, resultArea);
}

void MeterBridgeView::paintHeader (juce::Graphics& g)
{
    drawPanelSurface (g, headerArea.toFloat(), kPanel, kAccent);
    auto h = headerArea.reduced (10, 3);
    auto mark = h.removeFromLeft (28).reduced (3, 7).toFloat();
    g.setColour (kAccent.withAlpha (0.15f)); g.fillRoundedRectangle (mark, 5.0f);
    g.setColour (kAccent);   // three meter bars
    const float bw = 3.0f, base = mark.getBottom() - 4.0f;
    const float hs[3] { 6.0f, 11.0f, 8.0f };
    for (int i = 0; i < 3; ++i) g.fillRect (mark.getX() + 5.0f + i * 5.0f, base - hs[i], bw, hs[i]);
    auto brand = h.removeFromLeft (kBrandW);
    g.setColour (kText); g.setFont (uiFont (14.0f, true));
    g.drawFittedText ("Mix Study Note 010 Gain & Meter", brand.removeFromTop (21), juce::Justification::centredLeft, 1, 0.85f);
    g.setColour (kMuted); g.setFont (uiFont (9.5f));
    g.drawText ("by Johan Plus Kei   /   v" JucePlugin_VersionString, brand, juce::Justification::centredLeft);
}

juce::String MeterBridgeView::criteriaText() const
{
    const auto& m = mission();
    if (m.kind == ms10::Kind::Quiz) return tr ("合格の基準：予想ボタンで正しい答えを選んで［判定する］", "Pass: choose the right answer and press Judge");
    if (m.kind == ms10::Kind::Free) return tr ("判定はありません。メーターを自由に見比べます", "No judging: compare the meters freely");
    const float k = m.fixedTolerance ? 1.0f : jpk::lab::toleranceScale (proc.getLevel());
    const float tol = m.tolerance * k;
    juce::String t = tr ("合格の基準（", "Pass (") + u8 (jpk::lab::levelName (proc.getLevel(), ja())) + tr ("）：", "): ") + u8 (ms10::metricName (m.metric, ja())) + " ";
    if (m.metric == ms10::Metric::TruePeak)
        return t + num (m.target - tol, 1) + tr (" 〜 ", " to ") + num (m.target + tol, 1) + " dBTP" + tr ("（上限はどの難易度でも同じ）", " (same ceiling at every level)");
    return t + num (m.target, 1) + " " + ms10::metricUnit (m.metric) + u8 (" ±") + juce::String (tol, 1);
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
        return tr ("−1 dBTP を超えています。Input Gain を少し下げて。", "Over −1 dBTP. Bring Input Gain down a little.");
    return e > 0.0f ? tr ("目標より大きいです。Input Gain を下げます。", "Above the target. Turn Input Gain down.")
                    : tr ("目標より小さいです。Input Gain を上げます。", "Below the target. Turn Input Gain up.");
}

void MeterBridgeView::paintCard (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kGold);
    const auto& m = mission();
    const bool j = ja();
    auto r = area.reduced (14, 12);
    drawEyebrow (g, r.removeFromTop (16), "LEARNING PATH");
    auto titleRow = r.removeFromTop (26);
    drawPill (g, titleRow.removeFromLeft (48).reduced (0, 2).toFloat(), m.code, kGold, uiFont (10.5f, true));
    auto status = titleRow.removeFromRight (76);
    const bool showStatus = m.kind == ms10::Kind::Gain ? (proc.isLiveScore() ? score.valid : proc.hasJudged) : (m.kind == ms10::Kind::Quiz && proc.hasJudged);
    const auto& sc = m.kind == ms10::Kind::Gain ? shownScore() : proc.judged;
    if (showStatus && sc.valid) drawPill (g, status.reduced (1, 4).toFloat(), sc.passed ? tr ("合格", "PASS") : tr ("もう一度", "RETRY"), sc.passed ? kPass : kAccent, uiFont (9.5f, true));
    g.setColour (kText); g.setFont (uiFont (14.0f, true));
    g.drawFittedText (m.title.get (j), r.removeFromTop (42), juce::Justification::topLeft, 2);

    drawEyebrow (g, r.removeFromTop (16), "MISSION OBJECTIVE");
    auto goal = r.removeFromTop (78).reduced (0, 2);
    g.setColour (kAccent.withAlpha (0.10f)); g.fillRoundedRectangle (goal.toFloat(), 6.0f);
    g.setColour (kAccent); g.fillRoundedRectangle (juce::Rectangle<float> ((float) goal.getX(), (float) goal.getY() + 5.0f, 3.0f, (float) goal.getHeight() - 10.0f), 1.5f);
    g.setColour (kText); g.setFont (uiFont (11.0f, true));
    g.drawFittedText (m.goal.get (j), goal.reduced (10, 5), juce::Justification::topLeft, 5);

    drawEyebrow (g, r.removeFromTop (16), "PASS CRITERIA");
    auto crit = r.removeFromTop (58).reduced (0, 2);
    g.setColour (kGold.withAlpha (0.10f)); g.fillRoundedRectangle (crit.toFloat(), 6.0f);
    g.setColour (kGold); g.setFont (uiFont (10.5f));
    g.drawFittedText (criteriaText(), crit.reduced (9, 5), juce::Justification::topLeft, 4);

    drawEyebrow (g, r.removeFromTop (16), "FIRST MOVE");
    g.setColour (kText.withAlpha (0.88f)); g.setFont (uiFont (10.5f));
    g.drawFittedText (m.how.get (j), r.removeFromTop (84), juce::Justification::topLeft, 6);

    const float controlsY = (float) area.getBottom() - 292.0f;
    if (proc.hints.opened > 0)
    {
        juce::String h;
        const float need = proc.neededGain();
        for (int i = 0; i < std::min (proc.hints.opened, (int) m.hints.size()); ++i)
        {
            juce::String t = m.hints[(size_t) i].get (j);
            t = t.replace ("{v}", std::isfinite (need) ? gainText (need) : tr ("（▶ で再生すると計算します）", "(shown once the material plays)"));
            h << tr ("ヒント", "HINT ") << juce::String (i + 1) << "  " << t << "\n";
        }
        auto hint = juce::Rectangle<int> (r.getX(), r.getY(), r.getWidth(), (int) controlsY - 6 - r.getY()).reduced (0, 2);
        g.setColour (kHint.withAlpha (0.10f)); g.fillRoundedRectangle (hint.toFloat(), 5.0f);
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (hint);
        juce::AttributedString as; as.append (h.trimEnd(), uiFont (9.5f), kHint); as.setWordWrap (juce::AttributedString::byWord);
        as.draw (g, hint.reduced (8, 4).toFloat());
    }

    g.setColour (kLine.brighter (0.25f)); g.drawHorizontalLine ((int) controlsY, (float) area.getX() + 12.0f, (float) area.getRight() - 12.0f);
    drawEyebrow (g, juce::Rectangle<int> (area.getX() + 14, (int) controlsY + 8, 200, 16), "AUDIO SOURCE");
    drawEyebrow (g, juce::Rectangle<int> (area.getX() + 14, (int) controlsY + 92, 200, 16), "METER SETUP");
    g.setColour (kMuted); g.setFont (uiFont (10.0f, true));
    g.drawText ("VU 0 =", juce::Rectangle<int> (area.getX() + 14, refBtns[0].getY(), 62, refBtns[0].getHeight()), juce::Justification::centredLeft);
    if (m.kind == ms10::Kind::Quiz)
    {
        static const char* sj[] { "テスト信号：サイン 1 kHz", "テスト信号：バースト", "テスト信号：ピンクノイズ", "テスト信号：ビート", "テスト信号：サンプル間ピーク" };
        static const char* se[] { "Test signal: sine 1 kHz", "Test signal: tone bursts", "Test signal: pink noise", "Test signal: beat", "Test signal: inter-sample peak" };
        g.setColour (kGold); g.setFont (uiFont (9.5f));
        g.drawText (u8 (j ? sj[juce::jlimit (0, 4, m.signal)] : se[juce::jlimit (0, 4, m.signal)]),
                    juce::Rectangle<int> (area.getX() + 14, sourceBox.getBottom() + 4, area.getWidth() - 28, 22), juce::Justification::centredLeft);
    }
    else if ((int) param (mid::source) == 1)
    {
        g.setColour (kGold); g.setFont (uiFont (9.5f));
        const int st = proc.getChallenge().stem;
        g.drawText (tr ("Demo の素材：", "Demo material: ") + u8 (ms10::stemName (st, j)) + (st >= 0 ? " (" + juce::String (StemSynth::variationShort ((int) (proc.getChallenge().seed % 5u))) + ")" : juce::String()),
                    juce::Rectangle<int> (area.getX() + 14, sourceBox.getBottom() + 4, area.getWidth() - 28, 22), juce::Justification::centredLeft);
    }

    const int total = ms10::numMissions() - 1;   // free practice is not counted
    int passed = 0;
    for (int i = 0; i < ms10::numMissions(); ++i) if (ms10::missionAt (i).kind != ms10::Kind::Free && proc.getProgress().isPassed (ms10::missionAt (i).code)) ++passed;
    auto label = juce::Rectangle<int> (area.getX() + 14, area.getBottom() - 34, area.getWidth() - 28, 12);
    g.setColour (kMuted); g.setFont (uiFont (9.5f, true));
    g.drawText ("COURSE PROGRESS", label.removeFromLeft (label.getWidth() - 42), juce::Justification::centredLeft);
    g.drawText (juce::String (passed) + " / " + juce::String (total), label, juce::Justification::centredRight);
    auto bar = juce::Rectangle<float> ((float) area.getX() + 14.0f, (float) area.getBottom() - 18.0f, (float) area.getWidth() - 28.0f, 6.0f);
    g.setColour (kLine); g.fillRoundedRectangle (bar, 2.0f);
    g.setColour (kPass); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * (float) passed / (float) total), 2.0f);
}

void MeterBridgeView::paintTools (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kAccent);
    const auto& m = mission();
    const bool j = ja();
    auto r = area.reduced (16, 10);
    g.setColour (kText); g.setFont (uiFont (11.5f, true));
    if (proc.isMyMix())
    {
        g.drawText (tr ("ゲインの道具（ダブルクリックで 0 dB）", "Gain tool (double-click = 0 dB)"), r.removeFromTop (20), juce::Justification::centredLeft);
        auto info = r.withTrimmedLeft (170).reduced (10, 4);
        const auto row = [&] (const juce::String& name, float v, juce::Colour c)
        {
            auto line = info.removeFromTop (26);
            g.setColour (kMuted); g.setFont (uiFont (10.5f));
            g.drawText (name, line.removeFromLeft (190), juce::Justification::centredLeft);
            g.setColour (c); g.setFont (monoFont (17.0f, true));
            g.drawText (v > -150.0f ? num (v, 1, true) + " VU" : u8 ("—"), line, juce::Justification::centredLeft);
        };
        row (tr ("入力の平均 VU（ゲイン前）", "Input average VU (before gain)"), pre.vu > -150.0f && pre.valid ? pre.vu : -200.0f, kClean);
        row (tr ("出力の平均 VU（ゲイン後）", "Output average VU (after gain)"), post.vu > -150.0f && post.valid ? post.vu : -200.0f, kAccent);
        g.setColour (kMuted); g.setFont (uiFont (9.5f));
        g.drawFittedText (tr ("平均は直近3秒。VU の基準は左の「VU 0 =」で切り替えます。", "Average over the last 3 s. Switch the VU reference at left (VU 0 =)."), info.removeFromBottom (34), juce::Justification::topLeft, 2);
        return;
    }
    if (m.kind == ms10::Kind::Quiz)
    {
        g.drawText (tr ("予想する（ボタンで選んでから［判定する］）", "Predict (choose, then press Judge)"), r.removeFromTop (20), juce::Justification::centredLeft);
        r.removeFromTop (6);
        g.setColour (kGold); g.setFont (uiFont (14.0f, true));
        g.drawFittedText (m.question.get (j), r.removeFromTop (48), juce::Justification::centredLeft, 2);
        return;
    }
    g.drawText (m.kind == ms10::Kind::Free ? tr ("ゲイン（ダブルクリックで 0 dB）", "Gain (double-click = 0 dB)")
                                           : tr ("ゲインの道具（ダブルクリックで 0 dB）", "Gain tool (double-click = 0 dB)"), r.removeFromTop (20), juce::Justification::centredLeft);
    auto info = r.withTrimmedLeft (170).reduced (10, 4);
    if (m.kind == ms10::Kind::Free)
    {
        g.setColour (kText.withAlpha (0.88f)); g.setFont (uiFont (11.0f));
        g.drawFittedText (tr ("Input Gain は、メーターの前に入るゲイン（トリム）です。0 dB なら音は変わりません。\nトラックに挿してゲイン調整に、マスターに挿してラウドネスの確認に使えます。",
                              "Input Gain is a trim in front of the meters. At 0 dB the sound is unchanged.\nUse it as a gain trim on tracks, or for loudness checks on the master."),
                          info, juce::Justification::topLeft, 5);
        return;
    }
    g.setColour (kMuted); g.setFont (uiFont (10.5f, true));
    g.drawText (tr ("見るメーター", "Watch"), info.removeFromTop (18), juce::Justification::centredLeft);
    g.setColour (kGold); g.setFont (uiFont (15.0f, true));
    g.drawText (u8 (ms10::metricName (m.metric, j)) + tr ("　目標 ", "   target ") + num (m.target, 1) + " " + ms10::metricUnit (m.metric),
                info.removeFromTop (28), juce::Justification::centredLeft);
    info.removeFromTop (8);
    const auto row = [&] (const juce::String& name, float v, juce::Colour c)
    {
        auto line = info.removeFromTop (26);
        g.setColour (kMuted); g.setFont (uiFont (10.5f));
        g.drawText (name, line.removeFromLeft (190), juce::Justification::centredLeft);
        g.setColour (c); g.setFont (monoFont (17.0f, true));
        g.drawText (num (v, 1) + " " + ms10::metricUnit (m.metric), line, juce::Justification::centredLeft);
    };
    row (tr ("課題（ゲイン前）", "Problem (before gain)"), pre.valid || pre.peak > -150 ? MeterBridgeProcessor::metricValue (pre, m.metric) : -200.0f, kDirty);
    row (tr ("あなた（ゲイン後）", "Yours (after gain)"), post.valid || post.peak > -150 ? MeterBridgeProcessor::metricValue (post, m.metric) : -200.0f, kAccent);
    g.setColour (kMuted); g.setFont (uiFont (9.5f));
    g.drawFittedText (tr ("値は計測窓の中の平均（VU・LUFS）と最大（Peak・True Peak）。窓は Demo ならループ1周（約4〜6秒）、それ以外は3秒。ゲインを回したら窓の長さだけ待って読みます。",
                          "Values: average (VU, LUFS) and maximum (Peak, true peak) over the window: one Demo loop (about 4–6 s), otherwise 3 s. After turning the gain, wait that long."),
                      info, juce::Justification::topLeft, 2);
}

juce::StringArray MeterBridgeView::nowLines() const
{
    const int f = mission().show;
    juce::StringArray lines;
    auto vuDb = [] (double v) { return v > 1e-4 ? 20.0 * std::log10 (v) : -200.0; };
    const double peakNow = std::max (hPeak[0], hPeak[1]), rmsNow = std::max (s.rms[0], s.rms[1]);
    auto add = [&] (const char* name, const juce::String& v, const char* unit) { lines.add (juce::String (name).paddedRight (' ', 11) + v + " " + unit); };
    if (f & ms10::ShowVU)    add ("VU", num (std::max (vuDb (s.vu[0]), vuDb (s.vu[1])), 1, true), "VU");
    if (f & ms10::ShowPeak)  add ("Peak", num (peakNow), "dBFS");
    if (f & ms10::ShowTP)    add ("True peak", num (std::max (hTP[0], hTP[1])), "dBTP");
    if (f & ms10::ShowPPM)   add ("PPM", num (std::max (s.ppm[0], s.ppm[1])), "dBFS");
    if (f & ms10::ShowRMS)   add ("RMS", num (rmsNow), "dBFS");
    if (f & ms10::ShowM)     add ("M", num (s.M), "LUFS");
    if (f & ms10::ShowS)     add ("S", num (s.S), "LUFS");
    if (f & ms10::ShowI)     add ("I", num (s.I), "LUFS");
    if (f & ms10::ShowLRA)   add ("LRA", num (s.LRA), "LU");
    if (f & ms10::ShowPLR)   add ("PLR", num ((s.I > -150 && s.maxTP > -150) ? s.maxTP - s.I : -200), "dB");
    if (f & ms10::ShowCrest) add ("Crest", num ((peakNow > -150 && rmsNow > -150) ? peakNow - rmsNow : -200), "dB");
    return lines;
}

void MeterBridgeView::paintMeters (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kAccent);
    const auto& m = mission();
    auto r = area.reduced (14, 10);
    g.setColour (kGold); g.setFont (uiFont (12.0f, true));
    g.drawText (tr ("メーター", "METERS"), r.removeFromTop (22), juce::Justification::centredLeft);
    if (m.kind != ms10::Kind::Gain)
    {
        g.setColour (kMuted); g.setFont (uiFont (10.0f, true));
        g.drawText (proc.isMyMix() ? tr ("いまの値（出力）", "Now (output)") : tr ("今（このミッションで見る値）", "Now (values for this mission)"), r.removeFromTop (20), juce::Justification::centredLeft);
        r.removeFromTop (4);
        g.setColour (kText); g.setFont (monoFont (13.0f));
        for (const auto& l : nowLines()) g.drawText (l, r.removeFromTop (22), juce::Justification::centredLeft);
        if (s.burst >= 0)
        {
            static const char* b[] = { "5 ms", "10 ms", "50 ms", "300 ms", "1000 ms" };
            g.setColour (kGold); g.setFont (uiFont (11.0f, true));
            g.drawText (tr ("いまのバースト：", "Current burst: ") + b[juce::jlimit (0, 4, s.burst)], r.removeFromTop (26), juce::Justification::centredLeft);
        }
        if (m.kind == ms10::Kind::Quiz && ! proc.isPlaying())
        {
            g.setColour (kMuted); g.setFont (uiFont (10.0f));
            g.drawFittedText (tr ("左の ▶ でテスト信号を流すと計測します。", "Press ▶ on the left to play the test signal."), r.removeFromTop (40), juce::Justification::topLeft, 2);
        }
        return;
    }
    // table: target / problem (before gain) / yours (after gain)
    const int c0 = 104, cw = (r.getWidth() - c0) / 3;
    auto head = r.removeFromTop (20);
    head.removeFromLeft (c0);
    g.setFont (uiFont (9.5f, true));
    g.setColour (kClean); g.drawText (tr ("目標", "Target"), head.removeFromLeft (cw), juce::Justification::centred);
    g.setColour (kDirty); g.drawText (tr ("ゲイン前", "Before"), head.removeFromLeft (cw), juce::Justification::centred);
    g.setColour (kAccent); g.drawText (tr ("ゲイン後", "After"), head.removeFromLeft (cw), juce::Justification::centred);
    struct Row { const char* ja; const char* en; ms10::Metric k; };
    const Row rows[] { { "VU 平均", "VU avg", ms10::Metric::VU }, { "Peak 最大", "Peak max", ms10::Metric::Peak },
                       { "LUFS S", "LUFS S", ms10::Metric::LufsS }, { "TP 最大", "TP max", ms10::Metric::TruePeak } };
    for (const auto& row : rows)
    {
        const bool focus = row.k == m.metric;
        auto line = r.removeFromTop (30).reduced (0, 2);
        g.setColour (focus ? kGold : kText); g.setFont (uiFont (10.0f, focus));
        g.drawText (tr (row.ja, row.en), line.removeFromLeft (c0), juce::Justification::centredLeft);
        const juce::Colour cols[3] { kClean, kDirty, kAccent };
        const float vals[3] { focus ? m.target : -999.0f, MeterBridgeProcessor::metricValue (pre, row.k), MeterBridgeProcessor::metricValue (post, row.k) };
        for (int k = 0; k < 3; ++k)
        {
            auto cell = line.removeFromLeft (cw).reduced (2, 0);
            g.setColour (cols[k].withAlpha (focus ? 0.40f : 0.18f)); g.fillRoundedRectangle (cell.toFloat(), 3.0f);
            g.setColour (kText); g.setFont (monoFont (12.0f, focus));
            g.drawText (num (vals[k], 1), cell, juce::Justification::centred);
        }
    }
    r.removeFromTop (6);
    g.setColour (kMuted); g.setFont (uiFont (9.0f));
    g.drawFittedText (tr ("計測窓 ", "Window ") + juce::String (proc.scoreWindowSec(), 1) + tr (" 秒。VU は基準 ", " s. VU re ") + num (vuRefDb ((int) param (mid::vuRef)), 0)
                      + tr (" dBFS = 0 VU。", " dBFS = 0 VU.") + tr ("  Input Gain：", "  Input Gain: ") + num (param (mid::gain), 1, true) + " dB",
                      r.removeFromTop (34), juce::Justification::topLeft, 2);
}

void MeterBridgeView::paintMyMixCard (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kAccent);
    const bool j = ja();
    auto r = area.reduced (14, 12);
    drawEyebrow (g, r.removeFromTop (16), "MY MIX");
    auto titleRow = r.removeFromTop (26);
    drawPill (g, titleRow.removeFromLeft (56).reduced (0, 2).toFloat(), "MSN010", kAccent, uiFont (10.5f, true));
    g.setColour (kText); g.setFont (uiFont (14.0f, true));
    g.drawText (tr ("自分の曲の入力レベル", "Input level of your track"), titleRow.withTrimmedLeft (6), juce::Justification::centredLeft);
    g.setColour (kText.withAlpha (0.88f)); g.setFont (uiFont (10.5f));
    g.drawFittedText (tr ("DAW の入力をメーターで測り、Input Gain で整えます。点数や判定はありません。最初に挿して、ここでレベルを決めます。",
                          "Meters the DAW input and trims it with Input Gain. No score, no judging. Insert it first and set the level here."),
                      r.removeFromTop (70), juce::Justification::topLeft, 5);
    drawEyebrow (g, r.removeFromTop (16), "CHECKPOINTS");
    for (const auto& it : guide)
    {
        auto row = r.removeFromTop (34);
        auto dot = row.removeFromLeft (22).withSizeKeepingCentre (12, 12).toFloat();
        g.setColour (jpk::lab::lampColour (it.lamp)); g.fillEllipse (dot);
        g.setColour (kText); g.setFont (uiFont (10.5f));
        auto vr = row.removeFromRight (104);
        g.drawText (it.name.get (j), row, juce::Justification::centredLeft);
        g.setColour (kMuted); g.setFont (uiFont (9.5f)); g.drawText (it.value.isEmpty() ? u8 ("—") : it.value, vr, juce::Justification::centredRight);
    }
    const float controlsY = (float) area.getBottom() - 292.0f;
    g.setColour (kLine.brighter (0.25f)); g.drawHorizontalLine ((int) controlsY, (float) area.getX() + 12.0f, (float) area.getRight() - 12.0f);
    drawEyebrow (g, juce::Rectangle<int> (area.getX() + 14, (int) controlsY + 8, 200, 16), "INPUT");
    g.setColour (kMuted); g.setFont (uiFont (10.0f));
    g.drawFittedText (tr ("入力は DAW のトラックに固定です。", "The input is the DAW track."), juce::Rectangle<int> (area.getX() + 14, (int) controlsY + 30, area.getWidth() - 28, 40), juce::Justification::topLeft, 2);
    drawEyebrow (g, juce::Rectangle<int> (area.getX() + 14, (int) controlsY + 92, 200, 16), "METER SETUP");
    g.setColour (kMuted); g.setFont (uiFont (10.0f, true));
    g.drawText ("VU 0 =", juce::Rectangle<int> (area.getX() + 14, refBtns[0].getY(), 62, refBtns[0].getHeight()), juce::Justification::centredLeft);
}

void MeterBridgeView::paintGuide (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kGold);
    auto r = area.reduced (14, 10);
    g.setColour (kGold); g.setFont (uiFont (12.0f, true));
    g.drawText (tr ("ガイド", "GUIDE"), r.removeFromTop (24), juce::Justification::centredLeft);
    g.setColour (kMuted); g.setFont (uiFont (9.5f));
    g.drawFittedText (tr ("目安です。点数ではありません。", "A rule of thumb, not a score."), r.removeFromTop (18), juce::Justification::topLeft, 1);
    r.removeFromTop (6);
    bool any = false;
    for (const auto& it : guide)
    {
        if (it.lamp != jpk::lab::Lamp::Yellow && it.lamp != jpk::lab::Lamp::Red) continue;
        any = true;
        auto row = r.removeFromTop (58);
        auto dot = row.removeFromLeft (22).removeFromTop (22).withSizeKeepingCentre (12, 12).toFloat();
        g.setColour (jpk::lab::lampColour (it.lamp)); g.fillEllipse (dot);
        g.setColour (kText); g.setFont (uiFont (10.5f, true));
        g.drawText (it.name.get (ja()) + "  " + it.value, row.removeFromTop (20), juce::Justification::centredLeft);
        g.setColour (kText.withAlpha (0.88f)); g.setFont (uiFont (10.0f));
        g.drawFittedText (it.reason.get (ja()), row, juce::Justification::topLeft, 2);
    }
    if (! any)
    {
        const bool haveSignal = ! guide.empty() && guide[0].lamp != jpk::lab::Lamp::Off;
        g.setColour (haveSignal ? kPass : kMuted); g.setFont (uiFont (11.0f));
        g.drawFittedText (haveSignal ? tr ("気になる点はありません。", "Nothing stands out.") : tr ("再生すると表示されます（約3秒で安定）。", "Play to see the guide (settles in ~3 s)."), r.removeFromTop (40), juce::Justification::topLeft, 2);
    }
}

void MeterBridgeView::paintResult (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kGold);
    const auto& m = mission();
    const bool j = ja();
    auto r = area.reduced (14, 10);
    auto head = r.removeFromTop (24);
    g.setColour (kGold); g.setFont (uiFont (12.0f, true));
    g.drawText (tr ("判定", "RESULT"), head, juce::Justification::centredLeft);
    r.removeFromTop (44);   // Judge / Reveal
    if (m.kind == ms10::Kind::Free)
    {
        g.setColour (kText.withAlpha (0.9f)); g.setFont (uiFont (11.0f));
        g.drawFittedText (m.explain.get (j) + "\n\n" + m.hints[0].get (j) + "\n" + m.hints[1].get (j), r, juce::Justification::topLeft, 10);
        return;
    }
    if (m.kind == ms10::Kind::Quiz)
    {
        if (proc.hasJudged && ! proc.judgedStale)
        {
            const bool ok = proc.judged.passed;
            g.setColour (ok ? kPass : kWarn); g.setFont (uiFont (13.0f, true));
            g.drawText (ok ? tr ("正解 ✓", "Correct ✓") : tr ("ちがいます", "Not quite"), head.withTrimmedRight (0), juce::Justification::centredRight);
            g.setColour (ok ? kPass : kText.withAlpha (0.9f)); g.setFont (uiFont (10.5f));
            g.drawFittedText (ok ? tr ("解説：", "Why: ") + m.explain.get (j)
                                 : tr ("もう一度テスト信号を流して、光っている番号のメーターをよく見ましょう。別の答えを選んで、もう一度［判定する］。",
                                       "Play the test signal again and watch the highlighted meters. Choose another answer and press Judge again."),
                              r.removeFromTop (130), juce::Justification::topLeft, 7);
        }
        else
        {
            g.setColour (kText.withAlpha (0.9f)); g.setFont (uiFont (11.0f));
            g.drawFittedText (proc.quizChoice < 0 ? tr ("テスト信号を聴いてメーターを見たら、下の予想から1つ選んで［判定する］を押してください。", "Watch the meters with the test signal, choose one answer below, then press Judge.")
                                                  : tr ("選んだ答え：", "Your answer: ") + juce::String::charToString ((juce::juce_wchar) ('A' + proc.quizChoice)) + tr ("。［判定する］を押してください。", ". Press Judge."),
                              r.removeFromTop (70), juce::Justification::topLeft, 4);
        }
        if (proc.revealed)
        {
            auto box = r.removeFromTop (150).reduced (0, 4);
            g.setColour (kHint.withAlpha (0.10f)); g.fillRoundedRectangle (box.toFloat(), 5.0f);
            g.setColour (kHint); g.setFont (uiFont (10.5f));
            g.drawFittedText (tr ("答え合わせ：", "Reveal: ") + juce::String::charToString ((juce::juce_wchar) ('A' + m.correct)) + "  " + m.options[(size_t) m.correct].get (j) + "\n" + m.explain.get (j),
                              box.reduced (8, 5), juce::Justification::topLeft, 8);
        }
        return;
    }
    // gain
    const bool live = proc.isLiveScore();
    if (! live && proc.judgePendingAt > 0.0)
    {
        g.setColour (kGold); g.setFont (uiFont (11.0f, true));
        g.drawFittedText (tr ("判定中…（計測窓が落ち着くまでお待ちください）", "Judging… (waiting for the window to settle)"), r.removeFromTop (40), juce::Justification::topLeft, 2);
        return;
    }
    if (! score.valid)
    {
        const bool sounding = proc.internalSource() ? proc.isPlaying() : (pre.peak > -150.0f);
        g.setColour (kMuted); g.setFont (uiFont (11.0f));
        g.drawFittedText (sounding ? tr ("計測中…（", "Measuring… (") + juce::String (proc.scoreWindowSec(), 1) + tr (" 秒の窓がたまると判定できます）", " s window filling up)")
                                   : (proc.internalSource() ? tr ("▶ で再生すると判定できます（計測窓の長さで安定）。", "Press ▶: judging needs sound (settles after one window).")
                                                            : tr ("DAW を再生すると判定できます（約3秒で安定）。", "Play the DAW: judging needs sound (settles in ~3 s).")),
                          r.removeFromTop (50), juce::Justification::topLeft, 3);
    }
    else if (! live && ! proc.hasJudged)
    {
        g.setColour (kText.withAlpha (0.9f)); g.setFont (uiFont (11.0f));
        g.drawFittedText (tr ("メーターを見て Input Gain を合わせたら［判定する］を押してください。\n\n（いつも点数を見ながら練習したいときは「点数を常に表示」をオンに）",
                              "When the meter is on target, press Judge.\n\n(To practise with the score always visible, switch on \"Always show score\".)"),
                          r.removeFromTop (110), juce::Justification::topLeft, 6);
    }
    else
    {
        const auto& sc = shownScore();
        if (! live && proc.judgedStale)
        {
            g.setColour (kGold); g.setFont (uiFont (10.5f, true));
            g.drawFittedText (tr ("ゲインを変えました。もう一度［判定する］を押してください（下は前回の判定）。", "Gain changed. Press Judge again (below: the last judgement)."), r.removeFromTop (34), juce::Justification::topLeft, 2);
        }
        g.setColour (sc.passed ? kPass : kAccent); g.setFont (uiFont (13.0f, true));
        g.drawText ((sc.passed ? tr ("合格 ✓  ", "PASS ✓  ") : (live ? tr ("まだ  ", "Not yet  ") : tr ("不合格  ", "Fail  "))) + juce::String (juce::roundToInt (sc.score)) + tr (" 点", " pts"),
                    head.withTrimmedRight (158), juce::Justification::centredRight);
        for (const auto& it : sc.items)
        {
            auto row = r.removeFromTop (44);
            g.setColour (kText); g.setFont (uiFont (10.0f));
            g.drawText (it.name.get (j), row.removeFromTop (18), juce::Justification::centredLeft);
            auto bar = row.removeFromTop (14).reduced (0, 3).toFloat();
            g.setColour (kLine); g.fillRoundedRectangle (bar, 2.0f);
            const float cx = bar.getCentreX(), half = bar.getWidth() * 0.5f;
            const float e = juce::jlimit (-2.5f, 2.5f, it.error() / it.tolerance);
            g.setColour (it.ok() ? kPass : kWarn);
            g.fillRect (juce::Rectangle<float>::leftTopRightBottom (std::min (cx, cx + e / 2.5f * half), bar.getY(), std::max (cx, cx + e / 2.5f * half) + 1.0f, bar.getBottom()));
            g.setColour (kGold);
            g.drawVerticalLine ((int) (cx - half / 2.5f), bar.getY() - 2.0f, bar.getBottom() + 2.0f);
            g.drawVerticalLine ((int) (cx + half / 2.5f), bar.getY() - 2.0f, bar.getBottom() + 2.0f);
            g.setColour (kText); g.drawVerticalLine ((int) cx, bar.getY() - 3.0f, bar.getBottom() + 3.0f);
            g.setColour (kMuted); g.setFont (uiFont (9.5f));
            g.drawText (tr ("目標 ", "Target ") + num (it.reference, 1) + tr ("  あなた ", "  Yours ") + num (it.yours, 1) + tr ("  許容 ±", "  Tol ±") + juce::String (it.tolerance, 1),
                        row, juce::Justification::centredLeft);
        }
        r.removeFromTop (8);
        g.setColour (sc.passed ? kPass : kText.withAlpha (0.9f)); g.setFont (uiFont (10.5f));
        g.drawFittedText (coachText (sc), r.removeFromTop (110), juce::Justification::topLeft, 6);
    }
    if (proc.revealed)
    {
        const auto& c = proc.getChallenge();
        auto box = r.removeFromTop (96).reduced (0, 4);
        g.setColour (kHint.withAlpha (0.10f)); g.fillRoundedRectangle (box.toFloat(), 5.0f);
        g.setColour (kHint); g.setFont (uiFont (10.5f));
        const float need = proc.neededGain();
        g.drawFittedText (tr ("答え合わせ：素材は ", "Reveal: the material came in ") + num (c.hiddenDb, 1, true) + tr (" dB ずれて入っていました。\n目標に合う Input Gain：", " dB off.\nInput Gain that hits the target: ")
                          + gainText (need) + tr ("\n（素材の音量は場所によって違うので、メーターで最後に確かめます）", "\n(Material varies over time, so confirm on the meter.)"),
                          box.reduced (8, 5), juce::Justification::topLeft, 6);
    }
}

//==============================================================================
// Meter bridge (same meters and constants as Meter Bridge Lab 1.0, redrawn in the series colours)
void MeterBridgeView::drawBadge (juce::Graphics& g, juce::Point<float> c, int n, bool active) const
{
    const float r = 8.5f;
    if (active) { g.setColour (kGold); g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r); g.setColour (kBg); }
    else { g.setColour (kGold.withAlpha (0.45f)); g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 1.2f); }
    g.setFont (monoFont (10.0f, true));
    g.drawText (juce::String (n), juce::Rectangle<float> (c.x - r, c.y - r, 2 * r, 2 * r), juce::Justification::centred);
}

void MeterBridgeView::drawPanel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title, int badge) const
{
    const bool on = badge > 0 && badgeActive (badge);
    g.setColour (kPanel); g.fillRoundedRectangle (r.toFloat(), 8.0f);
    g.setColour (on ? kGold.withAlpha (0.7f) : kLine.brighter (0.12f));
    g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 8.0f, on ? 1.4f : 1.0f);
    int x = r.getX() + 12;
    if (badge > 0) { drawBadge (g, { (float) x + 7, (float) r.getY() + 15 }, badge, on); x += 22; }
    g.setColour (kMuted); g.setFont (monoFont (10.0f, true));
    g.drawText (title, x, r.getY() + 7, r.getWidth() - 24, 16, juce::Justification::centredLeft);
}

void MeterBridgeView::drawVU (juce::Graphics& g, juce::Rectangle<int> r, double v, const juce::String& ch) const
{
    const bool on = badgeActive (1);
    g.setColour (kPanel); g.fillRoundedRectangle (r.toFloat(), 8.0f);
    g.setColour (on ? kGold.withAlpha (0.7f) : kLine.brighter (0.12f)); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 8.0f, on ? 1.4f : 1.0f);
    auto face = r.reduced (10).toFloat();
    g.setColour (kCream); g.fillRoundedRectangle (face, 4.0f);

    // Landscape face (about 1.7:1, like a real VU window): the arc fills the width and the pivot sits below the face (hidden by the clip).
    const float R = (face.getWidth() * 0.5f - 14.0f) / std::sin (0.83f), R2 = R - 18;
    const juce::Point<float> pivot (face.getCentreX(), face.getY() + 16 + R);
    auto angOf = [] (double pct) { return (float) juce::jmap (juce::jlimit (0.0, 145.0, pct), 0.0, 141.25, -0.83, 0.83); };
    auto pct = [] (double db) { return 100.0 * std::pow (10.0, db / 20.0); };
    auto pt = [&] (float a, float rad) { return juce::Point<float> (pivot.x + rad * std::sin (a), pivot.y - rad * std::cos (a)); };
    {
        juce::Path arc; arc.addCentredArc (pivot.x, pivot.y, R - 4, R - 4, 0, angOf (pct (0)), angOf (pct (3)), true);
        g.setColour (juce::Colour (0xffc8473c)); g.strokePath (arc, juce::PathStrokeType (5.0f));
        juce::Path arc2; arc2.addCentredArc (pivot.x, pivot.y, R - 4, R - 4, 0, angOf (pct (-20)), angOf (pct (0)), true);
        g.setColour (kInk); g.strokePath (arc2, juce::PathStrokeType (1.2f));
    }
    g.setFont (monoFont (9.0f, true));
    for (int db : { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 })
    {
        const float a = angOf (pct (db));
        g.setColour (db > 0 ? juce::Colour (0xffc8473c) : kInk);
        g.drawLine ({ pt (a, R - 8), pt (a, R) }, 1.4f);
        if (db == -2 || db == -1) continue;   // keep the small face readable
        const juce::String t = db > 0 ? "+" + juce::String (db) : db == 0 ? "0" : juce::String (std::abs (db));
        const auto c = pt (a, R2 - 2);
        g.drawText (t, juce::Rectangle<float> (c.x - 14, c.y - 6, 28, 12), juce::Justification::centred);
    }
    g.setColour (kInk.withAlpha (0.8f)); g.setFont (uiFont (12.0f, true));
    g.drawText ("VU", juce::Rectangle<float> (face.getX(), pivot.y - R * 0.5f, face.getWidth(), 20), juce::Justification::centred);
    g.setFont (monoFont (10.0f)); g.setColour (kInk.withAlpha (0.55f));
    g.drawText (ch, face.reduced (8, 6), juce::Justification::topRight);
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (face.toNearestInt());
        const float a = angOf (100.0 * v);
        g.setColour (juce::Colour (0xff1b1b1b)); g.drawLine ({ pivot, pt (a, R + 2) }, 1.6f);
    }
    g.setColour (kInk.withAlpha (0.7f)); g.setFont (monoFont (10.0f));
    const double db = v > 1e-6 ? 20.0 * std::log10 (v) : -200;
    g.drawText ((db < -40 ? juce::String::fromUTF8 ("\xe2\x80\x94") : num (db, 1, true)) + " VU", face.reduced (8, 6), juce::Justification::bottomRight);
    drawBadge (g, { (float) r.getX() + 22, (float) r.getY() + 22 }, 1, on);
}

void MeterBridgeView::drawLoudness (juce::Graphics& g, juce::Rectangle<int> r) const
{
    drawPanel (g, r, "LOUDNESS  (LUFS)", 3);
    const double tgt = targetDb ((int) param (mid::target));
    auto a = r.reduced (14, 10).withTrimmedTop (22);
    g.setColour (kText); g.setFont (monoFont (38.0f, true));
    g.drawText (num (s.I), a.getX(), a.getY(), 170, 46, juce::Justification::centredLeft);
    g.setColour (kMuted); g.setFont (uiFont (9.0f));
    g.drawText ("Integrated", a.getX() + 2, a.getY() + 46, 120, 14, juce::Justification::centredLeft);
    if (s.I > -150)
    {
        const double d = s.I - tgt;
        g.setColour (std::abs (d) <= 1.0 ? kPass : kGold); g.setFont (monoFont (11.0f, true));
        g.drawText (num (d, 1, true) + " LU", a.getX() + 176, a.getY() + 8, 90, 16, juce::Justification::centredLeft);
        g.setColour (kMuted); g.setFont (uiFont (8.5f));
        g.drawText (juce::String ("vs target ") + num (tgt, 0), a.getX() + 176, a.getY() + 24, 120, 14, juce::Justification::centredLeft);
    }
    int y = a.getY() + 72;
    const std::pair<const char*, double> rows[] = { { "S  3 s", s.S }, { "M  400 ms", s.M } };
    for (auto& row : rows)
    {
        g.setColour (kMuted); g.setFont (monoFont (10.0f));
        g.drawText (row.first, a.getX(), y, 80, 14, juce::Justification::centredLeft);
        g.setColour (kText); g.setFont (monoFont (13.0f, true));
        g.drawText (num (row.second), a.getRight() - 60, y - 2, 60, 18, juce::Justification::centredRight);
        auto bar = juce::Rectangle<float> ((float) a.getX(), (float) y + 18, (float) a.getWidth() - 4, 6);
        g.setColour (kWell); g.fillRoundedRectangle (bar, 2.0f);
        const float f = (float) juce::jlimit (0.0, 1.0, (row.second + 40.0) / 40.0);
        g.setColour (kAccent.withAlpha (0.85f)); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * f), 2.0f);
        const float tx = bar.getX() + bar.getWidth() * (float) ((tgt + 40.0) / 40.0);
        g.setColour (kText.withAlpha (0.8f)); g.drawLine (tx, bar.getY() - 2, tx, bar.getBottom() + 2, 1.2f);
        y += 38;
    }
}

void MeterBridgeView::drawStats (juce::Graphics& g, juce::Rectangle<int> r) const
{
    drawPanel (g, r, juce::String ("PEAK & DYNAMICS"), 0);
    const double peakNow = std::max (hPeak[0], hPeak[1]);
    const double rmsNow = std::max (s.rms[0], s.rms[1]);
    const double plr = (s.I > -150 && s.maxTP > -150) ? s.maxTP - s.I : -200;
    const double crest = (peakNow > -150 && rmsNow > -150) ? peakNow - rmsNow : -200;
    struct Cell { const char* name; juce::String value; const char* unit; int badge; juce::Colour col; };
    const Cell cells[] = {
        { "TP max", num (s.maxTP), "dBTP", 2, s.maxTP > -1.0 ? kRed : kText },
        { "LRA", s.LRA > 0 ? num (s.LRA) : juce::String::fromUTF8 ("\xe2\x80\x94"), "LU", 3, kText },
        { "PLR", num (plr), "dB", 4, kText },
        { "CREST", num (crest), "dB", 4, kText } };
    const int cw = (r.getWidth() - 28) / 2, ch = (r.getHeight() - 42) / 2;
    for (int i = 0; i < 4; ++i)
    {
        const auto& c = cells[i];
        auto cell = juce::Rectangle<int> (r.getX() + 10 + (i % 2) * (cw + 8), r.getY() + 30 + (i / 2) * (ch + 6), cw, ch);
        g.setColour (kWell); g.fillRoundedRectangle (cell.toFloat(), 4.0f);
        drawBadge (g, { (float) cell.getX() + 14, (float) cell.getY() + 13 }, c.badge, badgeActive (c.badge));
        g.setColour (kMuted); g.setFont (monoFont (9.5f, true));
        g.drawText (c.name, cell.getX() + 28, cell.getY() + 5, cell.getWidth() - 30, 16, juce::Justification::centredLeft);
        g.setColour (c.col); g.setFont (monoFont (20.0f, true));
        g.drawText (c.value, cell.getX() + 8, cell.getBottom() - 32, cell.getWidth() - 50, 28, juce::Justification::centredLeft);
        g.setColour (kMuted); g.setFont (monoFont (9.5f));
        g.drawText (c.unit, cell.getRight() - 46, cell.getBottom() - 26, 40, 16, juce::Justification::centredRight);
    }
}

void MeterBridgeView::drawHistory (juce::Graphics& g, juce::Rectangle<int> r) const
{
    drawPanel (g, r, juce::String ("SHORT-TERM HISTORY  10 s"), 3);
    auto w = r.reduced (12, 10).withTrimmedTop (22).withTrimmedLeft (26).toFloat();
    g.setColour (kWell); g.fillRoundedRectangle (w, 4.0f);
    auto yOf = [&] (double l) { return juce::jmap ((float) juce::jlimit (-40.0, -4.0, l), -40.0f, -4.0f, w.getBottom() - 2, w.getY() + 2); };
    g.setFont (monoFont (9.0f));
    for (int l : { -36, -24, -12 })
    {
        g.setColour (kLine.withAlpha (0.8f)); g.drawHorizontalLine ((int) yOf (l), w.getX(), w.getRight());
        g.setColour (kMuted); g.drawText (minus() + juce::String (-l), (int) w.getX() - 28, (int) yOf (l) - 6, 24, 12, juce::Justification::centredRight);
    }
    const double tgt = targetDb ((int) param (mid::target));
    {
        const float y = yOf (tgt), dash[] = { 5.0f, 4.0f };
        g.setColour (kPass.withAlpha (0.8f)); g.drawDashedLine ({ w.getX(), y, w.getRight(), y }, dash, 2, 1.2f);
        g.setFont (monoFont (9.5f)); g.drawText ("target " + num (tgt, 0), (int) w.getRight() - 90, (int) y - 14, 86, 12, juce::Justification::centredRight);
    }
    auto plot = [&] (const std::vector<float>& h, juce::Colour c, float th)
    {
        if (h.size() < 2) return;
        juce::Path p; bool on = false;
        for (size_t i = 0; i < h.size(); ++i)
        {
            if (h[i] < -150) { on = false; continue; }
            const float x = w.getX() + w.getWidth() * (float) i / (float) (h.size() - 1);
            if (! on) { p.startNewSubPath (x, yOf (h[i])); on = true; } else p.lineTo (x, yOf (h[i]));
        }
        g.setColour (c); g.strokePath (p, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    plot (s.histM, kMuted.withAlpha (0.5f), 1.0f);
    plot (s.histS, kAccent, 2.0f);
    g.setFont (monoFont (9.5f));
    g.setColour (kAccent); g.drawText ("S", (int) w.getX() + 8, (int) w.getY() + 4, 20, 12, juce::Justification::centredLeft);
    g.setColour (kMuted); g.drawText ("M", (int) w.getX() + 24, (int) w.getY() + 4, 20, 12, juce::Justification::centredLeft);
}

void MeterBridgeView::drawBars (juce::Graphics& g, juce::Rectangle<int> r) const
{
    drawPanel (g, r, juce::String ("LEVELS (dBFS)"), 2);
    const float x0 = (float) r.getX() + 132, x1 = (float) r.getRight() - 62;
    auto xOf = [&] (double db) { return juce::jmap ((float) juce::jlimit (-60.0, 3.0, db), -60.0f, 3.0f, x0, x1); };
    struct Row { const char* name; const char* subJa; const char* subEn; const double* v; const double* hold; bool red; };
    const Row rows[] = {
        { "PEAK", "サンプル値・瞬時", "sample, instant", dPeak, hPeak, true },
        { "TRUE PEAK", "4× オーバーサンプル", "4x oversampled", dTP, hTP, true },
        { "RMS", "300 ms 平均", "300 ms average", s.rms, nullptr, false },
        { "PPM (EBU)", "10 ms 立ち上がり", "10 ms rise", s.ppm, nullptr, false } };
    int y = r.getY() + 30;
    for (auto& row : rows)
    {
        g.setColour (kText); g.setFont (monoFont (10.5f, true));
        g.drawText (row.name, r.getX() + 12, y, 118, 14, juce::Justification::centredLeft);
        g.setColour (kMuted); g.setFont (uiFont (7.5f));
        g.drawText (tr (row.subJa, row.subEn), r.getX() + 12, y + 13, 118, 12, juce::Justification::centredLeft);
        for (int c = 0; c < 2; ++c)
        {
            auto bar = juce::Rectangle<float> (x0, (float) y + 3 + c * 9, x1 - x0, 6);
            g.setColour (kWell); g.fillRoundedRectangle (bar, 2.0f);
            const double v = row.v[c];
            if (v > -60)
            {
                const float xv = xOf (v), xr = xOf (-1.0);
                g.setColour (kAccent.withAlpha (0.9f)); g.fillRoundedRectangle (bar.withRight (std::min (xv, xr)), 2.0f);
                if (xv > xr) { g.setColour (kRed); g.fillRect (bar.withLeft (xr).withRight (xv)); }
            }
            if (row.hold != nullptr && row.hold[c] > -60)
            {
                g.setColour (row.hold[c] > -1.0 ? kRed : kText); const float hx = xOf (row.hold[c]);
                g.fillRect (hx - 1, bar.getY() - 1, 2.0f, bar.getHeight() + 2);
            }
        }
        const double shown = row.hold != nullptr ? std::max (row.hold[0], row.hold[1]) : std::max (row.v[0], row.v[1]);
        g.setColour (row.red && shown > -1.0 ? kRed : kText); g.setFont (monoFont (12.0f, true));
        g.drawText (num (shown), (int) x1 + 6, y + 2, 52, 16, juce::Justification::centredRight);
        y += 28;
    }
    g.setFont (monoFont (8.5f)); g.setColour (kMuted);
    for (int db : { -60, -48, -36, -24, -18, -12, -6, 0 })
        g.drawText (db == 0 ? "0" : minus() + juce::String (-db), (int) xOf (db) - 14, y - 2, 28, 12, juce::Justification::centred);
}

//==============================================================================
void MeterBridgeView::resized()
{
    auto all = getLocalBounds().reduced (12, 10);
    headerArea = all.removeFromTop (50);
    {
        auto h = headerArea.reduced (10, 9);
        h.removeFromLeft (28 + kBrandW + 10);
        modeMyBtn.setBounds (h.removeFromLeft (70)); modeLessonBtn.setBounds (h.removeFromLeft (70)); h.removeFromLeft (12);   // My Mix | Lessons
        langBtn.setBounds (h.removeFromRight (44));
        h.removeFromRight (6);
        zoom.setBounds (h.removeFromRight (62));
        h.removeFromRight (12);
        nextBtn.setBounds (h.removeFromRight (82)); h.removeFromRight (6);
        newBtn.setBounds (h.removeFromRight (96)); h.removeFromRight (6);
        retryBtn.setBounds (h.removeFromRight (90)); h.removeFromRight (6);
        levelBox.setBounds (h.removeFromRight (96)); h.removeFromRight (6);
        prevBtn.setBounds (h.removeFromLeft (78)); h.removeFromLeft (6);
        missionBox.setBounds (h.removeFromLeft (std::min (h.getWidth(), 420)));
    }
    all.removeFromTop (10);
    cardArea = all.removeFromLeft (270);
    all.removeFromLeft (12);
    auto right = all.removeFromRight (330);
    all.removeFromRight (12);
    meterArea = right.removeFromTop (300);
    right.removeFromTop (10);
    resultArea = right;
    {
        auto rr = resultArea.reduced (14, 10);
        auto head = rr.removeFromTop (24);
        liveBtn.setBounds (head.removeFromRight (150));
        auto row = rr.removeFromTop (40).reduced (0, 4);   // [判定する] [答え合わせ] side by side
        judgeBtn.setBounds (row.removeFromLeft ((row.getWidth() - 8) / 2));
        row.removeFromLeft (8);
        revealBtn.setBounds (row);
    }
    toolsArea = all.removeFromBottom (200);
    all.removeFromBottom (12);
    bridgeArea = all;
    {
        auto b = bridgeArea;
        auto row1 = b.removeFromTop (196); b.removeFromTop (8);
        // VU panels are landscape (face 194x114 = 1.7:1); the loudness panel keeps the full row height.
        rVU1 = row1.removeFromLeft (214).removeFromTop (134); row1.removeFromLeft (8);
        rVU2 = row1.removeFromLeft (214).removeFromTop (134); row1.removeFromLeft (8);
        rLoud = row1;
        auto row2 = b.removeFromTop (160); b.removeFromTop (8);
        rBars = row2.removeFromLeft (452); row2.removeFromLeft (8);
        rStats = row2;
        rHist = b;
    }

    // left card controls (same places as the other Mix Study Notes)
    {
        const int y0 = cardArea.getBottom() - 292;
        auto c = juce::Rectangle<int> (cardArea.getX() + 14, y0 + 26, cardArea.getWidth() - 28, 260);
        auto srcRow = c.removeFromTop (28);
        playBtn.setBounds (srcRow.removeFromRight (60).reduced (1));
        srcRow.removeFromRight (4);
        sourceBox.setBounds (srcRow);
        c.removeFromTop (4);
        sampleBox.setBounds (c.removeFromTop (28));
        c.removeFromTop (30);   // METER SETUP eyebrow
        auto refRow = c.removeFromTop (28);
        refRow.removeFromLeft (62);
        const int w = refRow.getWidth() / 3;
        for (int i = 0; i < 3; ++i) refBtns[(size_t) i].setBounds (refRow.removeFromLeft (w).reduced (1));
        c.removeFromTop (4);
        auto tRow = c.removeFromTop (28);
        resetBtn.setBounds (tRow.removeFromRight (84).reduced (1));
        targetBtn.setBounds (tRow.reduced (1));
        c.removeFromTop (4);
        hintBtn.setBounds (c.removeFromTop (28).reduced (1));
    }

    // tools
    suggestBtn.setBounds (toolsArea.getX() + 196, toolsArea.getBottom() - 10 - 36 - 40, 300, 36);
    {
        auto t = toolsArea.reduced (16, 10);
        t.removeFromTop (26);
        auto col = t.removeFromLeft (160);
        gainL.setBounds (col.removeFromTop (20));
        gain.setBounds (col.removeFromTop (136));
        auto opts = toolsArea.reduced (16, 10).withTrimmedTop (26 + 6 + 48 + 10);
        const int n = std::max (1, (int) mission().options.size());
        const int w = (opts.getWidth() - (n - 1) * 8) / n;
        for (int i = 0; i < 3; ++i)
        {
            optBtns[(size_t) i].setBounds (opts.getX() + i * (w + 8), opts.getY(), w, 56);
        }
    }
}
