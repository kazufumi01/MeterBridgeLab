#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include "BridgeDSP.h"

// =============================================================================
//  Test signals for the experiments
//    0 Sine 1 kHz, RMS −18 dBFS (peak −15 = 0 VU)      1 Tone bursts 5/10/50/300/1000 ms
//    2 Pink noise −20 dBFS RMS        3 Beat (86 BPM, swing, peak −9 dBFS)
//    4 Inter-sample peak: fs/4 tone, samples at −22 dBFS, true peak −19 dBTP (VU about −4)
// =============================================================================
class TestSignals
{
public:
    enum Kind { Sine = 0, Burst, Pink, Beat, ISP };

    void prepare (double sampleRate)
    {
        fs = sampleRate; phase = 0; n = 0; pos = 0;
        renderPink(); renderBeat();
    }
    void reset() { phase = 0; n = 0; pos = 0; }

    void fill (int kind, juce::AudioBuffer<float>& b)
    {
        const int N = b.getNumSamples(), C = b.getNumChannels();
        const double a18 = std::pow (10.0, -15.0 / 20.0);   // peak −15 dBFS = −18 dBFS RMS = 0 VU (VU calibration 1.1.6)
        for (int i = 0; i < N; ++i)
        {
            float l = 0, r = 0;
            switch (kind)
            {
                case Sine: l = r = (float) (a18 * std::sin (phase)); break;
                case Burst:
                {
                    // cycle: burst, 1.6 s gap, next length
                    static const double lens[] = { 0.005, 0.010, 0.050, 0.300, 1.000 };
                    double t = n / fs, acc = 0; int k = 0;
                    const double cycle = (0.005 + 0.010 + 0.050 + 0.300 + 1.000) + 5 * 1.6;
                    t = std::fmod (t, cycle);
                    for (k = 0; k < 5; ++k) { if (t < acc + lens[k] + 1.6) break; acc += lens[k] + 1.6; }
                    const double local = t - acc;
                    if (k < 5 && local < lens[k])
                    {
                        // 1 ms raised-cosine edges so the bursts do not click
                        const double e = std::min ({ 1.0, local / 0.001, (lens[k] - local) / 0.001 });
                        l = r = (float) (a18 * std::sin (phase) * (0.5 - 0.5 * std::cos (bridge::kPi * std::max (0.0, e))));
                    }
                    break;
                }
                case Pink: l = pink.getSample (0, (int) (pos % pink.getNumSamples())); r = pink.getSample (1, (int) (pos % pink.getNumSamples())); break;
                case Beat: l = beat.getSample (0, (int) (pos % beat.getNumSamples())); r = beat.getSample (1, (int) (pos % beat.getNumSamples())); break;
                case ISP:
                {
                    const double A = std::pow (10.0, -22.0 / 20.0) * std::sqrt (2.0);
                    l = r = (float) (A * std::sin (bridge::kPi / 2.0 * (double) (n % 4) + bridge::kPi / 4.0));
                    break;
                }
                default: break;
            }
            phase += 2.0 * bridge::kPi * 1000.0 / fs; if (phase > 2.0 * bridge::kPi) phase -= 2.0 * bridge::kPi;
            ++n; ++pos;
            if (C > 0) b.setSample (0, i, l);
            if (C > 1) b.setSample (1, i, r);
        }
    }

    // Seconds into the burst cycle → which burst is playing (for the UI), −1 = gap
    int currentBurst() const
    {
        static const double lens[] = { 0.005, 0.010, 0.050, 0.300, 1.000 };
        const double cycle = 1.365 + 8.0; double t = std::fmod (n / fs, cycle), acc = 0;
        for (int k = 0; k < 5; ++k) { if (t < acc + lens[k] + 1.6) return k; acc += lens[k] + 1.6; }
        return -1;
    }

private:
    void renderPink()
    {
        const int len = (int) (fs * 4.0);
        pink.setSize (2, len); juce::Random rnd (1234);
        for (int c = 0; c < 2; ++c)
        {
            double b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0, ss = 0;
            auto* d = pink.getWritePointer (c);
            for (int i = 0; i < len; ++i)
            {
                const double w = rnd.nextDouble() * 2.0 - 1.0;   // Paul Kellet's refined pink filter
                b0 = 0.99886 * b0 + w * 0.0555179; b1 = 0.99332 * b1 + w * 0.0750759; b2 = 0.96900 * b2 + w * 0.1538520;
                b3 = 0.86650 * b3 + w * 0.3104856; b4 = 0.55000 * b4 + w * 0.5329522; b5 = -0.7616 * b5 - w * 0.0168980;
                const double p = b0 + b1 + b2 + b3 + b4 + b5 + b6 + w * 0.5362; b6 = w * 0.115926;
                d[i] = (float) p; ss += p * p;
            }
            const double g = std::pow (10.0, -20.0 / 20.0) / std::sqrt (ss / len);
            juce::FloatVectorOperations::multiply (d, (float) g, len);
        }
        // short crossfade so the 4 s loop is seamless
        const int xf = (int) (fs * 0.02);
        for (int c = 0; c < 2; ++c)
        {
            auto* d = pink.getWritePointer (c);
            for (int i = 0; i < xf; ++i) { const float a = (float) i / xf; d[i] = d[i] * a + d[len - xf + i] * (1 - a); }
        }
        pink.setSize (2, len - xf, true);
    }

    void renderBeat()
    {
        const double bpm = 86.0, beatS = 60.0 / bpm;
        const int bars = 4, len = (int) (fs * beatS * 4 * bars);
        beat.setSize (2, len); beat.clear();
        juce::Random rnd (99);
        auto at = [&] (int bar, int eighth) {        // swung 8th notes (60 %)
            const double b = bar * 4.0 + (eighth / 2) + ((eighth % 2) ? 0.6 : 0.0);
            return (int) (b * beatS * fs);
        };
        auto add = [&] (int start, int ch, float v) { if (start >= 0 && start < len) beat.addSample (ch, start, v); };

        for (int bar = 0; bar < bars; ++bar)
        {
            // kick: 1, the "and" of 2, 3 (and a pickup in the last bar)
            for (int e : { 0, 3, 4 })
            {
                const int s0 = at (bar, e); double ph = 0;
                for (int i = 0; i < (int) (0.45 * fs); ++i)
                {
                    const double t = i / fs, f = 45.0 + 85.0 * std::exp (-t / 0.035);
                    ph += 2 * bridge::kPi * f / fs;
                    const float v = (float) (0.95 * std::sin (ph) * std::exp (-t / 0.16) * std::min (1.0, t / 0.0015));
                    add (s0 + i, 0, v); add (s0 + i, 1, v);
                }
            }
            // snare: 2 and 4
            for (int e : { 2, 6 })
            {
                const int s0 = at (bar, e); double lp = 0;
                for (int i = 0; i < (int) (0.25 * fs); ++i)
                {
                    const double t = i / fs; const double nz = rnd.nextDouble() * 2 - 1; lp += 0.5 * (nz - lp);
                    const float v = (float) ((0.42 * (nz - lp) * std::exp (-t / 0.06)) + 0.35 * std::sin (2 * bridge::kPi * 190 * t) * std::exp (-t / 0.03));
                    add (s0 + i, 0, v * 0.95f); add (s0 + i, 1, v);
                }
            }
            // hats: every swung 8th, accent on the downbeats
            for (int e = 0; e < 8; ++e)
            {
                const int s0 = at (bar, e); double prev = 0;
                const double amp = (e % 2) ? 0.10 : 0.16;
                for (int i = 0; i < (int) (0.05 * fs); ++i)
                {
                    const double t = i / fs, nz = rnd.nextDouble() * 2 - 1, hp = nz - prev; prev = nz;
                    const float v = (float) (amp * hp * std::exp (-t / 0.012));
                    add (s0 + i, 0, v * 0.8f); add (s0 + i, 1, v);
                }
            }
            // bass + pad follow Am – F – C – G
            static const double roots[] = { 55.0, 43.654, 65.406, 48.999 };
            static const double chords[4][3] = { { 220.0, 261.63, 329.63 }, { 174.61, 220.0, 261.63 }, { 261.63, 329.63, 392.0 }, { 196.0, 246.94, 293.66 } };
            for (int e : { 0, 3, 4, 7 })
            {
                const int s0 = at (bar, e); const double f = roots[bar] * ((e == 7) ? 2.0 : 1.0);
                const int dur = (int) (beatS * (e == 0 ? 1.4 : 0.8) * fs);
                for (int i = 0; i < dur; ++i)
                {
                    const double t = i / fs, env = std::min (1.0, t / 0.004) * std::exp (-t / 0.5) * std::min (1.0, (dur - i) / (0.01 * fs));
                    const float v = (float) (0.42 * env * (std::sin (2 * bridge::kPi * f * t) + 0.3 * std::sin (4 * bridge::kPi * f * t)));
                    add (s0 + i, 0, v); add (s0 + i, 1, v);
                }
            }
            {
                const int s0 = at (bar, 0), dur = (int) (beatS * 4 * fs);
                for (int i = 0; i < dur; ++i)
                {
                    const double t = i / fs, env = std::min (1.0, t / 0.35) * std::min (1.0, (dur - i) / (0.3 * fs));
                    double l = 0, r = 0;
                    for (int k = 0; k < 3; ++k)
                        for (int h = 1; h <= 4; ++h)
                        {
                            const double f = chords[bar][k];
                            l += std::sin (2 * bridge::kPi * f * h * 1.0015 * t) / (h * h);
                            r += std::sin (2 * bridge::kPi * f * h * 0.9985 * t) / (h * h);
                        }
                    add (s0 + i, 0, (float) (0.035 * env * l)); add (s0 + i, 1, (float) (0.035 * env * r));
                }
            }
        }
        const float pk = beat.getMagnitude (0, len);
        if (pk > 0) beat.applyGain ((float) std::pow (10.0, -9.0 / 20.0) / pk);
    }

    double fs = 48000, phase = 0; long long n = 0, pos = 0;
    juce::AudioBuffer<float> pink, beat;
};
