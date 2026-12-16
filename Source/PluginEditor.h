#pragma once
// Mix Study Note 010 Gain & Meter — UI in the Mix Study Note layout (same colours, panels and placement as 020 / 025 / 065):
//   header / left: mission card + source + meter setup / centre: meter bridge + tools / right: meters + result (330 px).
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "ScalingEditor.h"

namespace ui
{
const juce::Colour kBg      (0xff15171b);
const juce::Colour kPanel   (0xff1d2026);
const juce::Colour kLine    (0xff2c3038);
const juce::Colour kText    (0xffe6e8ec);
const juce::Colour kMuted   (0xff8b919c);
const juce::Colour kAccent  (0xff5fd1c4);   // yours
const juce::Colour kDirty   (0xffe5785a);   // problem
const juce::Colour kClean   (0xff9aa3b5);   // reference / target
const juce::Colour kWarn    (0xff6fa0ff);
const juce::Colour kPass    (0xff7bd88f);
const juce::Colour kGold    (0xffe8c15a);
const juce::Colour kHint    (0xff9fd8ff);
const juce::Colour kWell    (0xff121418);
const juce::Colour kRed     (0xffef7a6e);
const juce::Colour kCream   (0xffefe4c8);
const juce::Colour kInk     (0xff2b2621);

constexpr float kTextScale = 1.20f;
constexpr int kBrandW = 330;
inline juce::Font uiFont (float s, bool bold = false)
{
   #if JUCE_MAC
    return juce::Font (juce::FontOptions ("Hiragino Sans", s * kTextScale, bold ? juce::Font::bold : juce::Font::plain));
   #else
    return juce::Font (juce::FontOptions (s * kTextScale, bold ? juce::Font::bold : juce::Font::plain));
   #endif
}
inline juce::Font monoFont (float s, bool bold = false)
{
   #if JUCE_MAC
    return juce::Font (juce::FontOptions ("Menlo", s, bold ? juce::Font::bold : juce::Font::plain));
   #else
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), s, bold ? juce::Font::bold : juce::Font::plain));
   #endif
}
}

class LabLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LabLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return ui::uiFont (11.0f, true); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return ui::uiFont (11.0f); }
    juce::Font getPopupMenuFont() override { return ui::uiFont (11.5f); }
    juce::Label* createSliderTextBox (juce::Slider&) override;
};

class MeterBridgeView : public juce::Component, private juce::Timer
{
public:
    explicit MeterBridgeView (MeterBridgeProcessor&);
    ~MeterBridgeView() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickForSnapshot() { proc.pumpForSnapshot(); timerCallback(); }

    ZoomButton zoom;
    std::function<void (int, int)> onBaseSizeChanged;
    static constexpr int kW = 1400, kH = 800;

private:
    void timerCallback() override;
    void refreshTexts();
    void refreshMissionBox();
    void refreshSampleList();
    bool ja() const { return proc.isJapanese(); }
    juce::String tr (const char* j, const char* e) const { return juce::String::fromUTF8 (ja() ? j : e); }
    const ms10::Mission& mission() const { return proc.isMyMix() ? ms10::myMixDisplay() : ms10::missionAt (proc.getMission()); }   // My Mix shows the free display set
    float param (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void setParam (const char* id, float v) { if (auto* p = proc.apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); } }
    bool badgeActive (int n) const;
    void judge();

    void paintHeader (juce::Graphics&);
    void paintCard (juce::Graphics&, juce::Rectangle<int>);
    void paintTools (juce::Graphics&, juce::Rectangle<int>);
    void paintMeters (juce::Graphics&, juce::Rectangle<int>);
    void paintResult (juce::Graphics&, juce::Rectangle<int>);
    void paintMyMixCard (juce::Graphics&, juce::Rectangle<int>);
    void paintGuide (juce::Graphics&, juce::Rectangle<int>);
    void applyMode();
    // meter bridge
    void drawPanel (juce::Graphics&, juce::Rectangle<int>, const juce::String& title, int badge) const;
    void drawBadge (juce::Graphics&, juce::Point<float> c, int n, bool active) const;
    void drawVU (juce::Graphics&, juce::Rectangle<int>, double value, const juce::String& ch) const;
    void drawLoudness (juce::Graphics&, juce::Rectangle<int>) const;
    void drawStats (juce::Graphics&, juce::Rectangle<int>) const;
    void drawHistory (juce::Graphics&, juce::Rectangle<int>) const;
    void drawBars (juce::Graphics&, juce::Rectangle<int>) const;
    juce::StringArray nowLines() const;
    juce::String criteriaText() const;
    juce::String coachText (const jpk::lab::ScoreResult&) const;
    juce::String gainText (float db) const;
    const jpk::lab::ScoreResult& shownScore() const { return proc.isLiveScore() ? score : proc.judged; }

    MeterBridgeProcessor& proc;
    LabLookAndFeel lnf;
    Snapshot s;
    double dPeak[2] { -200, -200 }, dTP[2] { -200, -200 }, hPeak[2] { -200, -200 }, hTP[2] { -200, -200 };
    double tPeak[2] { 0, 0 }, tTP[2] { 0, 0 };

    juce::ComboBox missionBox, levelBox, sourceBox, sampleBox;
    juce::TextButton prevBtn, retryBtn, newBtn, nextBtn, revealBtn, langBtn, hintBtn, playBtn, judgeBtn, resetBtn, targetBtn;
    std::array<juce::TextButton, 3> refBtns;
    std::array<juce::TextButton, 3> optBtns;
    juce::ToggleButton liveBtn;
    juce::TextButton modeMyBtn, modeLessonBtn, suggestBtn;   // header: My Mix | Lessons; apply the suggested gain
    std::vector<jpk::lab::GuideItem> guide;
    int lastMode = -1;
    juce::Slider gain;
    juce::Label gainL;
    juce::Array<juce::File> sampleFiles;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> aGain;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> aSource;

    juce::Rectangle<int> headerArea, cardArea, bridgeArea, toolsArea, meterArea, resultArea;
    juce::Rectangle<int> rVU1, rVU2, rLoud, rStats, rHist, rBars;
    jpk::lab::ScoreResult score;
    ScoreMeter::Reading pre, post;
    int lastMission = -1, sampleTick = 0;
    uint32_t lastSeed = 0;
    float lastGain = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeterBridgeView)
};

class MeterBridgeEditor : public ScalingEditor<MeterBridgeView, MeterBridgeProcessor>
{
public:
    explicit MeterBridgeEditor (MeterBridgeProcessor& p) : ScalingEditor (p, MeterBridgeView::kW, MeterBridgeView::kH, "MSN010") {}
};
