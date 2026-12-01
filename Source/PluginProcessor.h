#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "MeterDSP.h"
#include "TestSignals.h"

namespace mid
{
static const char* vuRef  = "vuref";    // 0: −18, 1: −14, 2: −20 dBFS = 0 VU
static const char* target = "target";   // 0: −14 LUFS, 1: −16, 2: −23
static const char* test   = "test";
static const char* signal = "signal";
}

inline double vuRefDb (int i)  { static const double v[] = { -18.0, -14.0, -20.0 }; return v[juce::jlimit (0, 2, i)]; }
inline double targetDb (int i) { static const double v[] = { -14.0, -16.0, -23.0 }; return v[juce::jlimit (0, 2, i)]; }

// Everything the editor draws, copied out under a lock 30× per second
struct Snapshot
{
    double peak[2] { -200, -200 }, tp[2] { -200, -200 }, rms[2] { -200, -200 }, ppm[2] { -200, -200 }, vu[2] { 0, 0 };
    double M = -200, S = -200, I = -200, LRA = 0, maxTP = -200, maxPeak = -200, maxM = -200, maxS = -200;
    std::vector<float> histS, histM;       // last 10 s, one point per 100 ms
    int burst = -1;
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
    const juce::String getName() const override { return "Meter Bridge Lab"; }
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

    void copySnapshot (Snapshot& s) { const juce::SpinLock::ScopedLockType l (snapLock); s = snap; }
    void requestReset() { resetRequested = true; }

private:
    void timerCallback() override;
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();

    double sr = 48000;
    TestSignals signals; int lastSignal = -1; bool lastTest = false;
    meter::KWeighting kw[2]; meter::TruePeak tpd[2]; meter::VU vu[2]; meter::PPM ppm[2]; meter::SlidingRMS rms[2];
    double blockSum = 0; int blockCount = 0, blockLen = 4800;

    // audio thread → timer
    std::atomic<float> aPeak[2], aTP[2], aRMS[2], aPPM[2], aVU[2];
    juce::AbstractFifo blockFifo { 1024 }; std::vector<double> blockBuf = std::vector<double> (1024, 0.0);
    std::atomic<bool> resetRequested { false }, audioReset { false };
    std::atomic<int> burstNow { -1 };

    // timer side
    meter::Loudness loud;
    std::vector<float> histS, histM;
    juce::SpinLock snapLock; Snapshot snap;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeterBridgeProcessor)
};
