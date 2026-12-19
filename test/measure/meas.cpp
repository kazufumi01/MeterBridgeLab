#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
// Measures what comes out of processBlock for every lesson / source.
struct Stat { double peak = -200, rms = -200, vuMax = -200, vuMean = -200, vuMin = 200, p5 = 0, p50 = 0, p95 = 0; };
static Stat run (MeterBridgeProcessor& p, double warm, double sec, double ref = -18.0)
{
    juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
    bridge::VU vu[2]; vu[0].prepare (48000); vu[1].prepare (48000);
    std::vector<double> vs; double pk = 0, ss = 0, n = 0, vsum = 0, vmax = 0, vmin = 1e9, vn = 0; const double A = std::pow (10.0, ref / 20.0);
    int blocks = (int) ((warm + sec) * 48000 / 512), wb = (int) (warm * 48000 / 512);
    for (int b = 0; b < blocks; ++b)
    {
        buf.clear(); p.processBlock (buf, midi);
        for (int i = 0; i < 512; ++i)
        {
            const double l = buf.getSample (0, i), r = buf.getSample (1, i);
            vu[0].process (l); vu[1].process (r);
            if (b >= wb)
            {
                pk = std::max ({ pk, std::abs (l), std::abs (r) }); ss += 0.5 * (l * l + r * r); n += 1;
                const double v = std::max (vu[0].value(), vu[1].value()) / A; vsum += v; if ((int) vn % 48 == 0) vs.push_back (20 * std::log10 (std::max (1e-9, v))); vmax = std::max (vmax, v); vmin = std::min (vmin, v); vn += 1;
            }
        }
    }
    Stat s; s.peak = 20 * std::log10 (std::max (1e-9, pk)); s.rms = 10 * std::log10 (std::max (1e-18, ss / n));
    s.vuMax = 20 * std::log10 (std::max (1e-9, vmax)); s.vuMin = 20 * std::log10 (std::max (1e-9, vmin)); s.vuMean = 20 * std::log10 (std::max (1e-9, vsum / vn));
    std::sort (vs.begin(), vs.end()); if (! vs.empty()) { s.p5 = vs[vs.size() / 20]; s.p50 = vs[vs.size() / 2]; s.p95 = vs[vs.size() * 95 / 100]; }
    return s;
}
int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    MeterBridgeProcessor p;
    p.setPlayConfigDetails (2, 2, 48000.0, 512); p.prepareToPlay (48000.0, 512);
    p.setMode (jpk::lab::Mode::Lessons);
    auto set = [&] (const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    set (mid::source, 1); p.setLevel (2); p.setPlaying (true);
    std::printf ("%-5s %-7s | %6s %6s | VU max/mean/min | Pre: vu peak lufsS tp\n", "mis", "case", "peak", "rms");
    for (int mi = 0; mi < ms10::numLessons(); ++mi)
    {
        const auto& m = ms10::missionAt (mi);
        p.setMission (mi);
        const int seeds = m.kind == ms10::Kind::Gain ? 5 : 1;
        for (int k = 0; k < seeds; ++k)
        {
            if (m.kind == ms10::Kind::Gain) p.newChallenge();
            set (mid::gain, 0.0f);
            const auto s = run (p, 8.0, 10.0);
            const auto pre = p.problemReading();
            std::printf ("%-5s s%d st%+d h%+5.1f | pk %6.1f rms %6.1f | VU max %+5.1f p95 %+5.1f p50 %+5.1f mean %+5.1f p5 %+5.1f | pre vu %+6.1f pk %6.1f S %6.1f tp %6.1f\n", m.code, k, p.getChallenge().stem, p.getChallenge().hiddenDb,
                         s.peak, s.rms, s.vuMax, s.p95, s.p50, s.vuMean, s.p5, 20*std::log10(std::max(1e-9f,(float)std::pow(10.f,pre.vu/20.f))), pre.peak, pre.lufsS, pre.tp);
            if (m.kind == ms10::Kind::Gain)
            {
                const float need = p.neededGain(); set (mid::gain, std::round (need * 10.0f) * 0.1f);
                const auto a = run (p, 8.0, 10.0); const auto post = p.yourReading();
                std::printf ("      answer g%+5.1f   | pk %6.1f rms %6.1f | VU max %+5.1f p95 %+5.1f p50 %+5.1f mean %+5.1f p5 %+5.1f | post vu %+6.1f pk %6.1f S %6.1f tp %6.1f\n", need, a.peak, a.rms, a.vuMax, a.p95, a.p50, a.vuMean, a.p5, post.vu, post.peak, post.lufsS, post.tp);
            }
        }
    }
    return 0;
}
