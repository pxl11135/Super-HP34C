# Super-HP34C（スーパー34C）

[English](README.md) | 日本語

### 現代技術で生まれ変わった1979年の名機

Hewlett-Packard HP-34C プログラム可能なRPN関数電卓を、Raspberry Pi Pico 2 W、OLED、ACTエミュレーション、Wi-Fi、高度な省電力制御によって現代によみがえらせるプロジェクトです。

<p align="center"><img src="images/super34c_front.webp" width="340" alt="スーパー34C完成品"></p>

## 開発の経緯

本プロジェクトは、古いHP-34Cを復活させる試みから始まりました。単にオリジナルの電子回路を復元するのではなく、オリジナルの筐体、キーボード、RPNの操作感を維持しながら、現代の技術による新しい機能を追加する方向へと発展しました。

## 主な特徴

- ACTプロセッサのエミュレーションによるHP-34Cファームウェアの実行
- オリジナルキーボードおよびRUN/PRGMスイッチの再利用
- 128 × 32 OLEDによる状態表示・電池残量表示
- CPUクロックおよび表示コントラストの調整
- Wi-Fiアクセスポイントとブラウザベースのプログラム編集環境（Studio）
- USBシリアルインターフェースとプログラムライブラリ
- LittleFSによる永続データ保存
- RAM保持・物理キー復帰に対応した自動電源オフ（APO）
- ゲームおよび表示アニメーションの追加

## システム構成

```mermaid
flowchart TD
    K[オリジナルキーボード] --> P[RP2350 / Pico 2 W]
    S[RUN / PRGM スイッチ] --> P
    P --> E[ACTエミュレータ]
    R[HP-34C ROM] --> E
    E --> D[表示・電卓内部状態]
    D --> O[SSD1306 OLED / I2C]
    P <--> F[LittleFS ストレージ]
    P <--> W[Wi-Fi Studio]
    P <--> U[USBシリアル]
    B[3.7 V Li-Po電池] --> V[VSYS / 電源管理]
    V --> P
```

上図は概念的なシステム構成図であり、配線図ではありません。ACTエミュレータが電卓のROMを実行し、その周辺のファームウェアが現代のハードウェアと拡張機能を制御します。

## ハードウェア仕様

| 項目 | 仕様 |
| --- | --- |
| ベース機種 | HP-34C（1979年） |
| マイコン | Raspberry Pi Pico 2 W / RP2350 |
| コールドブート時CPUクロック（V4.0.9.2） | 48 MHz |
| 表示器 | SSD1306、128 × 32、I2C |
| キーボード | オリジナルのキーマトリクス |
| 筐体 | HP-34Cオリジナルケース |
| 電池 | 3.7 V Li-Po |
| 通信 | USBシリアル、Wi-Fi |
| ストレージ | LittleFS |
| 低消費電力モード | POWMAN（RAM保持） |
| ファームウェア開発到達版 | V4.0.9.2（ソース版） |

## 省電力化

オリジナルの電卓としての操作感を損なわず、消費電流を低減することは、本開発の重要な目標の一つです。自動的に低消費電力状態へ移行し、計算状態を保持したまま復帰できます。

### POWMANの代表的な実測結果

| 動作状態 | 実測電流 |
| --- | ---: |
| スリープ前の通常動作 | 14.3 mA |
| POWMAN待機 | 0.756 mA |
| 復帰後の通常動作 | 13.8 mA |

```mermaid
xychart-beta
    title "POWMAN試験：実測消費電流 (mA)"
    x-axis [Active, Standby, Wake]
    y-axis "mA" 0 --> 16
    bar [14.3, 0.756, 13.8]
```

この試験では、通常動作時に比べて待機時の消費電流が約95%低減しました。

### 24 MHzにおけるOLEDコントラスト試験

| コントラスト設定値 | 実測電流 (mA) |
| ---: | ---: |
| 255 | 14.9 |
| 128 | 13.6 |
| 64 | 12.1 |
| 32 | 10.9 |
| 16 | 9.8 |
| 8 | 9.2 |
| 0 | 8.6 |

開発試験ではコントラスト16、CPUクロック24 MHzを使用しました。V4.0.9.2のコールドブートは48 MHzです。これらは開発時の実測値であり、実際の電池電流は供給電圧、表示内容、動作条件に依存します。コントラスト試験とPOWMAN試験は別々の測定です。

## ハードウェアの組み込み

オリジナルのキーボード基板と機構を再利用しました。Pico 2 Wをオリジナル筐体内部に搭載し、OLEDは交換したスモーク表示窓の内側に取り付けています。

| Pico 2 Wの搭載 | オリジナル基板への配線（開発途中） |
| --- | --- |
| <img src="images/super34c_pico_mount.webp" width="300" alt="Pico搭載位置"> | <img src="images/super34c_pcb_wiring.webp" width="300" alt="基板配線"> |

| 筐体内部の組み立て | OLEDモジュール |
| --- | --- |
| <img src="images/super34c_internal.webp" width="300" alt="内部構造"> | <img src="images/super34c_oled_module.webp" width="300" alt="OLEDモジュール"> |

| OLEDの組み込み | 表示試験 |
| --- | --- |
| <img src="images/super34c_oled_mount.webp" width="300" alt="OLED取り付け"> | <img src="images/super34c_oled_test.webp" width="300" alt="表示試験"> |

| 電池収納部 | 完成した筐体 |
| --- | --- |
| <img src="images/super34c_battery.webp" width="300" alt="電池収納部"> | <img src="images/super34c_finished.webp" width="300" alt="完成品"> |

これらの写真は製作の各段階を記録したものであり、完全な組み立て手順書や電池の安全対策ガイドではありません。

## Wi-Fi Studioと拡張機能

内蔵Wi-Fiアクセスポイントにより、Webブラウザから電卓のプログラムを扱うことができます。また、USBシリアルインターフェースから設定や開発用コマンドを利用できます。ファームウェアにはプログラムライブラリ、ゲーム、表示アニメーションも搭載しています。

<p align="center"><img src="images/super34c_animation.webp" width="260" alt="表示アニメーション"></p>

## スーパー34Cとスーパー31E

2台のヴィンテージ電卓を現代のマイコンで復活させました。表示器については、それぞれ異なる方式を採用しています。

<p align="center"><img src="images/super34c_and_31e.webp" width="480" alt="スーパー34Cとスーパー31E"></p>

| 項目 | スーパー34C | スーパー31E |
| --- | --- | --- |
| マイコン | Pico 2 W | Pico |
| 表示器 | OLED | オリジナル赤色LED |
| オリジナルキーボード・筐体 | 再利用 | 再利用 |
| Wi-Fi | あり | なし |
| プログラム機能 | あり | なし |

## 開発状況

スーパー34Cの試作機は組み立てが完了し、動作しています。ファームウェア、詳細な配線資料、操作説明書、サンプルプログラムは公開に向けて準備中です。

## 謝辞・ライセンス

本プロジェクトはHewlett-Packardの往年の電卓技術に着想を得た独立したプロジェクトです。HPおよびRaspberry Piとの提携関係や公式な承認はありません。

ACTエミュレータの原作者および適用されるソフトウェアライセンスについては確認中です。今回の初期資料公開にはHP電卓のROMを含めません。ROMの公開に先立ち、再配布の権利を確認する必要があります。現段階では新たなソフトウェアライセンスを設定していません。

## 技術資料

- [内部構造](docs/ARCHITECTURE_JP.md)
- [ハードウェアと製作](docs/HARDWARE_JP.md)
- [省電力技術](docs/POWER_MANAGEMENT_JP.md)
- [操作マニュアル](docs/USER_MANUAL_JP.md)
- [Wi-Fi Studio](docs/WIFI_STUDIO_JP.md)
- [コマンドリファレンス](docs/COMMAND_REFERENCE_JP.md)
- [第三者著作物・ライセンス](docs/THIRD_PARTY_NOTICES_JP.md)
