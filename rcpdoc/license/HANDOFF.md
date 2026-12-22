# ライセンス調査 引き継ぎメモ

更新日: 2026-12-19
対象リポジトリ: `pikachu364/S-MU2000`
対象ブランチ: `feature/rcp2-parser-skeleton`
関連ディレクトリ: `rcpdoc/license/`

## 1. 調査目的

S-MU2000 に RCP 対応を実装するにあたり、BSD 3-Clause を維持できるか、特に ValleyBell の RCP 関連実装・資料との類似性がライセンス上どのような意味を持つかを調査している。

現時点では、GPL 違反またはライセンス違反が成立したとは確認されていない。一方、BSD 3-Clause の維持が問題なく可能とも、反対に不可能とも確定していない。コードの由来・参照経緯・実際の取り込みの有無を引き続き確認する必要がある。

## 2. 現時点の主要な確認事項

### 2.1 ValleyBell と S-MU2000 の User SysEx 終端処理

ValleyBell の MidiConverters にある `rcp2mid.c` と、S-MU2000 の `src/rcp3.cpp` には、RCP3 User SysEx ヘッダー領域の末尾に連続する F7 を取り除き、取り除いた場合は F7 を 1 個だけ残す処理がある。

- ValleyBell 側の公開初期コミット: `a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e`（2019-05-28）
- ValleyBell 側の初期 `rcp2mid.c` では `GetTrimmedLength(0x18, data, 0xF7, 0x01)` を使用している。
- S-MU2000 側の実装追加コミット: `9f90290347b96f7b5c02b96127b2fd6b12ffc436`（2026-11-06）
- 比較時点の S-MU2000 `src/rcp3.cpp` blob: `728d7beffd423aca83833864e65017f6320e2513`

両者の境界動作は一致するため、具体的な類似点として記録する。ただし、処理の一致だけでは、コードの複製・翻訳・改変・派生物への該当や著作権侵害を証明しない。公開履歴と処理の類似だけから、実際に ValleyBell のコードを参照・転用したと断定してはならない。

RCP2/RCP3 のヘッダー分岐後に共通の User SysEx 領域読み込みへ合流する構造も確認している。なお、未確認の領域が残っているため「一切コピーしていない」とも断定しない。

### 2.2 ValleyBell の RCPFormat.txt

ValleyBell の初期公開コミットでは `rcp2mid.c` と `RCPFormat.txt` が同時に追加されている。同資料は User SysEx の 24 バイト領域や F7 によるパディング等を説明する第三者の形式解析資料として扱う。

公式の COME ON MUSIC 仕様書であることは確認できていない。したがって、公式仕様と断定せず、第三者資料として区別する。資料に記載されたフォーマット上の事実と、ValleyBell の実装固有の処理は分けて評価する。

### 2.3 他実装との比較

- `rcm2smf` は RCP2/G36 ヘッダー読み込み段階では User SysEx 領域をバイト列として保持し、後段の SysEx 変換で F7 を処理する。ValleyBell / S-MU2000 と同じ段階・同じトリミング方式ではない。
- `rcm2smf` の公開初期コミットは 2019-04-02、ValleyBell の公開初期コミットは 2019-05-28。公開履歴上の前後関係だけで、全ての実装の独立性や参照関係を確定することはできない。
- ValleyBell が一部の特殊コマンドについて rcm2smf を参照した旨の記述は、ValleyBell 側の参照を示すものであり、逆方向の派生関係を示すものではない。
- TiMidity++ の `rcp.c` は User SysEx の 24 バイト領域を読み込み、後段で F7 を処理する別方式。GPL のコードであり、比較対象として静的に確認しただけで、S-MU2000 への取り込みを示す証拠はない。クリーンな BSD 実装の出典として流用しない。
- QB64 の RCP 実装は ValleyBell の rcp2mid を基にした旨が明記されているため、独立実装の裏付けとして扱わない。
- MDPlayer、gearmulator 等の実装も比較資料として参照したが、由来の記載がある実装を独立した証拠として数えない。

複数実装が同じ機能要件を満たすことや、同じ仕様上の境界を処理することは、直ちにコード流用を意味しない。比較では、処理段階、データ構造、制御フロー、例外処理、コメント、式の構造、履歴を分けて確認する。

## 3. ライセンスに関する整理

1. BSD 3-Clause と GPL というライセンス名だけで、自動的に互換性・非互換性を断定しない。実際にどのコードを取り込んだか、改変・派生に当たるか、配布形態、各ライセンスの条件を確認する。
2. GPL コードを複製・改変して取り込んだ場合、クレジットや参考文献の記載だけで GPL の義務が解消されるわけではない。
3. ValleyBell のコードを取り込んでいない場合、必要に応じて References / Acknowledgements に形式解析資料や挙動比較の参照先を記載できる。ただし、実際に派生していないものを “derived from” や “based on” と表現しない。
4. MIT ライセンスの rcm2smf 等からコードを利用した場合は、BSD とは別に MIT の著作権表示・ライセンス表示の条件を確認し、必要な表示を保持する。
5. リポジトリ内に GPLv3 の ASIO ライセンス文書が存在することだけで、PortAudio 自体が GPL になるとは限らない。PortAudio と ASIO SDK / 関連ファイルを分けて確認する。
6. RCP/G36 のテスト用音楽データの権利と、変換ツールのソフトウェアライセンスは別問題として扱う。

## 4. 調査資料の構成・引き継ぎ元

調査資料は大きく三段階に分かれている。

### 4.1 初期調査リポジトリ

`pikachu364/S-MU2000-RCP2-research`（private、default branch: `main`）

README、PROGRESS、形式メモ、報告書 #01〜#11、引き継ぎ資料がある。初期方針として、既存ツールで挙動を比較し、利用前にライセンスを確認し、許可なくソースコードをコピーしない旨が記録されている。

この方針の存在は、独立実装を証明するものではない。また、報告書全ての内容を確認済みとは扱わない。

### 4.2 第2段階の調査記録

`pikachu364/S-MU2000` の `feature/rcp2-parser-skeleton` ブランチにある `rcpdoc/`。主な記録は `FACTS.md`、`HYPOTHESES.md`、`LOG.md`、`NEXT_STEPS.md`、`CHECKLIST.md`、各報告書、`references/`、`license/`。

現在のライセンス調査は `rcpdoc/license/` を中心に継続する。既存記録を読み直す場合は、確認済み事項・仮説・未解決事項を混同しない。

### 4.3 補足調査リポジトリ

`pikachu364/S-MU2000-private-data`（private、branch: `analysis/recomposer95-disasm`）の `報告書/`。

RCP2 パーサーの不一致、再生時の不一致、同一 tick のイベント順、COMEON8/8086 等の調査が含まれる。主として実装・再生・逆アセンブル関連の資料であり、ライセンスの証拠として自動的に扱わない。実際のコード由来や参照履歴に関係する記載がある場合に限り、該当部分を選択して確認する。

別チャットの会話履歴やプロンプトを確認したかのように扱わない。必要な履歴が提供されていない場合は、Git 履歴・ソース差分・既存文書など確認可能な証拠に基づいて進める。

## 5. 未解決事項

- ValleyBell と S-MU2000 の User SysEx 末尾 F7 処理が似ている具体的な理由・由来。実際の参照、独立実装、共通の仕様理解のいずれかは未確定。
- S-MU2000 の `src/rcp3.cpp` 初期追加コミットおよび周辺差分に、ValleyBell のコード・コメント・構造をコピーまたは翻訳した痕跡がないか。
- 初期調査報告書 #01〜#10 と中間引き継ぎ資料に、コードの出典・参照経緯・ライセンス判断に関する記録があるか。
- 第2段階の `FACTS.md`、`HYPOTHESES.md`、`LOG.md`、`NEXT_STEPS.md` と、現在のライセンス記録の間に未反映の事実がないか。
- 補足調査資料に実装の由来や参照履歴を示す記述があるか。
- 公式 Recomposer 資料や実際の RCP サンプルバイト列から、User SysEx の挙動を ValleyBell の資料とは独立して確認できるか。
- TiMidity++ の現行 User SysEx 読み込み・F7 処理が導入された正確な履歴。
- RCP v0 の実際のトラック数など、形式上の未解決点。

## 6. 次の調査手順

1. 初期調査リポジトリの報告書 #01〜#10 と中間引き継ぎ資料を、ライセンス・コード由来に関係する箇所に絞って確認する。
2. 第2段階の `rcpdoc/FACTS.md`、`HYPOTHESES.md`、`LOG.md`、`NEXT_STEPS.md` を既存のライセンス記録と照合する。
3. private-data リポジトリの報告書は、実装の由来・参照履歴に関係する記述がある場合だけ確認する。
4. `src/rcp3.cpp` の初期追加コミットと周辺差分を確認し、ValleyBell の関数本体・コメント・制御構造の複製や翻訳を示す具体的証拠があるか調べる。
5. 可能であれば公式 Recomposer 資料とサンプルデータで仕様を独立に検証し、第三者資料・実装固有の挙動と区別する。
6. 新しい事実が得られた場合は既存の `FINDINGS.md`、`COMPARISON.md`、`SOURCES.md`、`LOG.md` 等に追記し、確認済み・推測・未解決を明記する。

## 7. 作業上の制約

- この引き継ぎ更新はドキュメントのみ。ソースコードは変更しない。
- 明示的な依頼がない限り、ビルド・テストを実行しない。
- 既存の調査記録を起点にし、調査を最初からやり直さない。
- 確認していない資料や履歴を確認済みと記載しない。
- 事実、可能性、推測、未解決事項を明確に分ける。
- ドキュメントのみのコミットメッセージには必ず `[ci skip]` を含める。


## 8. 直近の追加調査（2026-12-19）

初期調査リポジトリの README / PROGRESS / RCP2_FORMAT_NOTES / 報告書 #01〜#10 / 中間引き継ぎ報告書を取得し、ライセンス・コード出典に関係する箇所を選択的に確認した。

- 初期文書には、既存ツールは挙動比較の参考に限定し、コードコピーを前提にせず、再利用時にはライセンスを先に確認する方針が明記されている。これは当初の開発方針を示すが、全コードの独立性を証明しない。
- 報告書 #01〜#10 は主にgearmulatorのRCP解析、MIDIイベント接続、タイミング等の技術調査。今回の選択的確認範囲では、ValleyBellコードのS-MU2000への取り込み有無を直接確定する記録は確認できなかった。
- 中間引き継ぎ報告書には、Glosaの変化テーブルについて「rcm2smf由来、さらにRecomposer CVS.EXE由来」とコードコメントで説明されている旨の記録がある。ただし対象はGlosaであり、S-MU2000のRCP parserの出典を示すものではない。一次資料同士の照合は未実施。
- GNU GPL FAQとGPLv2 §2を確認し、revised BSDとGPLの互換性の方向を整理した。BSD-3-ClauseコードをGPL側に取り込めることは、GPLコードをBSD単独ライセンスの作品へ取り込めることを意味しない。
- これらの内容は `FINDINGS.md` section 46、`LOG.md`、`SOURCES.md` に記録済み。

### 直近の記録コミット

- FINDINGS.md: `504b9e403faa40db8d8346ae4498c8847722aa88`
- LOG.md: `ce967a52f4529707a1034b2b88bd4522cc203d33`
- SOURCES.md: `cd5268b21e593a8015ff74e0755bc6e322a65390`

### 次の調査

1. Glosaの変化テーブル・コメント、rcm2smf側の該当テーブル、CVS.EXEに関する一次資料を照合する。ただしS-MU2000の出典とは分離する。
2. S-MU2000のRCP実装初出commitについて、ValleyBell側の関数単位でコード表現・制御構造・コメントを比較する。
3. User SysEx末尾F7 trimについて、独立した一次仕様資料または実装時の直接記録が得られるかを優先する。
4. 既存結論を維持し、直接証拠が増えた場合のみ更新する。

今回も静的資料確認のみ。ソースコード変更、ビルド、テスト実行は行っていない。


## 9. 直近の追加調査（2026-12-19）

ValleyBellとS-MU2000のRCP3初回実装差分、およびValleyBellリポジトリのLICENSE追加履歴を照合した。

- ValleyBell初回RCP実装（2019-05-28）の `rcp2mid.c` はUser SysExの0x18-byte領域に `GetTrimmedLength(..., 0xF7, 1)` を適用する。
- S-MU2000初回RCP3 parser（2026-11-06）は同じ境界動作を、0x18固定のinline処理で実装している。汎用helperの逐語的な複製ではないが、trimの順序と境界動作は一致。
- S-MU2000初回コードのtrack_count 0→18行には「legacy default used by the reference converter」というコメントがある。ただしconverter名は不明。ValleyBellのRCP2MIDコードは0→36を設定しており、G36 invalid fallback 18というコメントと実装に食い違いもある。したがって、このコメントだけでValleyBell参照とは断定しない。
- ValleyBellの初回RCP実装commit（2019-05-28）時点ではroot LICENSEを確認できず、GPLv2 LICENSEは2019-11-09のcommit `6426a6b6f997fa832561b94e0cdece5674c7007c` で追加された。commit messageは「using GPL v2, with the consent of superctr」。S-MU2000 RCP3初回実装時点ではGPLv2 LICENSEが存在した。
- 初回公開時点の別途許諾や、後日のLICENSE追加が過去のコードにどう適用される意図だったかは公開履歴だけでは確定しない。

記録先: `FINDINGS.md` section 47、`LOG.md`、`SOURCES.md`。
直近コミット:
- FINDINGS.md: 後述の更新コミット
- LOG.md: 後述の更新コミット
- SOURCES.md: 後述の更新コミット
- HANDOFF.md: 後述の更新コミット

次は「reference converter」の具体的な名称を既存記録から特定し、MDPlayer等の候補とtrack_count 0→18挙動を照合する。その後、User SysEx trimの実装時の直接参照記録を探す。結論は未確定のまま保持する。


補足: ValleyBell/MidiPlayerの `RCPLoader.cpp` も確認。コメントは `MDPlayer/RCP.cs` を参照し、RCPの0 track countは36、G36のinvalid値は18と説明するが、実コードは0を無条件で36にする。したがってS-MU2000の「reference converter」が何を指すかはなお未特定。この補足はtrack countのみで、User SysEx trimの由来を示さない。


## 10. 直近の追加調査（2026-12-19）— MDPlayer候補

「legacy default used by the reference converter」の候補としてkuma4649/MDPlayerを照合した。

- MDPlayerのRCP.csはRCP3 header COME ON MUSIC RECOMPOSER RCP3.0を認識し、RCP3時にHeader_G36()を呼ぶ。
- Header_G36()はoffset 0x208の1 byteをtrack countとして読み、18/36以外を18へfallbackする。したがって0→18となる。
- S-MU2000初回RCP3 parserもoffset 0x208からtrack countを読み、0→18とする。この対応によりMDPlayerがreference converterの最有力候補になった。
- ただし、MDPlayerは1 byte読込で18/36以外すべて18、S-MU2000は16 bit読込で0のみ18・36超はエラー。全体の処理は同一ではない。
- MDPlayerのLICENSE.txtはGPLv3。今回確認した一致は短いheader field処理の機能的対応であり、ソースコードの複製・翻訳・派生物該当性の証明ではない。
- S-MU2000のコメントにMDPlayer名はなく、直接の参照記録も未発見。MDPlayerを最有力候補とするが、確定扱いしない。
- ValleyBellのRCPFormatがMDPlayerをコマンド一覧の参考として挙げていることは、ValleyBell→MDPlayerの参照の証拠であって、S-MU2000→MDPlayerの直接証拠ではない。

記録先: FINDINGS.md section 48、LOG.md、SOURCES.md。
次はS-MU2000-private-dataおよびRCP2 researchの既存メモ・履歴でMDPlayerへの言及や初回RCP3実装時の参照記録がないか確認する。


## 11. 直近の追加調査（2026-12-19）— reference converter呼称の再評価

private-dataの過去引き継ぎ文書では、ValleyBell/MidiConvertersを明示的に「参照コンバーター」と呼んでいる（2026-10-29）。10-30文書ではValleyBellとrcm2smfを比較対象に並べ、10-31文書では参照コンバーターのコードをそのままコピーしない方針を記録している。

RCP2 research README/PROGRESSも、既存ツールを挙動比較に用い、コードをコピーする前提にせず独立実装する方針を記録している。

ValleyBell初回rcp2mid.cはRCP3 track countをoffset 0x0208からReadLE16で取得し、MDPlayer/RCP.csを許容値とG36 fallbackの根拠として明示している。ただしValleyBellのコメントはG36 invalid→18と説明する一方、実コードはtrack count 0を36へ設定しており不一致がある。

従って、前回の「MDPlayerがreference converterの最有力候補」という評価を修正した。
- プロジェクト内の呼称としてはValleyBellが有力。
- 18-track fallbackの実装根拠としてはMDPlayerも関係する。
- ValleyBellがMDPlayerを参照したという間接関係もあり得る。
- S-MU2000のRCP3コメントがどちらを指すかは未確定。

既存資料の確認範囲: private-dataのREADME、2026-10-27〜11-01のRCP2引き継ぎ文書、RCPCV/history.txt、research README/PROGRESS、報告書#11、既存実装調査報告、途中経過引き継ぎ報告。MDPlayerをS-MU2000が直接参照したと明記する記録は、この範囲では見つからなかった。

記録先: FINDINGS.md section 49、LOG.md、SOURCES.md。
次は、User SysEx trimとtrack countの参照元を分け、RCP3 parser初回commit前後のcommit・issue・private notesから直接的な由来記録がないか確認する。


## 12. RCPCVをUser SysEx trimの候補由来に追加（2026-12-19）

private-dataの `RCPCV/` には、1998年付のRCPCV 1.12説明書、API文書、header/wrapper、DLL/EXE、history.txtがある。説明書はRCP/R36/G36→SMF変換器とし、historyはversion 1.7/1.9でSysExの余分なF7を修正、version 1.9ではG36の場合と記録する。

private-dataのGit履歴では、G36入力は2026-10-30、RCPCV資料は2026-11-01 12:39:43 UTC、RCPCV出力MIDIは同日12:54:41 UTCに追加されている。S-MU2000のF7 trim追加commitは同日04:41:53 UTCであり、Git記録上はRCPCV資料・出力の方が後である。前項の「実装前にRCPCVの挙動を参照できた可能性」という時系列評価は撤回する。ローカルでの先行入手は確認できていない。

RCPCV historyは修正アルゴリズムやtrim境界を説明せず、S-MU2000が直接参照した記録も見つかっていない。RCPCV本体はDLLバイナリで、変換実装のソースコードは確認できない。説明書のAPI利用自由という記述を、コードや内部アルゴリズムの複製・再配布許諾と同一視しない。

RCPCVは機能上の先行例として記録するが、F7 trimの由来候補としての重みはValleyBellより低く評価する。ValleyBellとの比較および正確な時系列はFINDINGS.md section 51を参照。DLLの実行・逆アセンブル・ソース抽出は行っていない。


## 13. RCP3初回実装とF7 trimの時系列訂正（2026-12-19）

前項section 12のRCPCV時系列評価を訂正する。S-MU2000のRCP3 parser初回導入は2026-10-31の `1f42eecc` で、この時点ではtrack_count 0→18 fallbackのみがあり、User SysEx trimは未実装。User SysEx slotとF7 trimは2026-11-01 04:41:53 UTCの `e160c5e` で追加された。全F7 payloadでも1個を残す修正は04:42:30 UTCの `60e0652`。

RCPCV資料/historyのprivate-data追加は同日12:39:43 UTC、RCPCV変換MIDI出力の追加は12:54:41 UTC。よってGitHubの履歴上、RCPCV資料・出力はS-MU2000のF7 trim追加より後である。section 12の「RCPCV資料・変換結果がRCP3初回実装前に存在した」という記述は採用しない。RCPCVがローカルにそれ以前から存在した可能性は残るが、記録では確認できない。

ValleyBellの `GetTrimmedLength(..., F7, leaveLast=1)` は末尾F7をtrimし、trimが起きた場合は1つ戻す。S-MU2000のF7 trim処理はこれとアルゴリズム上よく一致する。10月末の開発記録が「参照コンバーター」としてValleyBell/MidiConvertersを明記している点も踏まえ、ValleyBellを有力な参考挙動候補とする。ただしコードのコピー・翻訳・派生を示す直接証拠はなく、独立実装の可能性も残る。

track_count 0→18 fallbackは10月31日の初回parser commitから存在するため、11月1日のRCPCV資料追加より前。ここもValleyBellを有力候補とするが、コメントだけで直接の参照元を断定しない。

BSD-3-Clauseの維持可否は未確定のまま。ソースコード変更・ビルド・テストは行っていない。

## 14. RCP2 parser不一致報告書の確認（2026-12-19）

private-dataのRCP2 parser不一致報告書を確認した。報告書はValleyBellを参照実装として示し、sample-01のイベント列完全一致、sample-02の4件不一致、sample-03の大規模なイベント数不一致を記録している。sample-03はS-MU2000側74,366、参照側23,745。FC展開中のFDを戻り位置として扱わないことが主要原因候補とされた。

重要な時系列:
- 報告書commit: 2026-10-26 08:00:19 UTC。
- その後のFC/FD修正commit `b7e3e5a`: 2026-10-26 08:33:13 UTC。
- 修正diffはFC参照範囲中のFDでrepeat状態を解除し、開始FC直後へ戻る処理を追加。コメントはreference converterの動作を明示する。
- 現行 `src/rcp.cpp` にもこの分岐がある。

評価:
- 数値上のイベント列不一致は、修正前のS-MU2000が参照出力と異なっていたことの記録として有用。
- 不一致だけで独立実装や非複製を証明しない。
- FC/FDについては、その後に参照コンバーターの挙動へ合わせた変更が記録されている。これは挙動参照の証拠であり、コードコピーの証拠とは区別する。
- 報告書はMIDIイベント比較であり、PCM波形比較ではない。
- 修正後のイベント比較、sample-02の4件、比較スクリプト、参照MIDIの生成バージョンは未確認。

次の作業:
1. sample-14配下のsample-01/02/03比較資料・比較スクリプトを確認する。
2. 参照MIDIの生成元・バージョン・設定を確認する。
3. 修正後の比較結果を探し、残差を整理する。
4. これらの結果を、コード由来調査と音声/PCM比較の論点に混ぜずに記録する。

ソースコード変更、build、testは行わない。ドキュメントのみのcommit messageには `[ci skip]` を含める。

## 15. MIDIイベント値の不一致と後続修正（2026-12-19）

sample-02のevent-compare.txtを確認。4件の不一致はtrack 6のtick 5135と5263にある同tickイベント2組。parser側はNote Off status `86 3C 00`をCC11より先に出し、reference側はCC11を先に出してNote On velocity 0 `96 3C 00`を後に出す。Note On velocity 0はNote Off相当として扱われるため、聴感上の差が小さくてもMIDIイベントbyte列は異なる。これはPCM波形比較ではない。

後続commit:
- `744a181` (2026-10-26 23:02 UTC): Note OffをNote On velocity 0へ変更し、reference converterに合わせる。
- `3bfb37c` (2026-10-27 02:50 UTC): 同tick controller/note順序を調整。
- `c513cd4` (2026-10-27 03:36 UTC): 並べ替え対象を限定。

sample-03のevent-compare.txtは74,366対23,745、mismatch_count 67,870。本文報告書のper-track表はtrack2以降がsample-01の値と混同しているため、比較ファイルの値を採用する。sample-01は27,974で完全一致。

この証拠は「出力が数値上異なるが、音楽的には同等になり得る」例を示す。ただし、コード独立性の証明ではなく、その後に参照挙動へ合わせた変更履歴も存在する。後続修正後の比較は未確認。

次: 比較元MIDIの生成元/バージョン/設定、比較スクリプト、後続修正後の結果を確認。コード変更・build・testなし。

## 16. sample-03参照コンバーターの版特定（2026-12-19）

sample-03/info.txtにreference converter commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01` が記録されている。ValleyBell/MidiConvertersの2026-01-23 commitであり、その時点のrcp2mid.c（blob `09f84edd986cbb9765230d63e54af1906a79ade7`）を確認した。この版にもUser SysEx F7 trimとRCP2 FC/FD parentPos処理がある。reference-conversion.txtはRCP2 file version 2の変換完了を記録。

これによりsample-03の比較基準版は特定できた。sample-01/02のreference commitは未確認。再変換・再比較は行っていない。

次: sample-01/02のinfo.txtを確認し、3サンプルの参照ビルドが同一か確認する。必要なら、許可を得たうえで後続修正状態の比較を計画する。コード変更・build・testなし。

## 17. 3サンプルの参照版統一と同tick順序履歴（2026-12-19）

sample-01/02のinfo.txtも取得し、sample-01/02/03すべてがValleyBell commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01` を参照していると確認した。

同tick順序の履歴では、10月29日10:32 UTCの `caae7f0` がNote Off-before-controllerを導入した後、11:32 UTCの `4783607` が固定優先順位を削除し、stable source orderを保持するようにした。後者のコメントは、固定Note Off優先がreference converterのdelay処理順と一致しない場合があると説明する。

現行src/rcp.cppはtick順のstable_sort後にイベント種別priority sortを行わず、source timeline順を保持する。またNote OffはNote On velocity 0として出力する。後続修正後のsample-02/03再比較は未確認。

次: 3サンプルの比較スクリプトとreference.mid生成記録を確認。修正後の再比較を行う場合は明示的な許可を得る。コード変更・build・testなし。



## 18. 2026-12-22時点の調査状況と次の優先事項

### 18.1 記録の正本

- ライセンス調査の正本は、このリポジトリの `feature/rcp2-parser-skeleton/rcpdoc/license/` 以下に置く。
- 機能別のコード比較は `COMPARISON.md`、時系列・調査手順・判断変更は `LOG.md`、総合評価は `FINDINGS.md`、参照元固定情報は `SOURCES.md` に記録する。
- 前回の別リポジトリへの追記は誤った場所だったため、当該追記を取り消した。以後はこのディレクトリを更新先とする。
- 今回あらためて確認したところ、F5/F6/E7、ノート移調、E1/E2、E6、DD/DE/DF、SysEx、FC/F8/F9、Note Gateの比較は既にLOG.md / COMPARISON.md / FINDINGS.mdに相当量記録されている。重複節を新設せず、既存記録を前提に追加調査を進める。

### 18.2 現在の重要な確認事項

- S-MU2000のRCP2実装には、ValleyBellの参照動作を明示的に採用・照合した箇所が複数ある。これは単なる偶然の挙動一致として扱わない。
- 具体的な対応は、User SysExのtoken処理、Note Gate/running-note、FC/FD、F8/F9、F5/F6/E7、ノート移調、E1/E2、E6、DD/DE/DF、同tickイベント順序などに及ぶ。
- ただし、参照動作の採用とGPLソースコード表現の複製は別の論点である。比較済みの多くの箇所では、S-MUの中間timeline/vector方式とValleyBellの直接MIDI出力・入力buffer走査方式に構造差があり、長い逐語的一致は確認されていない。
- Note Gateは、対応するValleyBell note-handler本文がChatGPT会話に提示された記録、後続のGPT支援実装報告、`running_note`型名の一致があるため、他の短い仕様処理より来歴確認の優先度が高い。一方、事前のno-copy方針、異なる状態表現・時間管理、helper本体の不一致も緩和材料として併記する。
- F8/F9・FCはGPT支援でreference-derived behaviorを実装した記録があるが、対応handler本文の直接提示は確認されておらず、コード構造も異なる。Note Gateと同じ懸念度にまとめない。
- RCP2 DD/DE/DFはValleyBellと同じGS状態遷移・Roland SysEx構成を実装し、実RCP2サンプルでも頻出する。一方、S-MU側でE6 mute/dummy後のGS SysEx抑止が不足している可能性があり、これはライセンスとは別の互換性課題。
- D0〜D3はValleyBell RCPFormat.txt/rcp2mid.cおよびTiMidity++の確認済み実装ではYamaha関連コマンド群として扱われる。S-MUのD0/D2/D3 MIDI aliasはこれらと意味が異なる。13曲の実RCP2サンプルではD0〜D3が未検出で、aliasを実データから裏付ける材料はまだ得られていない。legacy aliasの根拠文書・実例は未特定であり、誤りと断定せず未解決として扱う。

### 18.3 ライセンス評価の現在地

- 現時点で、GPLコードの逐語的な大規模コピーや、GPL関数本体のそのままの移植を確定した証拠は確認されていない。
- 一方、ValleyBellの実装を具体的に参照した来歴は複数箇所で確認されており、完全なclean-room実装であることも立証されていない。
- したがって「GPL違反確定」でも「BSD-3-Clauseで問題なく配布できると確認済み」でもない。BSD-3-Clauseの法的クリアランスは未解決として維持する。
- 2026-12-19の初期LOGにある「BSD-3-Clause maintenance remains reasonable」という実務評価は、後続のNote Gate来歴調査で既に撤回・留保されている。古い評価だけを抜き出して現状の結論にしない。

### 18.4 次の調査優先順位

1. **Note Gateの生成来歴をさらに特定する。** 元ChatGPT conversation JSON、tool trace、生成patch、実装前のローカル履歴が取得できるかを調べ、GPL本文が実装時コンテキストに存在したか、実際の出力にどの表現が反映されたかを確認する。
2. **User SysEx 0x90..0x97の表現比較を深める。** 同じtoken処理順だけでなく、異常値、未知token、F7欠落、checksum resetの条件分岐や初回diffを固定版同士で比較する。
3. **DD/DE/DFの互換性差を独立して確認する。** E6 mute/dummy状態でのSysEx出力抑止、状態初期化境界、track間のstate leakage、checksum境界を確認する。これはライセンス由来評価と混同しない。
4. **D0〜D3 aliasの根拠を探す。** Recomposer世代別の一次資料、legacy形式の実ファイル、作成元・年代の異なるサンプルを調べる。既存13曲で未検出という結果を全RCP2へ一般化しない。
5. **比較対象の固定を維持する。** ValleyBellはcommit `a73c748960d57bd194fb64931ce07d2c1fa1bd01`、S-MUは対象branchの確認時点blob SHAを記録し、masterの変動による比較ずれを避ける。

### 18.5 作業制約

- ライセンス調査のために製品ソースを書き換えない。修正案が必要な場合は、まず調査結果と影響範囲を報告する。
- build/test/sample再生成は、既存記録にある許可条件・手順を確認してから行う。
- 調査文書の追記は、該当する既存ファイルに時系列で行い、既存の結論を黙って書き換えない。評価を訂正する場合は訂正履歴と根拠を残す。


## 19. Note Gate会話履歴の分離確認（2026-12-22）

section 18.2のNote Gate来歴説明を、会話ID単位で確認した結果に基づいて補足する。

### 確認済みの会話記録

- GPL側の通常ノート処理抜粋（`CheckRunningNotes()`、同pitch検索、`remLen`更新、`cmdDurat=0`による新規Note On抑止）が貼られた会話は、`RCP対応コミット調査`（ID `6ac2fc8e-c784-83ee-8633-2e278cedd88e`）。
- S-MU Note Gateの実装を報告した会話は、`s-mu2000 rcp対応`（ID `6ad04633-ee08-83ee-8528-971955bbea08`）。この会話は別IDである。
- 実装会話の保存テキストでは、`CheckRunningNotes`、`AddRunningNote`、`RUN_NOTE`、`remLen`、`running_note`等のGPL側handler断片は見つからなかった。
- 実装会話の冒頭には、ValleyBellを挙動確認の参考に限定し、コードを写さず独立実装するno-copy方針がユーザーから提示され、ChatGPTも確認している。
- 同会話でGPTは参照挙動を実装すると説明し、Note Gate commit `0a4d13239484e9e95ceb767aed7c86c78947e527` を報告した。

### 評価上の留保

GPLコード提示会話と実装会話が別であるため、「GPL handler本文がNote Gate実装会話に直接貼られていた」とは言えない。これは実装時の直接的なコード提示を示す証拠を弱める。

ただし、会話アーカイブは抽出テキストであり、raw conversation JSON、tool trace、添付ファイル、モデルに渡された全コンテキストを保持していない。共有ファイルや別経路での情報受け渡しがあったかは未確認であり、別会話の内容が絶対に利用不可能だったとも断定しない。

したがってNote Gateは優先的な来歴確認対象として残すが、GPL派生物と確定しない。コード構造・状態表現の差、事前no-copy方針、逐語的一致が未確認である点を緩和材料として併記する。BSD-3-Clauseの法的クリアランスも未取得のまま維持する。

詳細は `LOG.md` の「2026-12-22 — Note Gate会話アーカイブのコンテキスト分離確認」を参照。


## 20. RCP2 User SysEx呼び出し側履歴とE6無効route差（2026-12-22）

- private transcriptの初期RCP2 parser調査区間には、ValleyBell rcp2mid.c の90..97呼び出し側に加え、0x98呼び出し側（GetMultiCmdDataSize → buffer確保 → ReadMultiCmdData → dummy route判定 → ProcessRcpSysEx → WriteLongEvent）も貼られている。90..97実装commit 67258717d1aeefd4068f8b65e7fa0fcac6d4bb6e と0x98実装commit 52591cef7debbd183a3505c790ec058896fae363 の双方より前の会話区間。ただしGetMultiCmdDataSize、ReadMultiCmdData、ProcessRcpSysExの関数本体は貼付範囲外で、個別message timestampも抽出アーカイブには残っていない。詳細はLOGの2026-12-22追記とFINDINGS section 28.1を参照。
- RCP2初期実装は `67258717`。その後 `d6e63fe` で置換値/0x84 checksum値もchecksumへ加算するよう修正、`9d8b1ca` でF0 prefix追加、`0491baa` で未知high-bit tokenをreferenceに合わせskipするよう変更。
- 新たに確認した互換性差: ValleyBellは90..97処理の冒頭で `midiDev == 0xFF` をskipし、E6 dummy route後のp1/p2検査をしない。S-MUはp1/p2の7-bit検査後に `current_route_enabled` を確認するため、E6で出力無効の後に範囲外p1/p2が来るとエラーになる。詳細は `LOG.md` の「RCP2 User SysEx実装前の呼び出し側コード露出とdummy-route境界差」と `FINDINGS.md` section 27.7を参照。
- 評価: ValleyBell呼び出し側コードへの事前接触を補強するが、ProcessRcpSysEx本体のコピー・翻訳・実質的翻案は未立証。BSD-3-Clauseの法的クリアランスは未解決。route差は互換性上の分岐順の違いであり、ライセンス結論とは分ける。


## 21. RCP2 0x98 caller code事前提示の確認（2026-12-22）

- 会話アーカイブの貼付出力 sed -n '840,1010p' /tmp/rcp2mid.c には、90..97だけでなく0x98 caller（962–979行付近）も含まれる。size算出、buffer確保、F7 continuation読込、dummy route判定、ProcessRcpSysEx呼出し、F0 MIDI SysEx出力までが提示されていた。
- GetMultiCmdDataSizeは別の貼付出力で関数冒頭（宣言・初期化・RCP2分岐・F7 recordを4 byte刻みで走査するfor文header）まで提示されているが、loop bodyや関数末尾は含まれない。ReadMultiCmdData / ProcessRcpSysExの関数本体は今回の全文検索では見つかっていない。この断片がS-MUの0x98実装commitより前か後かはtimestamp欠落により未確定。
- ValleyBellはsize/readの二段階と動的buffer、共通helperを使用する。S-MUはloop展開後sequenceをvectorで走査し、inlineでtoken展開する。S-MUのloop境界対策はb9a3e37eおよび1632352660で追加された別構造。
- 空continuation/F7のみでは、ValleyBellのWriteLongEventがF0 + length 0/1 + dataをtrack bufferへ書き、S-MUはeventを生成しない。writer出力段階の差は確認済み。ただしDINA.RCPの実例は24-byte payload付きで、空/F7-onlyの実例ではない。F7欠落と初期p1/p2範囲検査にもコード上の条件付き差がある。
- Provenance評価: 0x98 caller codeへの実装前接触は確認でき、来歴懸念は従来より具体化。ただしhelper本体の移植・長い逐語的一致・著作権上保護される表現の複製は未確認。GPL派生物ともclean-room独立とも確定せず、BSD-3-Clause clearanceは未解決。
- 詳細はLOGの「RCP2 0x98 caller code exposureの確認とcontinuation処理構造の比較」、FINDINGS section 28.1を参照。


## 22. DINA.RCP 0x98実サンプルとcontinuation長境界（2026-12-22）

- DINA.RCP（blob 835eb433e953c8b30fc902c27d1dda740bf5aabc、137,650 bytes）をBase64取得して18 tracksを直接走査。全trackのFEとtrack列末尾を確認。0x98はTrack 0 record 993 / file offset 5430の1件のみ。
- owner recordは98 5E 00 00。直後に13 F7 records（全p0=00）があり、payloadは26 byte。末尾F7 F7、次recordはindex1007の95 60 00 00。
- payload先頭24 byteに置換token 0x80..0x84や内部F7はない。ValleyBellは最初の末尾F7で終了し、S-MUは末尾F7列をtrimしてF7を1つ追加するため、静的に導かれる論理SysEx列は一致する。ただしDINA専用の実MIDI出力を直接比較したものではない。
- sample-10のevent dump/reference MIDIはDINA用ではない。event-dump-infoとreference-midi-infoにSelected sample=BUTTFLY.RCPと明記される。DINAの出力証拠として使用しない。
- ValleyBell GetMultiCmdDataSize / ReadMultiCmdData / ProcessRcpSysExはUINT16長さを使う。32,768 continuation records（65,536 data bytes）以上ではlength計算が16-bitでwrapする。RCP2 track length最大0x3FFFCの理論範囲内だが、実サンプルで発生は未確認。
- ValleyBell 0x98 callerはfile-wide rcpLenをcontinuation helpersに渡す一方、S-MUはtrack-local sequenceをparseしてFEを要求する。FE欠落のmalformed trackではtrack境界処理にも差がある。正常なDINA fileでこの差は発生していない。
- 詳細: LOGの「DINA.RCPの0x98実レコード再確認・continuation長の上限差」、FINDINGS section 28.3–28.6、COMPARISON末尾のDINA追加比較、SOURCES末尾のsample source一覧。
- 評価: reference callerへの実装前接触は既存確認のまま。DINA実例では論理出力が一致する。UINT16上限とtrack boundaryはhelper構造の差。GPL直接コピー/翻案は未立証、BSD-3-Clause clearanceは未解決。


## 23. 13件のRCP2サンプル横断走査とL_WING88の0x98（2026-12-22）

- private-data repoのRCP_DATA配下13件のRCP2 sampleをraw binaryで走査。track countはheader offset 0x1E6（0なら18）、track開始0x586、track length拡張、0x2C-byte header、4-byte record、FEで検証。全13ファイルで全宣言trackのFEを確認。
- 0x98はDINA 1件、L_WING88 122件、他11件は未検出。DINAの1 chainは13 F7 records / 26 bytes / 末尾F7×2。
- L_WING88はTrack 0に122 chain、合計779 continuation records / 1,558 bytes。chain長分布は3×1、4×1、5×117、7×1、47×1、133×1。末尾F7は全chainにあり、1個が117件、2個が5件。内部F7と0x80..0x84 tokenはなし。0xFFは3 byteで、ValleyBell/S-MU双方ともskip。
- 固定ValleyBellの最初のF7で終端する処理と、S-MUの末尾F7列trim後に1個再付加する処理を静的比較し、L_WING88は122/122 chainでF0を含む出力byte列が一致。DINAのchainも一致。これはruntimeでMIDIを生成して比較した結果ではない。
- L_WING88.RCP blob SHA c32e1ad8eeddd308d0da028d991586ce0d660f9b。header track count 36、全36 tracksでFE、track列終端offset 64642の後に34-byte trailer "RCFW Ver1.2-000 Serial:81-702634" + NUL×2。
- 0x98 continuation payloadには0x80..0x84 tokenがないが、header User SysEx slotにはRFANKAMX/SOLID_GS/WINGS_55でtoken-bearing templateがある（section 24）。0x98 payloadとUser SysEx headerを混同しない。
- 詳細はLOGの「公開RCPサンプル13曲の0x98 chain横断走査（L_WING88.RCP）」、FINDINGS 28.7、COMPARISONの0x98実サンプル横断比較、SOURCESのcorpus表。


## 24. RCP2 User SysEx header token実サンプルとWINGS_55 MIDI照合（2026-12-22）

- section 23の「0x80..0x84 tokenなし」は0x98 continuation payloadだけの結果。RCP2 header User SysEx slotsを別走査したところ、RFANKAMX / SOLID_GS / WINGS_55のslot 1にtoken-bearing templateを確認。13 sample全体で0x80/0x81/0x83/0x84あり、0x82は未検出。
- RFANKAMX slot1: 41 10 42 12 83 40 80 16 81 84 F7 + trailing F7×13。0x91×8、p1=18/19/22/25/27、p2=52/64。
- SOLID_GS slot1: 41 10 42 12 83 40 00 04 81 84 F7 + trailing F7×13。0x91×1、p2=100。
- WINGS_55 slot1: SOLID_GSと同じtemplate。0x91×213、p1=0、p2は0..100の一部値。保存済みValleyBell MIDIとrcm2smf MIDIの両方に、RCP側213呼び出しから導いたSysEx byte列が213/213件存在。exact converter commit不明、S-MU runtime比較ではない。
- checksum例: WINGS_55は F0 41 10 42 12 40 00 04 p2 checksum F7、checksum=(0x100-(0x44+p2))&0x7f。RFANKAMXは0x80 p1と0x81 p2を両方使用。
- RCPFormat.txt lines 62–66 / 119–131にslot layoutとtoken意味論が記載。ただし同ファイルはValleyBell/MidiConverters GPL-2.0 repository内にあり、別個のlicense statementなし。メーカー一次仕様書とは未確認。
- S-MU初回User SysEx commit 67258717、checksum fix d6e63fe、F0追加 9d8b1cad。現行sourceは置換値/0x84 checksum byteもchecksum accumulatorへ加算する。
- 詳細はLOG「RCP2 User SysExヘッダーに0x80..0x84 tokenを含む実サンプルを確認」、FINDINGS 28.8、COMPARISONのRCP2 User SysEx節、SOURCESのUser SysEx sources。

## 25. RCP2 signatureを持つR36補助sample 4件（2026-12-22）

- R36_DATA配下の4件は拡張子.R36だがRCM-PC98V2.0 signatureを持ち、RCP2 layoutで解析可能。全件36 tracks、全track FE、track列終端=file size。
- BLUEOP88 / EVAN88 / MIND55はUser SysEx tokenなし、0x90..0x97 commandなし。
- RUSTY_GSはslot 1に0x81が1個あるが、唯一のcommandはTrack 0 record 13の0x92でslot 2を選ぶため、slot 1は未使用。0x82は4件とも未検出。
- したがって、実使用tokenの確認は13件の.RCP corpus（RFANKAMX/SOLID_GS/WINGS_55）に基づく。RUSTY_GSのslot 1は格納されているだけの未使用template。
- 詳細はLOG「RCP2 signatureを持つR36 sample 4件のUser SysEx slot確認」、FINDINGS 28.9、COMPARISON補助corpus節、SOURCES supplementary R36 table。