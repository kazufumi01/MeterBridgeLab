# Meter Bridge Lab（JUCE プラグイン）

by Johan Plus Kei — VU・サンプルピーク・True Peak・PPM・RMS・LUFS（M / S / I / LRA）・PLR を1画面に並べ、各メーターが「どの時間を・どんな重み付けで見ているか」を並べて比較し、7つの内蔵実験で学べるメーターブリッジ・プラグイン（VST3 / AU / Standalone）。

![Meter Bridge Lab](docs/screenshot-main.png)

🔗 **学習ラボ・関連ページ / Learning labs & links：** [Learning labs（GitHub Pages）](https://kazufumi01.github.io/) ・ [メーターノート（Web 学習版）](https://kazufumi01.github.io/meter-note/) ・ [目次・解説記事（Seesaa・日本語）](https://jpk.seesaa.net/article/521891797.html)

## ⬇️ ダウンロード / Download

**[最新版をダウンロード / Download latest](https://github.com/kazufumi01/MeterBridgeLab/releases/latest)** — 無料配布中 / Free

| | 手動インストール（おすすめ） | インストーラー |
|---|---|---|
| **Mac**（macOS 11+, Apple Silicon / Intel） | [`MeterBridgeLab-1.0.0-mac.zip`](https://github.com/kazufumi01/MeterBridgeLab/releases/latest/download/MeterBridgeLab-1.0.0-mac.zip) | [`MeterBridgeLab-1.0.0-mac.pkg`](https://github.com/kazufumi01/MeterBridgeLab/releases/latest/download/MeterBridgeLab-1.0.0-mac.pkg) |
| **Windows**（10 / 11, 64bit）⚠️未検証 | [`MeterBridgeLab-1.0.0-win64.zip`](https://github.com/kazufumi01/MeterBridgeLab/releases/latest/download/MeterBridgeLab-1.0.0-win64.zip) | [`MeterBridgeLab-1.0.0-win64.exe`](https://github.com/kazufumi01/MeterBridgeLab/releases/latest/download/MeterBridgeLab-1.0.0-win64.exe) |

- インストール方法：**[INSTALL.md](INSTALL.md)**（日本語 / English）
- ⚠️ **Windows 版は実機での動作確認ができていません**（自動ビルドで作成。VST3 と Standalone）。 / The Windows build is untested on real hardware.
- Apple の公証・Windows のコード署名をしていないため、初回のみ警告が出ます。
- 不具合・要望は [Issues](https://github.com/kazufumi01/MeterBridgeLab/issues) へ。

---

## 主な機能

- **主要メーターを1画面で同時比較**
  - **VU メーター（L / R）**：300 ms で 99 % に達する2次機械モデル（約 1 % のオーバーシュート再現）。基準レベルを **−18 / −14 / −20 dBFS = 0 VU** からワンクリック切替
  - **Sample Peak & True Peak**：サンプルピークに加え、48タップ Blackman-Harris 窓付き sinc による **4倍オーバーサンプリング True Peak（dBTP）** を同時表示（ピークホールド付き）
  - **PPM & RMS**：EBU Type I PPM（約 10 ms 立ち上がり・2.8 秒で 24 dB 復帰）と 300 ms スライディング RMS バーを並列表示
  - **ラウドネスメーター（ITU-R BS.1770 K特性）**：Momentary（400 ms）・Short-term（3 s）・Integrated（絶対 −70 LUFS / 相対 −10 LU ゲーティング）・LRA（Loudness Range）をリアルタイム計測
  - **直近 10 秒のラウドネス履歴グラフ**：Momentary / Short-term の推移とターゲットライン（**−14 / −16 / −23 LUFS** 切替）を可視化
  - **ダイナミクス指標**：**PLR**（True Peak − Integrated LUFS）と **Crest Factor**（Peak − RMS）を表示し、ノーマライズ後にアタックの余白が残るかを確認可能
- **Learn モード（5種の内蔵テスト信号 × 7つの実験）**
  - 「予想する → テスト信号を流す → 該当番号のメーターを見る → 答えを見る」の順で、メーターごとの振る舞いの違いを体験学習
  - 内蔵テスト信号：1 kHz サイン波（−18 dBFS）／5・10・50・300・1000 ms トーンバースト／ピンクノイズ（−20 dBFS RMS）／ドラム＆ベース＋パッドのビート／サンプル間ピーク検証信号（サンプル値 −1 dBFS・True Peak +2 dBTP）
  - Learn を閉じれば通常のメーターブリッジとして DAW トラック／マスターバスで常時使用可能
- **表示・操作**：Reset（Integrated・最大値の再計測）、画面ズーム、日本語 / English 切替

---

## ビルド

```bash
./build.sh            # 手元の JUCE（~/Documents/jpkplugins/JUCE）を使う。無ければ CMake が JUCE 9.0.4 を取得
```

- Windows は GitHub Actions（`.github/workflows/build-win.yml`、手動実行）で VST3 / Standalone をビルドし、Inno Setup でインストーラーを作成
- Mac のインストーラー作成：`packaging/mac/build_pkg.sh [version]` ／ `packaging/mac/build_zip.sh [version]`（出力は `dist/`）

## ライセンス

JUCE は **Starter ライセンス** で使用。配布物はフリーウェア使用許諾（`packaging/mac/resources/license.txt`）に従います。
ソースは学習目的で公開していますが、無断での再配布・販売はできません。

---

**Johan Plus Kei** — [Spotify](https://open.spotify.com/artist/30PV2gqUbDDwvuWtKaok0x) ・ [Apple Music](https://music.apple.com/us/artist/johan-plus-kei/519360150) ・ [X](https://x.com/johanpluskei) ・ [Instagram](https://www.instagram.com/johanpluskei) ・ [Learning labs](https://kazufumi01.github.io/)

## Support / 支援

Meter Bridge Lab is free. If it helps your mixing or your classes, you can support development with a one-time tip via [PayPal](https://paypal.me/johanpluskei). More ways to help: <https://kazufumi01.github.io/support/>

Meter Bridge Lab は無料です。ミックスや授業で役立ったら、[PayPal](https://paypal.me/johanpluskei) からの投げ銭で開発を支えていただけるとうれしいです。
