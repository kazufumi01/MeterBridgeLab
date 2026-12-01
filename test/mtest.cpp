#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <iostream>

using namespace juce;
static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { std::cout << "FAIL " << msg << "\n"; ++fails; } else std::cout << "ok   " << msg << "\n"; } while (0)

static void setChoice (MeterBridgeProcessor& p, const char* id, int idx)
{
    if (auto* param = p.apvts.getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 ((float) idx));
}

static void pumpSeconds (MeterBridgeProcessor& p, double sec)
{
    AudioBuffer<float> b (2, 256);
    MidiBuffer m;
    const int blocks = (int) (sec * 48000.0 / 256.0);
    for (int k = 0; k < blocks; ++k)
    {
        b.clear();
        p.processBlock (b, m);
    }
    MessageManager::getInstance()->runDispatchLoopUntil (80);
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    MeterBridgeProcessor p;
    p.setRateAndBufferSizeDetails (48000, 256);
    p.prepareToPlay (48000, 256);

    if (argc <= 1)
    {
        // 1. 1 kHz sine at -18 dBFS -> maxPeak ~ -18 dBFS, VU ratio ~ 1.0 (= 0 VU at -18 ref)
        setChoice (p, mid::vuRef, 0);
        setChoice (p, mid::signal, TestSignals::Sine);
        setChoice (p, mid::test, 1);
        p.requestReset();
        pumpSeconds (p, 2.0);
        Snapshot s; p.copySnapshot (s);
        CHECK (std::abs (s.maxPeak - (-18.0)) < 0.2, "1 kHz sine maxPeak = " + String (s.maxPeak, 2));
        CHECK (std::abs (20.0 * std::log10 (std::max (1e-6, s.vu[0]))) < 0.3, "1 kHz sine VU = " + String (20.0 * std::log10 (std::max (1e-6, s.vu[0])), 2) + " VU");

        // 2. Inter-sample peak: sample maxPeak ~ -1 dBFS, True Peak maxTP ~ +2 dBTP
        setChoice (p, mid::signal, TestSignals::ISP);
        p.requestReset();
        pumpSeconds (p, 1.0);
        p.copySnapshot (s);
        CHECK (std::abs (s.maxPeak - (-1.0)) < 0.2, "ISP sample maxPeak = " + String (s.maxPeak, 2));
        CHECK (s.maxTP > 1.8 && s.maxTP < 2.3, "ISP true maxTP = " + String (s.maxTP, 2));

        // 3. Beat: integrated loudness finite and reasonable
        setChoice (p, mid::signal, TestSignals::Beat);
        pumpSeconds (p, 8.0);
        p.copySnapshot (s);
        CHECK (s.I > -25.0 && s.I < -8.0, "Beat integrated LUFS = " + String (s.I, 2));
        CHECK (s.maxTP > -7.0 && s.maxTP < -4.0, "Beat maxTP = " + String (s.maxTP, 2));

        std::cout << (fails ? "FAILED " : "ALL OK ") << fails << "\n";
        return fails;
    }

    // Screenshot mode: run Beat for 8s on Experiment 5 (M/S/I) in Japanese so all meters & 10s history look rich
    p.uiState.setProperty ("lang", "ja", nullptr);
    p.uiState.setProperty ("learn", true, nullptr);
    p.uiState.setProperty ("exp", 5, nullptr);
    setChoice (p, mid::vuRef, 0);
    setChoice (p, mid::target, 0);
    setChoice (p, mid::signal, TestSignals::Beat);
    setChoice (p, mid::test, 1);

    std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
    ed->setVisible (true);
    AudioBuffer<float> b (2, 256);
    MidiBuffer m;
    for (int sec = 0; sec < 8; ++sec)
    {
        for (int k = 0; k < 48000 / 256; ++k)
        {
            b.clear();
            p.processBlock (b, m);
        }
        MessageManager::getInstance()->runDispatchLoopUntil (60);
    }
    MessageManager::getInstance()->runDispatchLoopUntil (200);

    auto img = ed->createComponentSnapshot (ed->getLocalBounds());
    File out (argv[1]);
    out.deleteFile();
    FileOutputStream os (out);
    PNGImageFormat png;
    png.writeImageToStream (img, os);
    std::cout << "wrote " << argv[1] << " " << img.getWidth() << "x" << img.getHeight() << "\n";
    ed.reset();
    return 0;
}
