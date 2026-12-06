# コマンドリファレンス

[English / 日本語](COMMAND_REFERENCE.md) · [Project](../README_JP.md)

USBシリアルは9600bps、1行に1コマンドを入力します。以下は主要コマンドです。`help` で追加のシフトキー別名を確認できます。

| コマンド | 機能 |
|---|---|
| `version`, `status`, `romcheck` | 版・CPU・ROM CRC確認 |
| `clock 12/24/48/100/150` | MHz指定（Wi-Fi停止後） |
| `clock status`, `clock default` | クロック確認・起動時の元の周波数へ復帰 |
| `contrast 0..255`, `contrast status` | 輝度 |
| `apo on/off/status/now` | APO制御 |
| `apo safe/deep/powman`, `apo report` | 休止方式・復帰確認 |
| `apo time 60` | 待機時間（5～3600秒） |
| `eyes on/off/test/status`, `eyes sleep` | アニメーション |
| `wifi on/off/status`, `usb status` | 通信 |
| `battery`, `keyperf on/off/status` | 診断 |
| `menu`, `stack`, `calc`, `lib list`, `lib load NAME` | UI・ライブラリ |
| `save`, `load`, `memstatus` | 状態保存 |
| `memformat confirm` | FS利用不能時のみの初期化（データ消去） |
| `oled status`, `oled test`, `oled 32` | 表示診断 |
| `matrix on/off`, `key OCTAL` | キー診断 |
| `speed original/turbo`, `panel on/off` | 実行速度・表示 |

スラッシュ区切りは選択肢です。そのまま入力せず個別に指定してください。

出典：添付V4.0.9.2ソース一式。資料作成時のコンパイル・実機検証は未実施です。
