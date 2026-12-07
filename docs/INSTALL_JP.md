# 環境構築・書き込み手順 — V4.0.9.2

[English](INSTALL.md) | [トップ](../README_JP.md)

1. Arduino IDEとEarle Philhower版Arduino-Picoコアを導入し、Raspberry Pi Pico 2 Wを選択します。RP2350のPOWMAN対応が必要です。動作確認済みコアの正確なバージョンは未確認です。
2. ライブラリマネージャーでAdafruit GFX Library、Adafruit SH110X、Adafruit SSD1306と依存ライブラリを導入します。WiFi、WebServer、Wire、LittleFSはコア付属です。
3. [スケッチ](../firmware/ACT_Emulator_34C_V4_0_9_2/ACT_Emulator_34C_V4_0_9_2.ino)を開きます。フォルダ名とino名を一致させ、ヘッダを同じフォルダに保持してください。
4. 検証（コンパイル）を実行してから書き込みます。初回はBOOTSELを押しながらUSB接続し、IDEから書き込みます。電源経路の安全性が確認できない場合はUSB接続前に電池を外してください。
5. シリアルモニタを9600bpsで開き、`status`、`romcheck`を確認します。OLED、キー、RUN/PRGM、Wi-Fi、APO復帰を実機で確認します。

ROMは提供ソースに内蔵されています。今回の梱包ではコンパイル・実機試験を行っていません。書き込み設定によって保存データが消える場合があるため事前にバックアップしてください。第三者著作物の権利確認までは非公開で管理してください。[ライセンス注意事項](THIRD_PARTY_NOTICES_JP.md)
