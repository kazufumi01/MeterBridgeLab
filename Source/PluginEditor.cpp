#include "PluginEditor.h"

using namespace mtheme;

static juce::String minus() { return juce::String::fromUTF8 ("\xe2\x88\x92"); }
static juce::String num (double v, int d = 1, bool plus = false)
{
    if (v <= -150) return juce::String::fromUTF8 ("\xe2\x80\x94");
    const double r = std::round (v * std::pow (10, d)) / std::pow (10, d);
    return (r < 0 ? minus() : (plus && r > 0 ? "+" : "")) + juce::String (std::abs (r), d);
}

// Layout (1100 × 640)
static const juce::Rectangle<int> rVU1 { 12, 56, 236, 196 }, rVU2 { 256, 56, 236, 196 }, rLoud { 500, 56, 300, 196 },
                                  rStats { 808, 56, 280, 196 }, rHist { 12, 262, 580, 160 }, rBars { 604, 262, 484, 160 },
                                  rCard { 12, 432, 1076, 196 };

MeterBridgeView::MeterBridgeView (MeterBridgeProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);
    ref18.onClick = [this] { setParam (mid::vuRef, 0); };
    ref14.onClick = [this] { setParam (mid::vuRef, 1); };
    ref20.onClick = [this] { setParam (mid::vuRef, 2); };
    targetBtn.onClick = [this] { setParam (mid::target, (float) (((int) param (mid::target) + 1) % 3)); };
    resetBtn.onClick = [this] { proc.requestReset(); for (int c = 0; c < 2; ++c) hPeak[c] = hTP[c] = dPeak[c] = dTP[c] = -200; };
    learnBtn.onClick = [this] { proc.uiState.setProperty ("learn", ! learn(), nullptr); if (! learn()) setParam (mid::test, 0); };
    langBtn.onClick  = [this] { proc.uiState.setProperty ("lang", ja() ? "en" : "ja", nullptr); };
    playBtn.onClick  = [this]
    {
        setParam (mid::signal, (float) experiments()[(size_t) expIndex()].signal);
        setParam (mid::test, 1); proc.requestReset();
    };
    dawBtn.onClick   = [this] { setParam (mid::test, 0); proc.requestReset(); };
    auto go = [this] (int d)
    {
        const int n = juce::jlimit (0, (int) experiments().size() - 1, expIndex() + d);
        proc.uiState.setProperty ("exp", n, nullptr); showAnswer = false;
        if (param (mid::test) > 0.5f) { setParam (mid::signal, (float) experiments()[(size_t) n].signal); proc.requestReset(); }
    };
    prevBtn.onClick = [go] { go (-1); };
    nextBtn.onClick = [go] { go (1); };
    answerBtn.onClick = [this] { showAnswer = ! showAnswer; };
    playBtn.setColour (juce::TextButton::buttonColourId, accent.withAlpha (0.9f));
    playBtn.setColour (juce::TextButton::textColourOffId, onAcc);
    for (auto* b : { &ref18, &ref14, &ref20, &targetBtn, &resetBtn, &learnBtn, &langBtn, &playBtn, &dawBtn, &prevBtn, &nextBtn, &answerBtn })
        addAndMakeVisible (*b);
    addAndMakeVisible (zoom);
    setSize (1100, 640);
    refreshTexts();
    startTimerHz (30);
}

MeterBridgeView::~MeterBridgeView() { setLookAndFeel (nullptr); }

void MeterBridgeView::refreshTexts()
{
    const int ref = (int) param (mid::vuRef);
    ref18.setButtonText (minus() + "18"); ref14.setButtonText (minus() + "14"); ref20.setButtonText (minus() + "20");
    ref18.setToggleState (ref == 0, juce::dontSendNotification);
    ref14.setToggleState (ref == 1, juce::dontSendNotification);
    ref20.setToggleState (ref == 2, juce::dontSendNotification);
    targetBtn.setButtonText ("Target " + num (targetDb ((int) param (mid::target)), 0) + " LUFS  " + juce::String::fromUTF8 ("\xc2\xb7") + "  " + minus() + "1 dBTP");
    resetBtn.setButtonText (juce::String ("Reset"));
    learnBtn.setButtonText ("Learn"); learnBtn.setToggleState (learn(), juce::dontSendNotification);
    langBtn.setButtonText (ja() ? "EN" : juce::String::fromUTF8 ("日本語"));
    const bool testing = param (mid::test) > 0.5f;
    const bool expSig = testing && (int) param (mid::signal) == experiments()[(size_t) expIndex()].signal;
    playBtn.setButtonText (expSig ? tr ("テスト信号を再生中", "Test signal playing") : tr ("テスト信号を流す", "Play test signal"));
    dawBtn.setButtonText (tr ("DAWの音に戻す", "Back to DAW audio"));
    dawBtn.setToggleState (! testing, juce::dontSendNotification);
    prevBtn.setButtonText (tr ("前へ", "Back"));
    nextBtn.setButtonText (tr ("次の実験", "Next"));
    answerBtn.setButtonText (showAnswer ? tr ("予想に戻る", "Hide answer") : tr ("答えを見る", "Show answer"));
    for (auto* b : { &playBtn, &dawBtn, &prevBtn, &nextBtn, &answerBtn }) b->setVisible (learn());
}

void MeterBridgeView::resized()
{
    zoom.setBounds (176, 12, 46, 20);
    ref18.setBounds (300, 10, 44, 24); ref14.setBounds (346, 10, 44, 24); ref20.setBounds (392, 10, 44, 24);
    targetBtn.setBounds (470, 10, 220, 24);
    resetBtn.setBounds (880, 10, 70, 24);
    learnBtn.setBounds (956, 10, 62, 24);
    langBtn.setBounds (1024, 10, 64, 24);
    const int by = rCard.getBottom() - 34;
    playBtn.setBounds (rCard.getX() + 14, by, 150, 24);
    dawBtn.setBounds (rCard.getX() + 170, by, 130, 24);
    prevBtn.setBounds (rCard.getRight() - 166, by, 60, 24);
    nextBtn.setBounds (rCard.getRight() - 100, by, 86, 24);
    answerBtn.setBounds (rCard.getX() + 520, by, 110, 24);
}

bool MeterBridgeView::badgeActive (int n) const
{
    if (! learn()) return false;
    const auto& b = experiments()[(size_t) expIndex()].badges;
    return std::find (b.begin(), b.end(), n) != b.end();
}

void MeterBridgeView::timerCallback()
{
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
    refreshTexts();
    repaint();
}

// ---------------------------------------------------------------------------
void MeterBridgeView::drawBadge (juce::Graphics& g, juce::Point<float> c, int n, bool active) const
{
    const float r = 8.0f;
    if (active) { g.setColour (accent); g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r); g.setColour (onAcc); }
    else { g.setColour (accent.withAlpha (0.55f)); g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 1.2f); }
    g.setFont (mono (10.0f, true));
    g.drawText (juce::String (n), juce::Rectangle<float> (c.x - r, c.y - r, 2 * r, 2 * r), juce::Justification::centred);
}

void MeterBridgeView::drawPanel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title, int badge) const
{
    g.setColour (panel); g.fillRoundedRectangle (r.toFloat(), 6.0f);
    g.setColour (badge > 0 && badgeActive (badge) ? accent.withAlpha (0.6f) : line);
    g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 6.0f, 1.0f);
    int x = r.getX() + 12;
    if (badge > 0 && learn()) { drawBadge (g, { (float) x + 7, (float) r.getY() + 15 }, badge, badgeActive (badge)); x += 22; }
    g.setColour (muted); g.setFont (mono (10.0f, true));
    g.drawText (title, x, r.getY() + 7, r.getWidth() - 24, 16, juce::Justification::centredLeft);
}

void MeterBridgeView::drawVU (juce::Graphics& g, juce::Rectangle<int> r, double v, const juce::String& ch) const
{
    g.setColour (panel); g.fillRoundedRectangle (r.toFloat(), 6.0f);
    g.setColour (badgeActive (1) ? accent.withAlpha (0.6f) : line); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 6.0f, 1.0f);
    auto face = r.reduced (10).toFloat();
    g.setColour (cream); g.fillRoundedRectangle (face, 4.0f);
    g.setColour (juce::Colour (0x22000000)); g.drawRoundedRectangle (face, 4.0f, 1.0f);

    const float R = std::min (face.getWidth() * 0.45f / std::sin (0.83f), face.getHeight() - 44.0f), R2 = R - 18;
    const juce::Point<float> pivot (face.getCentreX(), face.getY() + 26 + R);
    auto angOf = [] (double pct) { return (float) juce::jmap (juce::jlimit (0.0, 145.0, pct), 0.0, 141.25, -0.83, 0.83); };
    auto pct = [] (double db) { return 100.0 * std::pow (10.0, db / 20.0); };
    auto pt = [&] (float a, float rad) { return juce::Point<float> (pivot.x + rad * std::sin (a), pivot.y - rad * std::cos (a)); };

    // red zone 0..+3
    {
        juce::Path arc; arc.addCentredArc (pivot.x, pivot.y, R - 4, R - 4, 0, angOf (pct (0)), angOf (pct (3)), true);
        g.setColour (juce::Colour (0xffc8473c)); g.strokePath (arc, juce::PathStrokeType (5.0f));
        juce::Path arc2; arc2.addCentredArc (pivot.x, pivot.y, R - 4, R - 4, 0, angOf (pct (-20)), angOf (pct (0)), true);
        g.setColour (ink); g.strokePath (arc2, juce::PathStrokeType (1.2f));
    }
    g.setFont (mono (9.5f, true));
    for (int db : { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 })
    {
        const float a = angOf (pct (db));
        g.setColour (db > 0 ? juce::Colour (0xffc8473c) : ink);
        g.drawLine ({ pt (a, R - 8), pt (a, R) }, 1.4f);
        const juce::String t = db > 0 ? "+" + juce::String (db) : db == 0 ? "0" : juce::String (std::abs (db));
        const auto c = pt (a, R2 - 2);
        g.drawText (t, juce::Rectangle<float> (c.x - 14, c.y - 6, 28, 12), juce::Justification::centred);
    }
    g.setColour (ink.withAlpha (0.8f)); g.setFont (ui (15.0f, true));
    g.drawText ("VU", juce::Rectangle<float> (face.getX(), pivot.y - R * 0.5f, face.getWidth(), 20), juce::Justification::centred);
    g.setFont (mono (10.0f)); g.setColour (ink.withAlpha (0.55f));
    g.drawText (ch, face.reduced (8, 6), juce::Justification::topLeft);

    // needle (clipped to the face)
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (face.toNearestInt());
        const float a = angOf (100.0 * v);
        g.setColour (juce::Colour (0xff1b1b1b)); g.drawLine ({ pivot, pt (a, R + 2) }, 1.6f);
        g.fillEllipse (pivot.x - 6, pivot.y - 6, 12, 12);
    }
    // readout
    g.setColour (ink.withAlpha (0.7f)); g.setFont (mono (10.0f));
    const double db = v > 1e-6 ? 20.0 * std::log10 (v) : -200;
    g.drawText ((db < -40 ? juce::String::fromUTF8 ("\xe2\x80\x94") : num (db, 1, true)) + " VU", face.reduced (8, 6), juce::Justification::bottomRight);
}

void MeterBridgeView::drawLoudness (juce::Graphics& g, juce::Rectangle<int> r) const
{
    drawPanel (g, r, "LOUDNESS  (LUFS)", 3);
    const double tgt = targetDb ((int) param (mid::target));
    auto a = r.reduced (14, 10).withTrimmedTop (22);
    g.setColour (text); g.setFont (mono (40.0f, true));
    g.drawText (num (s.I), a.getX(), a.getY(), 170, 46, juce::Justification::centredLeft);
    g.setColour (muted); g.setFont (ui (10.5f));
    g.drawText ("Integrated", a.getX() + 2, a.getY() + 46, 120, 14, juce::Justification::centredLeft);
    if (s.I > -150)
    {
        const double d = s.I - tgt;
        g.setColour (std::abs (d) <= 1.0 ? green : accent); g.setFont (mono (11.0f, true));
        g.drawText (num (d, 1, true) + " LU", a.getX() + 172, a.getY() + 8, 90, 16, juce::Justification::centredLeft);
        g.setColour (faint); g.setFont (ui (9.5f));
        g.drawText (juce::String ("vs target"), a.getX() + 172, a.getY() + 24, 100, 14, juce::Justification::centredLeft);
    }
    // S and M with a strip −40 … 0 LUFS
    int y = a.getY() + 72;
    const std::pair<const char*, double> rows[] = { { "S  3 s", s.S }, { "M  400 ms", s.M } };
    for (auto& row : rows)
    {
        g.setColour (muted); g.setFont (mono (10.0f));
        g.drawText (row.first, a.getX(), y, 80, 14, juce::Justification::centredLeft);
        g.setColour (text); g.setFont (mono (13.0f, true));
        g.drawText (num (row.second), a.getRight() - 60, y - 2, 60, 18, juce::Justification::centredRight);
        auto bar = juce::Rectangle<float> ((float) a.getX(), (float) y + 18, (float) a.getWidth() - 4, 6);
        g.setColour (well); g.fillRoundedRectangle (bar, 2.0f);
        const float f = (float) juce::jlimit (0.0, 1.0, (row.second + 40.0) / 40.0);
        g.setColour (accent.withAlpha (0.85f)); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * f), 2.0f);
        const float tx = bar.getX() + bar.getWidth() * (float) ((tgt + 40.0) / 40.0);
        g.setColour (text.withAlpha (0.8f)); g.drawLine (tx, bar.getY() - 2, tx, bar.getBottom() + 2, 1.2f);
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
    struct Cell { const char* name; juce::String value; juce::String unit; int badge; juce::Colour col; const char* noteJa; const char* noteEn; };
    const Cell cells[] = {
        { "TRUE PEAK max", num (s.maxTP), "dBTP", 2, s.maxTP > -1.0 ? red : text, "−1 dBTP を超えると赤", "red above −1 dBTP" },
        { "LRA", s.LRA > 0 ? num (s.LRA) : juce::String::fromUTF8 ("\xe2\x80\x94"), "LU", 3, text, "S の 10〜95 % の幅", "spread of S, 10–95 %" },
        { "PLR", num (plr), "dB", 4, text, "TP max − I", "TP max − I" },
        { "CREST", num (crest), "dB", 4, text, "Peak − RMS", "Peak − RMS" } };
    const int cw = (r.getWidth() - 28) / 2, ch = 76;
    for (int i = 0; i < 4; ++i)
    {
        const auto& c = cells[i];
        auto cell = juce::Rectangle<int> (r.getX() + 10 + (i % 2) * (cw + 8), r.getY() + 32 + (i / 2) * (ch + 8), cw, ch);
        g.setColour (well); g.fillRoundedRectangle (cell.toFloat(), 4.0f);
        int x = cell.getX() + 8;
        if (learn()) { drawBadge (g, { (float) x + 6, (float) cell.getY() + 13 }, c.badge, badgeActive (c.badge)); x += 18; }
        g.setColour (muted); g.setFont (mono (9.5f, true));
        g.drawText (c.name, x, cell.getY() + 5, cell.getWidth() - 20, 16, juce::Justification::centredLeft);
        g.setColour (c.col); g.setFont (mono (22.0f, true));
        g.drawText (c.value, cell.getX() + 8, cell.getY() + 24, cell.getWidth() - 50, 28, juce::Justification::centredLeft);
        g.setColour (muted); g.setFont (mono (10.0f));
        g.drawText (c.unit, cell.getRight() - 46, cell.getY() + 32, 40, 16, juce::Justification::centredRight);
        g.setColour (faint); g.setFont (ui (9.0f));
        g.drawText (tr (c.noteJa, c.noteEn), cell.getX() + 8, cell.getBottom() - 18, cell.getWidth() - 12, 14, juce::Justification::centredLeft);
    }
}

void MeterBridgeView::drawHistory (juce::Graphics& g, juce::Rectangle<int> r) const
{
    drawPanel (g, r, juce::String ("SHORT-TERM HISTORY  10 s"), 3);
    auto w = r.reduced (12, 10).withTrimmedTop (22).withTrimmedLeft (26).toFloat();
    g.setColour (well); g.fillRoundedRectangle (w, 4.0f);
    auto yOf = [&] (double l) { return juce::jmap ((float) juce::jlimit (-40.0, -4.0, l), -40.0f, -4.0f, w.getBottom() - 2, w.getY() + 2); };
    g.setFont (mono (9.0f));
    for (int l : { -36, -30, -24, -18, -12, -6 })
    {
        g.setColour (line.withAlpha (0.6f)); g.drawHorizontalLine ((int) yOf (l), w.getX(), w.getRight());
        g.setColour (faint); g.drawText (minus() + juce::String (-l), (int) w.getX() - 28, (int) yOf (l) - 6, 24, 12, juce::Justification::centredRight);
    }
    const double tgt = targetDb ((int) param (mid::target));
    {
        const float y = yOf (tgt), dash[] = { 5.0f, 4.0f };
        g.setColour (green.withAlpha (0.8f)); g.drawDashedLine ({ w.getX(), y, w.getRight(), y }, dash, 2, 1.2f);
        g.setFont (mono (9.5f)); g.drawText ("target " + num (tgt, 0), (int) w.getRight() - 90, (int) y - 14, 86, 12, juce::Justification::centredRight);
    }
    auto plot = [&] (const std::vector<float>& h, juce::Colour c, float th)
    {
        if (h.empty()) return;
        juce::Path p; bool on = false;
        for (size_t i = 0; i < h.size(); ++i)
        {
            if (h[i] < -150) { on = false; continue; }
            const float x = w.getX() + w.getWidth() * (float) i / (float) (h.size() - 1);
            if (! on) { p.startNewSubPath (x, yOf (h[i])); on = true; } else p.lineTo (x, yOf (h[i]));
        }
        g.setColour (c); g.strokePath (p, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    plot (s.histM, muted.withAlpha (0.45f), 1.0f);
    plot (s.histS, accent, 2.0f);
    g.setFont (mono (9.5f));
    g.setColour (accent); g.drawText ("S", (int) w.getX() + 8, (int) w.getY() + 4, 20, 12, juce::Justification::centredLeft);
    g.setColour (muted); g.drawText ("M", (int) w.getX() + 24, (int) w.getY() + 4, 20, 12, juce::Justification::centredLeft);
}

void MeterBridgeView::drawBars (juce::Graphics& g, juce::Rectangle<int> r) const
{
    drawPanel (g, r, juce::String ("LEVELS (dBFS)"), 2);
    const float x0 = (float) r.getX() + 150, x1 = (float) r.getRight() - 64;
    auto xOf = [&] (double db) { return juce::jmap ((float) juce::jlimit (-60.0, 3.0, db), -60.0f, 3.0f, x0, x1); };
    struct Row { const char* name; const char* subJa; const char* subEn; const double* v; const double* hold; bool red; };
    const Row rows[] = {
        { "PEAK", "サンプル値・瞬時", "sample, instant", dPeak, hPeak, true },
        { "TRUE PEAK", "4× オーバーサンプル", "4x oversampled", dTP, hTP, true },
        { "RMS", "300 ms 平均", "300 ms average", s.rms, nullptr, false },
        { "PPM (EBU)", "10 ms 立ち上がり・24 dB/2.8 s", "10 ms rise, 24 dB / 2.8 s fall", s.ppm, nullptr, false } };
    int y = r.getY() + 30;
    for (auto& row : rows)
    {
        g.setColour (text); g.setFont (mono (10.5f, true));
        g.drawText (row.name, r.getX() + 12, y, 130, 14, juce::Justification::centredLeft);
        g.setColour (faint); g.setFont (ui (9.0f));
        g.drawText (tr (row.subJa, row.subEn), r.getX() + 12, y + 13, 136, 12, juce::Justification::centredLeft);
        for (int c = 0; c < 2; ++c)
        {
            auto bar = juce::Rectangle<float> (x0, (float) y + 3 + c * 9, x1 - x0, 6);
            g.setColour (well); g.fillRoundedRectangle (bar, 2.0f);
            const double v = row.v[c];
            if (v > -60)
            {
                const float xv = xOf (v), xr = xOf (-1.0);
                g.setColour (accent.withAlpha (0.9f)); g.fillRoundedRectangle (bar.withRight (std::min (xv, xr)), 2.0f);
                if (xv > xr) { g.setColour (red); g.fillRect (bar.withLeft (xr).withRight (xv)); }
            }
            if (row.hold != nullptr && row.hold[c] > -60)
            {
                g.setColour (row.hold[c] > -1.0 ? red : text); const float hx = xOf (row.hold[c]);
                g.fillRect (hx - 1, bar.getY() - 1, 2.0f, bar.getHeight() + 2);
            }
        }
        const double shown = row.hold != nullptr ? std::max (row.hold[0], row.hold[1]) : std::max (row.v[0], row.v[1]);
        g.setColour (row.red && shown > -1.0 ? red : text); g.setFont (mono (12.0f, true));
        g.drawText (num (shown), (int) x1 + 6, y + 2, 52, 16, juce::Justification::centredRight);
        y += 28;
    }
    g.setFont (mono (8.5f)); g.setColour (faint);
    for (int db : { -60, -48, -36, -24, -18, -12, -6, 0 })
        g.drawText (db == 0 ? "0" : minus() + juce::String (-db), (int) xOf (db) - 14, y - 2, 28, 12, juce::Justification::centred);
}

juce::String MeterBridgeView::nowText() const
{
    const int f = experiments()[(size_t) expIndex()].show;
    juce::StringArray lines;
    auto vuDb = [] (double v) { return v > 1e-4 ? 20.0 * std::log10 (v) : -200.0; };
    const double peakNow = std::max (hPeak[0], hPeak[1]), rmsNow = std::max (s.rms[0], s.rms[1]);
    if (f & ShowVU)    lines.add ("VU          " + num (std::max (vuDb (s.vu[0]), vuDb (s.vu[1])), 1, true) + " VU");
    if (f & ShowPeak)  lines.add ("Peak        " + num (peakNow) + " dBFS");
    if (f & ShowTP)    lines.add ("True peak   " + num (std::max (hTP[0], hTP[1])) + " dBTP");
    if (f & ShowPPM)   lines.add ("PPM         " + num (std::max (s.ppm[0], s.ppm[1])) + " dBFS");
    if (f & ShowRMS)   lines.add ("RMS         " + num (rmsNow) + " dBFS");
    if (f & ShowM)     lines.add ("M           " + num (s.M) + " LUFS");
    if (f & ShowS)     lines.add ("S           " + num (s.S) + " LUFS");
    if (f & ShowI)     lines.add ("I           " + num (s.I) + " LUFS");
    if (f & ShowLRA)   lines.add ("LRA         " + num (s.LRA) + " LU");
    if (f & ShowPLR)   lines.add ("PLR         " + num ((s.I > -150 && s.maxTP > -150) ? s.maxTP - s.I : -200) + " dB");
    if (f & ShowCrest) lines.add ("Crest       " + num ((peakNow > -150 && rmsNow > -150) ? peakNow - rmsNow : -200) + " dB");
    if (s.burst >= 0)
    {
        static const char* b[] = { "5 ms", "10 ms", "50 ms", "300 ms", "1000 ms" };
        lines.add (tr ("いまのバースト  ", "Current burst  ") + b[s.burst]);
    }
    return lines.joinIntoString ("\n");
}

void MeterBridgeView::drawCard (juce::Graphics& g, juce::Rectangle<int> r) const
{
    if (! learn())
    {
        g.setColour (panel); g.fillRoundedRectangle (r.toFloat(), 6.0f);
        g.setColour (line); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 6.0f, 1.0f);
        g.setColour (muted); g.setFont (mono (10.0f, true));
        g.drawText (juce::String ("HOW TO READ"), r.getX() + 14, r.getY() + 10, 200, 14, juce::Justification::centredLeft);
        const char* gj[] = { "VU：300 ms の平均。耳で感じる「勢い」に近く、短いピークは映らない",
                             "Peak / True peak：瞬間の最大値。True peak はサンプルの間も含めた本当の山",
                             "LUFS：K 特性で重み付けした大きさ。M 400 ms、S 3 秒、I は全体",
                             "PLR：True peak − I。大きいほどアタックに余裕がある" };
        const char* ge[] = { "VU: a 300 ms average. Close to perceived drive; short peaks don't show",
                             "Peak / True peak: the instantaneous maximum; true peak includes what happens between samples",
                             "LUFS: K-weighted loudness. M is 400 ms, S is 3 s, I is the whole programme",
                             "PLR: true peak minus I. The bigger it is, the more room the attacks have" };
        for (int i = 0; i < 4; ++i)
        {
            const int y = r.getY() + 36 + i * 36;
            drawBadge (g, { (float) r.getX() + 24, (float) y + 9 }, i + 1, true);
            g.setColour (text); g.setFont (ui (12.5f));
            g.drawText (juce::String::fromUTF8 (ja() ? gj[i] : ge[i]), r.getX() + 42, y, r.getWidth() - 60, 18, juce::Justification::centredLeft);
        }
        return;
    }
    const auto& E = experiments(); const int i = expIndex(); const auto& e = E[(size_t) i];
    g.setColour (juce::Colour (0xff1d1b16)); g.fillRoundedRectangle (r.toFloat(), 6.0f);
    g.setColour (juce::Colour (0xff5a4620)); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 6.0f, 1.0f);

    auto left = juce::Rectangle<int> (r.getX() + 14, r.getY() + 10, 500, r.getHeight() - 52);
    g.setColour (accent); g.setFont (mono (10.0f, true));
    g.drawText (tr ("実験 ", "EXPERIMENT ") + juce::String (i + 1).paddedLeft ('0', 2) + " / " + juce::String ((int) E.size()).paddedLeft ('0', 2),
                left.getX(), left.getY(), 160, 14, juce::Justification::centredLeft);
    auto bar = juce::Rectangle<float> ((float) left.getX() + 150, (float) left.getY() + 6, 180, 3);
    g.setColour (juce::Colour (0xff2e2a20)); g.fillRoundedRectangle (bar, 1.5f);
    g.setColour (accent); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * (i + 1) / (float) E.size()), 1.5f);
    int bx = (int) bar.getRight() + 16;
    for (int b : e.badges) { drawBadge (g, { (float) bx, (float) left.getY() + 7 }, b, true); bx += 20; }

    g.setColour (text); g.setFont (ui (15.0f, true));
    g.drawText (juce::String::fromUTF8 (ja() ? e.titleJa : e.titleEn), left.getX(), left.getY() + 20, left.getWidth(), 22, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xffd2ccbf)); g.setFont (ui (12.0f));
    g.drawFittedText (juce::String::fromUTF8 (ja() ? e.textJa : e.textEn), left.getX(), left.getY() + 46, left.getWidth(), left.getHeight() - 46,
                      juce::Justification::topLeft, 5, 0.9f);

    // 予想 / answer
    auto pr = juce::Rectangle<int> (r.getX() + 530, r.getY() + 12, 290, r.getHeight() - 56);
    g.setColour (juce::Colour (0xff16150f)); g.fillRoundedRectangle (pr.toFloat(), 5.0f);
    g.setColour (showAnswer ? green : accent); g.setFont (mono (10.0f, true));
    g.drawText (showAnswer ? tr ("答え", "ANSWER") : tr ("予想", "PREDICT"), pr.getX() + 10, pr.getY() + 6, 100, 14, juce::Justification::centredLeft);
    g.setColour (text); g.setFont (ui (12.0f));
    g.drawFittedText (juce::String::fromUTF8 (showAnswer ? (ja() ? e.answerJa : e.answerEn) : (ja() ? e.predictJa : e.predictEn)),
                      pr.getX() + 10, pr.getY() + 24, pr.getWidth() - 20, pr.getHeight() - 30, juce::Justification::topLeft, 6, 0.9f);

    // 今 / now
    auto nr = juce::Rectangle<int> (r.getX() + 830, r.getY() + 12, r.getWidth() - 844, r.getHeight() - 56);
    g.setColour (juce::Colour (0xff16150f)); g.fillRoundedRectangle (nr.toFloat(), 5.0f);
    g.setColour (accent); g.setFont (mono (10.0f, true));
    g.drawText (tr ("今", "NOW"), nr.getX() + 10, nr.getY() + 6, 100, 14, juce::Justification::centredLeft);
    const bool testing = param (mid::test) > 0.5f;
    g.setColour (testing ? text : muted); g.setFont (mono (11.0f));
    g.drawFittedText (testing ? nowText() : tr ("「テスト信号を流す」で計測", "Press Play test signal") + juce::String ("\n\n") + nowText(),
                      nr.getX() + 10, nr.getY() + 24, nr.getWidth() - 16, nr.getHeight() - 28, juce::Justification::topLeft, 9, 1.0f);
}

void MeterBridgeView::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setColour (header); g.fillRect (0, 0, getWidth(), 44);
    g.setColour (line); g.drawHorizontalLine (44, 0, (float) getWidth());
    g.setColour (text); g.setFont (mono (14.0f, true));
    g.setFont (mono (12.5f, true));
    g.drawText ("METER BRIDGE LAB", 14, 6, 170, 20, juce::Justification::centredLeft);
    g.setColour (faint); g.setFont (ui (9.5f));
    g.drawText ("by Johan Plus Kei", 14, 24, 160, 14, juce::Justification::centredLeft);
    g.setColour (muted); g.setFont (mono (10.5f));
    g.drawText ("VU 0 =", 236, 10, 60, 24, juce::Justification::centredRight);
    g.drawText ("dBFS", 440, 10, 30, 24, juce::Justification::centredLeft);
    if (param (mid::test) > 0.5f)
    {
        static const char* names[] = { "SINE 1 kHz", "BURSTS", "PINK", "BEAT", "ISP" };
        g.setColour (accent); g.setFont (mono (10.5f, true));
        g.drawText (juce::String::fromUTF8 ("\xe2\x96\xb6 TEST  ") + names[juce::jlimit (0, 4, (int) param (mid::signal))], 700, 10, 170, 24, juce::Justification::centredLeft);
    }

    drawVU (g, rVU1, s.vu[0], "L");
    drawVU (g, rVU2, s.vu[1], "R");
    if (learn()) { drawBadge (g, { (float) rVU1.getX() + 20, (float) rVU1.getY() + 20 }, 1, badgeActive (1)); }
    drawLoudness (g, rLoud);
    drawStats (g, rStats);
    drawHistory (g, rHist);
    drawBars (g, rBars);
    drawCard (g, rCard);
}
