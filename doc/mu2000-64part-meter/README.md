# MU2000 16／32／64パートメーター調査

MU2000の16／32／64パートメーター表示について、実機仕様・RAM状態・Firmware処理・LCD表示経路を調査するための文書群。

## ChatGPTで調査を再開する場合

**最初から大容量の詳細資料をすべて読まないこと。** 次の順に必要な情報だけを読み込む。

1. [AI-START-HERE.md](AI-START-HERE.md) — 調査目的、固定前提、厳守事項、全体の読み方
2. [ACTIVE-TASK.md](ACTIVE-TASK.md) — 今取り組む作業、手順、完了条件
3. [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) — 現在有効な確定事項と未解決事項
4. [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md) — アドレス・関数・データ構造から詳細資料を探す
5. 対象テーマ別資料の該当節だけを読む
6. 必要な場合だけ統合調査記録とprivate-dataの該当ダンプを読む

## 文書の役割

| 文書 | 役割 | 読むタイミング |
|---|---|---|
| [AI-START-HERE.md](AI-START-HERE.md) | ChatGPT向けの最小入口・調査ルール | 毎回最初 |
| [ACTIVE-TASK.md](ACTIVE-TASK.md) | 現在の最優先作業・調査手順・完了条件 | 毎回 |
| [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) | 現在有効な事実・推定・未解決事項 | 毎回 |
| [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md) | アドレス・関数・構造・資料の索引 | 対象を探すとき |
| [00-current-status.md](00-current-status.md) | 旧入口との互換用案内 | 通常は不要 |
| [01-section-map.md](01-section-map.md) | 原本の節番号と分割先の対応表 | 節の所在確認・監査時 |
| [01-display-and-meter-core.md](01-display-and-meter-core.md) | 表示モード、メーター本体、Native/Firmware経路 | メーター本体の調査時 |
| [02-lcd-cgram-pipeline.md](02-lcd-cgram-pipeline.md) | LCD転送、表示バッファ、CGRAM | LCD表示経路の調査時 |
| [03-firmware-state-and-tables.md](03-firmware-state-and-tables.md) | 周辺Firmware状態・テーブル | 関連状態や共通処理の調査時 |
| [04-voice-records.md](04-voice-records.md) | Voiceレコード配置・初期化・読み書き | Voiceレコード調査時 |
| [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) | 実機PLG通信と仮想ボードのピーク取得経路 | プラグインボードの音量情報調査時 |\n| [06-body-plugin-signal-path.md](06-body-plugin-signal-path.md) | 本体・PLG間の制御MIDI／音声ストリーム経路 | 本体とボードの信号経路調査時 |
| [統合調査記録](../mu2000-64part-meter-investigation.md) | 原文・調査履歴・訂正履歴 | 根拠の原文確認時 |

## 原本と結論の優先順位

- **調査履歴・証拠の原本:** `mu2000-64part-meter-investigation.md`。原文を保全する。
- **現在の作業:** `ACTIVE-TASK.md`。
- **現在有効な結論:** `CURRENT-FINDINGS.md`。
- **詳細な命令列・根拠:** テーマ別資料。
- **節の所在:** `01-section-map.md`。
- **技術的な参照先:** `TECHNICAL-INDEX.md`。

過去節の「未解決」「次の調査」は、その節が書かれた時点の履歴である。後続節の訂正と現在の作業指示を優先する。文書間で食い違いがあれば、該当する原文・根拠まで戻って確認し、独断でどちらかを正しいとしない。

## 解析・文書更新ルール

1. 「確認済み」「推定」「調査済み・未解決」「未調査」「未確認」「撤回」を区別する。
2. 命令列で確認した処理と製品上の意味を同一視しない。
3. RAM/ROMダンプ本体は公開文書へ貼り付けず、private-dataのパス・アドレス範囲・ハッシュで参照する。
4. 大容量ダンプは全体を毎回読み込まず、対象アドレスのチャンクと必要な隣接範囲だけを読む。
5. 詳細な解析本文を入口文書へ重複コピーしない。
6. 調査文書はdocs系ブランチだけを更新する。
7. ユーザーの明示指示なしにソースコード変更、featureブランチへの反映、PR作成、mergeを行わない。

## 分割・整理の進捗

- [x] 元の統合調査記録を保全
- [x] §1～§14、§20.47～§20.50、§21.1～§21.21をテーマ別資料へ整理
- [x] LCD/CGRAM関連節、周辺Firmware節、Voiceレコード節を分割
- [x] 原文節番号・訂正履歴を保持
- [x] ChatGPT向けの段階読み込み入口・作業・結論・索引を分離
- [ ] 今後の調査で新しい節・結論が増えた場合、ACTIVE-TASK／CURRENT-FINDINGS／TECHNICAL-INDEX／節マップを同期更新
