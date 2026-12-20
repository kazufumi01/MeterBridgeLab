// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#pragma once
// MSN010 Gain & Meter UI in the JPK "Flat Instrument" design (jpk-lab-core JpkFlat.h / JpkTokens.h, spec jpk-component-spec-v1).
//   top bar | left: mission / pass criteria / source / meter setup / hint | centre: level bars, loudness history, gain tool | right: VU L/R, readout, judge.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "JpkFlat.h"
#include "ScalingEditor.h"

/** Quiz answer: a wide button with wrapped text (the flat segment button is one line only). Raised / selected + white dot, square corners. */
class OptionButton : public juce::Button
{
public:
    OptionButton() : juce::Button ({}) { setWantsKeyboardFocus (false); }
    void setLabel (const juce::String& letter, const juce::String& text) { tag = letter; body = text; repaint(); }
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        using namespace jpk::flat;
        const bool on = getToggleState();
        auto c = on ? col::selected : col::raised;
        if (over) c = c.brighter (0.08f);
        if (down) c = col::selected;
        g.setColour (c); g.fillRect (getLocalBounds());
        auto r = getLocalBounds().reduced (12, 6);
        auto chip = r.removeFromLeft (dim::chip).withSizeKeepingCentre (dim::chip, dim::chip);
        g.setColour (on ? col::hotBg : col::barBtn); g.fillRect (chip);
        g.setColour (on ? col::hotFg : col::text); g.setFont (mono (12.0f, true)); g.drawText (tag, chip, juce::Justification::centred, false);
        r.removeFromLeft (10);
        if (on) { auto d = r.removeFromRight (14); drawDot (g, (float) d.getCentreX(), (float) d.getCentreY(), 7.0f, col::text); }
        const auto lines = wrapLines (sans (14.0f), body, (float) r.getWidth());
        const int n = juce::jmin (3, (int) lines.size());
        const float lh = 19.0f; const float y0 = (float) r.getCentreY() - lh * (float) n * 0.5f;
        g.setColour (col::text); g.setFont (sans (14.0f));
        for (int i = 0; i < n; ++i) g.drawText (lines[(size_t) i], juce::Rectangle<float> ((float) r.getX(), y0 + lh * (float) i, (float) r.getWidth(), lh).toNearestInt(), juce::Justification::centredLeft, false);
    }
private:
    juce::String tag, body;
};

/** A number you drag: up / right = larger (0.5 steps, Shift = 0.1), double-click or Option+click = back to the default. Flat, one line. */
class DragValue : public juce::Component
{
public:
    DragValue() { setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }
    std::function<void (float)> onChange;      // value while dragging
    std::function<void()> onBegin, onEnd, onReset;
    void set (float v, const juce::String& unit_) { if (v != value || unit_ != unit) { value = v; unit = unit_; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        using namespace jpk::flat;
        g.setColour (isMouseOverOrDragging() ? col::selected : col::raised); g.fillRect (getLocalBounds());
        g.setColour (col::target); g.setFont (mono (15.0f, true));
        const auto t = (value < 0 ? juce::String::fromUTF8 ("\xe2\x88\x92") : (value > 0 ? juce::String ("+") : juce::String())) + juce::String (std::abs (value), 1);
        g.drawText (t, getLocalBounds().withTrimmedLeft (8).withTrimmedRight (46), juce::Justification::centredLeft, false);
        g.setColour (col::sub); g.setFont (sans (11.0f));
        g.drawText (unit, getLocalBounds().withTrimmedRight (6), juce::Justification::centredRight, false);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isAltDown()) { if (onReset) onReset(); return; }
        start = value; if (onBegin) onBegin();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.mods.isAltDown()) return;
        const float fine = e.mods.isShiftDown() ? 0.02f : 0.1f;                 // dB per pixel
        const float d = (float) (-e.getDistanceFromDragStartY() + e.getDistanceFromDragStartX()) * fine;
        const float step = e.mods.isShiftDown() ? 0.1f : 0.5f;
        if (onChange) onChange (std::round ((start + d) / step) * step);
    }
    void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isAltDown() && onEnd) onEnd(); }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (onReset) onReset(); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
private:
    float value = 0.0f, start = 0.0f; juce::String unit;
};

class MeterBridgeView : public juce::Component, private juce::Timer
{
public:
    explicit MeterBridgeView (MeterBridgeProcessor&);
    ~MeterBridgeView() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void tickForSnapshot() { proc.pumpForSnapshot(); timerCallback(); }
    void clickModeForTest (bool myMix) { (myMix ? modeMyBtn : modeLessonBtn).onClick(); }
    bool answerButtonsVisibleForTest() const { return optBtns[0].isVisible() || optBtns[1].isVisible() || optBtns[2].isVisible(); }
    void previewSceneHelp() { help.previewFor (sceneBtn); }   // for screenshots
    void previewHelp (int i) { juce::Component* t[] { &refBtns[0], &judgeBtn, gainKnob.get(), &stopBtn }; help.previewFor (*t[juce::jlimit (0, 3, i)]); }   // screenshots

    ZoomButton zoom;
    std::function<void (int, int)> onBaseSizeChanged;
    static constexpr int kW = 1400, kH = 880;

private:
    void timerCallback() override;
    void refreshTexts();
    void refreshPicker();
    void refreshSampleMenu();
    void applyMode();
    void judge();
    void setupHelp();
    void showSceneMenu();
    void paintTargetInfo (juce::Graphics&, juce::Rectangle<int>);
    bool ja() const { return proc.isJapanese(); }
    juce::String tr (const char* j, const char* e) const { return juce::String::fromUTF8 (ja() ? j : e); }
    const ms10::Mission& mission() const { return proc.isMyMix() ? ms10::myMixDisplay() : ms10::missionAt (proc.getMission()); }
    float param (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void setParam (const char* id, float v) { if (auto* p = proc.apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); } }
    bool badgeActive (int n) const;
    juce::String gainText (float db) const;
    juce::String criteriaText() const;
    juce::String coachText (const jpk::lab::ScoreResult&) const;
    juce::String helpTextFor (const juce::String&) const;
    std::vector<juce::String> missionSteps() const;

    void paintLeftLesson (juce::Graphics&);
    void paintLeftMyMix (juce::Graphics&);
    void paintLevels (juce::Graphics&);
    void paintHistory (juce::Graphics&);
    void paintTools (juce::Graphics&);
    void paintVU (juce::Graphics&);
    void paintReadout (juce::Graphics&);
    void paintJudge (juce::Graphics&);
    void paintGuide (juce::Graphics&);
    const jpk::lab::ScoreResult& shownScore() const { return proc.isLiveScore() ? score : proc.judged; }

    MeterBridgeProcessor& proc;
    jpk::flat::FlatLookAndFeel lnf;   // before the child components so it outlives them
    Snapshot s;
    double dPeak[2] { -200, -200 }, dTP[2] { -200, -200 }, hPeak[2] { -200, -200 }, hTP[2] { -200, -200 };
    double tPeak[2] { 0, 0 }, tTP[2] { 0, 0 };

    using FB = jpk::flat::FlatButton;
    using AK = jpk::flat::ArcKnob;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    jpk::flat::LessonPicker picker;
    FB prevBtn { "", FB::Skin::Bar }, nextBtn { "", FB::Skin::Bar }, retryBtn { "RETRY", FB::Skin::Bar }, newBtn { "NEW", FB::Skin::Bar }, langBtn { "EN", FB::Skin::Bar };
    FB modeLessonBtn { "LESSON", FB::Skin::Bar }, modeMyBtn { "MY MIX", FB::Skin::Bar };
    FB levelBtn[3] { { "BEG", FB::Skin::Bar }, { "INT", FB::Skin::Bar }, { "ADV", FB::Skin::Bar } };
    FB stopBtn { "", FB::Skin::Hot }, demoBtn { "DEMO", FB::Skin::Hot }, trackBtn { "TRACK" }, sampleBtn { "SAMPLE" }, songBtn { "" };
    FB hintBtn { "HINT" }, judgeBtn { "JUDGE" }, revealBtn { "ANSWER", FB::Skin::Outline }, liveBtn { "LIVE SCORE" };
    FB resetBtn { "RESET" }, suggestBtn { "" };
    FB basisBtn[4] { { "LUFS" }, { "RMS" }, { "PEAK" }, { "VU" } };
    FB sceneBtn { "SCENE" };
    DragValue targetVal;
    double vuAvg = -200.0;                   // smoothed VU (dB) for the TARGET difference
    FB refBtns[3] { { "-18" }, { "-14" }, { "-20" } };
    OptionButton optBtns[3];
    std::unique_ptr<AK> gainKnob;
    std::unique_ptr<SA> gainAtt;
    jpk::flat::CreditLabel credit;
    jpk::flat::HelpBubble help;

    bool helpOn = true;
    std::vector<std::pair<juce::Rectangle<int>, juce::String>> helpCells;
    juce::Array<juce::File> sampleFiles;
    std::vector<jpk::lab::GuideItem> guide;
    int lastMode = -1, lastMission = -1, sampleTick = 0;
    uint32_t lastSeed = 0;
    float lastGain = 0.0f;
    int sepX[4] {};

    juce::Rectangle<int> barArea, cardArea, levelsArea, histArea, toolsArea, vuArea, readoutArea, judgeArea;
    juce::Rectangle<int> codeR, titleR, missionLabelR, critR, sourceLabelR, autoR, setupLabelR, hintTextR, progLabelR, progBarR, descR, checkR, vuLabelR;
    juce::Rectangle<int> stepsR;
    jpk::flat::StepList stepList;
    jpk::lab::ScoreResult score;
    ScoreMeter::Reading pre, post;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeterBridgeView)
};

class MeterBridgeEditor : public ScalingEditor<MeterBridgeView, MeterBridgeProcessor>
{
public:
    explicit MeterBridgeEditor (MeterBridgeProcessor& p) : ScalingEditor (p, MeterBridgeView::kW, MeterBridgeView::kH, "MSN010") {}
    void previewHelp (int i) { getView().previewHelp (i); }
};
