# MU2000 64-part Meter Investigation

MU2000の16／32／64パートメーター表示について、実機仕様・RAM状態・Firmware処理・LCD表示経路を整理する。

## Current documents

- [現在の状態・次の調査](00-current-status.md)
- [統合調査記録の節マップ・分割計画](01-section-map.md)
- [表示仕様・メーター本体・Firmware表示経路](01-display-and-meter-core.md)
- [LCD転送・CGRAMパイプライン解析](02-lcd-cgram-pipeline.md)
- [Firmware状態管理・テーブル解析](03-firmware-state-and-tables.md)
- [Voiceレコード関連調査](04-voice-records.md)
- [元の統合調査記録](../mu2000-64part-meter-investigation.md)

## 読み進め方と文書の役割

1. 最初に [現在の状態・次の調査](00-current-status.md) を読む。現在の結論・未解決事項・次の作業の入口とする。
2. 調査対象の詳細は、下記のテーマ別文書を参照する。
3. 節番号・根拠・訂正履歴の原文確認や、分割コピーとの差分監査が必要な場合は [元の統合調査記録](../mu2000-64part-meter-investigation.md) を参照する。
4. [節マップ](01-section-map.md) は原本の節と分割先の対応表であり、内容の結論を定義する文書ではない。

## 原本と現在状態の優先順位

- **原文・証拠・調査履歴の原本:** `mu2000-64part-meter-investigation.md`。改変せず保全する。
- **現在の結論・未解決事項・次の作業:** `00-current-status.md`。原本の最新節（現時点では§21.19）を反映する。
- **詳細根拠:** テーマ別文書4点。原本からの参照用コピーであり、独立した新しい結論を追加する場所ではない。
- **節の所在:** `01-section-map.md`。

原本とテーマ別文書の内容が食い違う場合は原本を確認し、差分を修正する。分割・照合が完了しても原本の削除・縮約は行わない。

## Document organization policy

1. `00-current-status.md` は現在の確定事項、未解決事項、次の作業だけを記載する。
2. `01-section-map.md` で原文の節番号と分割先を管理する。
3. 詳細解析はテーマ別文書へ段階的に複製し、原文の節番号・根拠・訂正履歴を保持する。
4. 過去の調査時点での「未解決」は、後続節で解決している場合がある。現在の状態は原本の最新節（現時点では§21.18）を優先する。
5. 「確認済み」「推定」「調査済み・未解決」「未調査」「未確認」「撤回」を区別する。
6. RAM/ROMダンプ本体は解析文書へ貼り付けず、private-dataリポジトリのファイルパス・アドレス範囲・ハッシュ等で参照する。
7. 製品コードの変更、PR作成、マージは明示的な指示なしに行わない。

## テーマ別文書の選び方

| 調べたい内容 | 参照先 |
|---|---|
| PLAY表示モード、既存メーター、16／32／64パート処理 | [01-display-and-meter-core.md](01-display-and-meter-core.md) |
| LCD転送、CGRAM、表示データ生成・合成 | [02-lcd-cgram-pipeline.md](02-lcd-cgram-pipeline.md) |
| キュー、タスク、状態byte、テーブル、共通Firmware処理 | [03-firmware-state-and-tables.md](03-firmware-state-and-tables.md) |
| Voiceレコードの配置・初期化・読み書き | [04-voice-records.md](04-voice-records.md) |

## Progress

- [x] 原本を保全
- [x] 現在の状態文書を作成
- [x] 節マップを作成
- [x] §1～§14、§20.47～§20.50、§21.1～§21.19をテーマ別文書へ複製
- [x] LCD/CGRAM関連節（§15～§19、§20.15～§20.42）を分割
- [x] 周辺Firmware状態・テーブル関連節（§20.43～§20.46、§20.51～§20.62）を分割
- [x] Voiceレコード関連節（§20.63～§20.68）を分割
- [x] 元文書§20と訂正履歴をLCD/CGRAM資料へ追加
- [x] 全節の移行照合とリンク整備
