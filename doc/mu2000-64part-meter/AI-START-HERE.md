# MU2000 16／32／64パートメーター調査 — ChatGPT再開ガイド

この文書は、新しいChatGPTチャットで調査を再開するときの最初の入口である。詳細解析をここへ重複掲載せず、現在の作業・結論・資料構成・技術的な参照先へ段階的に案内する。

## 最初に読む順番

1. **この文書** — 調査目的、固定前提、厳守事項、読み込み順を確認する。
2. [ACTIVE-TASK.md](ACTIVE-TASK.md) — 現在の最優先作業、手順、完了条件を確認する。
3. [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) — 現時点で有効な結論、確認済み事項、推定、未解決事項を確認する。
4. [SECTION-MAP.md](SECTION-MAP.md) — 原本の節と分割先、各資料の役割、後続調査資料の依存関係を確認する。
5. [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md) — 対象アドレス・関数・配列・詳細資料の所在を探す。
6. 対象に必要なテーマ別資料・継続調査資料の現行要約を読む。元の命令列・snapshot・訂正経緯が必要な場合だけ対応する `-history.md` を開く。
7. 命令列・根拠の再確認が必要なときだけ、統合調査記録またはprivate-dataの該当ダンプを読む。

**毎回すべての詳細資料を一括で読み込まないこと。** 現在の作業と結論を確認してから、SECTION-MAPとTECHNICAL-INDEXで必要な資料を特定する。

## 調査目的

S-MU2000のレベルメーターを実機MU2000の16／32／64パート構成に対応させる。直近の課題は32パート表示でB側のメーターが正常に動かない問題の原因を詰めること、最終目標は64パートの音量取得・保持・処理・表示を正しく行えるようにすることである。

## 固定前提

- **ソース解析基準コミット:** `4032712f56184d795e8d739036dd6b4915d524ab`
- **調査文書の基準ブランチ:** `docs/organize-64part-meter-investigation`
- **この整理作業ブランチ:** `docs/ai-readable-meter-docs`
- `feature/mu2000-64part-meter` はソース解析・開発側、docsブランチは調査文書の整理・更新側として扱う。
- ブランチHEADのSHAが異なることだけを理由に、解析対象ソースが異なると判断しない。ソースの説明・検証は固定基準コミットに対して行う。
- 元の統合調査記録とテーマ別詳細資料は証拠・経緯の保管先であり、入口文書へ長文を複製しない。
- **ファイル名の数字は資料識別用であり、新旧・優先度・正確性を示さない。** 番号順だけで読む順序や結論の優先順位を決めない。
- 18はRound 56時点のarchive監査記録である。Round 57でraw dataが回収されているため、mapping tableの現行データとreaderは19を参照する。18の旧結論を現行事実として扱わない。

## 絶対に守ること

1. **事実・推定・未確認を混ぜない。** 命令列で確認した動作と製品上の意味を区別する。
2. 過去節・ACTIVE-TASK-historyの「未解決」「次の調査」は当時の履歴である。現在の作業指示はACTIVE-TASK.md、現行結論はCURRENT-FINDINGS.mdを確認する。
3. 一部の呼び出し元だけを確認した場合、全件確認済みと書かない。
4. アドレス・関数・データ構造を説明するときは、参照したファイル、範囲、SHA、確認範囲を記録する。
5. RAM/ROMダンプ本体を公開文書へ貼り付けない。private-dataリポジトリのパス・アドレス範囲・ハッシュで参照する。
6. 固定アドレス分割ファイルは必要な範囲だけ読む。private-dataの全体逆アセンブルを毎回丸ごと読み込まない。
7. `m_meter_cell[16]` はLCDセル描画状態・所有権であり、論理音量値配列と同じものとして拡張しない。
8. **ユーザーの明示指示なしにソースコード変更、featureブランチへの反映、PR作成、mergeを行わない。** 文書整理はdocs系ブランチに限定する。

## 文書の役割

| 文書 | 役割 |
|---|---|
| [README.md](README.md) | ディレクトリ全体の概要、文書一覧、基本的な読み方 |
| [AI-START-HERE.md](AI-START-HERE.md) | ChatGPT向けの入口、固定前提、厳守事項、参照順 |
| [ACTIVE-TASK.md](ACTIVE-TASK.md) | 現在の焦点、次の調査、未解決事項 |
| [ACTIVE-TASK-history.md](ACTIVE-TASK-history.md) | 完了済みRound 1～67の旧記録。過去の経緯が必要な場合のみ参照 |
| [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) | 現在有効な結論、確認済み事項、推定、未解決事項 |
| [SECTION-MAP.md](SECTION-MAP.md) | 原本節と分割先、各資料の役割、後続資料の依存関係 |
| [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md) | アドレス・関数・構造・関連資料の索引 |
| [00-current-status.md](00-current-status.md) | 旧入口との互換用案内。通常は参照不要 |
| [01-display-and-meter-core.md](01-display-and-meter-core.md) | 表示モード、メーター本体、Native／Firmware経路 |
| [01-display-and-meter-core-history.md](01-display-and-meter-core-history.md) | 過去の詳細調査本文・根拠・訂正履歴。現行結論の判断には使わず、必要箇所だけ参照 |
| [02-lcd-cgram-pipeline.md](02-lcd-cgram-pipeline.md) | LCD転送、表示バッファ、CGRAM、ROMパターン |
| [02-lcd-cgram-pipeline-history.md](02-lcd-cgram-pipeline-history.md) | 過去の詳細調査本文・逆アセンブル根拠・ROM table解析・snapshot照合・訂正履歴。現行結論の判断には使わず、必要箇所だけ参照 |
| [03-firmware-state-and-tables.md](03-firmware-state-and-tables.md) | 周辺Firmwareの現在有効なテーマ別要約・確認済み構造・注意点 |
| [03-firmware-state-and-tables-history.md](03-firmware-state-and-tables-history.md) | §20.43～§20.46、§20.51～§20.62の過去の詳細調査本文・根拠・訂正履歴。各節の未解決事項・次の調査は当時の記録 |
| [04-voice-records.md](04-voice-records.md) | Voice recordの配置・初期化・読み書き |
| [04-voice-records-history.md](04-voice-records-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) | 実機PLGと仮想ボードの音量取得・表示経路 |
| [05-plugin-board-volume-path-history.md](05-plugin-board-volume-path-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [06-body-plugin-signal-path.md](06-body-plugin-signal-path.md) | MU本体とPLG間の制御SysEx、演奏MIDI、音声信号経路 |
| [06-body-plugin-signal-path-history.md](06-body-plugin-signal-path-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [07-plugin-board-volume-rom-followup.md](07-plugin-board-volume-rom-followup.md) | PLGのPartAssign関連イベント値から本体表示値へのFirmware経路 |
| [07-plugin-board-volume-rom-followup-history.md](07-plugin-board-volume-rom-followup-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md) | 間接dispatcher、descriptor、callback登録・選択機構 |
| [08-dispatch-stub-registration-followup-history.md](08-dispatch-stub-registration-followup-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) | `0x00132AA8` handlerの引数・meter入力・record配列候補 |
| [09-132aa8-caller-record-pointer-history.md](09-132aa8-caller-record-pointer-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [10-native-b-side-meter-path.md](10-native-b-side-meter-path.md) | B側Native／Firmware fallbackと64-part slot集計 |
| [10-native-b-side-meter-path-history.md](10-native-b-side-meter-path-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [11-record-meter-writer-and-snapshot.md](11-record-meter-writer-and-snapshot.md) | 64件part recordのmeter writer／clearとRAM snapshot |
| [11-record-meter-writer-and-snapshot-history.md](11-record-meter-writer-and-snapshot-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [12-record-d7-counter-lifecycle.md](12-record-d7-counter-lifecycle.md) | record `+0xD7` counterとnode pointer、writer gate |
| [12-record-d7-counter-lifecycle-history.md](12-record-d7-counter-lifecycle-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [13-record-counter-registration-callers.md](13-record-counter-registration-callers.md) | D6／D7 registration・de-registration caller |
| [13-record-counter-registration-callers-history.md](13-record-counter-registration-callers-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [14-counter-reset-and-first-registration.md](14-counter-reset-and-first-registration.md) | counter reset、first-registration helper、initializer |
| [14-counter-reset-and-first-registration-history.md](14-counter-reset-and-first-registration-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [15-counter-readers-and-reset-paths.md](15-counter-readers-and-reset-paths.md) | counter reader、node cleanup、reset sequence |
| [15-counter-readers-and-reset-paths-history.md](15-counter-readers-and-reset-paths-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [16-d6-d7-distinct-lifetimes.md](16-d6-d7-distinct-lifetimes.md) | D6／D7のpartial・full cleanupとlifecycle差 |
| [16-d6-d7-distinct-lifetimes-history.md](16-d6-d7-distinct-lifetimes-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [17-d7-d6-cleanup-selection.md](17-d7-d6-cleanup-selection.md) | D7>D6判定、node選択、pool traversal、full cleanup |
| [17-d7-d6-cleanup-selection-history.md](17-d7-d6-cleanup-selection-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [18-mapping-table-1f528c-archive-audit.md](18-mapping-table-1f528c-archive-audit.md) | Round 56時点の過去archive監査。現行データの参照先ではない |
| [18-mapping-table-1f528c-archive-audit-history.md](18-mapping-table-1f528c-archive-audit-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md) | mapping table実データ、reader、16-mode bank選択の現行資料 |
| [19-mapping-table-1f528c-data-and-readers-history.md](19-mapping-table-1f528c-data-and-readers-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [20-16mode-lcd-lookup-tables.md](20-16mode-lcd-lookup-tables.md) | 16-mode LCD lookup tableと比較・更新処理 |
| [20-16mode-lcd-lookup-tables-history.md](20-16mode-lcd-lookup-tables-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [21-record-f6-writer-and-base-followup.md](21-record-f6-writer-and-base-followup.md) | record `+0xF6` の静的writer候補、直接caller、record base生成元の継続調査 |
| [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) | global `[0x01070604]` の4 Store経路と `0x001132DE` 上位dispatchの継続調査 |
| [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) | Round 69の `0x0010C4B0` caller監査の再照合メモ |
| [24-round69-120000-127fff-indirect-callback-audit.md](24-round69-120000-127fff-indirect-callback-audit.md) | `0x120000–0x127FFF`のindirect callback監査とVBR+0xFC vector候補 |
| [25-round70-callback-registration-and-object-path.md](25-round70-callback-registration-and-object-path.md) | Round 70のcallback slot登録／実行経路と代替object callback解析 |
| [26-round70-resume-audit.md](26-round70-resume-audit.md) | Round 70の追加照合・再開時監査記録 |
| [27-round71-callback-setter-r4-vbr-separation.md](27-round71-callback-setter-r4-vbr-separation.md) | setter R4保持、RAM callback slotとVBR+0xFC dispatchの区別 |
| [28-round72-vbr-default-vector-path.md](28-round72-vbr-default-vector-path.md) | VBR=0時のhandler entry14=`0x000418A0`、R4=20のhelper引き継ぎとreturn callback gate |
| [29-round73-setter-caller-capture-boundary.md](29-round73-setter-caller-capture-boundary.md) | setter callerの静的追跡境界、slot runtime値取得に必要なcapture |
| [統合調査記録](../mu2000-64part-meter-investigation.md) | 原文・過去の調査経緯・訂正履歴 |

## 更新ルール

- 新しい調査結果の詳細根拠は、対応するテーマ別資料と必要に応じて統合調査記録へ記録する。
- 現在の結論が変わった場合は `CURRENT-FINDINGS.md` を更新する。
- 次の作業が変わった場合は `ACTIVE-TASK.md` を更新する。
- アドレス・関数の所在が増えた場合は `TECHNICAL-INDEX.md` を更新する。
- 原本節の追加・移動、資料の追加・廃止・役割変更があった場合は `SECTION-MAP.md` と `README.md` を同期更新する。
- `SECTION-MAP.md` は構成と参照関係、`README.md` は利用者向けの概要と入口案内を担当する。両者に詳細解析本文を重複させない。
- ファイル番号だけから資料の新旧・権威性を推測しない。過去の調査記録と現在有効な結論を区別する。
- 同じ解析本文を複数の入口文書へ繰り返しコピーしない。
- 原本・テーマ別詳細資料の既存証拠や訂正履歴を、整理目的だけで削除・短縮しない。番号付き資料ではhistory fileへ原文を保持し、要約側には現在有効な整理を置く。


## 直近の追加調査資料

- [30-round75-vbr-context-plus8-gate.md](30-round75-vbr-context-plus8-gate.md) — VBR default handlerのcontext+8 gate（0xFFFFF178）、context+9/+11、record table 0xFFFFF1B4、list/state 0xFFFFF27Cの命令レベル解析。Round 74のcallback gate条件の前段を追跡。


## 最新のVBR handler追補

- [31-round76-node-status-and-shared-record-helpers.md](31-round76-node-status-and-shared-record-helpers.md) — node status wordの正確なbase、0x41BD0の6 callsite、0x42010の6 callsite、0xFFFFF178の複数writerを整理。Round 75のstatus word address説明を訂正。


- [32-round77-node-status-bit10-writers.md](32-round77-node-status-bit10-writers.md) — node status bit 0x0010の設定箇所5件と0x42010への接続。


- [33-round78-context-plus10-return-mode.md](33-round78-context-plus10-return-mode.md) — original target 0xFFFFF17A: readers/writers and its role in selecting direct RTE versus alternate callback/continuation handling.


- [34-round79-alternate-return-callback-slot.md](34-round79-alternate-return-callback-slot.md) — shared callback pointer at system-table+100, selector values in R1, static slot value, and the object setup that enables context+10.


- [35-round80-system-table-record-list-layout.md](35-round80-system-table-record-list-layout.md) — system-table pointer map; 0xFFFFF1B4 20-byte records and 0xFFFFF27C 8-byte list/state entries.

- [36-round81-vbr-record-counter-and-state-object.md](36-round81-vbr-record-counter-and-state-object.md) — Round 80 interpretation correction (+88 target is a state structure (at least 20 bytes accessed; total size unknown); +92 is a separate optional 8-byte-entry array) and record+16 decrement/transfer helper analysis.

- [37-round82-record-stack-pointer-writers.md](37-round82-record-stack-pointer-writers.md) — record+12 runtime writer sites and the common return-dispatch restore path.

- [38-round83-record-save-path-comparison.md](38-round83-record-save-path-comparison.md) — compare three record+12 writer paths and their distinct context/status gates.

- [39-round84-context-byte-access-inventory.md](39-round84-context-byte-access-inventory.md) — direct readers/writers for context+8/+9/+10 and scan caveats.

- [40-round85-pending-work-gate-producers.md](40-round85-pending-work-gate-producers.md) — producer conditions for context+8 and coupled context+6 updates.

- [41-round86-context-plus6-dispatch-selector.md](41-round86-context-plus6-dispatch-selector.md) — context+6 reader/writer trace and dispatch-table mapping.

- [42-round87-selector-map-entry-layout.md](42-round87-selector-map-entry-layout.md) — selector map at 0xFFFFF19C, entry count, and two-halfword layout.

- [43-round88-bitmap-and-selector-domain.md](43-round88-bitmap-and-selector-domain.md) — bitmap set/clear producers, scanner, and unresolved mismatch with selector-map count.
- [44-round97-64part-meter-runtime-capture-plan.md](44-round97-64part-meter-runtime-capture-plan.md) — Round 97のcapture計画・既存snapshot再抽出・Native meterとの比較。
- [45-round98-00402dd8-full-rom-literal-xref-audit.md](45-round98-00402dd8-full-rom-literal-xref-audit.md) — ROM listing全体の`0x00402DD8`直接literal xref監査とE240/E282 pipelineの命令列。
- [46-round99-e240-index-bound-and-e282-clear.md](46-round99-e240-index-bound-and-e282-clear.md) — E240 writer loopのcaller依存bound、E282 66-byte clear、複数store path。
- [47-round100-64mode-e240-e282-64index-loop.md](47-round100-64mode-e240-e282-64index-loop.md) — 64-mode entryのE240/E282 index 0～63 loop、store branch、平滑化とloop終端。
- [48-round101-e00c-clear-and-mapped-buffer-path.md](48-round101-e00c-clear-and-mapped-buffer-path.md) — E00Cの66-byte clear pathと、同generic dispatcherのmapped 64+2-byte output branch。E00C nonzero writerは未確定。現行作業はACTIVE-TASK.mdを優先する。
