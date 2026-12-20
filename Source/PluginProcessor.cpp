#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout MeterBridgeProcessor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { mid::vuRef, 1 }, "VU reference", StringArray { "-18 dBFS", "-14 dBFS", "-20 dBFS" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { mid::target, 1 }, "Target", StringArray { "-14 LUFS", "-16 LUFS", "-23 LUFS" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { mid::source, 1 }, "Source", StringArray { "Input", "Demo", "Sample" }, 1));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { mid::gain, 1 }, "Input Gain", NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
                                                  AudioParameterFloatAttributes().withLabel ("dB")));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { mid::tbasis, 1 }, "Target basis", StringArray { "LUFS", "RMS", "PEAK", "VU" }, 1));   // new instances: RMS -18 (MIX START); saved sessions keep their own value
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { mid::tvalue, 1 }, "Target value", NormalisableRange<float> (-36.0f, 3.0f, 0.1f), -18.0f,
                                                  AudioParameterFloatAttributes().withLabel ("dB")));
    return l;
}

MeterBridgeProcessor::MeterBridgeProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MSN010", layout())
{
    for (int c = 0; c < 2; ++c) { aPeak[c] = 0; aTP[c] = 0; aRMS[c] = 0; aPPM[c] = 0; aVU[c] = 0; }
    const bool ja = juce::SystemStats::getUserLanguage().startsWithIgnoreCase ("ja")
                 || juce::SystemStats::getDisplayLanguage().startsWithIgnoreCase ("ja");
    uiState.setProperty ("ja", ja, nullptr);
    histS.assign (100, -200.0f); histM.assign (100, -200.0f);
    challenge = ms10::makeChallenge (0, 1);
    audioChallenge = liveChallenge = challenge;
    challengeVersion = 1;
    modeA = (int) jpk::lab::ModePrefs::startMode (wrapperType == wrapperType_Standalone);
    uiState.setProperty ("mode", modeA.load(), nullptr);
    startTimerHz (30);
}

bool MeterBridgeProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return l.getMainInputChannelSet() == out;
}

void MeterBridgeProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    signals.prepare (sr);
    stems.prepare (sr);
    preMeter.prepare (sr); postMeter.prepare (sr);
    tmp.setSize (2, std::max (16, samplesPerBlock));
    resetBridge();
    blockLen = (int) std::round (sr * 0.1);
    appliedVersion = -1;
    if (uiState.hasProperty ("sampleFile")) samples.load (juce::File (uiState.getProperty ("sampleFile").toString()), sr, nullptr, kSampleRmsDb);
}

void MeterBridgeProcessor::resetBridge()
{
    for (int c = 0; c < 2; ++c) { kw[c].prepare (sr); tpd[c].reset(); vu[c].prepare (sr); ppm[c].prepare (sr); rms[c].prepare (sr); }
    blockSum = 0; blockCount = 0;
    resetRequested = true;
}

//==============================================================================
void MeterBridgeProcessor::resetGain()
{
    if (auto* p = apvts.getParameter (mid::gain)) p->setValueNotifyingHost (p->getDefaultValue());
}

void MeterBridgeProcessor::publishChallenge()
{
    hints.reset(); revealed = false; quizChoice = -1;
    hasJudged = judgedStale = false; judgePendingAt = 0.0;
    resetGain();
    if (ms10::missionAt (challenge.mission).kind != ms10::Kind::Free)
        if (auto* p = apvts.getParameter (mid::vuRef)) p->setValueNotifyingHost (0.0f);   // lessons assume −18 dBFS = 0 VU
    { const juce::SpinLock::ScopedLockType sl (challengeLock); audioChallenge = challenge; }
    ++challengeVersion;
}

void MeterBridgeProcessor::setMission (int idx)
{
    uiState.setProperty ("mission", idx, nullptr);
    challenge = ms10::makeChallenge (idx, challenge.seed);
    publishChallenge();
}

void MeterBridgeProcessor::newChallenge()
{
    challenge = ms10::makeChallenge (challenge.mission, challenge.seed * 1103515245u + 12345u);
    publishChallenge();
}

void MeterBridgeProcessor::retry()
{
    hasJudged = judgedStale = false; judgePendingAt = 0.0; quizChoice = -1;
    resetGain();
    scoreResetPending = true;
}

bool MeterBridgeProcessor::loadSample (const juce::File& f)
{
    if (! samples.load (f, sr, nullptr, kSampleRmsDb)) return false;
    uiState.setProperty ("sampleFile", f.getFullPathName(), nullptr);
    scoreResetPending = true;
    return true;
}

static const std::initializer_list<const char*> kToolIds { mid::gain, mid::vuRef };

void MeterBridgeProcessor::setMode (jpk::lab::Mode m)
{
    if (m == getMode()) return;
    if (m == jpk::lab::Mode::Lessons)
    {
        jpk::lab::MyMixSnapshot::save (apvts, uiState, kToolIds);
        modeA = 1; uiState.setProperty ("mode", 1, nullptr);
        publishChallenge();
    }
    else
    {
        modeA = 0; uiState.setProperty ("mode", 0, nullptr);
        playing = false; hasJudged = judgedStale = false; judgePendingAt = 0.0; revealed = false; quizChoice = -1;
        if (! jpk::lab::MyMixSnapshot::restore (apvts, uiState)) resetGain();
        scoreResetPending = true;
    }
}

float MeterBridgeProcessor::suggestedGain() const
{
    const auto pre = preMeter.read();
    if (! isMyMix() || ! pre.valid || pre.vu < -150.0f || pre.peak < -150.0f) return std::numeric_limits<float>::quiet_NaN();
    // follow the TARGET basis chosen with SCENE / TARGET (LUFS S, RMS, PEAK, VU)
    const int b = targetBasis();
    const float cur = b == ms10::BLufs ? pre.lufsS : b == ms10::BRms ? pre.rms : b == ms10::BPeak ? pre.peak : pre.vu;
    if (cur < -150.0f) return std::numeric_limits<float>::quiet_NaN();
    float g = std::round ((targetValue() - cur) * 2.0f) * 0.5f;
    // never let the peak pass the ceiling (drums / percussive material): round the cap down so it stays below
    const float cap = std::floor ((kSuggestPeakCeil - pre.peak) * 2.0f) * 0.5f;
    g = std::min (g, cap);
    return juce::jlimit (-24.0f, 24.0f, g);
}

std::vector<jpk::lab::GuideItem> MeterBridgeProcessor::guideItems() const
{
    using jpk::lab::GuideItem; using jpk::lab::Lamp; using T = jpk::lab::Text;
    std::vector<GuideItem> g;
    const auto r = postMeter.read();
    const bool ok = r.valid && r.peak > -150.0f;
    auto num = [] (float v, const char* u) { return juce::String (v, 1) + " " + u; };
    {   // average level: 0 VU is the reference, −3 … +1 is the working range
        GuideItem it { T { "平均 VU", "Average VU" }, ok ? num (r.vu, "VU") : juce::String(), Lamp::Off, {} };
        if (ok) {
            if (r.vu > 3.0f)        { it.lamp = Lamp::Red;    it.reason = T { "平均が +3 VU を超えています。入力が熱すぎます", "Average is above +3 VU: far too hot" }; }
            else if (r.vu > 1.0f)   { it.lamp = Lamp::Yellow; it.reason = T { "平均が +1 VU を超えています。ゲインを下げる余地あり", "Average is above +1 VU: you can lower the gain" }; }
            else if (r.vu < -3.0f)  { it.lamp = Lamp::Yellow; it.reason = T { "平均が −3 VU 未満です。［SUGGEST］でターゲットに合わせられます（Peak −6 dBFS が上限）", "Average is below −3 VU: use SUGGEST to reach the target (Peak ceiling −6 dBFS)" }; }
            else                    { it.lamp = Lamp::Green; }
        }
        g.push_back (it);
    }
    {   // peak
        GuideItem it { T { "Peak 最大", "Peak max" }, ok ? num (r.peak, "dBFS") : juce::String(), Lamp::Off, {} };
        if (ok) {
            if (r.peak > -0.1f)      { it.lamp = Lamp::Red;    it.reason = T { "ピークが 0 dBFS に達しています。クリップしています", "Peak reaches 0 dBFS: clipping" }; }
            else if (r.peak > -6.0f) { it.lamp = Lamp::Yellow; it.reason = T { "ピークが −6 dBFS を超えています。後段の余白が少なめ", "Peak is above −6 dBFS: little headroom for later stages" }; }
            else                     { it.lamp = Lamp::Green; }
        }
        g.push_back (it);
    }
    {   // true peak
        GuideItem it { T { "True Peak 最大", "True peak max" }, ok ? num (r.tp, "dBTP") : juce::String(), Lamp::Off, {} };
        if (ok) {
            if (r.tp > -1.0f)  { it.lamp = Lamp::Red;   it.reason = T { "True Peak が −1 dBTP を超えています。変換でクリップする恐れ", "True peak is above −1 dBTP: may clip in conversion" }; }
            else               { it.lamp = Lamp::Green; }
        }
        g.push_back (it);
    }
    {   // the chosen TARGET line (value and difference only, no lamp)
        const int b = targetBasis(); const float t = targetValue();
        const float v = b == ms10::BLufs ? r.lufsS : b == ms10::BRms ? r.rms : b == ms10::BPeak ? r.peak : r.vu;
        const char* nj[] { "LUFS S（差）", "RMS（差）", "Peak（差）", "平均 VU（差）" };
        const char* ne[] { "LUFS S (diff)", "RMS (diff)", "Peak (diff)", "Average VU (diff)" };
        g.push_back ({ T { nj[b], ne[b] }, ok ? num (v, ms10::basisUnit (b)) + juce::String (" (") + juce::String (v - t, 1) + ")" : juce::String(), Lamp::Off, {} });
    }
    return g;
}

void MeterBridgeProcessor::setTarget (int basis, float value)
{
    basis = juce::jlimit (0, ms10::kNumBasis - 1, basis);
    if (auto* pb = apvts.getParameter (mid::tbasis)) { pb->beginChangeGesture(); pb->setValueNotifyingHost (pb->convertTo0to1 ((float) basis)); pb->endChangeGesture(); }
    if (auto* pv = apvts.getParameter (mid::tvalue)) { pv->beginChangeGesture(); pv->setValueNotifyingHost (pv->convertTo0to1 (ms10::clampTarget (basis, value))); pv->endChangeGesture(); }
}

/** Old sessions only know the "Target" choice (−14 / −16 / −23 LUFS): carry it over to the new basis / value pair. Also follows host changes of the old parameter. */
void MeterBridgeProcessor::migrateTarget (bool stateHasValue)
{
    const int idx = (int) apvts.getRawParameterValue (mid::target)->load();
    if (! stateHasValue) setTarget (ms10::BLufs, (float) targetDb (idx));
    lastTargetIdx = idx;
}

bool MeterBridgeProcessor::internalSource() const
{
    if (isMyMix()) return false;
    if (ms10::missionAt (challenge.mission).kind == ms10::Kind::Quiz) return true;
    return (int) apvts.getRawParameterValue (mid::source)->load() != 0;
}

float MeterBridgeProcessor::metricValue (const ScoreMeter::Reading& r, ms10::Metric k)
{
    switch (k)
    {
        case ms10::Metric::VU:       return r.vu;
        case ms10::Metric::Peak:     return r.peak;
        case ms10::Metric::LufsS:    return r.lufsS;
        case ms10::Metric::TruePeak: return r.tp;
    }
    return -200.0f;
}

float MeterBridgeProcessor::neededGain() const
{
    const auto& m = ms10::missionAt (challenge.mission);
    const auto pre = preMeter.read();
    if (m.kind != ms10::Kind::Gain || ! pre.valid) return std::numeric_limits<float>::quiet_NaN();
    return juce::jlimit (-24.0f, 24.0f, m.target - metricValue (pre, m.metric));
}

jpk::lab::ScoreResult MeterBridgeProcessor::currentScore() const
{
    const auto& m = ms10::missionAt (challenge.mission);
    if (m.kind != ms10::Kind::Gain) return {};
    const float k = m.fixedTolerance ? 1.0f : jpk::lab::toleranceScale (getLevel());
    const auto you = postMeter.read();
    jpk::lab::Criterion c { jpk::lab::Text { ms10::metricName (m.metric, true), ms10::metricName (m.metric, false) },
                            ms10::metricUnit (m.metric), m.target, metricValue (you, m.metric), m.tolerance * k };
    return jpk::lab::ScoreResult::from ({ c }, you.valid);
}

//==============================================================================
void MeterBridgeProcessor::renderInternal (juce::AudioBuffer<float>& b, int n, const ms10::Challenge& c)
{
    const auto& m = ms10::missionAt (c.mission);
    const int src = (int) apvts.getRawParameterValue (mid::source)->load();
    if (m.kind == ms10::Kind::Quiz) { signals.fill (m.signal, b); return; }
    if (src == 2) { samples.render (b, 2, n); return; }
    float* L = b.getWritePointer (0); float* R = b.getWritePointer (1);
    float l4[4], r4[4];
    // Demo levels leave headroom so that a hidden boost (up to +2 dB, see makeChallenge) keeps the peak under −6 dBFS and the RMS under −18 dBFS:
    // the whole beat = the four parts summed at −12 dB, a single part at −6 dB
    if (c.stem < 0 || c.stem > 3)
        for (int i = 0; i < n; ++i) { stems.getSampleFrame (i, l4, r4); L[i] = 0.25f * (l4[0] + l4[1] + l4[2] + l4[3]); R[i] = 0.25f * (r4[0] + r4[1] + r4[2] + r4[3]); }
    else
        for (int i = 0; i < n; ++i) { stems.getSampleFrame (i, l4, r4); L[i] = 0.5f * l4[c.stem]; R[i] = 0.5f * r4[c.stem]; }
    stems.advance (n);
}

void MeterBridgeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int N = buffer.getNumSamples();
    const int C = std::min (2, getTotalNumInputChannels());
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, N);
    if (buffer.getNumChannels() > 1 && C == 1) buffer.copyFrom (1, 0, buffer, 0, 0, N);   // mono in: play from both sides

    {   // host transport (AUTO): the rising edge asks the message thread to switch to TRACK
        bool hp = false;
        if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) hp = pos->getIsPlaying();
        hostPlaying = hp;
        if (hp && ! hostWasPlaying.load() && autoSrc.load()) autoSwitchPending = true;
        hostWasPlaying = hp;
    }
    const int v = challengeVersion.load();
    if (v != appliedVersion)
    {
        const juce::SpinLock::ScopedTryLockType sl (challengeLock);
        if (sl.isLocked())
        {
            liveChallenge = audioChallenge; appliedVersion = v;
            stems.setVariation ((int) (liveChallenge.seed % (uint32_t) StemSynth::kNumVariations));
            signals.reset(); stems.resetPosition();
            preMeter.reset(); postMeter.reset(); audioReset = true;
        }
    }
    if (scoreResetPending.exchange (false)) { preMeter.reset(); postMeter.reset(); }

    const bool myMix = modeA.load() == 0;
    const auto& m = myMix ? ms10::myMixDisplay() : ms10::missionAt (liveChallenge.mission);   // My Mix: free display set, DAW input only
    const bool gainMission = m.kind == ms10::Kind::Gain;
    const int src = myMix ? 0 : (int) apvts.getRawParameterValue (mid::source)->load();
    const bool internal = m.kind == ms10::Kind::Quiz || src != 0;
    if (restartSource.exchange (false)) { signals.reset(); stems.resetPosition(); samples.restart(); preMeter.reset(); postMeter.reset(); audioReset = true; }
    const bool play = playing.load() && internal;
    {
        // Demo: score over exactly one loop of the arrangement (2 bars), so the reading does not drift; otherwise 3 s
        static const double bpms[StemSynth::kNumVariations] { 96.0, 116.0, 84.0, 124.0, 92.0 };
        const int var = (int) (liveChallenge.seed % (uint32_t) StemSynth::kNumVariations);
        const int w = (gainMission && src == 1) ? (int) std::round (8.0 * 60.0 / bpms[var] / 0.1) : 30;
        preMeter.setWindow (w); postMeter.setWindow (w);
    }
    const float hidden = gainMission ? juce::Decibels::decibelsToGain (liveChallenge.hiddenDb) : 1.0f;

    if (tmp.getNumSamples() != N) tmp.setSize (2, N, false, false, true);
    const float target = play ? 1.0f : 0.0f;
    if (play || fade > 0.0f)
    {
        renderInternal (tmp, N, liveChallenge);
        const float step = 1.0f / (float) (0.02 * sr);
        const float inGain = (gainMission && src == 0) ? hidden : 1.0f;
        for (int i = 0; i < N; ++i)
        {
            fade = fade < target ? std::min (target, fade + step) : std::max (target, fade - step);
            for (int c = 0; c < std::min (2, buffer.getNumChannels()); ++c)
                buffer.setSample (c, i, buffer.getSample (c, i) * (1.0f - fade) * inGain + tmp.getSample (c, i) * fade * hidden);
        }
        if ((fade >= 1.0f) != (target >= 1.0f) || fade <= 0.0f) audioReset = true;   // material switched: start the bridge afresh
    }
    else if (gainMission && src == 0) buffer.applyGain (hidden);

    // Input Gain (gain and free missions, My Mix), smoothed over the block
    const bool scoring = myMix || (gainMission && ((play && fade >= 1.0f) || src == 0));
    const double ref = vuRefDb ((int) apvts.getRawParameterValue (mid::vuRef)->load());
    if (buffer.getNumChannels() > 1 && scoring) preMeter.process (buffer.getReadPointer (0), buffer.getReadPointer (1), N, ref, play);
    const float g = m.kind == ms10::Kind::Quiz ? 1.0f : juce::Decibels::decibelsToGain (apvts.getRawParameterValue (mid::gain)->load());
    if (g != curGain || g != 1.0f) { buffer.applyGainRamp (0, N, curGain, g); curGain = g; }
    if (buffer.getNumChannels() > 1 && scoring) postMeter.process (buffer.getReadPointer (0), buffer.getReadPointer (1), N, ref, play);

    burstNow = (m.kind == ms10::Kind::Quiz && m.signal == TestSignals::Burst && play) ? signals.currentBurst() : -1;

    if (audioReset.exchange (false))
    {
        for (int c = 0; c < 2; ++c) { kw[c].prepare (sr); tpd[c].reset(); vu[c].prepare (sr); ppm[c].prepare (sr); rms[c].prepare (sr); }
        blockSum = 0; blockCount = 0;
        resetRequested = true;
    }

    // meter bridge: what you hear
    const int CC = std::min (2, buffer.getNumChannels());
    float pk[2] { 0, 0 }, tp[2] { 0, 0 };
    for (int i = 0; i < N; ++i)
    {
        double e = 0;
        for (int c = 0; c < CC; ++c)
        {
            const double x = buffer.getSample (c, i);
            pk[c] = std::max (pk[c], (float) std::abs (x));
            tp[c] = std::max (tp[c], (float) tpd[c].process (x));
            vu[c].process (x); ppm[c].process (x); rms[c].process (x);
            const double y = kw[c].process (x); e += y * y;
        }
        if (CC == 1) e *= 2.0;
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
        const int s = std::min (c, CC - 1);
        auto maxInto = [] (std::atomic<float>& a, float val) { float o = a.load(); while (val > o && ! a.compare_exchange_weak (o, val)) {} };
        maxInto (aPeak[c], pk[s]); maxInto (aTP[c], tp[s]);
        aRMS[c] = (float) rms[s].meanSquare(); aPPM[c] = (float) ppm[s].env; aVU[c] = (float) vu[s].value();
    }
}

void MeterBridgeProcessor::timerCallback()
{
    if ((int) apvts.getRawParameterValue (mid::target)->load() != lastTargetIdx) migrateTarget (false);   // the old Target parameter was moved (host automation)
    if (autoSwitchPending.exchange (false) && ! isMyMix() && ms10::missionAt (challenge.mission).kind != ms10::Kind::Quiz)
    {
        playing = false;
        if (auto* p = apvts.getParameter (mid::source)) p->setValueNotifyingHost (0.0f);   // TRACK = the DAW input
    }
    if (resetRequested.exchange (false))
    {
        loud.reset(); std::fill (histS.begin(), histS.end(), -200.0f); std::fill (histM.begin(), histM.end(), -200.0f);
        const juce::SpinLock::ScopedLockType l (snapLock);
        snap.maxTP = snap.maxPeak = -200;
    }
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
        snap.peak[c] = bridge::toDb (aPeak[c].exchange (0.0f));
        snap.tp[c]   = bridge::toDb (aTP[c].exchange (0.0f));
        snap.rms[c]  = aRMS[c] > 0 ? 10.0 * std::log10 ((double) aRMS[c]) : -200.0;
        snap.ppm[c]  = bridge::toDb (aPPM[c]);
        snap.vu[c]   = aVU[c] / std::pow (10.0, ref / 20.0);           // 1.0 = 0 VU
        snap.maxTP   = std::max (snap.maxTP, snap.tp[c]);
        snap.maxPeak = std::max (snap.maxPeak, snap.peak[c]);
    }
    snap.M = loud.M; snap.S = loud.S; snap.I = loud.I; snap.LRA = loud.LRA; snap.maxM = loud.maxM; snap.maxS = loud.maxS;
    snap.histS = histS; snap.histM = histM;
    snap.burst = burstNow.load();
}

//==============================================================================
void MeterBridgeProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::ValueTree root ("MSN010State");
    root.addChild (apvts.copyState(), -1, nullptr);
    auto ui = uiState.createCopy(); ui.setProperty ("seed", (int) challenge.seed, nullptr); ui.setProperty ("mission", challenge.mission, nullptr);
    root.addChild (ui, -1, nullptr);
    if (auto xml = root.createXml()) copyXmlToBinary (*xml, dest);
}

void MeterBridgeProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto root = juce::ValueTree::fromXml (*xml);
        auto p = root.getChildWithName (apvts.state.getType());
        if (p.isValid())
        {
            const bool hasTarget = p.getChildWithProperty ("id", juce::String (mid::tvalue)).isValid();   // check before replaceState adds the missing nodes
            apvts.replaceState (p); migrateTarget (hasTarget);
        }
        auto u = root.getChildWithName ("UI");
        if (u.isValid()) uiState.copyPropertiesFrom (u, nullptr);
        challenge = ms10::makeChallenge (std::min ((int) uiState.getProperty ("mission", 0), ms10::numLessons() - 1), (uint32_t) (int) uiState.getProperty ("seed", 1));
        // My Mix is what a DAW session opens in (also when it was saved in Lessons: Input Gain and VU reference come back from the snapshot)
        const auto startMode = jpk::lab::ModePrefs::startMode (wrapperType == wrapperType_Standalone);
        modeA = (int) startMode; uiState.setProperty ("mode", (int) startMode, nullptr); playing = false;
        if (startMode == jpk::lab::Mode::MyMix) jpk::lab::MyMixSnapshot::restore (apvts, uiState);
        else if (! jpk::lab::MyMixSnapshot::has (uiState)) jpk::lab::MyMixSnapshot::save (apvts, uiState, kToolIds);
        autoSrc = (bool) uiState.getProperty ("autoSrc", true);
        { const juce::SpinLock::ScopedLockType sl (challengeLock); audioChallenge = challenge; }
        ++challengeVersion;
    }
}

juce::AudioProcessorEditor* MeterBridgeProcessor::createEditor() { return new MeterBridgeEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MeterBridgeProcessor(); }
