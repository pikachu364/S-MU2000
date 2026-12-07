# MU2000 16／32／64パートメーター調査 — ChatGPT再開ガイド

この文書は、新しいChatGPTチャットで調査を再開するときの最初の入口である。ここに詳細解析を重複掲載せず、必要な資料へ段階的に案内する。

## 最初に読む順番

1. **この文書** — 調査の目的・厳守事項・読み込み順を確認する。
2. [ACTIVE-TASK.md](ACTIVE-TASK.md) — 現在の最優先作業と完了条件を確認する。
3. [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) — 現時点で有効な確定事項と未解決事項を確認する。
4. [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md) — 対象アドレス・関数・配列・詳細資料の所在を探す。
5. 対象に必要なテーマ別資料の該当節だけを読む。
6. 命令列・根拠の再確認が必要なときだけ、統合調査記録またはprivate-dataの該当ダンプを読む。

## 調査目的

S-MU2000のレベルメーターを実機MU2000の16／32／64パート構成に対応させる。直近の課題は32パート表示でB側のメーターが正常に動かない問題の原因を詰めること、最終目標は64パートの音量取得・保持・処理・表示を正しく行えるようにすることである。

## 固定前提

- **ソース解析基準コミット:** `4032712f56184d795e8d739036dd6b4915d524ab`
- **調査文書の基準ブランチ:** `docs/organize-64part-meter-investigation`
- **この整理作業ブランチ:** `docs/ai-readable-meter-docs`
- `feature/mu2000-64part-meter` はソース解析・開発側、docsブランチは調査文書の整理・更新側として扱う。
- ブランチHEADのSHAが異なることだけを理由に、解析対象ソースが異なると判断しない。ソースの説明・検証は固定基準コミットに対して行う。
- 元の統合調査記録とテーマ別詳細資料は証拠・経緯の保管先であり、入口文書へ長文を複製しない。

## 絶対に守ること

1. **事実・推定・未確認を混ぜない。** 命令列で確認した動作と製品上の意味を区別する。
2. 過去節の「未解決」「次の調査」は当時の履歴である。後続節の訂正と現在の作業指示を確認する。
3. 一部の呼び出し元だけを確認した場合、全件確認済みと書かない。
4. アドレス・関数・データ構造を説明するときは、参照したファイル、範囲、SHA、確認範囲を記録する。
5. RAM/ROMダンプ本体を公開文書へ貼り付けない。private-dataリポジトリのパス・アドレス範囲・ハッシュで参照する。
6. 固定アドレス分割ファイルは必要な範囲だけ読む。private-dataの全体逆アセンブルを毎回丸ごと読み込まない。
7. `m_meter_cell[16]` はLCDセル描画状態・所有権であり、論理音量値配列と同じものとして拡張しない。
8. **ユーザーの明示指示なしにソースコード変更、featureブランチへの反映、PR作成、mergeを行わない。** 文書整理はdocs系ブランチに限定する。

## 文書の役割

| 文書 | 役割 |
|---|---|
| [ACTIVE-TASK.md](ACTIVE-TASK.md) | 今やる作業、手順、完了条件 |
| [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) | 現在有効な結論、未解決事項 |
| [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md) | アドレス・関数・構造・参照先索引 |
| [00-current-status.md](00-current-status.md) | 旧入口との互換用。新しい入口文書へ誘導 |
| [01-section-map.md](01-section-map.md) | 統合調査記録の節番号と分割先の対応 |
| [01-display-and-meter-core.md](01-display-and-meter-core.md) | 表示モード、メーター本体、Native/Firmware経路 |
| [02-lcd-cgram-pipeline.md](02-lcd-cgram-pipeline.md) | LCD転送、表示バッファ、CGRAM |
| [03-firmware-state-and-tables.md](03-firmware-state-and-tables.md) | 周辺Firmware状態・テーブル |
| [04-voice-records.md](04-voice-records.md) | Voiceレコード。メーターとの直接接続は未確認 |
| [統合調査記録](../mu2000-64part-meter-investigation.md) | 原文・過去の調査経緯・訂正履歴 |

## 更新ルール

- 新しい調査結果の詳細根拠は、対応するテーマ別資料と統合調査記録へ記録する。
- 現在の結論が変わった場合は `CURRENT-FINDINGS.md` を更新する。
- 次の作業が変わった場合は `ACTIVE-TASK.md` を更新する。
- アドレス・関数の所在が増えた場合は `TECHNICAL-INDEX.md` を更新する。
- 節の追加・移動があった場合は `01-section-map.md` も更新する。
- 同じ解析本文を複数の入口文書へ繰り返しコピーしない。
- 原本・テーマ別詳細資料の既存証拠や訂正履歴を、整理目的だけで削除・短縮しない。
