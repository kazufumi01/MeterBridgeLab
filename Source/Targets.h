#pragma once
// MSN010 TARGET: the line you steer toward on the meters. A display aid (the missions keep their own fixed targets).
//   Basis: LUFS (short-term, existing) / RMS (300 ms) / PEAK (sample peak hold) / VU (average needle).
//   Each preset says in which scene to pick it (short text on screen + the SCENE menu, JA / EN).
#include <juce_core/juce_core.h>
#include <array>
#include <vector>
#include "LabMission.h"

namespace ms10
{
enum Basis { BLufs = 0, BRms = 1, BPeak = 2, BVu = 3, kNumBasis = 4 };

inline const char* basisName (int b) { static const char* n[] { "LUFS", "RMS", "PEAK", "VU" }; return n[juce::jlimit (0, 3, b)]; }
inline const char* basisUnit (int b) { static const char* n[] { "LUFS", "dBFS", "dBFS", "VU" }; return n[juce::jlimit (0, 3, b)]; }
inline float basisMin (int b) { static const float v[] { -36.0f, -36.0f, -24.0f, -12.0f }; return v[juce::jlimit (0, 3, b)]; }
inline float basisMax (int b) { static const float v[] { -6.0f, -6.0f, 0.0f, 3.0f }; return v[juce::jlimit (0, 3, b)]; }
/** Value a basis starts with when you switch to it (the first preset of the basis). */
inline float basisDefault (int b) { static const float v[] { -14.0f, -18.0f, -6.0f, -2.0f }; return v[juce::jlimit (0, 3, b)]; }
inline float clampTarget (int b, float v) { return juce::jlimit (basisMin (b), basisMax (b), v); }

struct TargetPreset
{
    int basis;
    float value;
    jpk::lab::Text name;    // scene
    jpk::lab::Text use;     // when to choose it (short, shown on screen)
};

inline const std::vector<TargetPreset>& targetPresets()
{
    using T = jpk::lab::Text;
    static const std::vector<TargetPreset> p {
        { BLufs, -19.5f, T { "MIX START（出発点）", "MIX START (starting point)" },
                         T { "出発点の目安（−21〜−18 の中央）。セクションを比べる補助で、固定の目標ではありません。画面は S（3 秒）。", "A starting guide (middle of −21 to −18) to compare sections, not a fixed goal. Read here on S (3 s)." } },
        { BLufs, -14.0f, T { "配信（Spotify・YouTube）", "Streaming (Spotify, YouTube)" },
                         T { "完成した曲の配信用。曲全体の Integrated で比べます。これより大きいと再生時に下げられます。", "For a finished track going to streaming. Compare the Integrated value. Louder than this gets turned down on playback." } },
        { BLufs, -16.0f, T { "Apple Music・ポッドキャスト", "Apple Music, podcasts" },
                         T { "Apple Music の音量そろえやポッドキャスト向け。−14 より少し余裕を持たせたいとき。", "For Apple Music normalisation and podcasts. Pick it when you want a little more room than −14." } },
        { BLufs, -23.0f, T { "放送（EBU R128）", "Broadcast (EBU R128)" },
                         T { "テレビ・ラジオ向け。放送局の規格は −23 LUFS です。", "For TV and radio. The broadcast standard is −23 LUFS." } },
        { BLufs, -20.0f, T { "マスタリング前のミックス", "Mix before mastering" },
                         T { "ミックスを渡す前の目安。Short-term が −20 前後なら、あとで 4〜6 dB 上げる余白が残ります。", "A guide for a mix you hand over. Short-term near −20 leaves 4 to 6 dB to raise later." } },
        { BRms, -18.0f, T { "MIX START（出発点）", "MIX START (starting point)" },
                        T { "出発点は −18 dBFS RMS（−21 は余裕側）。0 VU と同じ基準です。打楽器は Peak 優先。", "Start at −18 dBFS RMS (−21 is the roomier side), the same reference as 0 VU. Put Peak first for drums." } },
        { BRms, -21.0f, T { "余裕のあるミックス", "Roomy mix" },
                        T { "ダイナミクスを残したい録音・ミックス向け。ピークが −6 dBFS を超えにくくなります。", "For recordings and mixes that keep their dynamics. Peaks rarely pass −6 dBFS." } },
        { BRms, -14.0f, T { "完成したマスター", "Finished master" },
                        T { "密度の高いマスターの平均。VU は +3 を超えるので、VU 基準を −14 にして見ます。", "Average of a dense master. The VU goes past +3, so set the VU reference to −14 to read it." } },
        { BPeak, -6.0f, T { "MIX START（出発点）", "MIX START (starting point)" },
                        T { "出発点の上限は −6 dBFS（範囲 −12〜−6）。打楽器は Peak を最優先に。", "The start ceiling is −6 dBFS (range −12 to −6). Put Peak first for drums." } },
        { BPeak, -12.0f, T { "トラック単体（キックなど）", "Single track (kick etc.)" },
                         T { "単独パートの頭を −12 前後に。足し合わせても 2 ミックスで当たりません。", "Set a single part's peaks near −12 so the sum does not clip the stereo bus." } },
        { BPeak, -1.0f, T { "配信・CD の最終出力", "Final output for streaming / CD" },
                        T { "True Peak −1 dBTP 以下。変換やエンコードでのクリップを避けます。", "Keep true peak at or under −1 dBTP to avoid clipping in conversion and encoding." } },
        { BVu, -2.0f, T { "MIX START（出発点）", "MIX START (starting point)" },
                      T { "出発点は 0 VU 前後（−3〜+1）。ここでは中央寄りの −2。持続音向けで、打楽器は Peak 優先。", "Start near 0 VU (−3 to +1); −2 is the middle here. For sustained sounds; drums go by Peak." } },
        { BVu, 0.0f, T { "基準トーン合わせ", "Reference tone" },
                     T { "1 kHz のテストトーンを 0 VU に。機器の入出力レベルを合わせるときに使います。", "Put a 1 kHz test tone at 0 VU. Use it to line up the levels of equipment." } },
    };
    return p;
}

/** The preset that matches basis + value (within 0.05), or -1 for a custom value. */
inline int findPreset (int basis, float value)
{
    const auto& p = targetPresets();
    for (int i = 0; i < (int) p.size(); ++i)
        if (p[(size_t) i].basis == basis && std::abs (p[(size_t) i].value - value) < 0.05f) return i;
    return -1;
}

/** What to say when no preset matches (a value you dragged to). */
inline jpk::lab::Text customUse()
{
    return jpk::lab::Text { "自分で決めた値です。左の SCENE から、場面ごとの目安を選べます。", "Your own value. Pick a scene from SCENE for a guide." };
}
} // namespace ms10
