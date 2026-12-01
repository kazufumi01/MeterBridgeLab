#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "ScalingEditor.h"
#include "Experiments.h"

namespace mtheme
{
const juce::Colour bg     (0xff17181a);
const juce::Colour header (0xff1e1f22);
const juce::Colour panel  (0xff1f2023);
const juce::Colour well   (0xff121315);
const juce::Colour line   (0xff2e3035);
const juce::Colour text   (0xffe6e2d8);
const juce::Colour muted  (0xff8e9097);
const juce::Colour faint  (0xff63666d);
const juce::Colour accent (0xffe8a33a);
const juce::Colour onAcc  (0xff1c1305);
const juce::Colour red    (0xffef7a6e);
const juce::Colour green  (0xff8fc779);
const juce::Colour cream  (0xffefe4c8);
const juce::Colour ink    (0xff2b2621);

inline juce::Font ui (float s, bool b = false)
{
   #if JUCE_MAC
    return juce::Font (juce::FontOptions ("Hiragino Sans", s, b ? juce::Font::bold : juce::Font::plain));
   #else
    return juce::Font (juce::FontOptions (s, b ? juce::Font::bold : juce::Font::plain));
   #endif
}
inline juce::Font mono (float s, bool b = false)
{
   #if JUCE_MAC
    return juce::Font (juce::FontOptions ("Menlo", s, b ? juce::Font::bold : juce::Font::plain));
   #else
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), s, b ? juce::Font::bold : juce::Font::plain));
   #endif
}

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel()
    {
        setColour (juce::TextButton::buttonColourId, panel);
        setColour (juce::TextButton::buttonOnColourId, accent);
        setColour (juce::TextButton::textColourOffId, text);
        setColour (juce::TextButton::textColourOnId, onAcc);
        setColour (juce::ComboBox::outlineColourId, line);
    }
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = b.getToggleState();
        auto col = b.findColour (on ? juce::TextButton::buttonOnColourId : juce::TextButton::buttonColourId);
        if (! on && (over || down)) col = col.brighter (0.12f);
        g.setColour (col); g.fillRoundedRectangle (r, 4.0f);
        if (! on) { g.setColour (line); g.drawRoundedRectangle (r, 4.0f, 1.0f); }
    }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return ui (juce::jmin (12.0f, h * 0.5f)); }
};
}

class MeterBridgeView : public juce::Component, private juce::Timer
{
public:
    ZoomButton zoom;
    explicit MeterBridgeView (MeterBridgeProcessor&);
    ~MeterBridgeView() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshTexts();
    bool ja() const { return proc.uiState.getProperty ("lang", "ja").toString() == "ja"; }
    juce::String tr (const char* j, const char* e) const { return juce::String::fromUTF8 (ja() ? j : e); }
    bool learn() const { return (bool) proc.uiState.getProperty ("learn", true); }
    int expIndex() const { return juce::jlimit (0, (int) experiments().size() - 1, (int) proc.uiState.getProperty ("exp", 0)); }
    float param (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void setParam (const char* id, float v) { if (auto* p = proc.apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); } }
    bool badgeActive (int n) const;

    void drawPanel (juce::Graphics&, juce::Rectangle<int>, const juce::String& title, int badge) const;
    void drawBadge (juce::Graphics&, juce::Point<float> c, int n, bool active) const;
    void drawVU (juce::Graphics&, juce::Rectangle<int>, double value, const juce::String& ch) const;
    void drawLoudness (juce::Graphics&, juce::Rectangle<int>) const;
    void drawStats (juce::Graphics&, juce::Rectangle<int>) const;
    void drawHistory (juce::Graphics&, juce::Rectangle<int>) const;
    void drawBars (juce::Graphics&, juce::Rectangle<int>) const;
    void drawCard (juce::Graphics&, juce::Rectangle<int>) const;
    juce::String nowText() const;

    MeterBridgeProcessor& proc;
    mtheme::LookAndFeel lnf;
    Snapshot s;
    // display ballistics for the fast bars: hold 1.5 s, then fall 12 dB/s
    double dPeak[2] { -200, -200 }, dTP[2] { -200, -200 }, hPeak[2] { -200, -200 }, hTP[2] { -200, -200 };
    double tPeak[2] { 0, 0 }, tTP[2] { 0, 0 };
    bool showAnswer = false;

    juce::TextButton ref18, ref14, ref20, targetBtn, resetBtn, learnBtn, langBtn;
    juce::TextButton playBtn, dawBtn, prevBtn, nextBtn, answerBtn;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeterBridgeView)
};

class MeterBridgeEditor : public ScalingEditor<MeterBridgeView, MeterBridgeProcessor>
{
public:
    explicit MeterBridgeEditor (MeterBridgeProcessor& p) : ScalingEditor (p, 1100, 640, "meterbridge.zoom") {}
};
