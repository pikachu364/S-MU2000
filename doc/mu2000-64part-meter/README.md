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
| [AI-START-HERE.md](AI-START-HERE.md) | ChatGPT向けの最小入口。調査目的、固定前提、厳守事項、読み込み順を定義 | 毎回最初 |
| [ACTIVE-TASK.md](ACTIVE-TASK.md) | 現在の最優先作業、調査手順、完了条件 | 毎回 |
| [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) | 現在有効な結論、確認済み事項、推定、未解決事項 | 毎回 |
| [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md) | アドレス・関数・構造・関連資料の索引 | 対象や参照先を探すとき |
| [00-current-status.md](00-current-status.md) | 旧入口との互換用案内。新しい入口文書へ誘導 | 通常は不要 |
| [01-section-map.md](01-section-map.md) | 統合調査記録の節番号と分割先の対応表 | 節の所在確認・監査時 |
| [01-display-and-meter-core.md](01-display-and-meter-core.md) | 表示モード、メーター本体、Native/Firmwareの音量・表示経路 | メーター本体・表示値の調査時 |
| [02-lcd-cgram-pipeline.md](02-lcd-cgram-pipeline.md) | LCD転送、表示バッファ、CGRAM | LCD表示・文字パターン経路の調査時 |
| [03-firmware-state-and-tables.md](03-firmware-state-and-tables.md) | 周辺Firmware状態・テーブル | 関連状態や共通処理の調査時 |
| [04-voice-records.md](04-voice-records.md) | Voiceレコードの配置・初期化・読み書き | Voiceレコード調査時 |
| [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) | 実機PLG通信とS-MU2000仮想ボードの音量取得・表示経路 | PLGの音量情報取得方式を比較するとき |
| [06-body-plugin-signal-path.md](06-body-plugin-signal-path.md) | MU本体とPLG間の制御SysEx、演奏MIDI、SWP30経由の音声信号経路 | 本体・ボード間の信号経路や実機配線を調べるとき |
| [07-plugin-board-volume-rom-followup.md](07-plugin-board-volume-rom-followup.md) | 実機PLGのイベント値から本体LCDパート表示値へ至るFirmware処理のROMダンプ照合・継続記録 | PLG PartAssign、slot record、イベント値writerの解析を再開するとき |
| [08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md) | Firmwareの間接dispatcher、descriptor列、callback登録・選択機構と、関連stub群の調査記録 | 07で追跡するwriter／stubの登録元・呼び出し経路を調べるとき |
| [09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) | `0x00132AA8` handlerの引数・meter入力経路と、`0x00428D64`基点の64件record配列候補の同定。上位caller／dispatch登録元は未解決 | AA8のR4/R5/R6、record pointer、note eventとmeter値の関係を調べるとき |
- [14-counter-reset-and-first-registration.md](14-counter-reset-and-first-registration.md) | `+0xD6/+0xD7`とglobal counterの対応、first-registration helper、initializerとsnapshot照合 | counter初期化とzero→nonzero transitionを調べるとき |
- [16-d6-d7-distinct-lifetimes.md](16-d6-d7-distinct-lifetimes.md) | D6/D7のpartial/full cleanup差、node flagsとmeter source gateのlifecycle関係 | counterの役割差とmeter source更新期間を調べるとき |
- [15-counter-readers-and-reset-paths.md](15-counter-readers-and-reset-paths.md) | 64 record counter scan、node cleanup接続、global counter／meter source reset sequence | counter readerとreset pathを調べるとき |
- [13-record-counter-registration-callers.md](13-record-counter-registration-callers.md) | `+0xD7/+0xD6`のregistration/de-registration対、3 direct callsite、node setup後の共通counter更新 | counter増加元とnode生成経路を調べるとき |
- [12-record-d7-counter-lifecycle.md](12-record-d7-counter-lifecycle.md) | record `+0xD7`のincrement/decrement、node `+0x20` pointer、`+0x131` writer gateとの関係とsnapshot照合 | record lifecycleとmeter sourceの更新条件を調べるとき |
- [11-record-meter-writer-and-snapshot.md](11-record-meter-writer-and-snapshot.md) | 64件part recordの`+0x131` writer／clear、`+0xD7` gate、6 RAM snapshotの全件照合とmapping table未取得範囲 | record meter sourceとwriter条件を調べるとき |
- [10-native-b-side-meter-path.md](10-native-b-side-meter-path.md) | B側Native／Firmware fallbackの音量記録、64パートslot集計、draw_meter()の16要素境界と必要な変更箇所 | B側不動原因とC++側の変更範囲を確認するとき |
| [統合調査記録](../mu2000-64part-meter-investigation.md) | 原文・調査履歴・訂正履歴 | 根拠の原文確認時 |

### 05～09の関係

- **05**は、実機PLGの通信とS-MU2000仮想ボードの音量取得・表示方式を整理する資料。
- **06**は、本体とPLGの間にある制御MIDI・演奏MIDI・音声ストリームを区別し、実機の論理的な信号接続と仮想ボード実装との差を整理する資料。
- **07**は、実機PLGのPartAssignに関連するイベント値が、本体Firmwareのパート表示値へ渡る処理をROMダンプで追跡する継続調査メモ。05の音量経路を補足するが、PLG音声波形の実測ピークを示す資料ではない。
- **08**は、07で扱う処理に関係する間接呼び出し・descriptor・callback登録機構を掘り下げる調査メモ。descriptor実データとstubごとの登録先など、未確認事項を含むため、候補と確定事項を区別して読む。
- **09**は、`0x00132AA8`の引数とmeter入力値の経路を追い、handlerが参照するrecord pointerの実体を調べる資料。`0x00428D64`を基点とする64件・stride `0x134`のrecord配列が最有力候補だが、AA8入口のR4をその配列へ直接結びつける上位caller／dispatch登録元は未特定である。R5=note number、R6=velocityという解釈も強い推定として扱う。

06の音声信号経路と、07～09のFirmware上のイベント値・callback・meter work値経路は、関連はあるものの同一の処理経路ではない。PLGのMELI音声振幅をCPUが直接測定していることの証明として、07～09のイベント値処理を扱わないこと。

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
- [x] 本体・PLG間の信号経路資料と、PLGイベント値／dispatch stubの継続調査資料を追加
- [x] `0x00132AA8`の引数・meter入力経路・record配列候補の調査資料を追加
- [ ] 今後の調査で新しい節・結論が増えた場合、ACTIVE-TASK／CURRENT-FINDINGS／TECHNICAL-INDEX／節マップを同期更新
