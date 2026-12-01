#pragma once
#include <vector>

// =============================================================================
//  7 experiments. Each plays one test signal, points at numbered meters
//  (1 VU · 2 Peak/TP · 3 LUFS · 4 PLR) and asks for a prediction first.
//  "show" picks the live values in the 今 / Now box.
// =============================================================================
enum Show { ShowVU = 1, ShowPeak = 2, ShowTP = 4, ShowPPM = 8, ShowRMS = 16, ShowM = 32, ShowS = 64, ShowI = 128, ShowPLR = 256, ShowCrest = 512, ShowLRA = 1024 };

struct Experiment
{
    const char* titleJa; const char* titleEn;
    const char* textJa;  const char* textEn;
    const char* predictJa; const char* predictEn;
    const char* answerJa; const char* answerEn;
    int signal; std::vector<int> badges; int show;
};

inline const std::vector<Experiment>& experiments()
{
    static const std::vector<Experiment> E =
    {
        { "VU は「平均」を見る", "VU reads the average",
          "1 kHz・ピーク −18 dBFS のサイン波を流します。①VU と ②Peak を見比べてください。VU は基準（−18 dBFS = 0 VU）に合わせて 0 を指し、Peak は −18 dBFS を示します。",
          "Play a 1 kHz sine at −18 dBFS peak. Compare ① VU with ② Peak. With the reference at −18 dBFS = 0 VU, the needle sits at 0 and Peak reads −18 dBFS.",
          "針は 0 VU 付近？ それとも振り切れる？", "Will the needle sit near 0 VU, or slam?",
          "0 VU。VU は 300 ms かけて平均的なレベルを示す。基準を −14 にすると針は −4 VU に下がる",
          "0 VU. The VU shows the average over ~300 ms. Set the reference to −14 and the needle drops to −4 VU.",
          0, { 1, 2 }, ShowVU | ShowPeak | ShowRMS },

        { "短い音は VU に映らない", "Short sounds barely move a VU",
          "同じ −18 dBFS のサインを 5・10・50・300・1000 ms の長さで鳴らします。②Peak は毎回 −18 を示しますが、①VU の針はどこまで振れるでしょう？",
          "The same −18 dBFS sine plays for 5, 10, 50, 300 and 1000 ms. ② Peak reads −18 every time. How far does the ① VU needle move?",
          "5 ms の音で針はどこまで上がる？", "How far does the needle rise for a 5 ms burst?",
          "5 ms ではほぼ動かず、300 ms でやっと 0 VU 付近に届く。VU だけ見ているとアタックの大きさを見落とす",
          "5 ms barely moves it; it takes ~300 ms to reach 0 VU. Watching only a VU hides how big the attacks are.",
          1, { 1, 2 }, ShowVU | ShowPeak },

        { "PPM は 10 ms で追いつく", "A PPM catches up in 10 ms",
          "同じバーストで、PPM（EBU）の棒に注目します。PPM は約 10 ms の立ち上がりで、VU より速く Peak より遅い「中間」の針です。下がるときは 2.8 秒で 24 dB とゆっくり戻ります。",
          "Same bursts; watch the PPM (EBU) bar. It rises in about 10 ms — faster than a VU, slower than Peak — and falls back slowly, 24 dB in 2.8 s.",
          "5 ms のバーストで PPM は Peak より何 dB 低い？", "For the 5 ms burst, how far below Peak does the PPM read?",
          "5 ms では数 dB 低く、10 ms 以上ではほぼ一致する。放送で PPM が使われるのは、聞こえる大きさとピークの中間を素早く見られるから",
          "A few dB low at 5 ms, nearly equal from 10 ms on. Broadcast uses PPMs because they track something between loudness and peak, quickly.",
          1, { 2 }, ShowPeak | ShowPPM | ShowVU },

        { "サンプルピークと真のピーク", "Sample peak vs true peak",
          "サンプル値がすべて −1 dBFS の信号を流します。②の Peak は −1 dBFS ですが、TRUE PEAK はいくつを示すでしょう？",
          "Every sample of this signal is at −1 dBFS. ② Peak reads −1 dBFS. What does TRUE PEAK read?",
          "TRUE PEAK は −1 dBTP のまま？", "Does TRUE PEAK stay at −1 dBTP?",
          "+2 dBTP。サンプルの「間」で波形が 3 dB 高くなる。DA 変換やエンコードでクリップするので、配信では −1 dBTP 以下が目安",
          "+2 dBTP. The waveform peaks 3 dB higher between the samples, which clips in D/A or encoding. Keep it under −1 dBTP for streaming.",
          4, { 2 }, ShowPeak | ShowTP },

        { "LUFS は耳の重み付け", "LUFS is weighted like the ear",
          "RMS −20 dBFS のピンクノイズを流します。③LUFS と RMS は同じ値になるでしょうか？ 低域を削り、高域を少し持ち上げる K 特性で測っているのがポイントです。",
          "Play pink noise at −20 dBFS RMS. Will ③ LUFS match the RMS? The key is K-weighting: it trims the lows and lifts the highs a little.",
          "LUFS は RMS と同じ −20？", "Will LUFS equal the RMS, −20?",
          "ステレオなので左右のエネルギーが足され、K 特性も加わって RMS とはずれる。LUFS は「聴感上の大きさ」、RMS は「電気的な大きさ」",
          "It differs: both channels add up, and the K-weighting changes the balance. LUFS is perceived loudness; RMS is electrical level.",
          2, { 3 }, ShowRMS | ShowM | ShowS },

        { "M・S・I の違い", "Momentary, short-term, integrated",
          "ビートを流し、③の M（400 ms）、S（3 秒）、I（全体）を見比べます。M はキックごとに跳ね、S はゆっくり動き、I は時間とともに落ち着きます。Reset で I をやり直せます。",
          "Play the beat and compare ③ M (400 ms), S (3 s) and I (whole programme). M jumps with each kick, S drifts, I settles over time. Reset restarts I.",
          "曲全体の目安（−14 LUFS など）と比べるのはどれ？", "Which one do you compare with a target such as −14 LUFS?",
          "I（インテグレーテッド）。配信サービスは曲全体の I で音量をそろえる。M・S は場面ごとの変化を見るため",
          "I (integrated). Streaming services normalise by the integrated loudness of the whole track; M and S show how sections change.",
          3, { 3 }, ShowM | ShowS | ShowI | ShowLRA },

        { "PLR とクレスト：ダイナミクスの余白", "PLR and crest: room for dynamics",
          "④PLR は「真のピーク − インテグレーテッド」。CREST はピークと RMS の差です。ビートで数値を見て、−14 LUFS でも PLR が大きい音は、ノーマライズ後もアタックが生きています。",
          "④ PLR is true peak minus integrated loudness; CREST is peak minus RMS. On the beat, a large PLR at −14 LUFS means the attacks survive normalisation.",
          "このビートの PLR は 6 dB より大きい？ 小さい？", "Is this beat's PLR above or below 6 dB?",
          "大きいほど音の立ち上がりに余裕がある。強くリミッティングすると LUFS は上がるが PLR が縮み、配信で下げられたときに平たく聞こえる",
          "Larger means more room for transients. Heavy limiting raises LUFS but shrinks PLR, and after normalisation it sounds flat.",
          3, { 4, 2, 3 }, ShowPLR | ShowCrest | ShowTP | ShowI },
    };
    return E;
}
