# 統合調査記録の節マップ・分割実績

基準ファイル: `doc/mu2000-64part-meter-investigation.md`  
基準ブランチ: `feature/mu2000-64part-meter`  
基準コミット: `4032712f56184d795e8d739036dd6b4915d524ab`  
棚卸し日: 2026-12-07  
原本の規模: 8,945行（見出し数・文字数は未再集計）

## 目的

統合調査記録を、調査対象のまとまりに沿って分割するための対応表。ChatGPTでの再開は [AI-START-HERE.md](AI-START-HERE.md) から始め、[ACTIVE-TASK.md](ACTIVE-TASK.md)、[CURRENT-FINDINGS.md](CURRENT-FINDINGS.md)、[TECHNICAL-INDEX.md](TECHNICAL-INDEX.md) の順に必要な情報を読み込む。これは**原本の節と現在の分割先の対応表**である。原文の節番号・訂正履歴・根拠を維持し、分割後も元文書を履歴資料として残す。

## 分割先と対象範囲

| 分割先（実績） | 元文書の対象 | 主な内容 | 扱い |
|---|---|---|---|
| [`01-display-and-meter-core.md`](01-display-and-meter-core.md) | 目的・調査の分割、§1～§14（§7を含む）、§20.47～§20.50、§21.1～§21.21、§21.24.50～§21.24.72 | 表示モード、RAM比較、既存Nativeメーター、Firmwareの16/32/64処理、PLAYモード別分岐、LCD配置の既知部分 | メーター調査の中心。最初に分割する |
| [`02-lcd-cgram-pipeline.md`](02-lcd-cgram-pipeline.md) | §15～§20、§20.15～§20.42 | LCD I/O転送、表示バッファ、CGRAM、ROMパターン、変換・合成関数 | LCD/CGRAM経路としてまとめる。20.15～23は関連する状態・変換処理も含む |
| [`03-firmware-state-and-tables.md`](03-firmware-state-and-tables.md) | §20.43～§20.46、§20.51～§20.62 | キュー、タイマー、タスク、状態byte、テーブル、コールバック、管理レコード、共通ヘルパー | 周辺Firmware解析。メーターとの直接関係が確認された部分と未確認部分を明確に分ける |
| [`04-voice-records.md`](04-voice-records.md) | §20.63～§20.68 | Voiceレコード配置、初期化、番号、8byte読み書き、呼び出し元、0x0010FFCC経路 | Voiceレコード解析。64パートメーターとの直接接続は未確認として扱う |
| `AI-START-HERE.md` | 調査全体 | ChatGPT向けの最小入口、固定前提、厳守事項、読み込み順 | 新しいチャットで最初に読む |
| [`09-132aa8-caller-record-pointer.md`](09-132aa8-caller-record-pointer.md) | Round 21（2026-12-09） | `0x00132AA8`の上位dispatch、meter入力、record pointer同定。構造上の最有力候補と未解決callerを記録 | 現在のユーザー指定タスク |
| `ACTIVE-TASK.md` | 現在の最優先作業 | Round 21: `0x00132AA8` の上位caller／record pointer／meter入力の同定。Round 20は保留 | 現行タスクだけを管理 |
| `CURRENT-FINDINGS.md` | §21.24.65までの現行結論 | 確認済み事項、推定、未解決事項 | 現在有効な結論の要約 |
| `TECHNICAL-INDEX.md` | §20.47～§21.24.65等 | アドレス、関数、配列、詳細資料・ダンプの索引 | 対象資料を探すときに使う |
| `00-current-status.md` | 旧入口との互換 | 新しい入口4文書への案内 | 通常は参照不要 |

## 節の割り当て詳細

### A. 表示仕様・メーター本体

- 冒頭の「目的」「調査の分割」
- §1 表示モードの仕様
- §2 RAMダンプによる確認
- §3 既存コードの調査結果
- §4 現時点の結論
- §5 次に行う調査
- §6 変更・コミットに関する方針
- §7 Firmware／ROM解析の準備と現時点の到達点
- §8 LCD配置と既存メーター描画の対応
- §9～§14 Firmwareのパート処理、64件ループ、PLAYモード別ディスパッチ、32パート表示の位置計算
- §20.47～§20.50 64パート本体、LCD転送接点、32パート位置計算、0x0042158F／0x00421590の関連処理
- §21.1～§21.21 Native Engine・Firmware・LCD間のメーター経路、16パート制限、40byte表示バッファとLCD DDRAM位置の対応、候補レコードwriterの呼び出し元、動的dispatch未特定と前段状態処理、64件走査終端・補助index・表示位置端点の訂正、index64／65の補助値計算経路
- §21.24.50～§21.24.72 Native 16要素制限、ROM側16／32／64パート表示、buffer indexとLCD物理位置、16モードlookup tableの条件付き更新

### B. LCD・CGRAM・表示データ生成

- §20 0x0C5C78と0x0C6032の合成処理の比較、および直後の訂正履歴
- §15～§16 LCD転送関数、I/Oアドレス選択、呼び出し条件
- §17～§19 文字パターン変換、ROM参照、64byte出力
- §20.15～§20.23 状態byte・selector・変換処理の前提と関連経路
- §20.24～§20.42 40byte表示データ、LCD位置テーブル、CGRAMパターン、ROMテーブル、変換・マスク・合成

### C. 周辺Firmwareの状態管理・テーブル

- §20.43～§20.46 共通ヘルパー、キュー／リングバッファ、タイマー／タスク、RAM表示データコピー
- §20.51～§20.62 状態bit、テーブル参照、コールバック、管理レコード、24-bit判定、bit操作、メモリーコピー

この範囲はメーター解析中に調べた周辺経路を含む。タイトルやアドレスが近いという理由だけで、メーター表示との直接関係を確定扱いしない。

### D. Voiceレコード

- §20.63～§20.68 Voiceレコードの初期化・配置・番号・読み書き・呼び出し元
- §20.69は全体ステータスの履歴基準。§21.1～§21.21で表示・メーター経路の追加解析を記録。現在有効な結論は `CURRENT-FINDINGS.md`、現行タスクは `ACTIVE-TASK.md` を正とする

## 2026-12-09 Round 46 追記

16-mode fallback pathを追跡し、0x001291BEが64件recordの+0x131 byteをlocal bufferへ展開し、0x000D151Cが選択part値を0x0043E240へ供給する経路を [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.72 に追加。part index16～63は0x000C0BDAの3-slot候補検索を通らずrecord fallbackへ進む。現行結論は [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md)、次の作業は [ACTIVE-TASK.md](ACTIVE-TASK.md) Round 46を参照。

## 2026-12-09 Round 45 追記

0x0043E240のstep update条件、0x0043E00C gate、step +8／上限127、0x0042158FからのR12 bank offsetを [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.71 に追加。現行結論は [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §2.3、次の作業は [ACTIVE-TASK.md](ACTIVE-TASK.md) Round 45を参照。

## 2026-12-09 Round 44 追記

16-mode loopの0x0043E240入力16byteと0x0043E282平滑化16byteの関係、0x0043E098 lookup index、PART+ snapshotの値を [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.70 に追加。現行結論は [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §2.3、次の作業は [ACTIVE-TASK.md](ACTIVE-TASK.md) Round 44を参照。

## 2026-12-09 Round 43 追記

16パートlookup tableのindex式（selector*17+slot）、2 tableのbase差0x121、upper/lower bufferの条件付き更新、PART+ RAM snapshotの差分、現行ROM dump coverageの不足を [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.69 に追加。現行結論は [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md)、次の作業は [ACTIVE-TASK.md](ACTIVE-TASK.md) Round 43を参照。

## 2026-12-09 Round 42 追記

16パートFirmware表示処理`0x000D136A`の16回ループとbuffer index0～8／17～25への書き込みを [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.68 に追加。lookup table`0x001D2860`／`0x001D2981`は未取得。

## 2026-12-09 Round 41 追記

32／64パートのFirmware表示buffer indexとLCD位置テーブルの接続は [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.67 に追加。現行結論は [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §1.4／§2.2、関数索引は [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md) を参照。

## 分割・参照の実績

- 分割時点の元文書トップレベル見出し95件をテーマ別文書4点と照合し、未移行0件・重複0件を確認した。後続の§21.1～§21.21は原本にも追加し、01文書と照合している。
- 独立した訂正履歴見出し8件は、対応するLCD/CGRAM文書の末尾に原文のまま補遺として収録した。
- §20本体と直後の訂正履歴もLCD/CGRAM文書に収録した。
- 元文書の節番号・本文・訂正履歴は削除せず、原本を維持する。

## 分割時のルール

1. 原文の節番号を見出しまたは「元文書の節」欄に残す。
2. コード、アドレス、表、逆アセンブル、ダンプ名、blob SHAを要約だけに置き換えない。根拠情報はそのまま保持する。
3. 節内の「次の調査」は当時の履歴であり、現行タスクとしてコピーしない。現行タスクは `ACTIVE-TASK.md` を優先する。§21.8.5等に残る「次の調査」は当時の履歴として扱う。
4. 後続節で訂正された古い説明は削除せず、履歴として保持し、現在の結論側から訂正先を参照する。
5. 「確認済み」「推定」「調査済み・未解決」「未調査」「未確認」「撤回」を区別する。
6. Privateデータの実体やROM/RAMバイナリを公開文書へ複製しない。ファイルパス・アドレス範囲・ハッシュで参照する。
7. 分割完了後も元の統合調査記録は削除しない。移行漏れ・差分確認が終わるまでは原本として残す。
8. 分割先に同じ説明を何度も複製せず、共通事項は一か所に置いて相互リンクする。
9. 訂正履歴は該当するテーマ文書内に保持する。履歴専用ファイルへ再コピーして二重管理しない。

## 参照関係

- 現在の作業は [`ACTIVE-TASK.md`](ACTIVE-TASK.md)、現在有効な結論は [`CURRENT-FINDINGS.md`](CURRENT-FINDINGS.md) を正とする。
- ChatGPTの読み込み順・固定前提は [`AI-START-HERE.md`](AI-START-HERE.md)、アドレス等の所在は [`TECHNICAL-INDEX.md`](TECHNICAL-INDEX.md) を参照する。
- [`00-current-status.md`](00-current-status.md) は旧入口との互換用であり、現在状態の詳細を重複管理しない。
- 詳細根拠はテーマ別文書に置き、文書間で同じ解析本文を重複させない。
- Voiceレコードと周辺Firmwareの関係を調べる場合は、[`04-voice-records.md`](04-voice-records.md) と [`03-firmware-state-and-tables.md`](03-firmware-state-and-tables.md) を併読する。ただし、64パートメーターとの直接接続は未確認のまま扱う。
- LCDセル配置とメーター処理を照合する場合は、[`01-display-and-meter-core.md`](01-display-and-meter-core.md) と [`02-lcd-cgram-pipeline.md`](02-lcd-cgram-pipeline.md) を併読する。


## 基準コミット表記に関する注意

現在の整理文書と本マップはソース解析基準を `4032712f56184d795e8d739036dd6b4915d524ab` としている。一方、統合調査記録の冒頭には `3bf1848226885e80c3a48313fe45966210b61b91` が調査対象の基準コミットとして残っている。現行方針では3bf1848を過去のPR #21統合コミットとして扱っているが、原本ヘッダーとの整合性は未再確認である。根拠を照合するまで原本の記載を独断で変更しない。

## 推奨作業順

1. 新しいChatGPTチャットでは `AI-START-HERE.md` → `ACTIVE-TASK.md` → `CURRENT-FINDINGS.md` → 必要な `TECHNICAL-INDEX.md` の順に読む。
2. 新しい解析は `ACTIVE-TASK.md` の現行作業に照らして対象を決める。
3. 解析根拠は対応するテーマ別文書へ追加し、原本の節番号・根拠情報・訂正履歴も維持する。
4. 現在の結論が変わった場合は `CURRENT-FINDINGS.md`、次の作業が変わった場合は `ACTIVE-TASK.md` を更新する。
5. アドレス・関数・データ構造が増えた場合は `TECHNICAL-INDEX.md` を更新する。
6. 節の移動・追加を行った場合は、このマップとREADMEのリンク・割当を同時に更新する。
7. 原本は履歴・監査用に保持し、縮約・削除しない。
