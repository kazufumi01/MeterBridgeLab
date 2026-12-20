#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "BridgeDSP.h"
#include "TestSignals.h"
#include "Missions.h"
#include "StemSynth.h"
#include "SampleSource.h"
#include "LabMission.h"
#include "MyMix.h"
#include "Targets.h"

namespace mid
{
static const char* vuRef  = "vuref";    // 0: −18, 1: −14, 2: −20 dBFS = 0 VU
static const char* target = "target";   // 0: −14 LUFS, 1: −16, 2: −23
static const char* source = "source";   // 0 Input, 1 Demo, 2 Sample
static const char* gain   = "gain";     // Input Gain, dB
static const char* tbasis = "tbasis";   // TARGET basis: 0 LUFS, 1 RMS (default since 1.1.10), 2 PEAK, 3 VU   (v1.1.5, appended)
static const char* tvalue = "tvalue";   // TARGET value in the basis unit, dB (default −18 = RMS −18; sessions from before 1.1.5 carry over their LUFS line)
}

inline double vuRefDb (int i)  { static const double v[] = { -18.0, -14.0, -20.0 }; return v[juce::jlimit (0, 2, i)]; }
inline double targetDb (int i) { static const double v[] = { -14.0, -16.0, -23.0 }; return v[juce::jlimit (0, 2, i)]; }
/** Average VU that "Suggest gain" aims at: the middle of the −3 … +1 VU working range. */
constexpr float kSuggestVu = -2.0f;
/** "Suggest gain" never lets the peak go above this (dBFS), whatever the TARGET basis: percussive material is limited by peak, not by VU. */
constexpr float kSuggestPeakCeil = -6.0f;
/** Normalisation of Sample material (gated RMS, dBFS): demo level rule = average RMS −18 dBFS or lower, with room for the +1 to +2 dB offset. */
constexpr float kSampleRmsDb = -21.0f;

// Everything the meter bridge draws, copied out under a lock 30× per second
struct Snapshot
{
    double peak[2] { -200, -200 }, tp[2] { -200, -200 }, rms[2] { -200, -200 }, ppm[2] { -200, -200 }, vu[2] { 0, 0 };
    double M = -200, S = -200, I = -200, LRA = 0, maxTP = -200, maxPeak = -200, maxM = -200, maxS = -200;
    std::vector<float> histS, histM;       // last 10 s, one point per 100 ms
    int burst = -1;
};

/** Scoring meter for gain staging: 100 ms blocks over a sliding window (3 s; with the Demo loop exactly one loop, so the
    reading does not drift with the arrangement).
    VU = mean needle value (dB re the VU reference), Peak / True peak = max, LUFS S = K-weighted mean.
    Silent blocks are skipped; valid once 30 blocks have been seen since the last reset. */
class ScoreMeter
{
public:
    struct Reading { float vu = -200, peak = -200, lufsS = -200, tp = -200, rms = -200; bool valid = false; };

    void prepare (double fs)
    {
        for (int c = 0; c < 2; ++c) { kw[c].prepare (fs); vu[c].prepare (fs); tp[c].reset(); }
        blockLen = std::max (1, (int) std::round (fs * 0.1));
        reset();
    }
    void reset()
    {
        for (int c = 0; c < 2; ++c) { kw[c].s1.reset(); kw[c].s2.reset(); tp[c].reset(); vu[c].x = vu[c].v = 0; }
        ring.fill ({}); filled = 0; pos = 0; acc = {}; count = 0;
        out = {}; publish();
    }
    void process (const float* L, const float* R, int n, double vuRef, bool countSilence = false)
    {
        const double refA = std::pow (10.0, vuRef / 20.0);
        for (int i = 0; i < n; ++i)
        {
            const double x[2] { L[i], R[i] };
            double e = 0, v = 0;
            for (int c = 0; c < 2; ++c)
            {
                acc.peak = std::max (acc.peak, std::abs (x[c]));
                acc.tp = std::max (acc.tp, tp[c].process (x[c]));
                vu[c].process (x[c]); v = std::max (v, vu[c].value());
                const double y = kw[c].process (x[c]); e += y * y;
            }
            acc.e += e; acc.vu += v / refA; acc.raw += x[0] * x[0] + x[1] * x[1];
            if (++count >= blockLen)
            {
                if (countSilence || acc.raw / count > 1.0e-9)   // skip silence (about −90 dBFS) unless it is part of the material (Demo loop)
                {
                    acc.e /= count; acc.vu /= count; acc.raw /= 2.0 * count;   // raw: mean power per channel
                    ring[(size_t) pos] = acc; pos = (pos + 1) % window; filled = std::min (window, filled + 1);
                    compute();
                }
                acc = {}; count = 0;
            }
        }
    }
    Reading read() const
    {
        Reading r; r.vu = a[0].load(); r.peak = a[1].load(); r.lufsS = a[2].load(); r.tp = a[3].load(); r.rms = a[4].load(); r.valid = aValid.load();
        return r;
    }

private:
public:
    static constexpr int kMaxBlocks = 64;
    void setWindow (int blocks) { blocks = juce::jlimit (10, kMaxBlocks, blocks); if (blocks != window) { window = blocks; reset(); } }
    int getWindow() const { return window; }
private:
    int window = 30;
    struct Block { double e = 0, vu = 0, peak = 0, tp = 0, raw = 0; };
    void compute()
    {
        double e = 0, v = 0, pk = 0, t = 0, rw = 0;
        for (int i = 0; i < filled; ++i) { const auto& b = ring[(size_t) i]; e += b.e; v += b.vu; rw += b.raw; pk = std::max (pk, b.peak); t = std::max (t, b.tp); }
        out.rms = rw > 0 ? (float) (10.0 * std::log10 (rw / filled)) : -200.0f;   // plain RMS (no weighting): 10 log10 of the mean power
        out.lufsS = (float) bridge::ldb (e / filled);
        out.vu = (float) bridge::toDb (v / filled);
        out.peak = (float) bridge::toDb (pk);
        out.tp = (float) bridge::toDb (t);
        out.valid = filled >= window;
        publish();
    }
    void publish() { a[0] = out.vu; a[1] = out.peak; a[2] = out.lufsS; a[3] = out.tp; a[4] = out.rms; aValid = out.valid; }
    bridge::KWeighting kw[2]; bridge::VU vu[2]; bridge::TruePeak tp[2];
    std::array<Block, kMaxBlocks> ring {}; int filled = 0, pos = 0, count = 0, blockLen = 4800;
    Block acc;
    Reading out;
    std::atomic<float> a[5] { { -200.0f }, { -200.0f }, { -200.0f }, { -200.0f }, { -200.0f } }; std::atomic<bool> aValid { false };
};

class MeterBridgeProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    MeterBridgeProcessor();
    ~MeterBridgeProcessor() override { stopTimer(); }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::ValueTree uiState { "UI" };

    // ---- My Mix / Lessons (jpk-lab-core MyMix.h). My Mix = the DAW input through Input Gain with the meter bridge: no problem, no judging.
    jpk::lab::Mode getMode() const { return modeA.load() == 0 ? jpk::lab::Mode::MyMix : jpk::lab::Mode::Lessons; }
    bool isMyMix() const { return modeA.load() == 0; }
    void setMode (jpk::lab::Mode m);                 // Lessons keep your Input Gain / VU reference and give them back
    std::vector<jpk::lab::GuideItem> guideItems() const;   // from the 3 s scoring meter (message thread)
    float suggestedGain() const;                     // Input Gain that brings the TARGET basis to its value, capped so Peak <= kSuggestPeakCeil (0.5 dB steps), or NaN

    // ---- TARGET line (display aid): basis (LUFS / RMS / PEAK / VU) and value
    int targetBasis() const { return (int) apvts.getRawParameterValue (mid::tbasis)->load(); }
    float targetValue() const { return apvts.getRawParameterValue (mid::tvalue)->load(); }
    void setTarget (int basis, float value);         // message thread

    void copySnapshot (Snapshot& s) { const juce::SpinLock::ScopedLockType l (snapLock); s = snap; }
    void requestReset() { resetRequested = true; }
    void pumpForSnapshot() { timerCallback(); }   // tests: no message loop

    // missions (message thread). A new mission or problem puts Input Gain back to 0 dB.
    int getMission() const { return challenge.mission; }
    void setMission (int idx);
    void newChallenge();
    void retry();
    const ms10::Challenge& getChallenge() const { return challenge; }
    jpk::lab::ScoreResult currentScore() const;            // gain missions
    jpk::lab::Progress& getProgress() { return progress; }
    jpk::lab::HintLadder hints;
    bool revealed = false;
    int quizChoice = -1;                                    // quiz: chosen option

    bool isLiveScore() const { return (bool) uiState.getProperty ("liveScore", false); }
    void setLiveScore (bool b) { uiState.setProperty ("liveScore", b, nullptr); }
    jpk::lab::ScoreResult judged;
    bool hasJudged = false, judgedStale = false;
    double judgePendingAt = 0.0, lastToolChange = 0.0;

    ScoreMeter::Reading problemReading() const { return preMeter.read(); }   // before Input Gain
    ScoreMeter::Reading yourReading() const { return postMeter.read(); }     // after Input Gain
    static float metricValue (const ScoreMeter::Reading& r, ms10::Metric k);
    /** Input Gain that puts the mission's metric on target (from the pre-gain reading), or NaN. */
    float neededGain() const;
    /** Length of the scoring window in seconds (judging waits this long after the last change). */
    double scoreWindowSec() const { return 0.1 * postMeter.getWindow(); }

    // transport for the built-in material (test signals / Demo / Sample): starts stopped; when stopped the DAW input passes
    bool isPlaying() const { return playing.load(); }
    // AUTO: when the DAW starts playing, the built-in material stops and the source goes to the DAW input (TRACK).
    // The host play state comes from AudioPlayHead::getPosition()->getIsPlaying(). Not verified in a DAW yet.
    bool isAutoSource() const { return autoSrc.load(); }
    void setAutoSource (bool a) { autoSrc = a; uiState.setProperty ("autoSrc", a, nullptr); }
    bool isHostPlaying() const { return hostPlaying.load(); }
    void setPlaying (bool p) { if (p && ! playing.load()) restartSource = true; playing = p; }
    /** True when the mission's material comes from inside the plug-in (test signal, Demo or Sample). */
    bool internalSource() const;

    bool isJapanese() const { return (bool) uiState.getProperty ("ja", true); }
    void setJapanese (bool ja) { uiState.setProperty ("ja", ja, nullptr); }
    int getLevel() const { return jpk::lab::clampLevel ((int) uiState.getProperty ("level", 0)); }
    void setLevel (int l) { uiState.setProperty ("level", jpk::lab::clampLevel (l), nullptr); }

    jpk::SampleSource& getSamples() { return samples; }
    bool loadSample (const juce::File& f);

private:
    void timerCallback() override;
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void publishChallenge();
    void resetGain();
    void renderInternal (juce::AudioBuffer<float>& b, int n, const ms10::Challenge& c);
    void resetBridge();
    void migrateTarget (bool stateHasValue);
    int lastTargetIdx = 0;
    std::atomic<int> modeA { 0 };

    double sr = 48000;
    ms10::Challenge challenge;
    std::atomic<int> challengeVersion { 0 };
    int appliedVersion = -1;
    ms10::Challenge audioChallenge, liveChallenge;
    juce::SpinLock challengeLock;

    TestSignals signals;
    StemSynth stems;
    jpk::SampleSource samples;
    ScoreMeter preMeter, postMeter;
    std::atomic<bool> playing { false }, restartSource { false }, scoreResetPending { false };
    std::atomic<bool> autoSrc { true }, hostPlaying { false }, hostWasPlaying { false }, autoSwitchPending { false };
    float fade = 0.0f, curGain = 1.0f;
    juce::AudioBuffer<float> tmp;

    bridge::KWeighting kw[2]; bridge::TruePeak tpd[2]; bridge::VU vu[2]; bridge::PPM ppm[2]; bridge::SlidingRMS rms[2];
    double blockSum = 0; int blockCount = 0, blockLen = 4800;

    // audio thread → timer
    std::atomic<float> aPeak[2], aTP[2], aRMS[2], aPPM[2], aVU[2];
    juce::AbstractFifo blockFifo { 1024 }; std::vector<double> blockBuf = std::vector<double> (1024, 0.0);
    std::atomic<bool> resetRequested { false }, audioReset { false };
    std::atomic<int> burstNow { -1 };

    // timer side
    bridge::Loudness loud;
    std::vector<float> histS, histM;
    juce::SpinLock snapLock; Snapshot snap;
    jpk::lab::Progress progress { uiState, "MSN010" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeterBridgeProcessor)
};
