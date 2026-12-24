# Nature Clock (Chrome Extension & M5Stack Tab5 Firmware)

![Nature Clock — 実際の4季節スクリーンショット](./thumbnail.png)

見ているだけで楽しい自然の風景時計 **Nature Clock** のプロジェクトです。  
元の Chrome 拡張機能版と、**M5Stack Tab5 (ESP32-P4 + ESP32-C6)** 向け完全移植ファームウェア（PlatformIO）を含んでいます。

## スクリーンショット（実際のファームウェア描画出力 / 1280×720）

| 春（朝・虹・桜・家族・鳥・犬猫） | 夏（夕暮れ・飛行機・ホタル・キツネ＆リス） |
| :---: | :---: |
| ![Spring](./screenshots/spring.png) | ![Summer Dusk](./screenshots/summer_dusk.png) |
| **秋（午後・紅葉・落ち葉・馬＆羊）** | **冬（夜・オーロラ・雪景色・フクロウ）** |
| ![Autumn](./screenshots/autumn.png) | ![Winter Night](./screenshots/winter_night.png) |

## ディレクトリ構成

- `/` — Chrome 拡張機能版 (`manifest.json`, `index.html`, `script.js`, `style.css`, `background.js`, `icon.png`)
- `tab5_firmware/` — M5Stack Tab5 用ファームウェア (ESP32-P4, 1280×720 MIPI-DSI, ES8388 スピーカー, RX8130CE RTC, INA226 電源監視)

## M5Stack Tab5 ファームウェアの主な機能

- **リアルタイム天気・時刻同期 (Wi-Fi / ESP32-C6)**
  - Wi-Fi スキャン＆タッチキーボード入力で SSID 選択・接続・自動保存
  - NTP 時刻同期 + RX8130CE ハードウェア RTC 保持
  - Open-Meteo API による現在地の天気・気温・風速・台風/雷雨リアルタイム反映
- **四季・時間帯・天気で変化する自然描写**
  - 春・夏・秋・冬 / 朝・昼・夕・夜の空色、太陽、月齢（光る部分のみリアル描画）、星・12星座・流星群・オーロラ・花火大会
  - 立体雲、雨・小雨・雷雨・雪・強風・台風、木や屋根の積雪と落雪、風になびく草・落ち葉
  - 家族の散歩・手つなぎ・キス・なわとび・おにごっこ・雪だるま作り・朝のラジオ体操・超レアな UFO イベント
  - 多彩な動物（ねこ・たぬき・きつね・いぬ・ひつじ・やぎ・うま・にわとり＆ひよこ・クマ・リス・フクロウ・鳥の群れ）と季節の虫（ちょうちょ・てんとう虫・カブトムシ・クワガタ・セミ・バッタ・コオロギ・鈴虫・ホタル）
- **実録の環境音＆生き物の鳴き声 (16kHz 4-bit IMA-ADPCM)**
  - 風・草ずれ・雨・傘に当たる雨音・雷・飛行機・花火・ラジオ体操ピアノに加え、動物・鳥・フクロウ・ひぐらし・セミ・鈴虫・コオロギは実際の自然録音を搭載
  - 画面右下のスピーカーボタンおよび設定画面から ON/OFF・音量調整が可能
- **高精細 UI・設定・デバッグモード**
  - 8-bit アンチエイリアスフォント（Noto Sans / Noto Sans CJK JP）による滑らかな時計表示
  - 解像度切替（標準 640×360 / 高精細 1024×576 / ネイティブHD 1280×720）、照度センサー自動輝度調整、バッテリー％表示
  - 全66項目のイベント・天気・動物・虫・効果音をテストできるデバッグモード内蔵

## ビルド＆書き込み方法 (M5Stack Tab5)

[PlatformIO](https://platformio.org/) を使用します。M5Stack Tab5 を USB 接続した状態で以下を実行してください。

```bash
cd tab5_firmware
pio run -t upload
```

## 音声素材のクレジット

`tab5_firmware/src/sound_samples.h` に収録している実録の動物・鳥・虫の鳴き声は、Wikimedia Commons のフリーライセンス音声（Public Domain / CC0 / CC BY / CC BY-SA）を 16kHz モノラル IMA-ADPCM 形式にトリミング・変換して使用しています。

- Owl (`Strix aluco`), Cat, Dog, Sheep, Horse, Rooster, Bear, Japanese Bush Warbler (Uguisu), Evening Cicada (`Tanna japonensis`), Min-min Cicada (`Hyalessa maculaticollis`), Bell Cricket (`Suzumushi`), Field Cricket (`Gryllus pennsylvanicus`) — via Wikimedia Commons
