# MU2000 16／32／64パートメーター調査

MU2000の16／32／64パートメーター表示について、実機仕様・RAM状態・Firmware処理・LCD表示経路を調査するための文書群。

## ChatGPTで調査を再開する場合

**最初から大容量の詳細資料をすべて読まないこと。** 次の順に必要な情報だけを読み込む。

1. [AI-START-HERE.md](AI-START-HERE.md) — 調査目的、固定前提、厳守事項、全体の読み方
2. [ACTIVE-TASK.md](ACTIVE-TASK.md) — 今取り組む作業、手順、完了条件
3. [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) — 現在有効な確定事項と未解決事項
4. [SECTION-MAP.md](SECTION-MAP.md) — 原本の節と各資料の対応、資料間の依存関係を確認する
5. [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md) — アドレス・関数・データ構造から詳細資料を探す
6. 対象テーマ別資料・継続調査資料の該当節だけを読む
7. 必要な場合だけ統合調査記録とprivate-dataの該当ダンプを読む

## 文書の役割

| 文書 | 役割 | 読むタイミング |
|---|---|---|
| [AI-START-HERE.md](AI-START-HERE.md) | ChatGPT向けの最小入口。調査目的、固定前提、厳守事項、読み込み順を定義 | 毎回最初 |
| [ACTIVE-TASK.md](ACTIVE-TASK.md) | 現在の焦点、次の調査、未解決事項 | 毎回 |
| [ACTIVE-TASK-history.md](ACTIVE-TASK-history.md) | 完了済みRound 1～67の旧ACTIVE-TASK記録。現行作業指示ではない | 過去の調査経緯が必要な場合のみ |
| [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) | 現在有効な結論、確認済み事項、推定、未解決事項 | 毎回 |
| [SECTION-MAP.md](SECTION-MAP.md) | 原本節と分割先、後続資料の役割・依存関係を示す構成マップ | 資料体系や節の所在を確認するとき |
| [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md) | アドレス・関数・構造・関連資料の索引 | 対象や参照先を探すとき |
| [00-current-status.md](00-current-status.md) | 旧入口との互換用案内。新しい入口文書へ誘導 | 通常は不要 |
| [SECTION-MAP.md](SECTION-MAP.md) | 統合調査記録の節番号と分割先、後続資料の構成・依存関係 | 節の所在確認・資料体系の把握時 |
| [01-display-and-meter-core.md](01-display-and-meter-core.md) | 表示モード、メーター本体、Native／Firmwareの音量・表示経路 | メーター本体・表示値の調査時 |
| [01-display-and-meter-core-history.md](01-display-and-meter-core-history.md) | 旧01文書から分離した詳細調査本文・逆アセンブル根拠・snapshot照合・訂正履歴 | 過去の調査根拠や経緯を確認するとき。通常は不要 |
| [02-lcd-cgram-pipeline.md](02-lcd-cgram-pipeline.md) | LCD転送、表示バッファ、CGRAM | LCD表示・文字パターン経路の調査時 |
| [02-lcd-cgram-pipeline-history.md](02-lcd-cgram-pipeline-history.md) | 旧02文書から分離した詳細調査本文・逆アセンブル根拠・ROM table解析・RAM snapshot照合・訂正履歴 | 過去の解析根拠や経緯を確認するとき。通常は不要 |
| [03-firmware-state-and-tables.md](03-firmware-state-and-tables.md) | 周辺Firmware状態・テーブルの現在有効なテーマ別要約 | 関連状態や共通処理の概要を確認するとき |
| [03-firmware-state-and-tables-history.md](03-firmware-state-and-tables-history.md) | §20.43～§20.46、§20.51～§20.62の詳細調査本文・逆アセンブル根拠・table／snapshot照合・訂正履歴 | 過去の解析根拠や経緯を確認するとき。履歴中の未解決事項は現行状態を示さない |
| [04-voice-records.md](04-voice-records.md) | Voiceレコードの配置・初期化・読み書き | Voiceレコード調査時 |
| [04-voice-records-history.md](04-voice-records-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) | 実機PLG通信とS-MU2000仮想ボードの音量取得・表示経路。実機と仮想ボードの方式を比較する基礎資料 | PLGの音量情報取得方式を比較するとき |
| [05-plugin-board-volume-path-history.md](05-plugin-board-volume-path-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [06-body-plugin-signal-path.md](06-body-plugin-signal-path.md) | MU本体とPLG間の制御SysEx、演奏MIDI、SWP30経由の音声信号経路。音声信号経路とFirmware上のイベント値処理は別経路として整理 | 本体・ボード間の信号経路や実機配線を調べるとき |
| [06-body-plugin-signal-path-history.md](06-body-plugin-signal-path-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [07-plugin-board-volume-rom-followup.md](07-plugin-board-volume-rom-followup.md) | 実機PLGのPartAssignに関連するイベント値が、本体Firmwareのパート表示値へ渡る処理をROMダンプで追跡する継続調査メモ。PLG音声波形の実測ピークを示す資料ではない | PartAssign、slot record、イベント値writerの解析を再開するとき |
| [07-plugin-board-volume-rom-followup-history.md](07-plugin-board-volume-rom-followup-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md) | Firmwareの間接dispatcher、descriptor列、callback登録・選択機構と関連stub群の調査記録。未確認事項は候補と確定事項を区別する | 07で追跡するwriter／stubの登録元・呼び出し経路を調べるとき |
| [08-dispatch-stub-registration-followup-history.md](08-dispatch-stub-registration-followup-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) | `0x00132AA8` handlerの引数・meter入力経路と、`0x00428D64`基点の64件・stride `0x134`のrecord配列候補を同定。上位caller／dispatch登録元は未解決。R5=note number、R6=velocityは強い推定 | AA8のR4/R5/R6、record pointer、note eventとmeter値の関係を調べるとき |
| [09-132aa8-caller-record-pointer-history.md](09-132aa8-caller-record-pointer-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [10-native-b-side-meter-path.md](10-native-b-side-meter-path.md) | B側Native／Firmware fallbackの音量記録、64パートslot集計、`draw_meter()`の16要素境界と必要な変更箇所 | B側が動作しない原因とC++側の変更範囲を確認するとき |
| [10-native-b-side-meter-path-history.md](10-native-b-side-meter-path-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [11-record-meter-writer-and-snapshot.md](11-record-meter-writer-and-snapshot.md) | 64件part recordの`+0x131` writer／clear、`+0xD7` gate、6 RAM snapshotの全件照合。mapping table実データは後続19で回収済み | record meter sourceの更新条件とwriterを調べるとき |
| [11-record-meter-writer-and-snapshot-history.md](11-record-meter-writer-and-snapshot-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [12-record-d7-counter-lifecycle.md](12-record-d7-counter-lifecycle.md) | record `+0xD7`のincrement／decrement、node `+0x20` pointer、`+0x131` writer gateとの関係とsnapshot照合 | record lifecycleとmeter sourceの更新条件を調べるとき |
| [12-record-d7-counter-lifecycle-history.md](12-record-d7-counter-lifecycle-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [13-record-counter-registration-callers.md](13-record-counter-registration-callers.md) | `+0xD7`／`+0xD6`のregistration／de-registration対、3つのdirect callsite、node setup後の共通counter更新 | counterの増加元とnode生成経路を調べるとき |
| [13-record-counter-registration-callers-history.md](13-record-counter-registration-callers-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [14-counter-reset-and-first-registration.md](14-counter-reset-and-first-registration.md) | `+0xD6`／`+0xD7`とglobal counterの対応、first-registration helper、initializerとsnapshot照合 | counter初期化とzero→nonzero transitionを調べるとき |
| [14-counter-reset-and-first-registration-history.md](14-counter-reset-and-first-registration-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [15-counter-readers-and-reset-paths.md](15-counter-readers-and-reset-paths.md) | 64 record counter scan、node cleanupとの接続、global counter／meter sourceのreset sequence | counter readerとreset pathを調べるとき |
| [15-counter-readers-and-reset-paths-history.md](15-counter-readers-and-reset-paths-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [16-d6-d7-distinct-lifetimes.md](16-d6-d7-distinct-lifetimes.md) | D6／D7のpartial・full cleanupの違い、node flagsとmeter source gateのlifecycle関係 | counterの役割の違いとmeter sourceの更新期間を調べるとき |
| [16-d6-d7-distinct-lifetimes-history.md](16-d6-d7-distinct-lifetimes-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [17-d7-d6-cleanup-selection.md](17-d7-d6-cleanup-selection.md) | D7>D6判定からrecord node listの候補選択、node pool traversal、full cleanupへ進むsweep | D6/D7差分によるcleanup selectionと後段回収経路を調べるとき |
| [17-d7-d6-cleanup-selection-history.md](17-d7-d6-cleanup-selection-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [18-mapping-table-1f528c-archive-audit.md](18-mapping-table-1f528c-archive-audit.md) | Round 56時点のarchive監査。Round 57で内容はsupersede | 過去の収録状況を確認するとき |
| [18-mapping-table-1f528c-archive-audit-history.md](18-mapping-table-1f528c-archive-audit-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md) | `0x001F528C`の64-byte permutation、128-byte lookup block、reader、16-mode bank選択を解析 | mapping tableとrecord順序を調べるとき |
| [19-mapping-table-1f528c-data-and-readers-history.md](19-mapping-table-1f528c-data-and-readers-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [20-16mode-lcd-lookup-tables.md](20-16mode-lcd-lookup-tables.md) | `0x001D2860`／`0x001D2981`の17×17 LCD lookup table実データと`0x000D136A`の比較・更新処理 | 16-mode LCD buffer位置・文字変換を調べるとき |
| [20-16mode-lcd-lookup-tables-history.md](20-16mode-lcd-lookup-tables-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 詳細根拠・過去の経緯が必要な場合のみ |
| [21-record-f6-writer-and-base-followup.md](21-record-f6-writer-and-base-followup.md) | record `+0xF6` の静的writer候補 `0x001396B4`、直接caller `0x0013A3BC`、record base生成元の未解決事項 | PART selector dispatchの入力元を追跡するとき |
| [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) | global `[0x01070604]` の4 Store経路、値生成元・局所条件・既知caller、`0x001132DE` 上位dispatchの未解決事項 | Round 68-Aのglobal経路を追跡するとき |
| [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) | Round 69の`0x0010C4B0` caller再照合、callback slot／input byteの既知経路 | setter caller・slot実値・runtime orderingの履歴を確認するとき |
| [24-round69-120000-127fff-indirect-callback-audit.md](24-round69-120000-127fff-indirect-callback-audit.md) | `0x120000–0x127FFF`のindirect callback監査とVBR+0xFC vector dispatch候補 | vector経由のcaller候補と未解決VBR値を確認するとき |
| [25-round70-callback-registration-and-object-path.md](25-round70-callback-registration-and-object-path.md) | callback slot`0x01079CF0`の登録／clear／reader lifecycle、R4 input byte経路、代替object callbackのfield解析 | Round 70の現行結果と未解決caller・登録値を確認するとき |
| [26-round70-resume-audit.md](26-round70-resume-audit.md) | Round 70の追加照合・再開時の監査メモ | Round 70の補助履歴を確認するとき |
| [27-round71-callback-setter-r4-vbr-separation.md](27-round71-callback-setter-r4-vbr-separation.md) | setter R4保持、RAM callback slotとVBR+0xFC dispatchの区別 | Round 71の確認結果と未解決caller・runtime targetを確認するとき |
| [28-round72-vbr-default-vector-path.md](28-round72-vbr-default-vector-path.md) | VBR=0時のentry14=`0x000418A0`、R4=20→`0x000420B8`、return callback gate | VBR default pathとruntime未確認のRAM stateを確認するとき |
| [29-round73-setter-caller-capture-boundary.md](29-round73-setter-caller-capture-boundary.md) | callback setter callerの静的追跡境界、RAM dump coverage、必要なruntime capture | setter caller／登録R4／slot runtime値の未解決境界を確認するとき |
| [統合調査記録](../mu2000-64part-meter-investigation.md) | 調査の原文・調査履歴・訂正履歴をまとめた資料 | 根拠の原文や調査過程・訂正履歴を確認するとき |

## 原本と結論の優先順位

- **調査履歴・証拠の原本:** `mu2000-64part-meter-investigation.md`。原文を保全する。
- **現在の作業:** `ACTIVE-TASK.md`。
- **現在有効な結論:** `CURRENT-FINDINGS.md`。
- **詳細な命令列・根拠:** テーマ別資料。
- **節・資料構成の所在:** `SECTION-MAP.md`。
- **技術的な参照先:** `TECHNICAL-INDEX.md`。

ファイル名の数字は資料識別用であり、新旧・優先度・正確性を示さない。特に18はRound 56時点のarchive監査記録で、Round 57以降の実データとreaderは19を参照する。過去節の「未解決」「次の調査」は、その節が書かれた時点の履歴である。後続節の訂正と現在の作業指示を優先する。文書間で食い違いがあれば、該当する原文・根拠まで戻って確認し、独断でどちらかを正しいとしない。

## 解析・文書更新ルール

1. 「確認済み」「推定」「調査済み・未解決」「未調査」「未確認」「撤回」を区別する。
2. 命令列で確認した処理と製品上の意味を同一視しない。
3. RAM/ROMダンプ本体は公開文書へ貼り付けず、private-dataのパス・アドレス範囲・ハッシュで参照する。
4. 大容量ダンプは全体を毎回読み込まず、対象アドレスのチャンクと必要な隣接範囲だけを読む。
5. 詳細な解析本文を入口文書へ重複コピーしない。
6. 調査文書はdocs系ブランチだけを更新する。
7. ユーザーの明示指示なしにソースコード変更、featureブランチへの反映、PR作成、mergeを行わない。
8. 番号付きテーマ資料は、通常読む現行要約と、必要時だけ参照する詳細履歴を分ける。履歴中の未解決事項・次の調査は当時の記録として扱う。

## 分割・整理の進捗

- [x] 元の統合調査記録を保全
- [x] §1～§14、§20.47～§20.50、§21.1～§21.21をテーマ別資料へ整理
- [x] LCD/CGRAM関連節、周辺Firmware節、Voiceレコード節を分割
- [x] 原文節番号・訂正履歴を保持
- [x] ChatGPT向けの段階読み込み入口・作業・結論・索引を分離
- [x] 本体・PLG間の信号経路資料と、PLGイベント値／dispatch stubの継続調査資料を追加
- [x] `0x00132AA8`の引数・meter入力経路・record配列候補の調査資料を追加
- [x] D6/D7差分によるcleanup selectionとnode回収経路の調査資料を追加
- [x] 04〜20の各資料を現行要約と詳細履歴に分離し、旧本文・根拠・訂正履歴を保持
- [x] 18の旧archive監査、11の旧mapping未取得記述など、後続調査で更新された情報を現行要約から分離
- [x] `+0xF6` writer候補の継続調査資料を追加し、ACTIVE-TASK／CURRENT-FINDINGS／TECHNICAL-INDEX／節マップを同期更新
- [ ] 今後の調査で新しい節・結論が増えた場合、各入口・結論・索引を同期更新


## 直近の追加資料

- [30-round75-vbr-context-plus8-gate.md](30-round75-vbr-context-plus8-gate.md) — VBR default handlerのcontext+8 gate、record table／list-state連動、実行条件の整理。


- [31-round76-node-status-and-shared-record-helpers.md](31-round76-node-status-and-shared-record-helpers.md) — VBR node status wordとshared record helperの解析（Round 76）。


- [32-round77-node-status-bit10-writers.md](32-round77-node-status-bit10-writers.md) — node status bit 0x0010 writer候補（Round 77）。


- [33-round78-context-plus10-return-mode.md](33-round78-context-plus10-return-mode.md) — VBR context+10 (0xFFFFF17A) return-mode flag and direct-RTE/alternate-continuation branch.


- [34-round79-alternate-return-callback-slot.md](34-round79-alternate-return-callback-slot.md) — alternate return callback slot and context+10 setup path (Round 79).


- [35-round80-system-table-record-list-layout.md](35-round80-system-table-record-list-layout.md) — VBR system-table pointer map and record/list RAM layout (Round 80).

- [36-round81-vbr-record-counter-and-state-object.md](36-round81-vbr-record-counter-and-state-object.md) — VBR record+16 counter, 0xFFFFF27C state structure (at least 20 bytes accessed; total size unknown), separate +92 optional 8-byte array pointer, and 0x041C64 transfer helper (Round 81).

- [37-round82-record-stack-pointer-writers.md](37-round82-record-stack-pointer-writers.md) — VBR record+12 saved stack-pointer writers at 0x040AE8/0x040B66/0x0414C4 and dispatcher readback (Round 82).

- [38-round83-record-save-path-comparison.md](38-round83-record-save-path-comparison.md) — comparison of the three record+12 save paths and their entry conditions (Round 83).

- [39-round84-context-byte-access-inventory.md](39-round84-context-byte-access-inventory.md) — VBR context byte +8/+9/+10 reader/writer inventory (Round 84).

- [40-round85-pending-work-gate-producers.md](40-round85-pending-work-gate-producers.md) — trace of context+8 pending-work gate producers and context+6 index/sentinel updates (Round 85).

- [41-round86-context-plus6-dispatch-selector.md](41-round86-context-plus6-dispatch-selector.md) — trace establishing context+6 as dispatch selector/index with -1 sentinel (Round 86).

- [42-round87-selector-map-entry-layout.md](42-round87-selector-map-entry-layout.md) — 0xFFFFF19C selector-map initialization and two-halfword entry analysis (Round 87).

- [43-round88-bitmap-and-selector-domain.md](43-round88-bitmap-and-selector-domain.md) — trace of 0xFFFFF17C bitmap producers and selector-index/count inconsistency (Round 88)

- [44-round97-64part-meter-runtime-capture-plan.md](44-round97-64part-meter-runtime-capture-plan.md) — 64-part meter runtime capture plan, Native `part_base`／meter formula cross-check, and re-extraction of 10 existing RAM snapshots (Round 97).
- [45-round98-00402dd8-full-rom-literal-xref-audit.md](45-round98-00402dd8-full-rom-literal-xref-audit.md) — full-ROM direct literal xref audit and E240/E282 pipeline instruction paths (Round 98).
- [46-round99-e240-index-bound-and-e282-clear.md](46-round99-e240-index-bound-and-e282-clear.md) — E240 caller-dependent index bound, E282 66-byte clear helper, and multiple E240 store paths (Round 99).
- [47-round100-64mode-e240-e282-64index-loop.md](47-round100-64mode-e240-e282-64index-loop.md) — 64-mode E240/E282 loop over index 0–63, meter store branches, and smoothing (Round 100).
- [48-round101-e00c-clear-and-mapped-buffer-path.md](48-round101-e00c-clear-and-mapped-buffer-path.md) — E00C 66-byte clear path and a separate mapped 64+2-byte output branch; nonzero E00C writer remains unconfirmed (Round 101).
