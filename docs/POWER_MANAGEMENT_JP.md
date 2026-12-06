# 省電力技術

[English / 日本語](POWER_MANAGEMENT.md) · [Project](../README_JP.md)

標準APOは60秒後のPOWMANです。Wi-Fi動作、異常、ゲーム、マトリクス診断などでは休止を抑止します。POWMANはRUNの電卓画面に限定され、拒否時はSAFE待機になります。OLEDを消灯し、CPU/RAMと設定を `.uninitialized_data` に退避してCRCを付加し、SRAM保持と4本のGPIO復帰（GP21/26/27/28）を設定します。USBを切断して電源ドメインを停止します。復帰はENTERを推奨します。GP20はPOWMAN復帰対象外です。復帰時に早期ルーチンでCRCを検証し、通常のsetupで状態を復元します。この経路ではフラッシュを書き込みません。

```mermaid
flowchart TD
 A[60秒待機] --> B{休止可能か}
 B -- いいえ --> A
 B -- はい --> C[OLED消灯・状態退避・CRC]
 C --> D[SRAM保持・POWMAN]
 D --> E[ENTERで復帰]
 E --> F{CRC正常か}
 F -- はい --> G[CPU・RAM・設定復元]
 F -- いいえ --> H[通常起動]
```

開発時の代表実測値は通常14.3mA、POWMAN 0.756mA、復帰13.8mAです。別の24MHz・コントラスト16の試験では9.8mAでした。同一条件の比較ではありません。V4.0.9.2のコールドブートは48MHz、コントラスト16です。`clock 24` で低速化し、`apo report` で復帰結果を確認できます。これらは過去の試作測定であり最新版の新規検証ではありません。

出典：添付V4.0.9.2ソース一式。資料作成時のコンパイル・実機検証は未実施です。
