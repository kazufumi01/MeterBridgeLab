#pragma once
// Mix Study Note 010 Gain & Meter — mission table.
//   Ch 1–2: read the meters (quiz: predict with a choice button, then Judge).
//   Ch 3:   gain staging (Input Gain knob; a hidden gain offsets the material, scored on the result).
//   Ch 9:   free practice (the plain meter bridge on DAW audio).
#include <juce_core/juce_core.h>
#include "LabMission.h"
#include <vector>
#include <array>

namespace ms10
{
using T = jpk::lab::Text;

// meters the mission points at (numbered badges on the meter bridge)
enum Show { ShowVU = 1, ShowPeak = 2, ShowTP = 4, ShowPPM = 8, ShowRMS = 16, ShowM = 32, ShowS = 64, ShowI = 128, ShowPLR = 256, ShowCrest = 512, ShowLRA = 1024 };
enum class Kind { Quiz, Gain, Free };
enum class Metric { VU, Peak, LufsS, TruePeak };
enum Stem { StemBeat = -1, StemKick = 0, StemBass = 1, StemSnare = 2, StemLead = 3, StemRotate = 9 };

struct Mission
{
    const char* code;
    T title, goal, how;                 // how = "first move", always shown
    std::array<T, 2> hints;             // on request ({v} = from the problem)
    T explain;                          // shown after a pass / with Reveal
    Kind kind;
    int signal = 0;                     // quiz: TestSignals::Kind
    std::vector<int> badges;            // highlighted meter numbers (1 VU, 2 Peak/TP, 3 LUFS, 4 PLR)
    int show = 0;                       // values listed in the "now" box
    T question {};
    std::vector<T> options {};
    int correct = 0;
    Metric metric = Metric::VU;         // gain
    float target = 0.0f;                // gain: dB (VU: relative to the VU reference; Peak dBFS; LUFS; dBTP)
    float tolerance = 0.5f;             // advanced tolerance
    bool fixedTolerance = false;        // TP ceiling: the same at every level
    int stem = StemBeat;
    bool hiddenLowOnly = false;         // TP mission: the material always starts too low
};

inline const std::vector<Mission>& missions()
{
    static const std::vector<Mission> m {
        // ---------------------------------------------------------------- 1 read the meters
        { "1-1", T { "VU は「平均」を見る", "VU reads the average" },
          T { "1 kHz・RMS −18 dBFS（ピーク −15 dBFS）のサイン波で、①VU と ②Peak の違いを確かめる", "With a 1 kHz sine at −18 dBFS RMS (−15 dBFS peak), see how ① VU and ② Peak differ" },
          T { "▶ でテスト信号を流し、①VU の針と ②Peak の数値を見比べます。VU の基準は −18 dBFS RMS = 0 VU。", "Press ▶ to play the test signal and compare the ① VU needle with the ② Peak value. Reference: −18 dBFS RMS = 0 VU." },
          { T { "VU は約 300 ms かけて平均的なレベルを示す針です。", "A VU needle shows the average level over about 300 ms." },
            T { "サイン波はピークと平均の差が小さい（3 dB）音です。", "A sine has a small peak-to-average gap (3 dB)." } },
          T { "0 VU。VU は 300 ms かけて平均的なレベルを示す。基準を −14 にすると針は −4 VU に下がる。", "0 VU. The VU shows the average over ~300 ms. Set the reference to −14 and the needle drops to −4 VU." },
          Kind::Quiz, 0, { 1, 2 }, ShowVU | ShowPeak | ShowRMS,
          T { "針は 0 VU 付近？ それとも振り切れる？", "Will the needle sit near 0 VU, or slam?" },
          { T { "0 VU 付近で止まる", "Sits near 0 VU" }, T { "+3 VU に振り切れる", "Slams past +3 VU" }, T { "−10 VU あたり", "Around −10 VU" } }, 0 },

        { "1-2", T { "短い音は VU に映らない", "Short sounds barely move a VU" },
          T { "同じ −18 dBFS RMS のサインを 5・10・50・300・1000 ms の長さで鳴らし、①VU がどこまで振れるかを見る", "The same −18 dBFS RMS sine plays for 5, 10, 50, 300 and 1000 ms: how far does the ① VU swing?" },
          T { "▶ で再生。「今」の欄に、いま鳴っているバーストの長さが出ます。②Peak は毎回 −15 です。", "Press ▶. The Now box shows which burst is playing. ② Peak reads −15 every time." },
          { T { "VU の針は 300 ms で 99 % に届く速さで動きます。", "The VU needle takes 300 ms to reach 99 %." },
            T { "5 ms は 300 ms の 60 分の 1 です。", "5 ms is 1/60 of 300 ms." } },
          T { "5 ms ではほぼ動かず、300 ms でやっと 0 VU 付近に届く。VU だけ見ているとアタックの大きさを見落とす。", "5 ms barely moves it; it takes ~300 ms to reach 0 VU. Watching only a VU hides how big the attacks are." },
          Kind::Quiz, 1, { 1, 2 }, ShowVU | ShowPeak,
          T { "5 ms のバーストで、VU の針はどこまで上がる？", "For the 5 ms burst, how far does the VU needle rise?" },
          { T { "ほぼ動かない", "It barely moves" }, T { "−6 VU くらい", "About −6 VU" }, T { "0 VU まで上がる", "All the way to 0 VU" } }, 0 },

        { "1-3", T { "PPM は 10 ms で追いつく", "A PPM catches up in 10 ms" },
          T { "同じバーストで PPM（EBU）の棒を見て、VU・Peak との違いを知る", "With the same bursts, watch the PPM (EBU) bar and compare it with VU and Peak" },
          T { "▶ で再生し、②LEVELS の PPM と PEAK の棒を見比べます。", "Press ▶ and compare the PPM and PEAK bars in ② LEVELS." },
          { T { "PPM は約 10 ms で立ち上がり、2.8 秒で 24 dB ゆっくり戻ります。", "A PPM rises in about 10 ms and falls back 24 dB in 2.8 s." },
            T { "10 ms より短い音では、PPM は最後まで上がりきりません。", "For sounds shorter than 10 ms the PPM never fully rises." } },
          T { "5 ms では数 dB 低く、10 ms 以上ではほぼ一致する。放送で PPM が使われるのは、聞こえる大きさとピークの中間を素早く見られるから。", "A few dB low at 5 ms, nearly equal from 10 ms on. Broadcast uses PPMs because they track something between loudness and peak, quickly." },
          Kind::Quiz, 1, { 2 }, ShowPeak | ShowPPM | ShowVU,
          T { "5 ms のバーストで、PPM は Peak と比べてどう読める？", "For the 5 ms burst, how does the PPM compare with Peak?" },
          { T { "Peak より数 dB 低い", "A few dB below Peak" }, T { "Peak と同じ", "The same as Peak" }, T { "Peak より高い", "Above Peak" } }, 0 },

        { "1-4", T { "サンプルピークと本当のピーク", "Sample peak vs true peak" },
          T { "サンプル値がすべて −22 dBFS の信号で、TRUE PEAK がいくつを示すかを見る", "Every sample of this signal is at −22 dBFS: what does TRUE PEAK read?" },
          T { "▶ で再生し、②の PEAK と TRUE PEAK を見比べます。", "Press ▶ and compare PEAK and TRUE PEAK in ②." },
          { T { "TRUE PEAK はサンプルの「間」の波形の山まで計算します（4 倍オーバーサンプル）。", "TRUE PEAK also finds the waveform peaks between the samples (4× oversampling)." },
            T { "この信号はサンプルの間で 3 dB 高くなります。", "This signal peaks 3 dB higher between the samples." } },
          T { "−19 dBTP。サンプルの「間」で波形が 3 dB 高くなる。同じ信号をサンプル −1 dBFS で作ると +2 dBTP になり、DA 変換やエンコードでクリップする。配信では −1 dBTP 以下が目安。", "−19 dBTP. The waveform peaks 3 dB higher between the samples. The same signal built at −1 dBFS samples would read +2 dBTP and clip in D/A or encoding. Keep it under −1 dBTP for streaming." },
          Kind::Quiz, 4, { 2 }, ShowPeak | ShowTP,
          T { "TRUE PEAK はいくつを示す？", "What does TRUE PEAK read?" },
          { T { "−22 dBTP のまま", "Still −22 dBTP" }, T { "約 −19 dBTP", "About −19 dBTP" }, T { "約 −25 dBTP", "About −25 dBTP" } }, 1 },

        // ---------------------------------------------------------------- 2 loudness
        { "2-1", T { "LUFS は耳の重み付け", "LUFS is weighted like the ear" },
          T { "RMS −20 dBFS のピンクノイズで、③LUFS と RMS が同じになるかを確かめる", "With pink noise at −20 dBFS RMS, see whether ③ LUFS matches the RMS" },
          T { "▶ で再生し、③の M・S と ②の RMS を見比べます。", "Press ▶ and compare ③ M and S with ② RMS." },
          { T { "LUFS は K 特性（低域を削り、高域を少し上げる）で測り、左右のエネルギーを足します。", "LUFS uses K-weighting (trims the lows, lifts the highs a little) and adds both channels." },
            T { "左右が同じ音量なら、足すだけで約 +3 dB になります。", "With equal channels, adding them alone gives about +3 dB." } },
          T { "ずれる。左右のエネルギーが足され、K 特性も加わる。LUFS は「聴感上の大きさ」、RMS は「電気的な大きさ」。", "It differs: both channels add up, and K-weighting changes the balance. LUFS is perceived loudness; RMS is electrical level." },
          Kind::Quiz, 2, { 3 }, ShowRMS | ShowM | ShowS,
          T { "LUFS は RMS と同じ −20 になる？", "Will LUFS equal the RMS, −20?" },
          { T { "同じ −20 になる", "Yes, −20" }, T { "ずれる", "No, it differs" } }, 1 },

        { "2-2", T { "M・S・I の違い", "Momentary, short-term, integrated" },
          T { "ビートで ③の M（400 ms）・S（3 秒）・I（全体）の動き方の違いを見る", "On a beat, see how ③ M (400 ms), S (3 s) and I (whole programme) move" },
          T { "▶ で再生。M はキックごとに跳ね、S はゆっくり動き、I は時間とともに落ち着きます。Reset で I をやり直せます。", "Press ▶. M jumps with each kick, S drifts, I settles over time. Reset restarts I." },
          { T { "配信サービスは曲全体の大きさで音量をそろえます。", "Streaming services normalise by the loudness of the whole track." },
            T { "「全体」を表す値はどれでしょう。", "Which value stands for the whole?" } },
          T { "I（インテグレーテッド）。配信サービスは曲全体の I で音量をそろえる。M・S は場面ごとの変化を見るため。", "I (integrated). Streaming services normalise by the integrated loudness of the whole track; M and S show how sections change." },
          Kind::Quiz, 3, { 3 }, ShowM | ShowS | ShowI | ShowLRA,
          T { "−14 LUFS などの曲全体の目安と比べるのはどれ？", "Which one do you compare with a whole-track target such as −14 LUFS?" },
          { T { "M（400 ms）", "M (400 ms)" }, T { "S（3 秒）", "S (3 s)" }, T { "I（全体）", "I (integrated)" } }, 2 },

        { "2-3", T { "PLR とクレスト：ダイナミクスの余白", "PLR and crest: room for dynamics" },
          T { "④PLR（True peak − I）と CREST（Peak − RMS）で、アタックの余白を読む", "Read the room for attacks with ④ PLR (true peak − I) and CREST (peak − RMS)" },
          T { "▶ でビートを流し、④PLR と CREST を見ます。大きいほどアタックに余裕があります。", "Play the beat and watch ④ PLR and CREST. Larger means more room for the attacks." },
          { T { "リミッターはピークを押さえて、平均（LUFS）を持ち上げます。", "A limiter holds the peaks down and raises the average (LUFS)." },
            T { "PLR = True peak − I。分子と分母のどちらが動くかを考えます。", "PLR = true peak − I. Think about which side moves." } },
          T { "小さくなる。ピークは −1 dBTP あたりで止まったまま I だけが上がるので、差（PLR）が縮む。配信で音量を下げられると、平たく聞こえる。", "It shrinks. Peaks stay near −1 dBTP while I rises, so the gap (PLR) closes. After normalisation the track sounds flat." },
          Kind::Quiz, 3, { 4, 2, 3 }, ShowPLR | ShowCrest | ShowTP | ShowI,
          T { "強くリミッティングして LUFS を上げると、PLR はどうなる？", "Limit hard to raise the LUFS: what happens to PLR?" },
          { T { "大きくなる", "It grows" }, T { "小さくなる", "It shrinks" }, T { "変わらない", "It stays the same" } }, 1 },

        // ---------------------------------------------------------------- 3 gain staging
        { "3-1", T { "ベース（持続音）を −2 VU にそろえる", "Set the bass (sustained) to −2 VU" },
          T { "音量がずれたベースを、Input Gain で平均 −2 VU（スタート基準 −3〜+1 の中央）に合わせる", "The bass came in at the wrong level: bring its average to −2 VU (the middle of the start range, −3 to +1) with Input Gain" },
          T { "▶ で再生し、①VU の針が −2 VU 付近で安定するよう Input Gain を回します。基準は −18 dBFS RMS = 0 VU。", "Press ▶ and turn Input Gain until the ① VU needle settles near −2 VU. Reference: −18 dBFS RMS = 0 VU." },
          { T { "持続音は VU の針が安定します。針の「真ん中」を −2 に。右の表の「ゲイン後」は計測窓の平均です。", "A sustained sound keeps the needle steady. Put its middle at −2. After in the table is the average over the window." },
            T { "Input Gain をおよそ {v} にすると近づきます。", "Input Gain near {v} gets close." } },
          T { "出発点：持続音は VU −3〜+1（0 VU ＝ −18 dBFS）、Peak も −6 以下。打楽器は Peak 優先（3-2）。最後は耳で。", "Start: a sustained part at −3 to +1 VU (0 VU = −18 dBFS), peaks under −6. Drums go by Peak (3-2). Finish by ear." },
          Kind::Gain, 3, { 1 }, ShowVU | ShowPeak | ShowRMS, {}, {}, 0, Metric::VU, -2.0f, 0.5f, false, StemBass },

        { "3-2", T { "キックは Peak で −12 dBFS に", "Peak the kick at −12 dBFS" },
          T { "アタックの強いキックを、②Peak で −12 dBFS に合わせる（VU では見落とす音）", "Set a punchy kick to −12 dBFS on ② Peak (a sound a VU underreads)" },
          T { "▶ で再生し、②PEAK の数値が −12 dBFS 前後になるよう Input Gain を回します。", "Press ▶ and turn Input Gain until ② PEAK reads around −12 dBFS." },
          { T { "Peak は計測窓の中の最大値で比べます。VU の針は低く見えますが気にしません。", "Peak is compared as the maximum over the window. Ignore the VU needle reading low." },
            T { "Input Gain をおよそ {v} にすると近づきます。", "Input Gain near {v} gets close." } },
          T { "キックやスネアは VU・RMS が低く出て正常（Peak −12 で RMS −24 前後）。無理に 0 VU へ上げず Peak 優先（上限 −6）。", "Kick and snare read low on VU and RMS, and that is normal (RMS near −24 at Peak −12). Go by Peak (ceiling −6), not 0 VU." },
          Kind::Gain, 3, { 2 }, ShowPeak | ShowTP | ShowVU, {}, {}, 0, Metric::Peak, -12.0f, 0.5f, false, StemKick },

        { "3-3", T { "どのパートも同じ大きさへ（LUFS）", "Every part to the same loudness (LUFS)" },
          T { "課題ごとに違うパート（キック・ベース・スネア・リード）を、③LUFS の S で −20 LUFS に合わせる", "Each problem brings a different part (kick, bass, snare, lead): set it to −20 LUFS on ③ S" },
          T { "▶ で再生し、③の S（3 秒）が −20 になるよう Input Gain を回します。［別の課題］で次のパートへ。", "Press ▶ and turn Input Gain until ③ S (3 s) reads −20. New problem = the next part." },
          { T { "パートごとに Peak・VU の見え方は違いますが、LUFS でそろえると聴感の大きさがそろいます。MSN060 Balance の準備です。", "Peak and VU read differently per part, but matching LUFS matches perceived loudness. This prepares MSN060 Balance." },
            T { "Input Gain をおよそ {v} にすると近づきます。", "Input Gain near {v} gets close." } },
          T { "全パートを同じラウドネスにそろえておけば、フェーダー 0 dB ＝ 同じ大きさ。そこからの段差がそのまま「バランス」になります。", "With every part at the same loudness, fader 0 dB means equal loudness — every step from there is the balance itself." },
          Kind::Gain, 3, { 3 }, ShowS | ShowM | ShowPeak, {}, {}, 0, Metric::LufsS, -20.0f, 0.5f, false, StemRotate },

        { "3-4", T { "True Peak を天井（−9 dBTP）まで上げる", "Raise it up to the ceiling (−9 dBTP)" },
          T { "小さく入ったビートを、True Peak が −9 dBTP の天井を超えない範囲でできるだけ上げる（−9.5〜−8.5 dBTP）", "The beat came in low: raise it as far as possible without passing the −9 dBTP ceiling (−9.5 to −8.5 dBTP)" },
          T { "▶ で再生し、②TRUE PEAK max を見ながら Input Gain を上げます。赤くなったら超えています。", "Press ▶ and raise Input Gain while watching ② TRUE PEAK max. Red means you went over." },
          { T { "判定は計測窓の中の True Peak 最大値。天井（−9 dBTP）を超えたら不合格です（この幅はどの難易度でも同じ）。", "Judged on the true-peak maximum over the window. Over the −9 dBTP ceiling fails (the width is the same at every level)." },
            T { "Input Gain をおよそ {v} にすると −9 dBTP 付近になります。", "Input Gain near {v} lands around −9 dBTP." } },
          T { "天井は場面で変わります。MIX の出発点は Peak −12〜−6、配信・CD の最終出力は −1 dBTP 以下。サンプルピークだけだと変換後にクリップすることも（1-4）。", "The ceiling depends on the scene: a mix starts at Peak −12 to −6, a final streaming / CD output stays under −1 dBTP. Sample peak alone can clip after conversion (1-4)." },
          Kind::Gain, 3, { 2 }, ShowTP | ShowPeak | ShowI, {}, {}, 0, Metric::TruePeak, -9.0f, 0.5f, true, StemBeat, true },

        // ---------------------------------------------------------------- 9 free
        { "9-1", T { "自由練習：メーターブリッジ", "Free practice: meter bridge" },
          T { "DAW の音をそのまま測る。Input Gain はゲイン調整として使える", "Meter the DAW audio as it is. Input Gain works as a plain gain trim" },
          T { "トラックやマスターに挿して、①〜④のメーターを見比べます。音源を Demo／Sample にすると内蔵素材でも練習できます。", "Insert it on a track or the master and compare meters ① to ④. Switch the source to Demo / Sample to practise on built-in material." },
          { T { "①VU＝平均、②Peak／TP＝瞬間、③LUFS＝聴感、④PLR＝余白。", "① VU = average, ② Peak / TP = instant, ③ LUFS = perceived, ④ PLR = room for attacks." },
            T { "迷ったら：出発点は Peak −6 以下・持続音は VU −3〜+1、パートは LUFS でそろえ、最後は −1 dBTP。そして最後は耳。", "Rule of thumb: start with Peak under −6 and sustained parts at −3 to +1 VU, match parts in LUFS, end at −1 dBTP — and finish by ear." } },
          T { "メーターは「何を・どの時間で」見ているかで答えが違います。目的に合ったメーターを選ぶのがゲイン調整の第一歩です。", "Each meter answers a different question (what, over what time). Picking the right one is the first step of gain staging." },
          Kind::Free, 3, { 1, 2, 3, 4 }, ShowVU | ShowPeak | ShowTP | ShowS | ShowI | ShowPLR },
    };
    return m;
}

inline int numMissions() { return (int) missions().size(); }
/** Lessons = every mission but the last one (free practice, no judging): that one is the display set of My Mix. */
inline int numLessons() { return numMissions() - 1; }
inline const Mission& myMixDisplay() { return missions().back(); }
inline const Mission& missionAt (int i) { return missions()[(size_t) juce::jlimit (0, numMissions() - 1, i)]; }

struct Challenge
{
    int mission = 0;
    uint32_t seed = 1;
    float hiddenDb = 0.0f;    // gain applied to the material before your Input Gain
    int stem = StemBeat;      // resolved
};

inline Challenge makeChallenge (int missionIdx, uint32_t seed)
{
    const auto& m = missionAt (missionIdx);
    uint64_t z = (uint64_t) seed + 0x9e3779b97f4a7c15ULL;   // splitmix64: nearby seeds give unrelated problems
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL; z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL; z ^= z >> 31;
    juce::Random r ((juce::int64) (z >> 1));
    Challenge c; c.mission = missionIdx; c.seed = seed;
    c.stem = m.stem == StemRotate ? (int) (seed % 4u) : m.stem;
    if (m.kind == Kind::Gain)
    {
        const bool low = m.hiddenLowOnly || r.nextFloat() < 0.6f;
        // half-dB steps; too hot is kept small (+1 to +2 dB) so the start stays under −6 dBFS peak
        const float v = low ? -(6.0f + 9.0f * r.nextFloat()) : (1.0f + 1.0f * r.nextFloat());
        c.hiddenDb = std::round (v * 2.0f) * 0.5f;
    }
    return c;
}

inline const char* stemName (int s, bool ja)
{
    static const char* j[4] { "キック", "ベース", "スネア", "リード" };
    static const char* e[4] { "Kick", "Bass", "Snare", "Lead" };
    if (s < 0 || s > 3) return ja ? "ビート" : "Beat";
    return (ja ? j : e)[s];
}

inline const char* metricName (Metric k, bool ja)
{
    switch (k)
    {
        case Metric::VU:       return ja ? "VU（平均）" : "VU (average)";
        case Metric::Peak:     return ja ? "Peak（最大）" : "Peak (max)";
        case Metric::LufsS:    return ja ? "LUFS（窓の平均）" : "LUFS (window)";
        case Metric::TruePeak: return ja ? "True Peak（最大）" : "True peak (max)";
    }
    return "";
}
inline const char* metricUnit (Metric k)
{
    switch (k) { case Metric::VU: return "VU"; case Metric::Peak: return "dBFS"; case Metric::LufsS: return "LUFS"; case Metric::TruePeak: return "dBTP"; }
    return "";
}
} // namespace ms10
