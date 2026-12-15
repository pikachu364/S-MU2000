# 統合調査記録・関連資料の構成マップ

基準ファイル: `doc/mu2000-64part-meter-investigation.md`  
基準ブランチ: `feature/mu2000-64part-meter`  
ソース解析基準コミット: `4032712f56184d795e8d739036dd6b4915d524ab`  
この文書の更新日: 2026-12-15  
現在の調査状態: [ACTIVE-TASK.md](ACTIVE-TASK.md) を正とする（Round 101 — 64-mode E240/E282 64-index loopとE00C 66-byte clear pathを確認。E00C nonzero writer・gate生成順・実行時RAM captureは未確認）

## 目的と位置づけ

この文書は、統合調査記録の原文節と、テーマ別資料・後続調査資料の対応、および文書間の参照関係を示す構成マップである。

このディレクトリは、当初の統合調査記録をテーマ別に分割した資料だけでなく、分割後に独立して進めたFirmware追跡、RAM snapshot照合、ROM table解析などの継続調査資料も含む。したがって、**READMEに列挙された全資料をこのマップの対象とする**。後続資料のすべてが統合調査記録の特定節から単純に切り出されたものとは限らない。

04〜20の番号付き資料は、現行結論・確認済み事項・現在の未解決事項をまとめた通常参照用の要約ファイルと、元の詳細調査本文・根拠・訂正履歴を保持する `-history.md` に分かれている。現行状態はCURRENT-FINDINGS／ACTIVE-TASKと要約側を優先し、history内の未解決事項・次の調査は当時の記録として読む。

ChatGPTで調査を再開する場合は、[README.md](README.md) と [AI-START-HERE.md](AI-START-HERE.md) の案内に従う。現在の作業・結論・索引はそれぞれ [ACTIVE-TASK.md](ACTIVE-TASK.md)、[CURRENT-FINDINGS.md](CURRENT-FINDINGS.md)、[TECHNICAL-INDEX.md](TECHNICAL-INDEX.md) を正とする。このマップは節・資料の所在を確認するためのものであり、最新の結論や作業指示を重複管理しない。

## 文書体系の全体像

### 入口・状態管理・索引

| 文書 | 役割 | 扱い |
|---|---|---|
| [README.md](README.md) | ディレクトリ全体の案内、文書一覧、読み方、更新ルール | 文書体系の入口 |
| [AI-START-HERE.md](AI-START-HERE.md) | ChatGPT向けの最小入口、調査目的、固定前提、厳守事項、読み込み順 | 新しい調査チャットで最初に読む |
| [ACTIVE-TASK.md](ACTIVE-TASK.md) | 現在の焦点、次の調査、未解決事項 | 現在の作業指示の正 |
| [ACTIVE-TASK-history.md](ACTIVE-TASK-history.md) | 旧ACTIVE-TASKに記録されていた完了済みRound 1～67の記録 | 調査経緯の参照用。記載された当時の「次」「未解決」は現行作業指示ではない |
| [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) | 現在有効な結論、確認済み事項、推定、未解決事項 | 現在の結論の正 |
| [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md) | アドレス、関数、構造、関連資料・ダンプの索引 | 技術情報の所在検索 |
| [00-current-status.md](00-current-status.md) | 旧入口との互換用案内 | 新しい入口文書へ誘導。通常は参照不要 |
| [SECTION-MAP.md](SECTION-MAP.md) | 統合調査記録の節と分割先、および後続資料の構成対応 | この文書 |

### 統合調査記録から分割したテーマ別資料

| 分割先 | 元文書の対象・主な範囲 | 主な内容 |
|---|---|---|
| [01-display-and-meter-core.md](01-display-and-meter-core.md) | 現在有効なテーマ別要約。旧調査記録の冒頭整理・現行結論・解決済み事項・現在の未解決事項 | 表示モード、RAM状態、Nativeメーター、Firmware表示・meter経路の現行整理 |
| [01-display-and-meter-core-history.md](01-display-and-meter-core-history.md) | 旧01文書から分離した§1～§14、§20.47～§20.50、§21.1～§21.21、§21.24.50以降の詳細調査本文・根拠・訂正履歴 | 過去の解析経緯、逆アセンブル根拠、snapshot照合を確認するとき。履歴中の未解決事項は現行状態を示さない |
| [02-lcd-cgram-pipeline.md](02-lcd-cgram-pipeline.md) | 現在有効なLCD/CGRAMテーマ別整理 | LCD転送、40-byte表示buffer、64-byte CGRAMパターン、変換経路の結論と現在の未解決事項 |
| [02-lcd-cgram-pipeline-history.md](02-lcd-cgram-pipeline-history.md) | 旧02文書の§15～§20、§20.15～§20.42および末尾の訂正履歴 | LCD I/O転送、表示buffer、CGRAM、ROMパターン、変換・合成関数の詳細根拠と過去の調査経緯。履歴中の未解決事項は現行状態を示さない |
| [03-firmware-state-and-tables.md](03-firmware-state-and-tables.md) | 現在有効なテーマ別要約 | 周辺Firmwareの共通helper、queue、timer/task、状態byte、table、callback、管理record、memory copy等の確認済み構造・注意点・未確定論点 |
| [03-firmware-state-and-tables-history.md](03-firmware-state-and-tables-history.md) | §20.43～§20.46、§20.51～§20.62 | 詳細調査本文、逆アセンブル根拠、table／snapshot照合、訂正履歴。節内の「未解決」「次の調査」は当時の記録 |
| [04-voice-records.md](04-voice-records.md) | §20.63～§20.68 | Voice recordの配置、初期化、番号、8-byte読み書き、呼び出し元、関連アドレス経路 |
| [04-voice-records-history.md](04-voice-records-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |

### 分割後に追加された継続調査資料

以下は、READMEに記載された現在の資料体系に合わせた一覧である。これらは原本の節をそのまま再分割したものではなく、後続の調査テーマ・解析結果を独立して記録する資料を含む。

| 文書 | 主な対象・内容 | 位置づけ・参照時の注意 |
|---|---|---|
| [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) | 実機PLG通信とS-MU2000仮想ボードの音量取得・表示経路 | 実機と仮想ボードの音量情報取得方式を比較する基礎資料 |
| [05-plugin-board-volume-path-history.md](05-plugin-board-volume-path-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |
| [06-body-plugin-signal-path.md](06-body-plugin-signal-path.md) | MU本体とPLG間の制御SysEx、演奏MIDI、SWP30経由の音声信号経路 | 音声信号経路とFirmware上のイベント値処理を別経路として扱う |
| [06-body-plugin-signal-path-history.md](06-body-plugin-signal-path-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |
| [07-plugin-board-volume-rom-followup.md](07-plugin-board-volume-rom-followup.md) | 実機PLGのPartAssignに関連するイベント値から本体Firmwareのパート表示値へ渡る処理 | ROM dumpによる継続調査。PLG音声波形の実測ピークを示す資料ではない |
| [07-plugin-board-volume-rom-followup-history.md](07-plugin-board-volume-rom-followup-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |
| [08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md) | 間接dispatcher、descriptor列、callback登録・選択機構、関連stub群 | 未確認事項は候補と確定事項を区別する |
| [08-dispatch-stub-registration-followup-history.md](08-dispatch-stub-registration-followup-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |
| [09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) | `0x00132AA8` handlerの引数・meter入力経路、`0x00428D64`基点の64件・stride `0x134`のrecord配列候補 | 上位caller／dispatch登録元は未解決。R5=note number、R6=velocityは強い推定として扱う |
| [09-132aa8-caller-record-pointer-history.md](09-132aa8-caller-record-pointer-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |
| [10-native-b-side-meter-path.md](10-native-b-side-meter-path.md) | B側Native／Firmware fallbackの音量記録、64-part slot集計、`draw_meter()`の16要素境界 | B側が動作しない原因とC++側の変更範囲を確認する資料 |
| [10-native-b-side-meter-path-history.md](10-native-b-side-meter-path-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |
| [11-record-meter-writer-and-snapshot.md](11-record-meter-writer-and-snapshot.md) | 64件part recordの`+0x131` writer／clear、`+0xD7` gate、RAM snapshot照合 | meter sourceの更新条件とwriterを調べる |
| [11-record-meter-writer-and-snapshot-history.md](11-record-meter-writer-and-snapshot-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |
| [12-record-d7-counter-lifecycle.md](12-record-d7-counter-lifecycle.md) | record `+0xD7`のincrement／decrement、node `+0x20` pointer、`+0x131` writer gate | record lifecycleとmeter source更新条件の関係を扱う |
| [12-record-d7-counter-lifecycle-history.md](12-record-d7-counter-lifecycle-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |
| [13-record-counter-registration-callers.md](13-record-counter-registration-callers.md) | `+0xD7`／`+0xD6`のregistration／de-registration、direct callsite、node setup後のcounter更新 | counterの増加元とnode生成経路 |
| [13-record-counter-registration-callers-history.md](13-record-counter-registration-callers-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |
| [14-counter-reset-and-first-registration.md](14-counter-reset-and-first-registration.md) | `+0xD6`／`+0xD7`とglobal counter、first-registration helper、initializer | counter初期化とzero→nonzero transition |
| [14-counter-reset-and-first-registration-history.md](14-counter-reset-and-first-registration-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |
| [15-counter-readers-and-reset-paths.md](15-counter-readers-and-reset-paths.md) | 64-record counter scan、node cleanupとの接続、global counter／meter sourceのreset sequence | counter readerとreset path |
| [15-counter-readers-and-reset-paths-history.md](15-counter-readers-and-reset-paths-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |
| [16-d6-d7-distinct-lifetimes.md](16-d6-d7-distinct-lifetimes.md) | D6／D7のpartial・full cleanupの違い、node flagsとmeter source gate | D6/D7のlifecycle上の差。製品上の意味は未確定事項と区別する |
| [16-d6-d7-distinct-lifetimes-history.md](16-d6-d7-distinct-lifetimes-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |
| [17-d7-d6-cleanup-selection.md](17-d7-d6-cleanup-selection.md) | D7>D6判定、record node listの候補選択、node pool traversal、full cleanup | cleanup selectionと後段回収経路 |
| [17-d7-d6-cleanup-selection-history.md](17-d7-d6-cleanup-selection-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |
| [18-mapping-table-1f528c-archive-audit.md](18-mapping-table-1f528c-archive-audit.md) | `0x001F528C` mapping tableのarchive収録範囲監査 | Round 56時点の監査記録。Round 57でraw dataが回収され、当初の「未収録」結論はsupersede。現行データは19を参照 |
| [18-mapping-table-1f528c-archive-audit-history.md](18-mapping-table-1f528c-archive-audit-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |
| [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md) | `0x001F528C`の64-byte permutation、128-byte lookup block、reader、16-mode bank選択 | Round 57以降のmapping table実データとreader解析。製品上の対応関係には未確定事項が残る |
| [19-mapping-table-1f528c-data-and-readers-history.md](19-mapping-table-1f528c-data-and-readers-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |
| [20-16mode-lcd-lookup-tables.md](20-16mode-lcd-lookup-tables.md) | `0x001D2860`／`0x001D2981`の17×17 LCD lookup table実データと`0x000D136A`の比較・更新処理 | 16-mode LCD buffer位置・文字変換を調べる資料 |
| [20-16mode-lcd-lookup-tables-history.md](20-16mode-lcd-lookup-tables-history.md) | 詳細調査本文・解析根拠・snapshot照合・訂正履歴。本文中の未解決事項／次の調査は記録当時の状態であり、現行結論ではない。 | 原文根拠・過去の調査経緯を確認するときだけ参照 |
| [21-record-f6-writer-and-base-followup.md](21-record-f6-writer-and-base-followup.md) | `0x001396B4` の `+0xF6..+0x115` writer、直接caller `0x0013A3BC`、dispatch record baseとの同一性の未解決点 | 後続の継続調査資料。静的writerの確認と動的接続の未確認を区別する |
| [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) | global `[0x01070604]` の4 Store経路、値生成元、局所条件、既知caller、`0x001132DE` の上位dispatch未解決点 | Round 68-Aのglobal Store経路とreader時系列を追うとき |
| [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) | `0x0010C4B0` caller監査の再照合、`0x01079CF0` callback slotの既知setter／reader経路、R4 input byteの即時producer | Round 69の再照合履歴。setter caller・slot値・runtime orderingは未解決 | 
| [24-round69-120000-127fff-indirect-callback-audit.md](24-round69-120000-127fff-indirect-callback-audit.md) | `0x120000–0x127FFF`のindirect call監査、VBR+0xFC vector dispatch候補 | VBR runtime値とvector targetは未確認 | 
| [25-round70-callback-registration-and-object-path.md](25-round70-callback-registration-and-object-path.md) | callback slot setter／clear／reader lifecycle、input byte producer、`0x001486EC` object+4/+8/+0x0C field path | setter caller・登録値、R6 object creator・+0x0C writer、runtime順序 | Round 70の現行調査結果 |
| [26-round70-resume-audit.md](26-round70-resume-audit.md) | Round 70の追加照合・再開時の監査メモ | 当時の確認範囲と未解決事項は履歴として参照 | Round 70の補助記録 |
| [27-round71-callback-setter-r4-vbr-separation.md](27-round71-callback-setter-r4-vbr-separation.md) | setter R4の保持、RAM callback slotとVBR+0xFC dispatchの機構差 | setter caller・R4生成元・runtime target・C4B0接続 | Round 71の現行調査結果 |
| [28-round72-vbr-default-vector-path.md](28-round72-vbr-default-vector-path.md) | VBR=0時のentry14=`0x000418A0`、R4=20→`0x000420B8`、return callback gate | runtime VBR／RAM context・callback flag／C4B0接続 | Round 72の現行調査結果 |
| [29-round73-setter-caller-capture-boundary.md](29-round73-setter-caller-capture-boundary.md) | setter caller／R4生成元の静的追跡境界、RAM dump coverageとruntime capture要件 | setter entry trace、slot runtime値、外部/API一次資料 | Round 73の現行調査結果 |

## 原本の節割り当て詳細

### A. 表示仕様・メーター本体 — 01／01-history

- `01-display-and-meter-core.md`: 現在有効なテーマ別要約・結論・解決済み事項・現在の未解決事項
- `01-display-and-meter-core-history.md`: 冒頭の「目的」「調査の分割」、§1 表示モードの仕様
- §2 RAM dumpによる確認
- §3 既存コードの調査結果
- §4 現時点の結論
- §5 次に行う調査
- §6 変更・commitに関する方針
- §7 Firmware／ROM解析の準備と現時点の到達点
- §8 LCD配置と既存メーター描画の対応
- §9～§14 Firmwareのpart処理、64件loop、PLAY mode別dispatch、32-part表示の位置計算
- §20.47～§20.50 64-part本体、LCD転送接点、32-part位置計算、`0x0042158F`／`0x00421590`の関連処理
- §21.1～§21.21 Native Engine・Firmware・LCD間のmeter経路、16-part制限、40-byte表示bufferとLCD DDRAM位置の対応、候補record writerのcaller、dynamic dispatch、64件走査終端・補助index・表示位置端点の訂正
- §21.24.50以降 Native 16要素制限、ROM側16／32／64-part表示、buffer indexとLCD物理位置、16-mode lookup table、64-record mapping、fallback、関連writer／dispatch追跡

### B. LCD・CGRAM・表示データ生成 — 02

- §20 で扱う `0x0C5C78` と `0x0C6032` の合成処理比較、および直後の訂正履歴
- §15～§16 LCD転送関数、I/O address選択、呼び出し条件
- §17～§19 文字pattern変換、ROM参照、64-byte出力
- §20.15～§20.23 状態byte・selector・変換処理の前提と関連経路
- §20.24～§20.42 40-byte表示data、LCD位置table、CGRAM pattern、ROM table、変換・mask・合成

### C. 周辺Firmwareの状態管理・table — 03

- §20.43～§20.46 共通helper、queue／ring buffer、timer／task、RAM表示data copy
- §20.51～§20.62 状態bit、table参照、callback、管理record、24-bit判定、bit操作、memory copy

この範囲はmeter解析中に調べた周辺経路を含む。titleやaddressが近いという理由だけで、meter表示との直接関係を確定扱いしない。

### D. Voice record — 04

- §20.63～§20.68 Voice recordの初期化・配置・番号・読み書き・caller
- §20.69は全体statusの履歴基準。後続の表示・meter経路の結論は01およびCURRENT-FINDINGS.mdを参照する

## 継続調査資料の依存関係

調査テーマごとの主な参照順を示す。詳細な現在の結論・未解決事項は各資料とCURRENT-FINDINGS.mdを確認する。

1. **実機PLGと本体間の音量・信号経路:** 05 → 06 → 07 → 08。制御イベント、演奏MIDI、音声信号、callback dispatchを混同しない。
2. **AA8 handlerとrecord pointer:** 09を起点に、01のmeter本体解析およびTECHNICAL-INDEX.mdのaddress索引を参照する。
3. **B側Native meter:** 10を起点に、01のNative／Firmware経路、11のrecord meter source解析を参照する。
4. **record meter sourceとnode counter lifecycle:** 11 → 12 → 13 → 14 → 15 → 16 → 17。D6/D7の構造上の処理と製品上の意味を区別する。
5. **64-entry mapping table:** 18は過去のarchive監査、19が実データとreaderの現行資料。Round 56の未収録結論を現在の事実として引用しない。
6. **16-mode LCD lookup:** 20を参照し、01の16-mode処理および02のLCD/CGRAM経路と照合する。
7. **global `[0x01070604]` とPART selectorの値経路:** 21でrecord `+0xF6` writer候補を確認し、22でglobalの4 Store経路と `0x001132DE` のdispatchを追う。caller・runtime orderの確定前に同一record／同一phaseと仮定しない。

## 現在状態の参照先

- 現在の最優先作業・次の手順: [ACTIVE-TASK.md](ACTIVE-TASK.md)
- 現在有効な結論・未解決事項: [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md)
- address・function・data structureの所在: [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md)
- ChatGPTでの読み込み順・固定前提: [AI-START-HERE.md](AI-START-HERE.md)
- 調査履歴・原文・訂正履歴: [統合調査記録](../mu2000-64part-meter-investigation.md)
- RAM/ROM dump等の実体: private-data repositoryの該当資料。公開文書へbinaryやprivate dataを複製しない。

2026-12-11時点のACTIVE-TASK.mdではRound 68-Aを実施中であり、01の詳細資料には§21.24.79までの追跡がある。Round番号と節番号は別の管理軸であり、節マップだけで「最新の結論」を定義しない。必ずACTIVE-TASK.mdとCURRENT-FINDINGS.mdを確認する。

## 分割・参照の実績と維持ルール

- 分割時点の元文書トップレベル見出し95件をテーマ別文書4点と照合し、未移行0件・重複0件を確認した。後続の§21節は原本にも追加し、対応するテーマ別資料と照合する。
- 独立した訂正履歴見出し8件は、対応するLCD/CGRAM文書の末尾に原文のまま補遺として収録した。
- §20本体と直後の訂正履歴もLCD/CGRAM文書に収録した。
- 元の統合調査記録の節番号・本文・訂正履歴は削除せず、原本を維持する。
- 原文の節番号を見出しまたは「元文書の節」欄に残す。
- code、address、table、逆アセンブル、dump名、blob SHAを要約だけに置き換えない。根拠情報は該当する詳細資料に保持する。
- 節内の「次の調査」は当時の履歴であり、現行taskとしてコピーしない。現行taskはACTIVE-TASK.mdを優先する。
- 後続節で訂正された古い説明は履歴として保持し、現在の結論から訂正先を参照する。
- 「確認済み」「推定」「調査済み・未解決」「未調査」「未確認」「撤回」を区別する。
- Private dataの実体やROM/RAM binaryを公開文書へ複製しない。file path・address範囲・hashで参照する。
- 分割完了後も元の統合調査記録は削除しない。移行漏れ・差分確認が終わるまでは原本として残す。
- 詳細な解析本文を入口文書や複数の資料へ重複コピーしない。共通事項は一か所に置き、相互linkする。
- 番号付き資料の現行要約には現在有効な結論・未解決事項を置き、元の詳細本文・根拠・訂正履歴は対応するhistory fileに保持する。履歴を要約側へ重複掲載しない。
- 節の移動・追加、後続資料の追加・廃止、資料のsupersedeがあった場合はREADME.mdとこのマップを同時に更新する。
- このマップとREADME.mdの役割は異なる。READMEは読み始める人向けの案内、このマップは原本節・継続調査資料の対応と依存関係を示す。

## 基準commit表記に関する注意

整理文書と本マップのソース解析基準は `4032712f56184d795e8d739036dd6b4915d524ab`。一方、統合調査記録の冒頭には `3bf1848226885e80c3a48313fe45966210b61b91` が調査対象の基準commitとして残っている。現行方針では3bf1848を過去のPR #21統合commitとして扱っているが、原本headerとの整合性は未再確認である。根拠を照合するまで原本の記載を独断で変更しない。

## 推奨作業順

1. 新しいChatGPT chatではREADME.mdとAI-START-HERE.mdを入口にし、AI-START-HERE.md → ACTIVE-TASK.md → CURRENT-FINDINGS.mdの順に読む。
2. 対象addressやfunctionをTECHNICAL-INDEX.mdで探し、必要なテーマ別資料・継続調査資料の該当箇所だけを読む。
3. 原文節の所在や分割先を確認するときに、このマップを使う。
4. 新しい解析根拠・訂正履歴は対応するhistory fileへ追加し、現行要約には更新後の結論と必要な参照先を反映する。原本の節番号・根拠情報・訂正履歴は保持する。
5. 現在の結論が変わった場合はCURRENT-FINDINGS.md、次の作業が変わった場合はACTIVE-TASK.md、address等が増えた場合はTECHNICAL-INDEX.mdを更新する。
6. 節の移動・追加や資料構成の変更時は、このマップとREADME.mdのリンク・役割・依存関係を同期更新する。
7. 原本は履歴・監査用に保持し、縮約・削除しない。


## Round 75追加資料

- [30-round75-vbr-context-plus8-gate.md](30-round75-vbr-context-plus8-gate.md): VBR default handlerのcontext+8 gateとrecord/list stateの連動。Round 72/74のVBR vector・return callback gate解析を前提とする。


- [31-round76-node-status-and-shared-record-helpers.md](31-round76-node-status-and-shared-record-helpers.md): VBR handler node status wordのbase訂正、shared helper callsites、context+8 gate writers。


- [32-round77-node-status-bit10-writers.md](32-round77-node-status-bit10-writers.md): node status bit 0x0010を設定する5箇所と0x42010 call path。


- [33-round78-context-plus10-return-mode.md](33-round78-context-plus10-return-mode.md): context+10 (0xFFFFF17A) readers/writers and the return dispatcher branch distinction from context+8/+9.


- [34-round79-alternate-return-callback-slot.md](34-round79-alternate-return-callback-slot.md): shared callback/service entry at system-table+100 and context+10 object setup.


- [35-round80-system-table-record-list-layout.md](35-round80-system-table-record-list-layout.md): system-table pointer/count descriptors, 0xFFFFF1B4 record table and 0xFFFFF27C list/state entries.


## Round 81追加資料

- [36-round81-vbr-record-counter-and-state-object.md](36-round81-vbr-record-counter-and-state-object.md): Round 80の+88/+92解釈を訂正し、0xFFFFF27Cのstate structure (at least 20 bytes accessed; total size unknown)、+92 optional 8-byte-entry array、record+16 decrement、0x041C64のrecord/state transferを整理。

- [37-round82-record-stack-pointer-writers.md](37-round82-record-stack-pointer-writers.md): record+12のR15保存箇所3件と0x041D24 dispatcherでの読み戻しを整理。

- [38-round83-record-save-path-comparison.md](38-round83-record-save-path-comparison.md): record+12保存経路3件の入口条件比較。context+8/+9/+10の区別を維持。

- [39-round84-context-byte-access-inventory.md](39-round84-context-byte-access-inventory.md): context+8/+9/+10の直接参照・書き込み箇所と、広域スキャン時の誤帰属防止を整理。

- [40-round85-pending-work-gate-producers.md](40-round85-pending-work-gate-producers.md): context+8の生成条件、context+6との連動、ノードindexの関係を整理。

- [41-round86-context-plus6-dispatch-selector.md](41-round86-context-plus6-dispatch-selector.md): context+6の読出し・書込みと、+60テーブルから+64レコードへのディスパッチ対応を整理。

- [42-round87-selector-map-entry-layout.md](42-round87-selector-map-entry-layout.md): 0xFFFFF19C selector mapのエントリ数・4-byte stride・+0/+2 halfwordの用途を整理。

- [43-round88-bitmap-and-selector-domain.md](43-round88-bitmap-and-selector-domain.md): 0xFFFFF17C bitmapのset/clear、bit scan、+60 selector table countとの不整合を記録。

## Round 97追加資料

- [44-round97-64part-meter-runtime-capture-plan.md](44-round97-64part-meter-runtime-capture-plan.md): 64パートmeterの動的RAM capture計画。静的に確認済みのE240/E282・64件record・LCD bufferと、未取得の演奏中traceを区別し、capture条件と比較手順を定義。


## Round 98–99追加資料

- [45-round98-00402dd8-full-rom-literal-xref-audit.md](45-round98-00402dd8-full-rom-literal-xref-audit.md): ROM listing全126 chunkにおける`0x00402DD8`直接literal xref監査、およびE240 writer／E282 smoothingの命令列。
- [46-round99-e240-index-bound-and-e282-clear.md](46-round99-e240-index-bound-and-e282-clear.md): E282の66-byte clear helper、E240 writer loopのcaller引数由来bound、E240の複数store path。
- 現行作業は[ACTIVE-TASK.md](ACTIVE-TASK.md)、現行結論は[CURRENT-FINDINGS.md](CURRENT-FINDINGS.md)を正とする。


## Round 100追加資料

- [47-round100-64mode-e240-e282-64index-loop.md](47-round100-64mode-e240-e282-64index-loop.md): 64-mode entry `0x0D1F04`のE240/E282 index 0～63 loop、複数のE240 store path、E282平滑化、64終端比較を記録。
- Round 99のcaller依存boundとE282 clearは[46-round99-e240-index-bound-and-e282-clear.md](46-round99-e240-index-bound-and-e282-clear.md)を参照。
- 現行作業は[ACTIVE-TASK.md](ACTIVE-TASK.md)、現行結論は[CURRENT-FINDINGS.md](CURRENT-FINDINGS.md)を正とする。


## Round 101追加資料

- [48-round101-e00c-clear-and-mapped-buffer-path.md](48-round101-e00c-clear-and-mapped-buffer-path.md): E00Cの66-byte zero clear callerと、generic dispatcher内の別mapped 64+2-byte output branchを記録。nonzero E00C writerは未確定。
- 64-mode meter loopは[47-round100-64mode-e240-e282-64index-loop.md](47-round100-64mode-e240-e282-64index-loop.md)、E240 bound／E282 clear helperは[46-round99-e240-index-bound-and-e282-clear.md](46-round99-e240-index-bound-and-e282-clear.md)を参照。
