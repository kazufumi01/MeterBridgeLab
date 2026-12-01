#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout MeterBridgeProcessor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { mid::vuRef, 1 }, "VU reference", StringArray { "-18 dBFS", "-14 dBFS", "-20 dBFS" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { mid::target, 1 }, "Target", StringArray { "-14 LUFS", "-16 LUFS", "-23 LUFS" }, 0));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { mid::test, 1 }, "Test signal", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { mid::signal, 1 }, "Signal",
                                                   StringArray { "Sine 1 kHz", "Tone bursts", "Pink noise", "Beat", "Inter-sample peak" }, 0));
    return l;
}

MeterBridgeProcessor::MeterBridgeProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MeterBridge", layout())
{
    for (int c = 0; c < 2; ++c) { aPeak[c] = 0; aTP[c] = 0; aRMS[c] = 0; aPPM[c] = 0; aVU[c] = 0; }
    const bool ja = juce::SystemStats::getUserLanguage().startsWithIgnoreCase ("ja")
                 || juce::SystemStats::getDisplayLanguage().startsWithIgnoreCase ("ja");
    uiState.setProperty ("lang", ja ? "ja" : "en", nullptr);
    uiState.setProperty ("learn", true, nullptr);
    uiState.setProperty ("exp", 0, nullptr);
    histS.assign (100, -200.0f); histM.assign (100, -200.0f);
    startTimerHz (30);
}

bool MeterBridgeProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return l.getMainInputChannelSet() == out;
}

void MeterBridgeProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    signals.prepare (sr);
    for (int c = 0; c < 2; ++c) { kw[c].prepare (sr); tpd[c].reset(); vu[c].prepare (sr); ppm[c].prepare (sr); rms[c].prepare (sr); }
    blockLen = (int) std::round (sr * 0.1); blockSum = 0; blockCount = 0;
    resetRequested = true;
}

void MeterBridgeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int N = buffer.getNumSamples();
    const int C = std::min (2, getTotalNumInputChannels());
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, N);

    // Learn mode: the test signal replaces the input (and is what you hear)
    const bool test = apvts.getRawParameterValue (mid::test)->load() > 0.5f;
    const int sig = (int) apvts.getRawParameterValue (mid::signal)->load();
    if (test)
    {
        if (! lastTest || sig != lastSignal) { signals.reset(); audioReset = true; }
        signals.fill (sig, buffer);
        burstNow = sig == TestSignals::Burst ? signals.currentBurst() : -1;
    }
    else if (lastTest) audioReset = true;
    lastTest = test; lastSignal = sig;

    if (audioReset.exchange (false))
    {
        for (int c = 0; c < 2; ++c) { kw[c].prepare (sr); tpd[c].reset(); vu[c].prepare (sr); ppm[c].prepare (sr); rms[c].prepare (sr); }
        blockSum = 0; blockCount = 0;
        resetRequested = true;
    }

    float pk[2] { 0, 0 }, tp[2] { 0, 0 };
    for (int i = 0; i < N; ++i)
    {
        double e = 0;
        for (int c = 0; c < C; ++c)
        {
            const double x = buffer.getSample (c, i);
            pk[c] = std::max (pk[c], (float) std::abs (x));
            tp[c] = std::max (tp[c], (float) tpd[c].process (x));
            vu[c].process (x); ppm[c].process (x); rms[c].process (x);
            const double y = kw[c].process (x); e += y * y;
        }
        if (C == 1) e *= 2.0;              // mono plays from both speakers
        blockSum += e;
        if (++blockCount >= blockLen)
        {
            if (blockFifo.getFreeSpace() > 0)
            {
                int s1, n1, s2, n2; blockFifo.prepareToWrite (1, s1, n1, s2, n2);
                if (n1 > 0) blockBuf[(size_t) s1] = blockSum / blockCount;
                blockFifo.finishedWrite (n1);
            }
            blockSum = 0; blockCount = 0;
        }
    }
    for (int c = 0; c < 2; ++c)
    {
        const int s = std::min (c, C - 1);
        auto maxInto = [] (std::atomic<float>& a, float v) { float o = a.load(); while (v > o && ! a.compare_exchange_weak (o, v)) {} };
        maxInto (aPeak[c], pk[s]); maxInto (aTP[c], tp[s]);
        aRMS[c] = (float) rms[s].meanSquare(); aPPM[c] = (float) ppm[s].env; aVU[c] = (float) vu[s].value();
    }
}

void MeterBridgeProcessor::timerCallback()
{
    if (resetRequested.exchange (false))
    {
        loud.reset(); std::fill (histS.begin(), histS.end(), -200.0f); std::fill (histM.begin(), histM.end(), -200.0f);
        const juce::SpinLock::ScopedLockType l (snapLock);
        snap.maxTP = snap.maxPeak = -200;
    }
    // loudness blocks
    const int ready = blockFifo.getNumReady();
    if (ready > 0)
    {
        int s1, n1, s2, n2; blockFifo.prepareToRead (ready, s1, n1, s2, n2);
        auto take = [this] (int s, int n) { for (int i = 0; i < n; ++i)
        {
            loud.push (blockBuf[(size_t) (s + i)]);
            histS.erase (histS.begin()); histS.push_back ((float) loud.S);
            histM.erase (histM.begin()); histM.push_back ((float) loud.M);
        } };
        take (s1, n1); take (s2, n2);
        blockFifo.finishedRead (n1 + n2);
    }

    const double ref = vuRefDb ((int) apvts.getRawParameterValue (mid::vuRef)->load());
    const juce::SpinLock::ScopedLockType l (snapLock);
    for (int c = 0; c < 2; ++c)
    {
        snap.peak[c] = meter::toDb (aPeak[c].exchange (0.0f));
        snap.tp[c]   = meter::toDb (aTP[c].exchange (0.0f));
        snap.rms[c]  = aRMS[c] > 0 ? 10.0 * std::log10 ((double) aRMS[c]) : -200.0;
        snap.ppm[c]  = meter::toDb (aPPM[c]);
        snap.vu[c]   = aVU[c] / std::pow (10.0, ref / 20.0);           // 1.0 = 0 VU
        snap.maxTP   = std::max (snap.maxTP, snap.tp[c]);
        snap.maxPeak = std::max (snap.maxPeak, snap.peak[c]);
    }
    snap.M = loud.M; snap.S = loud.S; snap.I = loud.I; snap.LRA = loud.LRA; snap.maxM = loud.maxM; snap.maxS = loud.maxS;
    snap.histS = histS; snap.histM = histM;
    snap.burst = burstNow.load();
}

void MeterBridgeProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::ValueTree root ("MeterBridgeState");
    root.addChild (apvts.copyState(), -1, nullptr);
    root.addChild (uiState.createCopy(), -1, nullptr);
    if (auto xml = root.createXml()) copyXmlToBinary (*xml, dest);
}

void MeterBridgeProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto root = juce::ValueTree::fromXml (*xml);
        auto p = root.getChildWithName (apvts.state.getType());
        if (p.isValid()) apvts.replaceState (p);
        auto u = root.getChildWithName ("UI");
        if (u.isValid()) uiState.copyPropertiesAndChildrenFrom (u, nullptr);
    }
}

juce::AudioProcessorEditor* MeterBridgeProcessor::createEditor() { return new MeterBridgeEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MeterBridgeProcessor(); }
