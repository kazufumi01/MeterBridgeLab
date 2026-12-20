// MSN010: for every gain mission and several seeds, set the answer gain (from the pre-gain reading) and check it passes,
// and that 0 dB does not. Then render screens to PNG.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

static void run (MeterBridgeProcessor& p, double sec)
{
    juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
    for (int b = 0; b < (int) (sec * 48000 / 512); ++b) { buf.clear(); p.processBlock (buf, midi); }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File dir (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "shots"));
    dir.createDirectory();
    auto& prefs = ZoomPrefs::file();
    const auto savedPassed = prefs.getValue ("MSN010.passed"), savedHints = prefs.getValue ("MSN010.hints");
    MeterBridgeProcessor p;
    p.setPlayConfigDetails (2, 2, 48000.0, 512);
    p.prepareToPlay (48000.0, 512);
    p.setMode (jpk::lab::Mode::Lessons);   // a new instance starts in My Mix; these are the Lessons tests
    auto set = [&] (const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    set (mid::source, 1);
    p.setLevel (2);
    p.setPlaying (true);
    int fails = 0;
    for (int mi = 0; mi < ms10::numMissions(); ++mi)
    {
        const auto& m = ms10::missionAt (mi);
        if (m.kind != ms10::Kind::Gain) continue;
        p.setMission (mi);
        for (int k = 0; k < 4; ++k)
        {
            p.newChallenge();
            run (p, 6.0);
            const auto before = p.currentScore();
            const float need = p.neededGain();
            set (mid::gain, std::round (need * 10.0f) * 0.1f);
            run (p, 6.0);
            const auto after = p.currentScore();
            const bool ok = after.passed && ! before.passed;
            if (! ok) ++fails;
            std::printf ("%s %-4s stem %d hidden %+5.1f  zero: pass=%d %6.2f | answer gain %+5.1f: pass=%d yours %6.2f target %6.2f\n", ok ? "OK" : "NG", m.code,
                         p.getChallenge().stem, p.getChallenge().hiddenDb, (int) before.passed, before.items.empty() ? 0.f : before.items[0].yours,
                         need, (int) after.passed, after.items.empty() ? 0.f : after.items[0].yours, m.target);
        }
    }
    {
        MeterBridgeProcessor q; q.setPlayConfigDetails (2, 2, 48000.0, 512); q.prepareToPlay (48000.0, 512); q.setMode (jpk::lab::Mode::Lessons);
        juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
        for (int i = 0; i < 512; ++i) { buf.setSample (0, i, 0.25f); buf.setSample (1, i, -0.25f); }
        q.processBlock (buf, midi);
        const bool same = std::abs (buf.getSample (0, 300) - 0.25f) < 1e-6f && std::abs (buf.getSample (1, 300) + 0.25f) < 1e-6f;
        std::printf ("%s stopped passes the input: %d\n", same ? "OK" : "NG", (int) same); if (! same) ++fails;
    }
    // ---- My Mix
    {
        MeterBridgeProcessor q; q.setPlayConfigDetails (2, 2, 48000.0, 512); q.prepareToPlay (48000.0, 512);
        auto qset = [&] (const juce::String& id, float v) { auto* x = q.apvts.getParameter (id); x->setValueNotifyingHost (x->convertTo0to1 (v)); };
        auto qget = [&] (MeterBridgeProcessor& pr, const char* id) { return pr.apvts.getRawParameterValue (id)->load(); };
        juce::MidiBuffer midi;
        double ph = 0.0;
        auto sine = [&] (juce::AudioBuffer<float>& b, float amp) { for (int i = 0; i < b.getNumSamples(); ++i) { const float v = amp * (float) std::sin (ph); ph += 2.0 * juce::MathConstants<double>::pi * 1000.0 / 48000.0; b.setSample (0, i, v); b.setSample (1, i, v); } };
        auto check = [&] (bool ok, const char* what) { std::printf ("%s My Mix: %s\n", ok ? "OK" : "NG", what); if (! ok) ++fails; };
        check (q.isMyMix(), "a new instance starts in My Mix (DAW)");
        juce::AudioBuffer<float> in (2, 512), out;
        bool exact = true;
        for (int k = 0; k < 20; ++k) { sine (in, 0.3f); out.makeCopyOf (in); q.processBlock (out, midi);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) if (out.getSample (c, i) != in.getSample (c, i)) exact = false; }
        check (exact, "0 dB = the DAW input, bit for bit (and no built-in material)");
        // suggested gain: sine at -26 dBFS RMS against VU 0 = -18 dBFS
        for (int k = 0; k < 400; ++k) { sine (in, 0.0708f); out.makeCopyOf (in); q.processBlock (out, midi); }
        check (q.targetBasis() == ms10::BRms && std::abs (q.targetValue() + 18.0f) < 0.05f, "TARGET defaults to RMS -18 (MIX START)");
        q.setTarget (ms10::BVu, -2.0f);
        for (int k = 0; k < 60; ++k) { sine (in, 0.0708f); out.makeCopyOf (in); q.processBlock (out, midi); }
        const float sg = q.suggestedGain();
        check (std::isfinite (sg) && sg > 0.0f, "a quiet input gets a positive suggested gain");
        qset (mid::gain, sg);
        for (int k = 0; k < 400; ++k) { sine (in, 0.0708f); out.makeCopyOf (in); q.processBlock (out, midi); }
        check (std::abs (q.yourReading().vu - kSuggestVu) < 0.5f + 0.01f, "after applying the suggestion the average VU is -2 (within 0.5)");
        {   // drum-like: sparse clicks (peak -10 dBFS, low VU). Suggest must respect Peak <= -6 dBFS whatever the basis
            qset (mid::gain, 0.0f);
            auto clicks = [&] (juce::AudioBuffer<float>& b) { b.clear(); for (int i = 0; i < b.getNumSamples(); i += 256) { b.setSample (0, i, 0.316f); b.setSample (1, i, 0.316f); } };
            q.setTarget (ms10::BVu, -2.0f);
            for (int k = 0; k < 600; ++k) { clicks (in); out.makeCopyOf (in); q.processBlock (out, midi); }
            const float sd = q.suggestedGain();
            check (std::isfinite (sd) && sd <= 4.0f + 0.01f, "percussive input: Suggest gain is capped so Peak stays at or below -6 dBFS (VU basis)");
            q.setTarget (ms10::BPeak, -6.0f);
            const float sp = q.suggestedGain();
            check (std::isfinite (sp) && std::abs (sp - 4.0f) < 0.51f, "PEAK basis: Suggest gain brings Peak to -6 dBFS");
            q.setTarget (ms10::BVu, -2.0f);
            qset (mid::gain, sg);
            for (int k = 0; k < 600; ++k) { sine (in, 0.0708f); out.makeCopyOf (in); q.processBlock (out, midi); }
        }
        auto gi = q.guideItems();
        check (gi.size() == 4 && gi[0].lamp == jpk::lab::Lamp::Green, "after applying it the average-VU lamp is green");
        // TARGET: default = the old -14 LUFS line; basis / value round trip; an old session (only "Target") carries over
        q.setTarget (ms10::BPeak, -6.0f);
        check (q.targetBasis() == ms10::BPeak && std::abs (q.targetValue() + 6.0f) < 0.05f, "TARGET can be PEAK -6");
        q.setTarget (ms10::BVu, 9.0f);
        check (std::abs (q.targetValue() - 3.0f) < 0.05f, "TARGET value is clamped to the basis range (VU max +3)");
        q.setTarget (ms10::BRms, -18.0f);
        { juce::MemoryBlock tb; q.getStateInformation (tb); MeterBridgeProcessor t2; t2.setPlayConfigDetails (2, 2, 48000.0, 512); t2.prepareToPlay (48000.0, 512);
          t2.setStateInformation (tb.getData(), (int) tb.getSize());
          check (t2.targetBasis() == ms10::BRms && std::abs (t2.targetValue() + 18.0f) < 0.05f, "TARGET is saved in the session"); }
        { MeterBridgeProcessor o; o.setPlayConfigDetails (2, 2, 48000.0, 512); o.prepareToPlay (48000.0, 512);
          { auto* x = o.apvts.getParameter (mid::target); x->setValueNotifyingHost (x->convertTo0to1 (2.0f)); }
          juce::MemoryBlock ob; o.getStateInformation (ob);
          // strip the new parameters from the saved state = a session from before 1.1.5
          if (auto xml = juce::AudioProcessor::getXmlFromBinary (ob.getData(), (int) ob.getSize()))
          {
              auto root = juce::ValueTree::fromXml (*xml); auto ps = root.getChildWithName (o.apvts.state.getType());
              for (int i = ps.getNumChildren() - 1; i >= 0; --i) { const auto id = ps.getChild (i).getProperty ("id").toString(); if (id == mid::tvalue || id == mid::tbasis) ps.removeChild (i, nullptr); }
              juce::MemoryBlock old; if (auto x2 = root.createXml()) juce::AudioProcessor::copyXmlToBinary (*x2, old);
              MeterBridgeProcessor n; n.setPlayConfigDetails (2, 2, 48000.0, 512); n.prepareToPlay (48000.0, 512);
              n.setStateInformation (old.getData(), (int) old.getSize());
              check (n.targetBasis() == ms10::BLufs && std::abs (n.targetValue() + 23.0f) < 0.05f, "an old session (Target -23 LUFS) opens with LUFS -23");
          } }
        qset (mid::gain, 0.0f);
        // loud input: peak and true peak lamps
        qset (mid::gain, 0.0f);
        for (int k = 0; k < 400; ++k) { sine (in, 0.99f); out.makeCopyOf (in); q.processBlock (out, midi); }
        gi = q.guideItems();
        check (gi[1].lamp == jpk::lab::Lamp::Yellow || gi[1].lamp == jpk::lab::Lamp::Red, "guide: a hot input lights Peak");
        check (gi[2].lamp == jpk::lab::Lamp::Red, "guide: true peak above -1 dBTP is red");
        // Lessons borrow Input Gain and VU reference; My Mix gets them back
        qset (mid::gain, 6.0f); qset (mid::vuRef, 1.0f);
        q.setMode (jpk::lab::Mode::Lessons);
        check (std::abs (qget (q, mid::gain)) < 1e-4f && qget (q, mid::vuRef) < 0.5f, "Lessons start with gain 0 dB and VU -18");
        juce::MemoryBlock mb; q.getStateInformation (mb);   // saved while in Lessons
        q.setMode (jpk::lab::Mode::MyMix);
        check (std::abs (qget (q, mid::gain) - 6.0f) < 0.05f && qget (q, mid::vuRef) > 0.5f, "back to My Mix: your gain and VU reference are back");
        MeterBridgeProcessor r; r.setPlayConfigDetails (2, 2, 48000.0, 512); r.prepareToPlay (48000.0, 512);
        r.setStateInformation (mb.getData(), (int) mb.getSize());
        check (r.isMyMix() && std::abs (qget (r, mid::gain) - 6.0f) < 0.05f, "a session saved in Lessons reopens in My Mix with your gain");
        // screen
        MeterBridgeProcessor e; e.setPlayConfigDetails (2, 2, 48000.0, 512); e.prepareToPlay (48000.0, 512);
        { auto* x = e.apvts.getParameter (mid::gain); x->setValueNotifyingHost (x->convertTo0to1 (-3.0f)); }
        std::unique_ptr<juce::AudioProcessorEditor> ed (e.createEditor());
        ed->setSize (MeterBridgeView::kW, MeterBridgeView::kH);
        juce::Image img;
        juce::Random rnd (3);
        for (int k = 0; k < 3; ++k)
        {
            for (int b = 0; b < 120; ++b)
            { for (int i = 0; i < 512; ++i) { const float v = 0.35f * (float) std::sin (ph) * (0.6f + 0.4f * rnd.nextFloat()); ph += 0.131; in.setSample (0, i, v); in.setSample (1, i, v * 0.8f); } out.makeCopyOf (in); e.processBlock (out, midi); }
            if (auto* pe = dynamic_cast<MeterBridgeEditor*> (ed.get())) pe->getView().tickForSnapshot();
            img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        }
        juce::File f = dir.getChildFile ("mymix.png"); f.deleteFile();
        juce::FileOutputStream os (f); juce::PNGImageFormat png; png.writeImageToStream (img, os);
    }
    std::function<void()> pre;
    bool sceneHelp = false;
    auto shot = [&] (int mi, int hintsOpen, bool reveal, int level, const juce::String& name)
    {
        p.setLevel (level); p.setMission (mi);
        if (pre) { pre(); pre = nullptr; }
        for (int i = 0; i < hintsOpen; ++i) p.hints.openNext();
        p.revealed = reveal;
        run (p, 4.0);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setSize (MeterBridgeView::kW, MeterBridgeView::kH);
        juce::Image img;
        for (int k = 0; k < 3; ++k) { run (p, 0.2); if (auto* pe = dynamic_cast<MeterBridgeEditor*> (ed.get())) { pe->getView().tickForSnapshot(); if (sceneHelp) pe->getView().previewSceneHelp(); } img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); }
        juce::File f = dir.getChildFile (name + ".png"); f.deleteFile();
        juce::FileOutputStream os (f); juce::PNGImageFormat png; png.writeImageToStream (img, os);
    };
    shot (0, 0, false, 0, "m11_quiz");
    pre = [&] { p.quizChoice = 0; jpk::lab::ScoreResult r; r.valid = r.passed = true; r.score = 100; p.judged = r; p.hasJudged = true; };
    shot (1, 1, false, 0, "m12_quiz_judged");
    pre = [&] { run (p, 7.0); set (mid::gain, std::round (p.neededGain() * 10.0f) * 0.1f); run (p, 5.0); p.judged = p.currentScore(); p.hasJudged = true; };
    shot (7, 2, false, 0, "m31_gain_judged");
    pre = [&] { run (p, 7.0); set (mid::gain, std::round (p.neededGain() * 10.0f) * 0.1f); run (p, 5.0); p.judged = p.currentScore(); p.hasJudged = true; };
    shot (7, 0, true, 0, "m31_gain_judged_answer");
    pre = [&] { p.hasJudged = false; p.quizChoice = 1; };
    shot (1, 0, true, 0, "m12_quiz_unjudged_answer");
    pre = [&] { p.hasJudged = false; };
    shot (7, 0, true, 0, "m31_gain_unjudged_answer");
    pre = [&] { p.quizChoice = 0; jpk::lab::ScoreResult r; r.valid = r.passed = true; r.score = 100; p.judged = r; p.hasJudged = true; };
    shot (1, 0, true, 0, "m12_quiz_judged_answer");
    pre = [&] { p.quizChoice = 2; jpk::lab::ScoreResult r; r.valid = true; r.passed = false; p.judged = r; p.hasJudged = true; };
    shot (1, 0, true, 0, "m12_quiz_retry_answer");
    p.setLiveScore (true);
    shot (9, 0, true, 1, "m33_live_reveal");
    p.setLiveScore (false);
    pre = [&] { p.setTarget (ms10::BRms, -18.0f); };
    shot (7, 0, false, 0, "m31_target_rms");
    pre = [&] { p.setTarget (ms10::BPeak, -6.0f); };
    shot (10, 0, false, 0, "m34_target_peak");
    pre = [&] { p.setTarget (ms10::BVu, -2.0f); };
    shot (0, 0, false, 0, "m11_target_vu");
    sceneHelp = true; shot (7, 0, false, 0, "start_levels_help"); sceneHelp = false;
    for (int bi = 0; bi < 4; ++bi)
    {
        const int pi = ms10::findPreset (bi, bi == 0 ? -19.5f : bi == 1 ? -18.0f : bi == 2 ? -6.0f : -2.0f);
        const bool ok = pi >= 0 && juce::String (ms10::targetPresets()[(size_t) pi].name.ja).contains ("MIX START");
        std::printf ("%s MIX START preset for basis %d\n", ok ? "OK" : "NG", bi); if (! ok) ++fails;
    }
    pre = [&] { p.setTarget (ms10::BVu, -2.0f); run (p, 7.0); set (mid::gain, std::round (p.neededGain() * 10.0f) * 0.1f); run (p, 5.0); p.judged = p.currentScore(); p.hasJudged = true; };
    shot (7, 0, false, 0, "m31_mixstart_vu_judged");
    pre = [&] { p.setTarget (ms10::BRms, -18.0f); };
    shot (7, 0, false, 0, "target_mixstart_rms");
    pre = [&] { run (p, 7.0); set (mid::gain, std::round (p.neededGain() * 10.0f) * 0.1f); run (p, 5.0); p.judged = p.currentScore(); p.hasJudged = true; };
    shot (8, 0, false, 0, "m32_gain_judged");
    pre = [&] { run (p, 7.0); set (mid::gain, std::round (p.neededGain() * 10.0f) * 0.1f); run (p, 5.0); p.judged = p.currentScore(); p.hasJudged = true; };
    shot (10, 0, false, 0, "m34_gain_judged");
    {   // Lesson (quiz, judged, ANSWER open) -> MY MIX by button: nothing of the lesson may stay on screen
        p.setMode (jpk::lab::Mode::Lessons); p.setMission (1); p.quizChoice = 0; p.revealed = true;
        jpk::lab::ScoreResult r; r.valid = r.passed = true; r.score = 100; p.judged = r; p.hasJudged = true;
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setSize (MeterBridgeView::kW, MeterBridgeView::kH);
        auto* pe = dynamic_cast<MeterBridgeEditor*> (ed.get());
        pe->getView().tickForSnapshot();
        const bool before = pe->getView().answerButtonsVisibleForTest();
        pe->getView().clickModeForTest (true);
        pe->getView().tickForSnapshot();
        const bool ok = before && ! pe->getView().answerButtonsVisibleForTest();
        std::printf ("%s Lesson -> MY MIX hides the answer buttons\n", ok ? "OK" : "NG"); if (! ok) ++fails;
        juce::Image img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f = dir.getChildFile ("lesson_to_mymix.png"); f.deleteFile();
        juce::FileOutputStream os (f); juce::PNGImageFormat png; png.writeImageToStream (img, os);
        p.revealed = false;
    }
    p.setTarget (ms10::BLufs, -14.0f);
    prefs.setValue ("MSN010.passed", savedPassed); prefs.setValue ("MSN010.hints", savedHints);
    if (savedPassed.isEmpty()) prefs.removeValue ("MSN010.passed");
    if (savedHints.isEmpty()) prefs.removeValue ("MSN010.hints");
    prefs.saveIfNeeded();
    std::printf ("fails=%d\n", fails);
    return fails == 0 ? 0 : 1;
}
