# Mix Study Note 010 Gain & Meter — by Johan Plus Kei

**無料配布中 / Free.** VST3 / AU / Standalone（Mac: Apple Silicon / Intel）

メーターの読み方（VU・Peak・True Peak・LUFS）と、Input Gain でのゲインステージングを練習するプラグインです。Mix Study Note シリーズの最初に挿す 010 番。旧 **Meter Bridge Lab** を作り直したものです。
Practise reading meters (VU, peak, true peak, LUFS) and gain staging with Input Gain. The first plug-in of the Mix Study Note series, rebuilt from **Meter Bridge Lab**.

| 練習 / Lessons | 自分の曲 / My Mix |
|---|---|
| [![MSN010 Gain & Meter](docs/after_1.1.2_m31_gain_judged.png)](https://github.com/kazufumi01/MeterBridgeLab/releases/latest) | [![MSN010 My Mix](docs/after_1.1.1_mymix.png)](https://github.com/kazufumi01/MeterBridgeLab/releases/latest) |
| 3-1 VU 0 に合わせる（判定後）/ Gain to 0 VU, judged | 自分の曲のゲインとメーター / your own track |

- **自分の曲 / My Mix**（DAW の既定）：自分のトラックに挿して Input Gain とメーターブリッジとして使えます。［ゲインを提案］で平均 VU を 0 VU に合わせる値を入れ、目安ランプ（点数なし）で行き過ぎを知らせます。
  **My Mix** (default in a DAW): use it on your own track as Input Gain plus a meter bridge, with a gain suggestion and guide lights (no score).
- **練習 / Lessons**（Standalone の既定）：メーターのクイズ 7 本とゲイン課題 4 本。耳と目で調整して［判定する］、［答え合わせ］で答えが分かります。
  **Lessons** (default in Standalone): 7 meter quizzes and 4 gain missions. Press **Judge**; **Reveal** shows the answer.
- ダウンロード / Download: [Releases](https://github.com/kazufumi01/MeterBridgeLab/releases/latest)
  - Mac（macOS 11+、AU / VST3 / Standalone）：`*-mac.pkg` インストーラー、または `*-mac.zip`（手動。zip 内の HOW_TO_INSTALL.txt を参照）
    Mac: `*-mac.pkg` installer, or `*-mac.zip` for manual install (see HOW_TO_INSTALL.txt).
  - Windows（10 / 11 64bit、VST3 / Standalone）：`*-win64.exe` インストーラー、または `*-win64.zip`（手動）
    Windows: `*-win64.exe` installer, or `*-win64.zip` for manual install.
- Mac 版は未公証です。pkg を開いて止められたら「システム設定 › プライバシーとセキュリティ」の「このまま開く」を押してください（macOS 14 以前は pkg を右クリック › 開く）。zip 版は初回にターミナルで検疫フラグを外します。
  Mac builds are not notarized: if the pkg is blocked, click **Open Anyway** in System Settings › Privacy & Security (macOS 14 or earlier: right-click the pkg › Open).
- **Windows 版は実機で動作未検証です**（自動ビルド、コード署名なし。「PC が保護されました」→「詳細情報」→「実行」）。不具合は Issues へ。
  **The Windows build is untested on real hardware** (automated build, not code-signed). Please report problems via Issues.
- 旧 Meter Bridge Lab 1.0.0 は [v1.0.0](https://github.com/kazufumi01/MeterBridgeLab/releases/tag/v1.0.0) からダウンロードできます（別のプラグインとして共存できます）。
  The previous Meter Bridge Lab 1.0.0 stays available at [v1.0.0](https://github.com/kazufumi01/MeterBridgeLab/releases/tag/v1.0.0) and can be installed alongside.

Mix Study Note シリーズは、番号順に立ち上げていくと卓の信号の流れどおりに MIX が進むように並べています（010 Gain & Meter → 020 Cleanup → 025 Dynamic Cleanup → … → 060 Balance → 065 Pan & Width → …）。
The Mix Study Note numbers follow the console signal flow, so opening them in order walks you through a mix.

- 学習ノート / Study notes: https://kazufumi01.github.io/ （初級 1 ゲイン / Basic 1 Gain、メーターノート / Meter note）
- 日本語での解説はブログで → [jpk.seesaa.net](https://jpk.seesaa.net/) / Japanese tutorials on my blog: [jpk.seesaa.net](https://jpk.seesaa.net/)

© 2026 Johan Plus Kei, Kazufumi Nishida. 無料で使えますが、無断の再配布・販売はできません（同梱の license.txt）。
Free to use; please do not redistribute or sell (see license.txt). Uses JUCE and the VST3 SDK; VST is a trademark of Steinberg Media Technologies GmbH.

---

## 開発メモ / Development
- ビルド：`./build.sh`（ユニバーサル。ビルド後にユーザーのプラグインフォルダへコピーする）
- テスト：`test/run.sh`、画面：`test/shot`
- 配布 zip：`packaging/mac/build_zip.sh MeterBridge "MSN010 Gain and Meter" MSN010-GainMeter <ver>`
- インストーラー（Mac）：`packaging/mac/build_pkg.sh MeterBridge "MSN010 Gain and Meter" MSN010-GainMeter <ver> com.jpk.msn010`
- Windows：Actions の「Build Windows」を手動実行（release_tag に `v<ver>` で Release に添付）
- 仕様は SPEC.md、経緯は DECISIONS.md、現在地は HANDOFF.md
- 共通コード：ThirdParty/jpk-lab-core（jpk-lab-core/tools/vendor.sh で同期。ここでは編集しない）

---

**Johan Plus Kei** — [Spotify](https://open.spotify.com/artist/30PV2gqUbDDwvuWtKaok0x) ・ [Apple Music](https://music.apple.com/us/artist/johan-plus-kei/519360150) ・ [X](https://x.com/johanpluskei) ・ [Instagram](https://www.instagram.com/johanpluskei) ・ [Learning labs](https://kazufumi01.github.io/)

## Support / 支援

Mix Study Note 010 Gain & Meter is free. If it helps your mixing or your classes, you can support development with a one-time tip via [PayPal](https://paypal.me/johanpluskei). More ways to help: <https://kazufumi01.github.io/support/>

Mix Study Note 010 Gain & Meter は無料です。ミックスや授業で役立ったら、[PayPal](https://paypal.me/johanpluskei) からの投げ銭で開発を支えていただけるとうれしいです。
