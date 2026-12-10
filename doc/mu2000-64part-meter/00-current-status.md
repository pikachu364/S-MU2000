# MU2000 64-part Meter Investigation — Current Status

このファイルは旧入口との互換性のために残している。**新しいChatGPTチャットでの調査再開には、下記の5文書を使用する。**

## 読み込み順

1. [AI-START-HERE.md](AI-START-HERE.md) — 調査目的・固定前提・厳守事項
2. [ACTIVE-TASK.md](ACTIVE-TASK.md) — 現在の最優先作業・手順・完了条件
3. [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) — 現在有効な結論・未解決事項
4. [SECTION-MAP.md](SECTION-MAP.md) — 原本節と資料の対応・依存関係
5. [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md) — アドレス・関数・データ構造の索引

詳細な根拠はテーマ別資料を参照する。

## 現在の管理情報

- ソース解析基準コミット: `4032712f56184d795e8d739036dd6b4915d524ab`
- 調査文書の基準ブランチ: `docs/organize-64part-meter-investigation`
- 現在の整理ブランチ: `docs/ai-readable-meter-docs`
- 原文・調査履歴: [統合調査記録](../mu2000-64part-meter-investigation.md)
- 詳細資料の節割当: [SECTION-MAP.md](SECTION-MAP.md)

## 現在の最優先課題

`0x0042158F` の値が0始まりか1始まりかという記述矛盾を解決する。PART＋系列snapshotの`0x0042158F`変化とLCD 40byte bufferを照合し、`0x40/0x41`と`A/D1/A/D2`表示の同時点相関を確認した。ただしPART－前後差分と実機LCDの写真・表示記録は未取得で、MIDI part番号との対応および0始まり／1始まりの判定は未完了。詳細な作業手順は [ACTIVE-TASK.md](ACTIVE-TASK.md) を参照する。

## 重要な固定ルール

- ソースの説明・検証は固定基準コミット `4032712f...` に対して行う。
- docsブランチのHEADとソース解析基準コミットを混同しない。
- 事実・推定・未確認を区別し、過去節の「次の調査」を現行タスクとしてそのまま転記しない。
- `m_meter_cell[16]` はLCD描画状態・所有権であり、論理音量値配列ではない。
- ユーザーの明示指示なしにソース変更、featureブランチへの反映、PR作成、mergeを行わない。

## 詳細資料

- [表示仕様・メーター本体](01-display-and-meter-core.md)
- [LCD転送・CGRAMパイプライン](02-lcd-cgram-pipeline.md)
- [Firmware状態管理・テーブル](03-firmware-state-and-tables.md)
- [Voiceレコード](04-voice-records.md)
- [節マップ](SECTION-MAP.md)

旧版にあった詳細な確認事項・未解決事項・調査履歴は、原本およびテーマ別資料に保持する。現在の結論は [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md)、次の作業は [ACTIVE-TASK.md](ACTIVE-TASK.md) を正とする。
