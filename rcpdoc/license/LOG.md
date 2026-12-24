# 調査ログ

## 2026-12-19

- `rcpdoc/license/` を新設。
- 対象を `feature/rcp2-parser-skeleton` ブランチに固定。
- 対象ブランチのルートLICENSEがBSD 3-Clauseであることを再確認。
- S-MU2000の`src/rcp.cpp`, `src/rcp.h`, `src/rcp3.cpp`, `src/rcp3.h`のblob SHAを記録。
- ValleyBell/MidiConvertersの`rcp2mid.c`, `RCPFormat.txt`, `LICENSE`を確認。LICENSEはGPL Version 2, June 1991。
- rcm2smfの`LICENSE`, `package.json`, `rcm_converter.js`を確認。MIT表記を確認。
- S-MU2000のソースに、ValleyBellの仕様資料・参照コンバーターの処理・計算式を明示的に参照するコメントが複数あることを確認。
- F5処理、F6コメント収集、E7テンポ式、Note Off表現などについて、ValleyBell側の対応箇所を初期確認。
- この時点ではコードの逐語コピー・翻訳・著作権法上の派生物該当性を確定していない。
- 初期結果を`SOURCES.md`, `COMPARISON.md`, `FINDINGS.md`に記録。

### 次回作業

1. F5/F6/F7の処理を両実装で行単位・構造単位に比較する。
2. E7テンポ処理、FC/FD、F8/F9ループ処理を比較する。
3. rcm2smfの対応処理と比較し、仕様由来の共通点と実装固有の共通点を区別する。
4. 比較対象のcommit SHAを固定し、後日の更新で参照先が動かないようにする。


## 2026-12-19 — 機能別比較の追加

- F5/F6/F7/E7/FC/FD/F8/F9/Note gateについて、S-MU2000、ValleyBell、rcm2smfの対応処理を追加確認。
- FC/FDはS-MU2000とValleyBellで動作上の対応が強い一方、vector index方式とbyte offset方式で実装構造が異なることを記録。
- F8/F9とNote gateについて、S-MU2000・ValleyBell・rcm2smfのデータ構造および境界方針の差を記録。
- `COMPARISON.md`と`FINDINGS.md`を更新。
- 現時点の結論は未確定。参照実装の具体的な動作を参考にした箇所があることと、コード表現の移植・派生物該当性を分けて扱う。


## 2026-12-19 — rcm2smf出典表記の確認

- rcm2smfの主要JavaScript 6ファイルを検索し、ValleyBell/MidiConverters/rcp2mid/GPL-2の明示的文字列がないことを確認。
- 文字列がないことを独立実装の証明として扱わない旨を記録。
- rcm2smf LICENSEのblob SHAを記録。

- ValleyBellの`midi_utils.h`も確認し、running-noteのNote Off velocity 0x80がNote On velocity 0として出力されることを確認。S-MU2000との出力表現は一致するが、running-note管理構造は異なることを追記。


## 2026-12-19 — rcm2smf初期commitの確認

- `rcm_converter.js`の初期commit（2019-04-02）を取得。初期時点ですでにRCP parser、FC Same Measure、F8/F9 loop処理が含まれることを確認。
- 初期版にもValleyBell/MidiConverters/rcp2midの明示的参照表記は見つからなかった。
- 履歴上の事実は記録するが、独立実装の証明とは扱わない。


## 2026-12-19 — ValleyBellとrcm2smfの参照関係を追加確認

- 現行ValleyBell rcp2mid.c 冒頭に、rcm2smfを「より特殊なコマンド」の参考として謝意を示すコメントがあることを確認。
- GitHubのパス履歴で、rcm2smf rcm_converter.js の初期commitが2019-04-02、ValleyBell rcp2mid.c の初期commitが2019-05-28であることを確認。
- ValleyBellの初期公開版の先頭にはrcm2smfへの謝意コメントがなく、現行版には存在する。コメントが追加されたcommitは未特定。
- rcm2smfをValleyBellと単純に独立した代替実装とする従来の整理を修正。少なくとも特殊コマンド領域ではValleyBellからrcm2smfへの明示的な参照関係がある。
- コードコピー・翻訳の有無、対象コマンド、MITライセンス表示の完全性は未確認として扱う。
- SOURCES.md、COMPARISON.md、FINDINGS.mdに参照関係と時系列を追記。


### ValleyBell側の参照コメント追加commitを特定

- 2020-09-21のcommit 6886ec17で、RCPFormat.txtにMDPlayerとrcm2smfのソースコードを参考にした旨、特にコマンド一覧を参考にした旨が追加されたことをdiffで確認。
- 2020-09-24のcommit 87187f61で、rcp2mid.c冒頭にrcm2smfを特殊コマンドの参考として謝意を示すコメントが追加されたことをdiffで確認。
- 「謝意コメントの追加時期は未特定」という先の記述を更新。対象コードの具体的な流用・派生物該当性は未確定として維持。


## 2026-12-19 — SysExテンプレート・メーカー固有コマンド比較

- S-MU2000 src/rcp.cppの90..97/98処理、ValleyBell rcp2mid.cのProcessRcpSysEx・C0..DF処理、rcm2smfのconvertSysEx・イベント処理、RCPFormat.txtの該当仕様を比較。
- 90..97、98、80..84、F7 continuationの基本意味論がRCPFormat.txtに記載されていることを確認。
- 3実装でhelper構造・言語・データ構造が異なることを確認。S-MU2000は90..97と98を別処理、ValleyBellはProcessRcpSysEx、rcm2smfはconvertSysExを使用。
- checksum式の表記差は7-bit出力として算術的に等価であり、表記だけでは由来の証拠にならないと整理。
- 未知の高bit値の扱いに差があることを記録（ValleyBell/S-MU2000の98はskip、rcm2smfは拒否、S-MU2000の90..97はエラー）。
- RCPFormat.txtにC0..CF/D0..D3/DC..DFの意味論がある一方、S-MU2000の今回の該当範囲で確認できたメーカー固有短縮コマンドはDD/DE/DFであり、未実装範囲の棚卸しを課題化。
- COMPARISON.md、FINDINGS.mdへ比較結果を追記。

## 2026-12-19 — RCP2メーカー固有コマンド/RCP3構造解析の調査

- S-MU2000対象ブランチのrcp.cpp/rcp3.cpp/rcp.h/rcp3.hを再取得しblob SHAを固定。
- RCP2 timeline expanderを確認。DD/DE/DFはGS SysEx状態・生成処理。D0/D2/D3は汎用MIDIチャンネルイベントとして処理され、RCPFormat.txtのYamaha固有意味論とは一致しない。
- C0..CF、D1、DCは今回確認したRCP2 timeline expander内では処理を確認できなかった。ファイル全体・別経路の完全な不存在までは断定しない。
- RCP3 parserはヘッダー/トラック/6-byteイベントの構造解析とUser SysEx slot読込を行う。RCP3コマンド意味論の展開処理はrcp3.cpp/.h内で確認できなかった。
- ValleyBell RCPFormat.txtのYamaha/Rolandコマンド定義とRCP3構造、rcp2mid.cのRCP2/RCP3別処理を比較対象として取得。
- 今回の範囲で具体的なGPLコードの逐語コピーを示す証拠は確認していない。実装範囲の不足とコード由来の法的評価は別問題として記録。
- SOURCES.md、COMPARISON.md、FINDINGS.md、LOG.mdを更新。


## 2026-12-19 — RCP3イベント意味論・境界検査の調査

- RCPFormat.txtのRCP3 header/command定義、ValleyBell rcp2mid.cの共通イベントループとFC処理、S-MU2000 rcp3.cpp/.hを比較。
- RCP3イベント6-byte配置をcode/u8 p2/u16 p0/u16 p1として整理。ValleyBellも同じ配置で読み込む。
- ValleyBellはRCP2/RCP3の読み込みを分けた後、共通switchでコマンド意味論を処理する。RCP3 FCだけはcommand IDをoffsetへ変換する専用分岐がある。
- S-MU2000はRCP3構造イベントを保持するが、FC参照解決・コマンド意味論・SysEx/F6 continuationの展開は未実装。
- S-MU2000 RCP3 parserでFE後のtrack payload余剰byteと最終track後のファイル余剰byteが検査されないことをコード上で確認。仕様上許容かは未解決として記録。
- RCP3 track countの仕様記載（18/36）とS-MU2000の0→18補正・36以下許容の関係を課題化。
- COMPARISON.md、FINDINGS.md、SOURCES.md、LOG.mdを更新。

## 2026-12-19 — RCP3 SysEx / F7 continuationの追加調査

- ValleyBell RCPFormat.txt（SHA `be56c5f7953e8529ccd583d34c12ba47f6cd4ed8`）の90..98、F6、F7記述を再確認。
- ValleyBell rcp2mid.c（SHA `09f84edd986cbb9765230d63e54af1906a79ade7`）のGetMultiCmdDataSize/ReadMultiCmdData/ProcessRcpSysExを取得して確認。
- RCP2はF7を4-byte間隔で走査し、2 byte/recordを収集する。
- RCP3はF7を6-byte間隔で走査し、command byteを除く5 byte/recordを収集する。
- G36 F6 commentも全5 parameter byteを使用することを仕様書で確認。
- S-MU2000 rcp3.cpp/.hを再取得。raw event structは5-byte parameter領域を保持できるが、F7連結・98 SysEx展開・G36 F6抽出は実装されていないことを確認。
- S-MU2000-private-dataをGitHub code searchでRCP3/G36/sample語句検索したが、結果は0件。検索インデックスの対象範囲やバイナリファイルの有無が不明なため、サンプルが存在しないとは結論しない。
- 実データ確認は未完了。次にprivate-data内のサンプル配置・ファイル名を別手段で確認し、RCP3サンプルがあればF6/F7/98の実例を抽出する。

## 2026-12-19 — private-data解析ブランチの所在訂正

- ユーザー指定により、実解析ブランチは `pikachu364/S-MU2000-private-data:analysis/recomposer95-disasm` と確認。従来のdefault branch/code-search中心の確認は不十分であり、過去の検索0件は実データ不存在の根拠にならないと訂正。
- この資料群ではRecomposer 98の機能・挙動解析を継続せず、S-MU2000のRCP関連コードのライセンス・出典調査に範囲を限定する。


## 2026-12-19 — ライセンス本文・互換性の確認

- S-MU2000のLICENSE、src/rcp.cpp、ValleyBellのLICENSE/rcp2mid.c/RCPFormat.txt、rcm2smfのLICENSE/package.jsonを再取得しblob SHAを記録。
- S-MU2000はBSD 3-Clause、ValleyBellはGNU GPL Version 2（確認した本文にor-later指定なし）、rcm2smfはMITであることを確認。
- FSFのライセンス一覧でModified BSD（3-clause BSD）がGPL互換と説明されていることを確認。互換性は方向性を持ち、GPLコードをBSD単独ライセンスの作品へ取り込めるという意味ではないと整理。
- GPLv2 §2(b)の作品全体への条件を確認し、GPLコードが一体的な派生作品に含まれる場合はBSD単独表示を維持できない可能性を記録。
- S-MU2000の参照コメントと既調査のコード構造比較を整理。現時点で具体的なGPLコードのコピーを立証する箇所は特定できていないが、コピー不存在・法的クリアランスとは結論しない。
- SOURCES.md、COMPARISON.md、FINDINGS.md、README.mdを更新。


## 2026-12-19 — feature/rcp2-g36-integration third_party調査

- feature/rcp2-g36-integration/third_partyの直下5項目（clap、earcut.hpp、imgui、portaudio、vst3）を確認し、個別LICENSE、README、ルートNOTICE.txtを照合。
- CLAP MIT、earcut.hpp ISC、Dear ImGui MIT、PortAudioのMIT型許諾文、VST3 pluginterfaces MITと確認。NOTICEには各依存の出典・版・用途が記録されている。
- PortAudioとSteinberg ASIO SDKは別扱い。ASIO SDKはソースツリーに同梱されず、ASIO有効ビルド時に別途取得。ASIO対応standalone配布は別途許諾がなければGPLv3 buildになるとのリポジトリ内説明を確認。
- third_partyは外部コードを実際に取り込む依存物管理、RCP調査は仕様参照とreference converter実装コードの参照・複製可能性を切り分ける調査であると整理。
- 出典コメントを削除しても由来・ライセンス義務は変わらないため、RCPの参照コメントは削除しない方針を記録。
- GitHub commit messageに[skip ci]を付け、文章のみの資料更新としてCI起動を抑制する。

## 2026-12-19 — S-MU2000 RCP実装の初出commit・参照コメント確認

- GitHub APIで `src/rcp.cpp` のpath historyを確認。公開履歴上の初出は2026-10-27のcommit `8ac4292698338f29a6629f4d4c9a8e1480eaf56f`。
- 同commitで `src/rcp.cpp` は新規ファイルとして追加され、diff上の追加範囲は1,660行。commit metadata上のauthor/committerはpikachu364。
- 親commit `d474b279dd750dbf5ca4377dadbfa4400ea15205`には `src/rcp.cpp` が存在しないことをContents APIの404で確認。
- 初回導入時点のコードに、RCPFormat.txtをレイアウト参照元とするコメント、およびF5/E7/Note Off/FC-FD/E5/track routing等でreference converterの動作を参照するコメントがすでに存在することをdiffから確認。
- よって参照コメントは後付けではなく、公開Git履歴上の初回実装時点から存在する。
- この事実は公開履歴上の初出と参照関係を示すが、外部作業履歴・コードの独立性・GPL派生物該当性を確定するものではない。
- FINDINGS.mdに確認事実、限界、暫定評価を追記。


## 2026-12-19 — 既存回帰fixtureの静的確認（RCP2 Track Count 0 / RCP3 User SysEx）

- 対象ブランチ `feature/rcp2-parser-skeleton` の `src/verify.cpp`（blob SHA `58792f729835e5eb0ab16da4d082fed2a8117ffb`）を取得し、RCP2 Track Count 0とRCP3 User SysExのfixtureを確認。
- RCP2 fixtureはoffset 0x1e6を0にした合成ヘッダーで18への補正を検査し、別の合成bufferで18 track分の走査と各FE終端を検査する。実RCP v0ファイルを使った試験ではないため、section 41の実仕様上の18/36差は未解決のまま。
- RCP3 fixtureは合成G36ヘッダーのUser SysEx slotに単一終端F7を含むテンプレートを置き、プレイヤー経由で期待SysEx byte列との一致を検査する。
- `src/rcp3.cpp` のtrim処理は末尾F7列を除去後、最大1 byteを戻す。今回確認したfixtureは末尾F7が1 byteだけであり、複数F7・全領域F7・F7なし等の境界条件を区別して検証していない。
- このテスト範囲の確認は、User SysEx trimのコード由来や独立性を証明しない。既存のValleyBellとの具体的類似に関する留保を維持する。
- 今回は静的読解のみ。ビルド・テスト実行・実ファイル解析・ソース変更は行っていない。
- `FINDINGS.md` section 42、`SOURCES.md` の回帰fixture出典情報を更新。


## 2026-12-19 — RCP3 User SysEx末尾F7 trimのValleyBell初回公開コードとの照合

- ValleyBell/MidiConvertersの初回公開commit `a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e`（2019-05-28）を取得。初回追加の `rcp2mid.c` に、User SysEx payloadの長さを `GetTrimmedLength(0x18, data, 0xF7, 0x01)` で決める処理と、その汎用helperがすでに存在することを確認。
- 同じ初回commitのRCPFormat.txtはRCP3.0 User SysEx領域をoffset B18、payloadを18h bytes、F7 paddingと記述。仕様書はpaddingを示すが、末尾F7を1 byte残すtrim-lengthアルゴリズムまでは明記しない。
- ValleyBellのUser SysEx slot読込はRCP2/RCP3 header別解析の後に共通処理として配置され、RCP3側も同じ処理を通る構造であることを確認。
- S-MU2000 `src/rcp3.cpp` の初回追加commit `9f90290347b96f7b5c02b96127b2fd6b12ffc436`（2026-11-06）のdiffに、末尾F7列を後ろからtrimし、trim発生時に1 byte戻す処理がすでに含まれていることを確認。ValleyBellのhelper callと境界条件を含めて同じ動作。
- rcm2smfの取得masterではheader parserはUser SysEx bytesをsliceとして保持し、後段 `convertSysEx` が最初のF7で停止して末尾F7を追加する。ValleyBell/S-MU2000のheader時点のtrim-length計算とは異なる。
- 評価を更新。本件は単なるF7 paddingの仕様一致ではなく、具体的なアルゴリズム一致として優先調査対象にする。ただし短い機能的処理であり、仕様から独立に導かれた可能性も残るため、コピー・翻訳・GPL派生物と断定しない。
- 開発時の直接出典・会話・作業記録が未確認。公開履歴上の先行とアルゴリズム一致のみでは実際の参照関係を立証できない。
- COMPARISON.md section追加、FINDINGS.md section 43、SOURCES.md出典を更新。
- 今回は静的読解のみ。ソースコード変更・ビルド・テスト実行なし。


## 2026-12-19 — RCPFormat.txtの資料性を明確化

- ValleyBell/MidiConvertersの初回公開commit `a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e` のcommit metadataとfile listを確認し、`rcp2mid.c` と `RCPFormat.txt` が同じcommitで追加されたことを記録。
- 今回確認した範囲でRCPFormat.txtがCOME ON MUSIC公式資料である根拠は得ていないため、第三者の形式解析資料として扱う。ValleyBellコードから独立した公式仕様の裏付けとは数えない。
- F7 paddingの形式根拠と、末尾F7を1 byte残す具体的アルゴリズムの由来を、独立した一次資料なしに確定しない。


## 2026-12-19 — TiMidity++のUser SysEx終端処理を比較

- Debian SourcesのTiMidity++ `timidity/rcp.c`（package snapshot `2.10.4-2.2`）を静的読解。
- User SysEx slotの24 bytesをそのまま読み込み、0x90..0x97処理でF7を追加して後段へ渡し、`preprocess_sysex` が最初のF7で終了した後、出力にF7を1 byte追加する方式を確認。
- ValleyBell/S-MU2000のheader時点のtrim-length計算とは異なる段階の実装で、同じ終端正規化の目的を別の方法で達成している。
- これは機能目的が複数の方法で実現可能であることを示す補助材料。ただしTiMidity++処理の導入時期・独立性・S-MU2000との参照関係・ライセンス本文は未確認。
- ValleyBell/S-MU2000の具体的アルゴリズム一致という観察は撤回せず、コピー・派生物の断定もしない。
- FINDINGS.md section 44、COMPARISON.md、SOURCES.mdに記録。
- 今回は静的読解のみ。コード変更・ビルド・テスト実行なし。


## 2026-12-19 — TiMidity++のライセンス表示・公開履歴を補足

- TiMidity++公式サイトのプロジェクト説明でGNU GPL配布を確認。
- Debian Sources snapshot `2.10.4-2.2` とGitHub公開ミラー `geofft/timidity` の `timidity/rcp.c` 冒頭にGPLv2-or-later表示があることを確認。GitHub取得blob SHAは `bbc1a0a3179e0f4521c92717b077ae2d7e1439ed`。
- GitHub公開履歴で2003-10-11のRCP tempo gradation commit `7c3d920916266a87cae0c8ae5b41ee7f40823440` と、2003-12-24のsystem exclusive関連commit `25ae1e7ec13435d2f90c455c64e14ba4913c6fe0` を確認。
- 2003-12-24 commitのdiffはSysExイベント処理に関連するが、現行のUser SysEx slot読込・最初のF7で終了する処理の初出を示すとは確認できない。今回の履歴検索では当該処理の導入commitを特定できず、導入時期は未確認のまま。
- TiMidity++はGPLv2-or-laterコードであり、今回の比較は処理方式・ライセンス表示の確認に限定。S-MU2000へコードを取り込んだ事実はなく、開発時の参照関係も未確認。
- FINDINGS.md section 45、COMPARISON.md、SOURCES.mdに追記。
- 今回は静的読解・公開履歴確認のみ。S-MU2000のソースコード変更、ビルド、テスト実行なし。


## 2026-12-19 — 調査資料の三段階構成・引き継ぎ元を確認

### 調査資料の位置づけ

今回、ユーザーから次の3つの資料群が調査の経緯・引き継ぎ元として指定された。今後はこれらを混同せず、時系列と目的を分けて参照する。

1. **初期調査段階** — `pikachu364/S-MU2000-RCP2-research`（private、default branch: `main`）
   - README、PROGRESS.md、doc/RCP2_FORMAT_NOTES.md、reports/ を確認対象とする。
   - README/PROGRESSから、当初の目的はRCP2再生対応であり、既存ツールは挙動比較の参考として扱い、コードの無断転載を避ける方針だったことを確認。
   - RCP3/G36は将来拡張候補で、確認できた根拠なしに対応済みと扱わない方針だった。
   - reportsには調査報告書 #01〜#11 と途中経過・引き継ぎ資料が存在する。今回の確認では #11 のGUI/VST3接続設計資料を取得したが、#01〜#10の全内容を再精査したわけではない。

2. **第2段階の調査記録** — `pikachu364/S-MU2000/rcpdoc`（branch: `feature/rcp2-parser-skeleton`）
   - README、FACTS、HYPOTHESES、LOG、NEXT_STEPS、CHECKLIST、reports、references、license の各資料群がある。
   - 現在のライセンス調査は `rcpdoc/license/` を専用記録として継続する。
   - 実装・仕様調査の一般記録とライセンス出自調査の結論を混同しない。

3. **現在参照する追加資料群** — `pikachu364/S-MU2000-private-data`（branch: `analysis/recomposer95-disasm`、path: `報告書/`）
   - RCP2 parser mismatch、RCP2再生不一致、同一tickイベント順序、COMEON8/8086関連など複数の報告書が存在する。
   - 今回は報告書一覧と、RCP2パーサー不一致調査報告書および同一tickイベント順序の引き継ぎ文書を確認した。
   - これらは主として機能・再生差異・逆アセンブル等の調査資料であり、ライセンス調査の直接証拠とは限らない。ライセンス上の出自を示す記録が含まれるかは、必要な箇所を個別に確認する。

### 今回確認できた事実と限界

- 初期調査リポジトリはGitHub API上でprivateと確認。接続済みGitHub経由で内容を取得できた。
- 初期調査資料の方針には「既存ツールは挙動比較の参考」「利用時はライセンス確認」「ソースコードの無断転載を避ける」とある。これは当初の方針を示す資料であり、実際の全コードが独立実装であることの証明ではない。
- private-dataの報告書には「明示的許可があるまでソースコードを変更しない」とする複数の引き継ぎ指示がある。今回のライセンス調査でも、従来のユーザー指示どおりソースコードは変更しない。
- 初期資料・第2段階資料・現在のprivate-data報告書の内容をすべて通読したわけではない。今回取得したファイルとディレクトリ一覧を明記し、未読資料の内容を推測で補わない。
- リポジトリ間の時系列・調査方針は開発経緯の整理に役立つが、ValleyBell等のコードを実際にコピーした／していないことを直接立証するものではない。

### 今後の進め方

1. 初期調査のreports #01〜#10および途中経過報告書を、ライセンス調査に関係する箇所に絞って確認する。
2. 第2段階の `rcpdoc/FACTS.md`、`HYPOTHESES.md`、`LOG.md`、`NEXT_STEPS.md` と現在の `rcpdoc/license/` の記録間で、参照元・開発時期・実装経緯に関する食い違いがないか確認する。
3. private-dataの報告書は、実際のRCP実装の由来や開発時の参照履歴に関係する記載がある場合に限り、ライセンス調査の補助証拠として扱う。
4. 開発時のChatGPTプロンプトや会話履歴は、この会話から別チャット全体を検索できないため、アクセスできたと装わない。必要な場合はユーザー提供資料を待つ。それまではGit履歴・ソース比較・当時の文書で調査する。
5. 既存結論（section 45まで）を維持し、追加証拠が得られた場合のみ訂正・追記する。

今回は資料の位置づけ確認と静的読解のみ。ソースコード変更、ビルド、テスト実行は行っていない。


## 2026-12-19 — 初期調査報告書 #01〜#10・中間引き継ぎ資料のライセンス観点確認

- 初期調査リポジトリのREADME、PROGRESS、RCP2_FORMAT_NOTES、報告書#01〜#10、中間引き継ぎ報告書を取得し、ライセンス・コード出典・参照関係に関係する箇所を中心に選択的確認。
- README/PROGRESS/FORMAT_NOTESで、既存ツールは挙動比較の参考とし、コードコピーを前提にせず、再利用時にはライセンス確認を先に行うという初期方針を確認。これは開発意図の記録であり、全コードの独立性を証明しないとFINDINGS.md section 46に明記。
- 報告書#01、#04、#07等は主にgearmulatorのRCP解析・MIDIイベント接続経路等の技術調査。今回の選択的確認範囲では、ValleyBellコードのS-MU2000への取り込み有無を直接確定する記録は確認できなかった。
- 中間引き継ぎ報告書に、Glosaの変化テーブルについて「rcm2smfに由来し、さらにRecomposer CVS.EXEに由来する」とコードコメントで説明されている旨の記録を確認。ただし対象はGlosaのテーブルであり、S-MU2000のRCP parserの出典を示すものではない。一次ソース同士の独立照合は未実施。
- GNU GPL FAQとGPLv2 §2の説明を再確認し、revised BSDとGPLの互換性の方向と、GPLコードをBSD単独ライセンスの作品へ取り込めるかという問題を分離。BSDコードをGPL側に取り込めることは、その逆方向の許可を意味しない。
- FINDINGS.md section 46に資料一覧、確認事項、限界、暫定評価、次の確認事項を追記。
- 今回は静的資料確認のみ。S-MU2000ソースコード変更、ビルド、テスト実行なし。


## 2026-12-19 — RCP3初回差分・ValleyBell LICENSE履歴の照合

- S-MU2000のRCP3 parser初回追加commit `9f90290347b96f7b5c02b96127b2fd6b12ffc436` のdiffを取得。User SysEx trim処理が初回追加時から存在することを確認。
- ValleyBell/MidiConverters初回RCP実装commit `a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e` の `rcp2mid.c` を同commit refで取得。User SysEx読込時の `GetTrimmedLength(0x18, ..., 0xF7, 0x01)` とhelper本体を確認。
- S-MU2000は同じtrim境界動作を、0x18固定のinline処理として記述。逐語的な関数一致ではないが、処理順・境界条件は一致する。
- S-MU2000初回コードに「legacy default used by the reference converter」というコメントを確認。ただしconverter名は不明。ValleyBell側の0 track count処理は0→36であり、G36不正値fallback 18というコメントとの不一致もあるため、同コメントをValleyBell参照の直接証拠とはしない。
- ValleyBellのGPLv2 LICENSEは初回RCP実装commit時点ではrootに存在せず、2019-11-09のcommit `6426a6b6f997fa832561b94e0cdece5674c7007c` で追加されたことを確認。commit messageは「using GPL v2, with the consent of superctr」。S-MU2000 RCP3初回実装（2026-11-06）時点ではGPLv2 LICENSEが公開されていた。
- 初回公開時点の別途許諾や2019-11-09のLICENSE追加の遡及的意図・範囲は、公開履歴のみでは確定しないとFINDINGS.md section 47に記録。
- FINDINGS.md section 47、LOG.md、SOURCES.md、HANDOFF.mdを更新。コード変更・ビルド・テストなし。

- 追加照合: ValleyBell/MidiPlayer `RCPLoader.cpp`（commit `f878ba19cbf0a7bf332822c53f023a1c657873ea`、blob `deddcb1dd3475f1d6026ed81a3ed6c8fd67ea963`）。track countコメントは `MDPlayer/RCP.cs` を参照し、RCP 0→36 / G36 invalid→18と説明するが、コードは0→36を無条件適用する。S-MU2000の「reference converter」名の特定には至らず、F7 trimの由来とも無関係。


## 2026-12-19 — MDPlayerをreference converter候補として照合

- kuma4649/MDPlayerのRCP.csを取得。RCP3 headerを認識し、RCP3時にHeader_G36を使うことを確認。
- Header_G36はoffset 0x208の1 byteをtrack countとして読み、18/36以外は18へfallbackする。
- S-MU2000初回RCP3 parserもoffset 0x208を読み、0→18 fallbackを行う。0値の扱いが一致するため、reference converter候補としてMDPlayerが有力になった。
- ただしMDPlayerは1 byte読込・18/36以外すべて18、S-MU2000は16 bit読込・0のみ18・36超はエラーであり、全体の挙動は異なる。
- MDPlayer LICENSE.txtはGPLv3。READMEもGPLv3に準ずると記載。短いfield処理の機能的対応だけではコード複製や派生物該当性を示さない。
- S-MU2000のreference converterコメントにMDPlayer名はなく、直接的な参照記録も未発見。最有力候補とし、確定扱いしない。
- FINDINGS.md section 48、LOG.md、SOURCES.md、HANDOFF.mdへ追記。コード変更・ビルド・テストなし。


## 2026-12-19 — reference converter呼称の再評価・既存メモ確認

- private-dataの2026-10-29引き継ぎ文書はValleyBell/MidiConvertersを明示的に「参照コンバーター」と呼ぶ。10-30文書はValleyBellとrcm2smfを比較対象に並記。10-31文書は参照コンバーターのコードをそのままコピーしない方針を記録。
- RCP2 research README/PROGRESSには、既存ツールを挙動比較に使い、コードをコピーする前提にせず独立実装するという方針がある。
- ValleyBell初回rcp2mid.cはRCP3のtrack countをoffset 0x208からReadLE16で取得し、MDPlayer/RCP.csを許容値・G36 fallbackの根拠として明示。
- ValleyBellソースコメントはG36 invalid count→18と説明する一方、直後の実コードはtrack countが0ならfileVerを区別せず36にする。コメントと実装に不一致がある。
- MDPlayerのRCP.csはRCP3 headerを認識し、offset 0x208の1 byteを読み、18/36以外を18へfallbackする。S-MU2000の0→18とは機能的に一致するが、全体の挙動は異なる。
- 過去文書での「参照コンバーター」という呼称はValleyBellを指す可能性を高めるため、前回の「MDPlayerが最有力候補」という評価を修正。ValleyBellがプロジェクト内の参照コンバーター候補、MDPlayerは18-track fallbackの実装根拠・間接参照候補と整理した。
- private-dataのREADME、引き継ぎ文書2026-10-27〜11-01、RCPCV/history.txt、RCP2 research README/PROGRESS、報告書#11、既存実装調査報告、途中経過引き継ぎ報告を確認。MDPlayerをS-MU2000が直接参照したと明記する記録は今回の範囲では未発見。
- FINDINGS.md section 49、LOG.md、SOURCES.md、HANDOFF.mdに追記。コード変更・ビルド・テストなし。


## 2026-12-19 — RCPCVのG36 SysEx修正履歴（旧時系列評価・section 51で訂正）

- RCPCV 1.12の説明書、API文書、header、C++ wrapper、DLL/EXE、history.txtを確認。変換本体のソースコードは未確認。
- `RCPCV/history.txt` はversion 1.7および1.9でSysExに余分なF7が付く問題を修正し、version 1.9はG36の場合と明記。
- 当初、RCP3 parser初回commitを11/06と誤認し、RCPCV資料が実装前に存在したと評価したが、これは誤り。section 51で訂正した通り、RCP3 parser初回は10/31、F7 trim追加は11/01 04:41:53 UTC、RCPCV資料追加は同日12:39:43 UTC、RCPCV出力MIDI追加は12:54:41 UTC。
- Git記録上、RCPCV資料・出力はS-MU2000のF7 trim追加後。ローカルでの先行入手可能性は未確認。
- RCPCVのAPI利用許諾と、コード/アルゴリズムの複製・改変・再配布許諾は区別する。DLLの実行・逆アセンブル・ソース抽出は行っていない。
- 詳細な訂正・ValleyBell比較はFINDINGS.md section 51。


## 2026-12-19 — RCP3/RCPCV時系列の訂正・ValleyBell F7 trim再比較

- src/rcp3.cppのGit履歴を再取得し、RCP3 parserの初回追加は2026-10-31 07:12:31 UTCのcommit `1f42eecc1d65ed5b222f5da5530f034182e981d5` と確認。11/06の `9f902903` は初回導入ではない。
- 初回parser commitにはtrack_count 0→18 fallbackがあるが、User SysEx slot処理は含まれない。
- User SysEx slot解析とF7 trimは2026-11-01 04:41:53 UTCの `e160c5e` で追加。全バイトF7の場合の境界修正は04:42:30 UTCの `60e0652`。
- RCPCV資料は同日12:39:43 UTCのprivate-data commit `5915fb7`、RCPCV MIDI出力は12:54:41 UTCの `e3dcfce` で追加。したがってGit記録上はS-MU2000 F7 trim実装後。section 50の「RCPCV資料・変換結果が実装前に存在」は訂正。
- ValleyBell `GetTrimmedLength(..., 0xF7, 0x01)` とS-MU2000のF7末尾trimはアルゴリズム上よく一致。既存開発記録上の「参照コンバーター」もValleyBellを指す可能性が高い。ただしコードコピー・翻訳・派生著作物性は立証されていない。
- ローカルでのRCPCV資料入手時期はGit upload時刻からは確定できない。RCPCV非参照も断定しない。
- FINDINGS.md section 51、SOURCES.md、HANDOFF.mdに訂正を記録。

## 2026-12-19 — RCP2 parser不一致報告書とFC/FD修正commitの照合

- private-dataの「RCP2 パーサー不一致調査報告書」を取得。sample-01は27,974件で完全一致、sample-02は20,299件対20,299件で4件不一致、sample-03は74,366件対23,745件の大規模差を記録。
- 報告書はFC展開中のFDを通常レコードとして扱う点を有力原因とし、WINGS_55.RCP track 0の具体的なFC/FD位置を示す。
- 報告書追加commitは2026-10-26 08:00:19 UTC（ed52fdbb...）。33分弱後の2026-10-26 08:33:13 UTCに `b7e3e5a`「Fix RCP2 FC reference return at FD」が追加され、FC参照範囲内のFDでreturn_pcへ戻る分岐が導入された。
- 修正diffのコメントはreference converterのFD復帰動作を明記。現行src/rcp.cppにも同じ分岐が存在する。
- これは修正前の数値的不一致と、その後の参照挙動への追従を示す。コード複製の証明ではない。また報告書はMIDIイベント列比較でありPCM波形比較ではない。
- 修正後の比較結果、sample-02残り4件、sample-03差分数の定義、参照MIDIの生成バージョンは未確認。
- 静的確認のみ。コード変更・build・testなし。

## 2026-12-19 — sample-02/03イベント比較ファイルの直接確認

- sample-02のevent-compare.txtを直接取得。4 mismatchはtrack 6のtick 5135/5263に集中し、parser側はNote Off `86 3C 00`→CC11、reference側はCC11→Note On velocity 0 `96 3C 00`。ノート終了のMIDI表現と同tick順序の差。
- Note On velocity 0はNote Off相当として扱われるため、音楽的結果が近くてもイベントbyte列は異なる。PCM比較ではない。
- 後続commit `744a181`（2026-10-26 23:02 UTC）がNote Off表現をNote On velocity 0へ変更。`3bfb37c`（10-27 02:50 UTC）が同tick順序を調整し、`c513cd4`（10-27 03:36 UTC）が並べ替え範囲を限定した。いずれも比較記録より後。修正後の再比較は未確認。
- sample-03のevent-compare.txtの実per-track値はtrack0..8が8755,11465,4705,7051,10260,3475,2423,22654,3578、track9..17は0。報告書本文のtrack2以降の表はsample-01の値と混同しているため不採用。総数74,366対23,745とmismatch_count 67,870は比較ファイルと一致。
- sample-01は27,974、mismatch_count 0、exact_match true。
- 参照MIDIの生成ツール・バージョン、修正後再比較、比較スクリプトの定義は未確認。

## 2026-12-19 — reference converterのcommit特定

- sample-03/info.txtにreference converter commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01` の記載を確認。
- ValleyBell/MidiConvertersの同commitは2026-01-23 15:23:22 UTC、rcp2mid.c blob `09f84edd986cbb9765230d63e54af1906a79ade7`。
- この版にもUser SysExのF7 trim（GetTrimmedLength、line 698）とRCP2 FC/FDのparentPos制御（lines 1296–1378）が存在。
- sample-03のreference-conversion.txtはRCP file version 2の変換完了を示す。
- sample-01/02のreference commitは未確認。再変換・再比較は未実施。

## 2026-12-19 — 3サンプル同一reference commitと同tick順序履歴

- sample-01/info.txt、sample-02/info.txtも取得し、3サンプルすべてreference commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01` で比較したことを確認。
- `caae7f0`（2026-10-29 10:32 UTC）は同tick Note Off優先を導入。
- `4783607`（2026-10-29 11:32 UTC）は固定Note Off優先を削除し、stable source orderを保持。コメントは固定priorityがreference converterと一致しない場合があることを説明。
- 現行src/rcp.cppもstable tick sort後にイベント種別priorityを追加せず、source timeline順を保持。Note Off出力はNote On velocity 0。
- 修正後のsample-02/03再比較は未実施。



## 2026-12-19 — RCP3 User SysEx trimの初回diff・境界修正を再照合

- 対象ブランチの現行 `src/rcp3.cpp` を再取得。User SysEx payload 0x18 bytesについて、末尾0xF7を後方から除去し、除去が発生した場合に1 byte戻す処理を確認。
- ValleyBell `rcp2mid.c` の初回公開commit `a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e` に、`GetTrimmedLength(0x18, ..., 0xF7, 0x01)` と同等の処理が存在することを再確認。仕様書 `RCPFormat.txt` はpayloadがF7でpaddingされることを記すが、「末尾F7を1 byte残す」長さ計算までは明記していない。
- S-MU2000 commit `9f90290347b96f7b5c02b96127b2fd6b12ffc436`（2026-11-06）の追加diffに、同じtrim＋1 byte復元の処理が含まれていることを確認。
- S-MU2000 commit `e160c5e43aa73b4ecd261ac8e18ce67729aa0d5f`（2026-11-01）のdiffでは、trim後の `length > 0` の場合に限って1 byte戻す条件だった。commit `60e0652d2ed568f22975983b559a253fd59c0755`（2026-11-01）のdiffでこの条件が外され、payload全体がF7の場合にも1 byteを残すよう修正された。
- したがって、境界修正の履歴はS-MU2000内部の設計判断を示す。ただし、commit graph上で `e160` / `60e` と `9f` がどのような親子関係にあるかは今回の取得結果だけでは確定していない。公開日時だけで単一の直線的な変更順序と解釈しない。
- 現行処理とValleyBell処理のアルゴリズム・境界結果の一致は、単なるF7 padding仕様の一致より強い類似点である。一方、短い汎用的な末尾trim処理であり、コードの逐語コピー・翻訳・GPL派生物該当性をそれだけで立証するものではない。
- 直接の実装経緯（当時のChatGPT会話、参照した資料・コード、実装前のメモ）は未確認。次はcommit graphと開発時の参照履歴を固定し、コード表現の一致範囲をさらに比較する。
- 今回はGitHub上の静的読解のみ。ソースコード変更、ビルド、テスト実行なし。


## 2026-12-19 — Git親子関係とRCP2/RCP3 User SysEx実装の再確認

### 確認済み事実
- GitHub REST commit metadataで各commitの親を確認した。
  - RCP3初回parser `1f42eecc`（2026-10-31）parent: `f42c4bd3`
  - User SysEx追加 `e160c5e`（2026-11-01）parent: `63ccbe75`
  - 全F7境界修正 `60e0652`（2026-11-01）parent: `a28b0b82`
  - G36 parser追加 `9f902903`（2026-11-06）parent: `047db63d`
- `e160c5e` と `9f902903` のGitHub compare結果は `diverged`（ahead_by 101 / behind_by 792）。したがって、この2 commitを単純な同一直線上の連続変更として扱うことはできない。以前のLOGの「初回実装→F7 trim→境界修正→後日のparser追加」という時系列記述は、公開日時順の説明に限り、同一branchの親子関係を示すものではない。
- 現行 `src/rcp3.cpp` は0x18-byte User SysEx payloadを後方からF7 trimし、trimされた場合は1 byteを戻す。全byteがF7なら1 byteを残す。
- 現行 `src/rcp.cpp` のRCP2 User SysEx処理は末尾F7 paddingをすべて除去し、コメント上は後段SysEx processorが終端F7を出力するとしている。RCP2とRCP3で実装方針が異なる。
- RCP3初回追加diff `e160c5e` は `length > 0` の場合だけ1 byte戻す条件であり、`60e0652` は全F7ケースにも1 byte残すよう条件を変更した。

### 暫定評価
- F7 trimについて、RCP3側はValleyBellの `GetTrimmedLength(..., 0xF7, 1)` とアルゴリズム・境界結果が一致する。一方RCP2側は別の後段終端処理を採用している。この違いはS-MU2000内でもフォーマット別の設計があることを示す。
- commit日時だけから実装由来や参照順序を確定できない。特に `e160c5e` と `9f902903` はcompare上で分岐しているため、各commitの親をたどり、対象branchの祖先関係を確定する必要がある。
- GitHub connectorのcommit要約レスポンスはparentsを省略することがあるため、今回の親情報はREST commit metadataから取得した。

### 未解決
1. `1f42eecc`、`e160c5e`、`60e0652`、`9f902903` の全祖先関係と、それぞれのbranch/ref。
2. F7 trimを追加した時点の開発者メモ・ChatGPT会話・参照資料。
3. ValleyBell初回公開commit時点のLICENSEファイル内容と、`rcp2mid.c` に適用されるGPL versionの厳密な固定。
4. RCP3 User SysEx処理のコード表現全体の比較（単なるアルゴリズム一致を超える変数名・制御構造・コメント・周辺処理）。

今回はGitHubのソース・履歴を読むだけで、コード変更、ビルド、テストは実施していない。


## 2026-12-19 — RCP3 commit ancestryとValleyBell初回ライセンス履歴の訂正

### Git ancestry
- GitHub compare APIで 1f42eecc1d65ed5b222f5da5530f034182e981d5 と e160c5e43aa73b4ecd261ac8e18ce67729aa0d5f を比較し、status ahead、ahead_by 52、behind_by 0、merge-baseが 1f42eecc と確認。したがってRCP3初回parser commit 1f42eecc は e160c5e の祖先。
- e160c5e と 60e0652d2ed568f22975983b559a253fd59c0755 はstatus ahead、ahead_by 2、behind_by 0、merge-baseが e160c5e。したがって全F7境界修正 60e0652 は e160c5e の後続commit。
- 60e0652 と 9f90290347b96f7b5c02b96127b2fd6b12ffc436 はstatus diverged、ahead_by 101、behind_by 794、merge-base 5d9a87d31bfdeecb5b4648c1d19fd46d0b1240bb。9f902903 は上記RCP3初期実装系列の直線的な後続commitではない。
- よって以前の「1f42eeccとe160c5eが分岐」という整理は誤り。正しくは 1f42eecc が e160c5e の祖先、e160c5e が 60e0652 の祖先。9f902903 は別系譜として扱う。

### ValleyBell初回公開コードとLICENSE
- ValleyBell/MidiConvertersの rcp2mid.c 初回追加commitは a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e、日時は2019-05-28 09:59:08 UTC。diffでは rcp2mid.c が新規追加され、同時に RCPFormat.txt も追加されている。
- rcp2mid.c の初回diffに Written by Valley Bell の表示がある。初回commit時点のrootに LICENSE は見つからず、後のLICENSE追加commit 6426a6b6f997fa832561b94e0cdece5674c7007c の親 49a0105589a57c11fd42a5bfe6453abdc8b372db に対するContents API照会も404となった。
- LICENSE追加commitは2019-11-09 14:22:28 UTC、messageは「add LICENSE file / using GPL v2, with the consent of superctr」。diffはGNU General Public License Version 2, June 1991の本文を追加している。
- 現行LICENSE本文もGPLv2である。今回確認したLICENSE追加commitの説明はGPLv2採用を明示するが、2019-05-28から11-09までの個別許諾の有無、GPLv2条件が初回公開時にどのような形で提示されていたか、後日追加LICENSEの遡及的な意図・適用範囲は公開履歴だけでは確定しない。
- したがって「初回公開時からLICENSEファイルが存在した」とは記述しない。一方、S-MU2000のRCP3初回実装（2026-10-31/11-01）より前にValleyBell側でGPLv2 LICENSEが公開されていた事実は確認できる。
- 以上は公開Git履歴とライセンスファイルの時系列の確認であり、S-MU2000へのコード取り込みや著作権法上の派生物該当性を単独で確定しない。

今回はGitHub公開ソース・履歴の静的確認のみ。S-MU2000のソースコード変更、ビルド、テスト実行は行っていない。


## 2026-12-19 — BSD表示の適用範囲とRCPコードの出典コメントを照合

### 確認済み事実
- 対象branchのroot `LICENSE`（blob `5435665addfc4bb86dbffadefb974befd27d1eef`）はBSD 3-Clauseで、著作権表示はtarbohおよびMAME contributors。
- `README.md` の「Origins and license」は、MAME由来ファイルと個別ライセンスを列挙した後、「This repository's own code is BSD-3-Clause.」と明記している。
- `NOTICE.txt` はBSD 3-Clauseをプロジェクトのライセンスとして掲げ、個別ファイルの `license:` / `copyright-holders:` 行をauthoritativeと説明している。NOTICEの確認範囲にValleyBell/MidiConverters、rcp2mid.c、GPLv2の個別帰属・許諾表示は見当たらなかった。
- RCPソースの現行blobと出典コメントを再確認した。
  - `src/rcp.cpp` blob `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`: RCPFormat.txt参照のほか、Tempo2Mid式、Note Off表現、FC/FD、GS parameter、E5、dummy channelについてreference converterとの一致・参照を説明するコメントがある。
  - `src/rcp.h` blob `796cc773bb117cc6c009d1fafb4a51b83bfc70e5`: F6 collector、F5 decoder、E7 decoder、Tempo2Mid式などをValleyBell/MidiConvertersのhandler/formulaに「based on」「matching」と明記する宣言コメントがある。
  - `src/rcp3.cpp` blob `728d7beffd423aca83833864e65017f6320e2513`: track_count 0→18 fallbackをreference converterに合わせる旨のコメントがある。
  - `src/rcp3.h` blob `e2fa05bbd5bb98c550d5f09fb7d2a1ebd73f23a1`: 冒頭にBSD-3-Clause表記。
- つまり、プロジェクトの包括的なBSD表示と、RCP実装がGPLv2ライセンスのValleyBell converterを参照対象にしたことを示すソースコメントが同時に存在する。現行のNOTICE/READMEでは、その参照対象コードを第三者コードとして同梱したという説明や、当該箇所に対する別ライセンス表示は確認できなかった。

### BSD 3-Clause維持判断への意味
- 参照コメントは、動作・式・handlerをValleyBell実装と照合した事実を示す有力な出典記録である。一方、コメント中の「based on」「matching」は開発者自身の説明ではあるものの、それだけでソースコードの複製・翻訳・改変やGPL派生物該当性が確定するわけではない。
- 反対に、ファイル先頭の `license:BSD-3-Clause`、root LICENSE、READMEの包括表示だけで、ValleyBell由来の表現が存在しないことやBSDで再許諾できる権利が確保されていることも証明されない。
- 現時点で直ちにBSD表示を撤回すべきとまでは立証されていないが、RCPコード全体を無条件に「独立したBSDオリジナルコード」と扱うには出典・実装経緯の追加確認が必要。特に `src/rcp.h` の「based on」コメントに対応する実装関数とValleyBell側handlerの表現比較を優先する。
- NOTICEにValleyBellの記載がないことは確認したが、参照・比較をしただけなら必ずしも第三者コードのNOTICE記載が必要とは限らない。実際にGPLコードを複製・翻案している場合、単にNOTICEを追加するだけでBSD単独ライセンスを維持できるわけではない。

### 暫定判定
**追加確認が必要で現時点では判断不能。** 公開ソース上のBSD表示は確認できるが、ValleyBellの具体的処理を「based on」と説明する箇所が複数あり、コード表現の独立性・許諾範囲を確定できていないため。

### 次の確認
1. `src/rcp.h` のF5/F6/E7/Tempo2Mid helperと、対応するValleyBell handler/helperを、式だけでなく制御構造・データの受け渡し・コメント単位で比較する。
2. `src/rcp.cpp` のFC/FD、Note Off、GS parameter、E5の各ブロックについて、初回導入diffとValleyBell側の対応箇所を固定して比較する。
3. 開発時に「based on」と記載した範囲が、挙動の参考・独立した再実装を意味するのか、コードの翻訳・改変を含むのか、当時の作業記録に基づいて確認する。

今回はGitHub上のファイル・コメントの静的確認のみ。ソースコード変更、ビルド、テスト実行は行っていない。


## 2026-12-19 — RCP2 F5/F6/E7 helperの実装表現を個別比較

※前回の「BSD表示・参照コメントの棚卸し」を繰り返すものではない。今回は、そこで出典明示を確認したF5/F6/E7 helperの実コードと、対応するValleyBell `rcp2mid.c` の関数本体・追加commit diffを照合した。

### 比較対象を固定
- S-MU2000 branch: `feature/rcp2-parser-skeleton`
- S-MU2000 `src/rcp.h` blob: `796cc773bb117cc6c009d1fafb4a51b83bfc70e5`
- S-MU2000 `src/rcp.cpp` blob: `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`
- ValleyBell `rcp2mid.c`: commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01`、blob `09f84edd986cbb9765230d63e54af1906a79ade7`

### F5 Key Signature
- ValleyBellは `RcpKeySig2Mid` でbit 3をflat/sharpの符号、下位3 bitを調号数、bit 4をminor flagとして扱う。
- S-MU2000 `decode_key_signature_event` も同じbit配置を読み、符号付きaccidentalsとminorへ変換する。p0をdelayとして進めず0にする点も、ValleyBellがkey dataとして消費した後に `cmdP0Delay = 0` とする処理に対応する。
- ただしS-MU2000はC++の構造体へデコードするhelper、ValleyBellはMIDI meta event用byte bufferへ変換するhelperで、関数の制御構造・出力形式は異なる。確認した一致は短いビットフィールドの意味とdelay扱いである。
- S-MU2000初回追加commit `6f336595b8` のdiffは上記mappingを直接追加し、コメントで「referenced converter's mapping」と説明する。

### F6 Comment / F7 continuation
- ValleyBellのF6 caseは `GetMultiCmdDataSize` と `ReadMultiCmdData` を呼び、RCP2では初期F6 recordのp1/p2に続き、直後に連なるF7 recordの各2 byteを集める。連結後に末尾ASCII spaceをtrimしてMIDI text meta eventへ出力する。
- S-MU2000 `extract_comment_data` はF6開始を検証し、後続F7 recordのみp1/p2をvectorへ追加する。FE終端の存在を事前検証し、records_consumedとエラーを返す。
- データ列の仕様上の対応（F6本体+F7 continuationの2 byte単位）は同じだが、ValleyBellは汎用multi-command readerとファイルoffsetを使い、S-MU2000は既に構造化された `sequence_event` vectorを走査する。S-MU2000のFE存在検証・失敗時処理も独自に追加されている。現時点でhelper本体の逐語的・構造的な移植を示す一致は確認していない。
- S-MU2000初回追加commit `3ecc743f88` のdiffにhelper全体が現れる。追加時コメントはValleyBell RCP2 handlerを根拠として明示している。
- S-MU2000の `trim_comment_trailing_spaces` は末尾0x20をvectorからpopする単純なloop。ValleyBellは共通 `GetTrimmedLength(..., ' ', 0)` を使う。機能は同じだがコード構造は異なる。

### E7 Tempo conversion
- ValleyBell `Tempo2Mid` は `60000000U * 64U / (bpm * scale)` を計算し、丸め処理をしない。
- S-MU2000 `rcp2_tempo_us_per_quarter` はゼロ値を拒否した後、64-bit演算で `(60000000ull * 64ull) / (bpm * scale)` を計算する。整数式の定数・乗除算関係・切り捨て結果はValleyBellと一致する。S-MU2000はoverflow安全性のため中間値をu64にしている。
- Git履歴では初回helper追加 `44414a4d72`（2026-10-15）が「reference converter」の整数式を使うと説明。その後、式を誤って変更した `b3fe453af1` を経て、`de05e74db7` のdiffでValleyBellの `60,000,000 * 64 / (BPM * scale)` 形式へ明示的に戻している。最終コードはValleyBellの式を意識的に再採用した履歴を持つ。
- ただし、ここで一致するのは数値変換の数学式と最小限の整数演算表現であり、関数全体・制御構造・データ構造のコピーは確認できない。数学的な変換関係そのものと、その実装コード表現を区別する必要がある。

### BSD 3-Clause維持判断への評価
- F5/F6/E7はいずれもValleyBellを参照した事実がコメントとGit履歴から確認できる。したがって「ValleyBellを参照せず独立に発見した実装」と説明するのは不正確。
- 一方、今回のコード表現比較では、F5は短い仕様ビット解釈、F6は同じrecord chainを別データモデル・別走査方式で処理、E7は同じ数学式を安全な型で計算している。ValleyBellの関数本体を逐語的または大きな構造単位で複製した証拠は今回確認できなかった。
- 「based on」「matching」といった開発者コメントおよび式の再採用履歴は参照・挙動適合の証拠として重いが、それのみでGPLコードの著作権上の派生物と確定するものではない。特に数式・プロトコル上の意味・短いビット演算と、具体的なソース表現を区別する。
- 今回の3 helperに限れば、現時点でBSD 3-Clauseを妨げるほどのコード表現の複製は確認できていない。ただしRCP全体の他の参照箇所（FC/FD、SysEx、E5、Note Off等）を未評価のまま全体のBSD維持可能と結論づけることはできない。

### 判定の更新
**全体判定は引き続き「追加確認が必要で現時点では判断不能」。** 今回比較したF5/F6/E7 helperについては、参照関係は明確だが、実装本体の具体的複製を示す証拠は見つからなかった。全体判定を変えるには、残るRCP2の参照箇所とRCP3 User SysEx処理の由来を別途評価する必要がある。

今回はGitHub上のソース、commit diff、ValleyBellの固定commitを静的比較したのみ。S-MU2000のソースコード変更、ビルド、テスト実行は行っていない。


## 2026-12-19 — FC/FD repeat処理のコード表現・制御フロー比較

### 比較対象
- S-MU2000 `src/rcp.cpp` blob `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`、`expand_fc_repeats`。
- S-MU2000初回FC展開追加commit `3ed9ef3ab1`。
- S-MU2000関連修正commit: `552da055dd`（FC chain return位置）、`b7e3e5aacd`（FC参照中のFD）、`270f7d097f`（FD zero-time扱い）。
- ValleyBell `rcp2mid.c` commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01` のRCP2 `case 0xFC` / `case 0xFD`。

### ValleyBell側の具体的処理
- RCP2 FCでは4 byte record単位で入力位置を戻し、`cmdP0Delay`、`cmdP1`、`cmdP2`を読む。
- measure IDは `cmdP0Delay | ((cmdP1 & 0x03) << 8)`。
- 参照先offsetは `((cmdP1 & ~0x03) << 0) | (cmdP2 << 8)`。つまりp1下位2 bitはmeasure ID側に属し、offsetには含めない。
- `measurePos[measureID]` も計算するが、実際のジャンプはコメントにある通りmeasure IDから再計算した位置ではなく、ファイル内の実offset `trkBasePos + repeatPos` を使用する。
- FCが連続する場合は `do/while(rcpData[inPos] == 0xFC)` でFC chainをたどる。すでに `parentPos` がある状態でFCに来た場合は親位置へ戻る。
- FDはmeasure endとして処理し、`parentPos` があればその位置へ戻る。FD自体のdelayは0。

### S-MU2000側の具体的処理
- `expand_fc_repeats` は `raw.p1 | (raw.p2 << 8)` をbyte offsetとして組み立て、44-byte track headerを引き、4-byte record indexへ変換する。
- FC開始時に `return_pc` を保存し、targetへjump。target位置にFCがある場合はchainとしてたどり、訪問済みFCを記録して循環を拒否する。
- 参照中にtargetより後方のFCに達した場合はreturnし、参照中のFDでもFDを出力してreturnする。
- ValleyBellの `parentPos` / `measurePos` / file cursorを中心とする処理に対し、S-MU2000は構造化済みevent vector、index、visited list、step/record上限、明示的エラーを使う。今回見た範囲では、制御構造の逐語移植や大きなコード断片の一致は見当たらない。
- S-MU2000初回追加commit `3ed9ef3ab1` のdiffは、vector indexを使う独自のstate machineとしてhelperを追加している。後続commit `552da055dd` と `b7e3e5aacd` はchain/FD境界の挙動を修正している。

### 重要な実装差（機能確認事項。ソース変更はしていない）
- ValleyBellのoffset式ではp1下位2 bitをmaskする。
- S-MU2000現行 `resolve_target` はp1全体をoffset下位byteとして使用している。
- したがって、p1下位2 bitが0以外のFC recordでは、S-MU2000のtarget indexがValleyBellと異なる可能性がある。これはライセンス類似性を示す証拠ではなく、FCフィールド解釈の差分として別途検証が必要。
- 今回は実データfixtureやテストを実行していないため、影響する入力の存在・再現性・実害は未確認。ビルド・テスト・ソース変更も行っていない。

### BSD 3-Clause維持判断への評価
- FC/FDの動作仕様を参照し、ValleyBellの挙動に合わせようとしたことはS-MU2000のコメントおよび修正履歴から明らか。
- しかし、実装はCのファイルcursor・parentPos方式と、C++のvector index・明示的な有限展開state machine方式で大きく異なる。今回の比較ではValleyBellの具体的コード表現を複製・翻訳したことを示す一致は確認できなかった。
- FC offsetの分解方法には相違があり、S-MU2000が単純なコード移植であるという仮説とは整合しにくい。ただし、差異があることだけで他の箇所の独立性まで証明することはできない。
- FC/FDに関する現時点の評価は「仕様・挙動の参照は明確、関数本体の具体的複製は未確認」。BSD単独ライセンスを妨げるコード表現の複製を示す証拠は今回の比較では見つからなかった。

### 全体判定
**追加確認が必要で現時点では判断不能（変更なし）。** FC/FDは今回の比較で大きなコード表現の一致を確認できなかったが、RCP2の他の参照処理とRCP3の由来が未評価。FC offsetのフィールドmask差は別途機能上の確認事項として保留する。

次の調査は、FC/FDを繰り返すのではなく、ValleyBellを参照すると記載されたE5 commandまたはRCP2 SysEx (DD/DE/DF・User SysEx) のいずれか未比較の領域に進む。


## 2026-12-19 — RCP2 SysEx置換処理・GSパラメーター処理の比較

### 比較対象と初出履歴
- ValleyBell `MidiConverters/rcp2mid.c` commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01`。
- ValleyBell `ProcessRcpSysEx`（同ファイルの関数定義、約1832行付近）およびRCP2 `case 0x90..0x97`。
- ValleyBell RCP2 `case 0xDD/0xDE/0xDF`。
- S-MU2000 `src/rcp.cpp` blob `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`。
- S-MU2000 RCP2 parser初回追加commit `8ac4292698338f29a6629f4d4c9a8e1480eaf56f` のdiffに、0x98 SysExおよび0x90..0x97 User SysExの置換処理がすでに存在することを確認。

### User SysEx（0x90..0x97）とValleyBell ProcessRcpSysExの比較
両実装は次の置換コードを同じ意味で処理する。
- 0x80: command p1を出力
- 0x81: command p2を出力
- 0x82: MIDI channelを出力
- 0x83: Roland checksum accumulatorを0に戻す
- 0x84: accumulatorからRoland checksumを計算して出力
- 0xF7: SysEx終端を出力して処理を終了
- 0x00..0x7F: 通常データとして出力しchecksumへ加算

処理順序も、checksum初期化→templateを先頭から走査→特殊tokenを置換→通常dataを出力・checksum加算→F7で終了、という同じ構成。
- ValleyBellは `ProcessRcpSysEx` で汎用処理し、呼出側が末尾F7を補完する。
- S-MU2000は `expand_note_key_signature_tempo_timeline` 内のUser SysEx分岐でlambda `append_data` とtemplate走査を実装し、F7未出力なら末尾に補完する。
- checksum式はValleyBell `(0x100 - chkSum) & 0x7F`、S-MU2000 `(0x100u - checksum) & 0x7fu`。S-MU2000は通常加算時に7bit maskを適用するが、最終値の下位7bitはValleyBellの8bit accumulator方式と一致する。
- したがって、単にSysEx結果が一致するだけでなく、置換tokenの列挙、分岐順、checksumのreset/emit、F7での終了と末尾補完まで強い対応がある。

### 0x98 SysEx
S-MU2000初回追加commit `8ac4292698338f29a6629f4d4c9a8e1480eaf56f` のdiffにも、0x98のmulti-record payloadを置換処理するコードが存在する。0x80..0x84とF7の処理はUser SysEx側と同型で、ValleyBell `ProcessRcpSysEx` のtoken semanticsと対応する。S-MU2000側はF6/F7 record連結、vector、出力イベント構築、入力検証を組み合わせた実装。

### DD/DE/DF（Roland GS parameter）
- ValleyBellは6-byte `gsParams` をtrackごとにゼロ初期化。DFがdevice/model、DDがaddress high/low、DEがparameter dataを設定し、DEでRoland SysExを出力。
- S-MU2000は4つのstate byteをtimeline関数内でゼロ初期化。DF/DDでstateを更新し、DEで同じRoland manufacturer ID (0x41)、device/model、command (0x12)、address/data、checksum、F7を構成。
- checksum式はValleyBellの4-byte合計に対する `(0x100 - sum) & 0x7f` とS-MU2000の `(0x80 - (sum & 0x7f)) & 0x7f` で、結果は同じ。
- S-MU2000はp1/p2の7bit範囲を検証してから処理する。ValleyBellの当該caseには同等の明示的範囲拒否はない。
- GS parameterの状態割当と出力メッセージは仕様に強く拘束される短い処理であり、これ単独でコード複製の証明とはしない。

### コード表現・由来の評価
- User SysExの置換token処理は、ValleyBellの `ProcessRcpSysEx` とかなり強い構造的対応がある。これはこれまでのF5/F6/E7やFC/FDの単なる仕様・数式一致よりも、翻案の可能性を慎重に評価すべき証拠。
- 一方、token値と意味、checksum規則、F7終端はRCP/ Roland SysEx仕様に由来し得る。ValleyBellコードを見て翻案したのか、仕様資料から独立に同じ最小処理を実装したのかは、公開コード比較だけでは確定できない。
- S-MU2000側の初回追加commitに処理がすでに存在することは確認したが、その実装前の作業資料・参照資料・作者の実装過程は確認できていない。
- ValleyBell `MidiConverters` の現行LICENSEおよび後日追加されたGPLv2履歴は既存記録の通り。もしこの処理がGPLv2コードの翻案であれば、BSD 3-Clause単独表示との両立には権利者の別途許諾等が必要となる可能性がある。NOTICE追記だけで解消する問題ではない。

### BSD 3-Clause維持判断への評価
- 今回のUser SysEx置換処理は、BSD単独ライセンスを維持できるか判断する上で、これまでの比較中で最も重要な未解決点の一つ。
- ただし、コード表現の類似は強いものの、仕様由来の独立実装という可能性を排除できる資料は未取得。現時点でGPL由来の翻案と断定はしない。
- 必要な追加確認は、(1)実装時に参照した資料・ソース、(2)0x80..0x84置換処理の実装経緯、(3)ValleyBellまたは権利者からの個別許諾の有無・範囲。
- 現段階では「追加確認が必要で現時点では判断不能」を維持。ただしUser SysEx置換処理について、BSD単独ライセンスを維持できる根拠の確認優先度を引き上げる。

ソース変更・ビルド・テストは行っていない。


## 2026-12-19 — 開発者からの生成経緯に関する追加情報

開発者本人から、次の説明を受領した。
- ValleyBellの実装を参考にした。
- ライセンス違反にならないように、ChatGPTにコードを作成させた。
- それでも実際にライセンス違反に該当するかは調査が必要との認識。

### 評価上の扱い
- この説明は、ValleyBellを参照した事実と、GPL違反を避ける意図を示す開発者自身の一次情報として扱う。
- 「ChatGPTに作成させた」という事実だけでは、出力コードが著作権上独立した表現であることや、GPL対象コードの翻案を含まないことは証明されない。
- 一方、ValleyBellを参考にしたことだけでGPL違反が成立するわけでもない。アイデア・手順・方法・アルゴリズムと、保護され得る具体的なコード表現を分けて評価する。
- 米国著作権法17 U.S.C. §102(b)および米国著作権局の説明は、アイデア・手順・プロセス・システム・方法・アルゴリズム自体と、それらの具体的表現を区別している。GNU GPLv2 section 0/2は「work based on the Program」を著作権法上の派生物として扱い、プログラムまたはその一部を含む逐語コピー・改変・翻訳を例示する。
- したがって、今回のUser SysEx置換処理の類似については、ChatGPTへの入力が「仕様・挙動の説明」だったのか、「ValleyBellのソースコードやその近い抜粋」だったのか、また生成時にどのような制約を指定したかが重要な調査資料となる。
- 現在の会話記録からは、当時のChatGPTプロンプト全文、添付ソース、生成回答全文を確認できていない。開発者の説明を超えて、それらを推測しない。
- 以後の調査では、Git上のコード類似だけでなく、実際のプロンプト・入力資料・生成結果・修正履歴を確認できる範囲で照合し、仕様由来の一致と表現の引継ぎを区別する。

### 暫定判断
- 開発者の説明は、違反回避を意図して独立した実装を求めた経緯として重要である。
- ただし、意図やAI利用だけで法的結論は決まらない。現時点の総合判定は引き続き「追加確認が必要で現時点では判断不能」。


## 2026-12-19 — 当時のRCP2調査報告書リポジトリを確認

- ユーザー指定の公開資料 `pikachu364/S-MU2000-RCP2-research` の `reports/` を確認。
- `RCP2仕様・既存実装 調査報告書.md` では、ValleyBell/MidiConverters の `rcp2mid.c` をRCP系コマンドの比較対象候補として明示している。
- `調査報告書 #02.md` の「未解決事項」では、ValleyBell/MidiConvertersとの比較を今後の調査対象として列挙している。
- これらの報告書は、RCP2調査の過程でValleyBell実装を調査・比較対象として扱っていたことを裏付ける。ただし、報告書だけでは、S-MU2000実装時にChatGPTへ入力したプロンプト、添付したValleyBellコードの範囲、生成回答との対応までは確認できない。
- したがって、今回の資料は「ValleyBellを参考にした調査経緯」の裏付けとして扱い、「AI生成コードが独立表現である」または「GPLコードの翻案である」ことの直接証拠とは扱わない。
- 追加調査では、報告書の作成・更新時期とRCP実装の初回commitを照合し、当時のプロンプト・入力資料・生成回答が別途保存されているかを確認する。既に実施したF5/F6/E7、FC/FD、SysExのコード比較は繰り返さない。


## 2026-12-19 — ValleyBellを参考先に選んだ経緯の補足

### ユーザー指定資料
- [RCP2対応化・開発引き継ぎ文書](https://github.com/pikachu364/S-MU2000/blob/feature/rcp2-parser-skeleton/rcpdoc/S-MU2000%20RCP2%20%E5%AF%BE%E5%BF%9C%E5%8C%96%20%E2%80%94%20%E9%96%8B%E7%99%BA%E5%BC%95%E3%81%8D%E7%B6%99%E3%81%8E%E6%96%87%E6%9B%B8.txt)
- [RCP解析・実装ノート README](https://github.com/pikachu364/S-MU2000/blob/feature/rcp2-parser-skeleton/rcpdoc/README.md)
- [RCP対応ライセンス調査 README](https://github.com/pikachu364/S-MU2000/blob/feature/rcp2-parser-skeleton/rcpdoc/license/README.md)

### 資料から確認できる経緯
- 開発引き継ぎ文書（本文の更新日: 2026-10-24）は、JMPlayer / ValleyBellを仕様比較の参考先とし、コードをコピーしない方針を明記している。
- 同文書は、ValleyBellを参照先に含めた開発上の指示・制約を示すが、ValleyBellを選ぶに至った比較検討や選定理由までは説明していない。
- rcpdoc/README.mdは、RCP2の解析・実装を会話履歴に依存せず継続するための資料構成、読む順番、事実と仮説の区別、過去レポートの参照先をまとめている。ValleyBell選定理由そのものは記載していない。
- license/README.mdは、RCP対応を進める際に実装のしやすさをChatGPTに相談し、ValleyBell/MidiConvertersを技術的な参考先として選択した、と説明している。また、開発時点でGPLコードをそのまま取り込まない方針を意識していたこと、rcm2smfも比較候補とすることを記載している。
- license/README.mdのGit履歴上の初出は2026-12-19のcommit `180523c558ad8a4375735ffa1f1f24dee76a56f8`。したがって、上記の選定理由は現時点で確認できる開発者による経緯説明として扱う。2026-10月当時に作成された同時代の記録であるとは確認できていない。

### 評価・留保
- 現時点で記録できる選定経緯は「実装のしやすさをChatGPTに相談し、その技術的参考先としてValleyBell/MidiConvertersを選んだ」「GPLコードをそのまま取り込まない方針を意識していた」というもの。
- 一方、ChatGPTとの当時の相談全文、ValleyBellと他候補を比較した具体的な判断材料、プロンプトに与えた資料・コードの範囲は、今回の資料からは確認できない。
- したがって、ValleyBellを選んだ理由を「RCP仕様の網羅性」「実装品質」「他候補より優れていた」など、資料にない具体的評価へ膨らませない。
- 参考先として選定したことと、ValleyBellのコード表現を実装へ取り込んだかどうかは別の論点である。前者は経緯説明で確認できるが、後者は既存の機能別比較・生成資料の確認に基づいて評価する。
- この補足によって、BSD 3-Clause維持に関する総合判定は変更しない。引き続き「追加確認が必要で現時点では判断不能」。

今回はユーザー指定の文書とGit履歴の確認、および調査ログへの経緯補足のみ。ソースコード変更、ビルド、テスト実行は行っていない。



## 2026-12-19 — 2026-10月のRCP2作業レポートにある非流用方針を確認

### 確認した資料
- `rcpdoc/reports/rcp2-local-progress-2026-10-15.md`（本文の日付: 2026-10-15）
- `rcpdoc/reports/rcp2-work-log-2026-10-16.md`（本文の日付: 2026-10-16）
- `rcpdoc/reports/README.md`

### 記録内容
- 10月15日付レポートは、既存ツールの挙動を参考にし、コードを流用せず、実際の変換結果と比較する方針を記載している。
- 同レポートは、RCP2のトラック長・ヘッダー等を参照実装と照合した作業を記録している。
- 10月16日付レポートも、既存ツールの挙動と比較し、曖昧な仕様を文書化する方針を記載している。
- これらは、少なくともRCP2作業の初期段階から「既存ツールの挙動は参考にするが、コードは流用しない」という開発方針が文書化されていたことを示す。
- ただし、これら2つのレポート本文はValleyBellの名前を明示していない。したがって、この方針がValleyBellのどのファイル・どのコード確認に対して、どのように運用されたかまでは直接証明しない。
- ファイル名・本文には2026-10-15/16の日付があるが、今回取得できたGitHubのパス別コミット履歴では当該2ファイルのコミット記録を確認できなかった。このため、本文記載の日付と同時期にGitへ登録されたことまでは独立に確認できていない。
- 既知のRCP2 parser初回追加commitは `8ac4292698338f29a6629f4d4c9a8e1480eaf56f`（2026-10-27）であり、レポート本文の日付は実装初回追加より前を示している。ただし、上記のGit履歴上の制約があるため、厳密な作成時期の裏付けとしては限定的に扱う。

### BSD 3-Clause維持判断への意味
- この資料は、開発者が「コピーしない」方針を持っていたという説明を補強する。
- しかし、方針・意図は実際のコードの由来を証明しない。既に確認したUser SysEx token置換処理などの構造的対応について、仕様資料から独立に実装したのか、ValleyBellの具体的表現を入力・参照して生成または修正したのかは未解決のまま。
- したがって、現段階で「コピーしない方針だったのでBSD 3-Clauseを維持できる」とは判断しない。一方で、この資料だけからライセンス違反とも判断しない。
- 次に必要なのは、当時のChatGPTへのプロンプト、入力したValleyBellソースまたは抜粋、生成回答、生成後の人手修正履歴の確認。これらが存在しない場合は、その欠落自体を記録し、コード比較で確認できる範囲と限界を明示する。

### 暫定結論
**追加確認が必要で現時点では判断不能（変更なし）。** 「コピーしない方針」の存在を示す資料は増えたが、BSD 3-Clause単独で配布できることを裏付ける由来資料にはなっていない。

今回は既存レポートとGitHubの履歴情報の確認、および本ログへの追記のみ。ソースコード変更、ビルド、テスト実行は行っていない。



## 2026-12-19 — RCP2実装の初回Git追加単位と由来追跡の限界

### 確認対象
- S-MU2000 commit `8ac4292698338f29a6629f4d4c9a8e1480eaf56f`（2026-10-27 13:46:37 UTC）
- commit parent: `d474b279dd750dbf5ca4377dadbfa4400ea15205`
- GitHub commit APIが示す変更ファイルとdiff

### 確認できた事実
- この初回RCP2 parser追加commitで、`src/rcp.cpp` は新規ファイルとして1,660行追加されている。`src/rcp.h` も新規ファイルとして298行追加されている。
- `src/rcp.cpp` の先頭には `// license:BSD-3-Clause` が記載されている。
- 同ファイル内のRCP2ヘッダー構造については `ValleyBell/MidiConverters` の `RCPFormat.txt` を参考にした旨がコメントされている。
- 同commitで追加された `src/rcp.h` には、F6 comment collector、F5 decoder、E7 decoder等について、ValleyBell/MidiConvertersのRCP2 handlerを「based on」とするコメントや、Tempo2Mid式を「matching」とするコメントが存在する。
- GitHub上で確認できるこのcommitのdiffは、`src/rcp.cpp` 全体を新規追加として示している。したがって、この公開履歴だけでは、ファイル追加前の作業版、ChatGPT生成直後の出力、人手による修正の各段階を差分で追跡できない。
- commitのauthor/committerはリポジトリ所有者のGitHub noreply identityである。これはGit commit上の記録であり、ChatGPTの利用や生成物の由来を証明するメタデータではない。

### 評価
- 初回コミットのBSD-3-Clauseヘッダーは、開発時にBSDとして扱う意図・宣言があったことを示す。しかし、その宣言だけでは、ファイル内の全コードについてBSD単独で再配布する権利が確保されていることを証明しない。
- ValleyBell由来を示すコメントは、少なくとも一部の仕様・実装挙動を同プロジェクトに照らして実装したことを明示している。ただし「based on」というコメントだけで、著作権上の派生物に該当するかは確定しない。対象箇所の具体的な表現、入力資料、生成過程を別途見る必要がある。
- 1,660行を一括追加した履歴は、実装が一括で生成されたことを意味しない。ローカル作業やAIとの対話履歴がGitに残されていない可能性があるため、そこは推測しない。
- この履歴から分かるのは、公開Gitの初回登録時点と登録単位、およびソース内の出典コメントまでである。ChatGPTに渡したValleyBellコードの範囲、生成回答、生成後の改変内容は依然として不明。

### 次の確認事項
- 当時のChatGPT会話履歴・プロンプト・入力したソース断片・回答コードが、開発者側に保存されているか確認する。
- もし保存されていれば、特に `ProcessRcpSysEx` と対応するS-MU2000 User SysEx置換処理について、入力と生成出力を実際の初回commitと照合する。
- 保存されていなければ、証拠がないことを記録し、既存コード比較だけでBSD単独維持を断定できない点を残す。

### 暫定結論
**追加確認が必要で現時点では判断不能（変更なし）。** 初回コミットのBSDヘッダーはライセンス宣言の証拠だが、コードの独立性・権利関係を裏付けるものではない。現状ではBSD 3-Clause単独での維持可能性を確定できない。

今回はGit commit metadata/diffと既存ソースコメントの確認、および本ログへの追記のみ。ソースコード変更、ビルド、テスト実行は行っていない。


## 2026-12-19 — 対象ブランチのRCP2実装初期履歴を再特定（8ac429の適用範囲を訂正）

### 重要な訂正
- 先行記録「RCP2実装の初回Git追加単位と由来追跡の限界」で、commit `8ac4292698338f29a6629f4d4c9a8e1480eaf56f` を対象ブランチの初回RCP2 parser追加commitとして扱ったが、これは対象ブランチの履歴ではない。
- 対象ブランチのupstream sync前バックアップ `backup/feature-rcp2-parser-skeleton-before-upstream-sync-20261112` の先端は `c09af6ea1029b34d559993d2b49f562a6c72eb4c`。現対象ブランチ先端 `729e3ac8a5164996c381689765fda0ee1418f6b7` は、このバックアップ先端から295 commit先行し、behind 0であることをcompare APIで確認した。
- 一方、`8ac4292698338f29a6629f4d4c9a8e1480eaf56f` と上記バックアップ先端は履歴が分岐しており、merge baseは `5d9a87d31bfdeecb5b4648c1d19fd46d0b1240bb`。したがって8ac429は別の履歴上のcommitであり、対象ブランチの初回追加履歴の根拠として使用しない。
- 8ac429の1,660行一括追加という観察自体はそのcommitについての事実だが、対象ブランチの実装経緯を説明する証拠ではない。先行記録はこの適用範囲の誤りを訂正するために残し、本追記を優先する。

### 対象ブランチ側で確認した実際の初期履歴
upstream sync前バックアップを基点に `src/rcp.cpp` のpath historyを取得し、次のcommitとdiffを確認した。

| Commit | 日時 (UTC) | 内容 |
|---|---|---|
| `2286dca655dcebaceddbc8f1562adbfa14d9c833` | 2026-10-14 12:11 | `src/rcp.cpp` を42行で新規追加。RCP2形式識別の最小scaffold |
| `167e4e1bcbeb1a67c3b4e2a67e7814b51c06fd45` | 2026-10-14 12:16 | 固定ヘッダーの読み取りを追加。RCPFormat.txtをレイアウト参照元と明記 |
| `de8b4e1ec89c1894830e5b2a90f0e9385981dd14` | 2026-10-14 12:27 | 4-byte sequence recordの境界付き解析を追加 |
| `3ecc743f883c097f9e6ff7469b83e7e244c5e2fb` | 2026-10-14 23:45 | F6 comment-data collectorを追加 |
| `6f336595b89f128fe5c8aff9b8a36fc48bdf802b` | 2026-10-15 00:13 | F5 key signature decoderを追加 |
| `a2483f4da8b40e22f8eb5a8e1f5b85ca70a3f282` | 2026-10-15 00:32 | E7 tempo event decoderを追加 |
| `44414a4d72d3a7b305f84ac162e078a3227df0ea` | 2026-10-15 00:26 | guarded tempo conversion helperを追加（path history上の関連commit） |

※時刻はGitHub commit metadata。上表は初期履歴の主要例であり、全commitの列挙ではない。

### 由来調査に関係するコードコメント
- F6 collector追加commit `3ecc743f...` のdiffでは、関数コメントに「based on ValleyBell/MidiConverters' RCP2 handler」と明記されている。
- F5 decoder追加commit `6f336595...` のdiffでは、コメントに「based on ValleyBell/MidiConverters' RCP2 handler」と明記され、bit mappingとp0をdelayとして扱わない点をreference converterに対応させる旨が記載されている。
- ヘッダー拡張commit `167e4e1...` は、固定ヘッダーレイアウトの参照元をValleyBellのRCPFormat.txtと明記している。
- これらは対象ブランチの実際の履歴に存在する明示的な参照関係を示す。ただし、コメントだけでは具体的なコード表現の翻案・複製の有無までは決まらない。

### 評価
- 対象ブランチでは、RCP2実装は2026-10-14に42行の形式識別scaffoldとして始まり、少なくとも10月15日にはヘッダー・レコード解析、F6/F5/E7等の機能を段階的commitで追加していた。したがって「対象ブランチのparser全体が10月27日に一括追加された」という先行記録の読み方は誤り。
- 段階的なGit履歴は、機能ごとの変更時期やコメントの導入時点を追える点で、由来調査に有用。ただし、各commitの前にChatGPTがどの入力を受け取り、どの出力を返し、その後どのように編集されたかはGit履歴だけでは分からない。
- 特にF6/F5は、初期commit時点でValleyBell handlerをbased onとするコメントが存在する。これは単なる後日の説明ではなく、実装時点のソースに記録された参照関係である。一方、それが仕様・挙動の参照を意味するのか、コード表現の入力・翻案を意味するのかは未確定。
- 今後は対象ブランチまたはその祖先であるバックアップブランチに限定してcommit履歴を扱う。別系統のcommitを対象ブランチの証拠に混在させない。

### 暫定結論
**追加確認が必要で現時点では判断不能（変更なし）。** 対象ブランチの初期履歴を正しく特定できたが、プロンプト・入力ソース・生成回答・生成後修正履歴は未確認であり、BSD 3-Clause単独で維持可能かはまだ判断できない。

今回はGitHub上のbranch ancestry、path history、commit diffの確認と本ログへの追記のみ。ソースコード変更、ビルド、テスト実行は行っていない。

## 2026-12-19 — ChatGPT会話履歴の不存在とUser SysEx仕様根拠の再評価

### 開発経緯に関する追加確認
- ユーザーから、当時のChatGPT会話履歴は残っていないとの回答を得た。
- したがって、当時のプロンプト、ChatGPTへ入力したValleyBellコードまたは抜粋、生成回答、生成後の手修正を、会話履歴から再構成することは現状できない。
- これは由来を直接確認する証拠が欠けていることを意味する。コードをコピーした証拠でも、独立生成・独立実装の証明でもない。今後は公開仕様、固定した参照実装、対象ブランチのGit履歴、実際のソース表現を根拠として評価する。

### User SysEx 0x90..0x97 の仕様根拠を追加確認
- ValleyBell/MidiConverters RCPFormat.txt（commit a73c748960d57bd194fb64931ce07d2c1fa1bd01 に固定）を再確認。
- 同資料は、0x90..0x97のUser SysExは0x98と同じ方法で前処理されること、p1/p2を置換値として使えることを明記している。
- 同資料は0x80=p1、0x81=p2、0x82=current MIDI channel、0x83=Roland checksum初期化、0x84=checksum挿入、0xF7=終端の意味を具体的に記載している。
- ValleyBell ProcessRcpSysEx の0x80..0x84処理とS-MU2000 src/rcp.cpp の0x90..0x97処理には対応があるが、主要なtoken意味論はRCPFormat.txt自体に明記されている。従って、この対応だけをGPLコード表現の流用を示す証拠として扱うのは適切でない。
- S-MU2000側はテンプレートを別々のヘッダーデータとして受け取り、7-bit検証、未知置換コードのエラー化、終端の明示管理、独自のイベント構築を行う。ValleyBell関数の制御構造をそのまま複製したとは、今回の比較からは確認できない。
- ただし、RCPFormat.txt自体がValleyBell/MidiConverters内の資料であり、ユーザーが同資料を参考にしたことは確認済みである。これをValleyBellのコードから完全に独立した一次仕様と誤認しない。法的評価では「仕様資料に明記された機能的意味論」と「実装コードの表現」を分ける。

### RCP3 User SysEx末尾F7 trimの再評価
- S-MU2000 src/rcp3.cpp 初回追加commit 9f90290347b96f7b5c02b96127b2fd6b12ffc436 に、末尾F7列を取り除いた後、1 byteを保持する処理がすでに含まれている。
- ValleyBell初回公開 rcp2mid.c の GetTrimmedLength(..., 0xF7, 0x01) と、結果の境界動作は一致する。
- RCPFormat.txtはUser SysExの18h-byte領域がF7でpaddingされることを記載するが、「末尾F7を1 byte残す」汎用trim helperの具体的実装までは記載しない。
- ただし、paddingされた終端列から有効データと単一終端を得る処理は、形式記述とMIDI SysEx終端要件から独立に導き得る短い機能的処理でもある。現時点でこの一致のみからコード表現の翻案・複製を断定しない。
- 当時のChatGPT会話履歴がないため、この処理の生成・編集過程を追跡することはできない。現存するGit履歴とコード比較だけでは、独立実装かコード参照由来かを確定できない。

### 現時点の評価更新
- User SysEx 0x90..0x97のtoken意味論の一致は、RCPFormat.txtに直接記載された仕様上の共通性で説明できる部分が大きく、従来の「強い構造的対応」という観察を、GPLコード流用の疑いを強める証拠としては引き下げる。
- RCP3末尾F7 trimは具体的なアルゴリズム一致として引き続き由来確認の対象だが、短く機能的な処理であり、仕様から独立に導ける可能性が残る。
- F5/F6の初期commitにある「based on ValleyBell/MidiConverters handler」というコメント、ならびにE7/FC/FD等の他の対応箇所は、コード表現と仕様由来を分けた個別確認が引き続き必要。
- 今回確認した範囲では、ValleyBellのGPLコードを逐語的にコピーしたと立証できる箇所は特定していない。一方、ChatGPT会話履歴がなく、初回実装前の作業ファイルも存在を確認できないため、BSD単独での配布権限を積極的に証明できたわけでもない。

### 暫定結論
**追加確認が必要で現時点では判断不能（BSD 3-Clause表記は変更しない）。** 現段階で違反を認定する根拠は不足している。User SysEx tokenの一致は仕様記述で説明できる一方、F7 trimおよびF5/F6等の由来確認は残る。会話履歴がないこと自体は違反の証拠ではないが、独立生成を証明する材料にもならない。

今回は公開仕様・固定commitの静的比較と調査ログの追記のみ。ソースコード変更、ビルド、テスト実行は行っていない。
## 2026-12-19 — F5/F6の機能仕様と初期実装差分を追加照合

### F5 Key Signature
- 固定したRCPFormat.txtはF5のp0について、bit 0..2が調号数、bit 3がsharp/flat、bit 4がmajor/minorであることを明記している。またF5をKey Signature Changeと定義し、F0..FFのdelay p0は無視される旨も記載する。
- S-MU2000の初期追加commit 6f336595b89f128fe5c8aff9b8a36fc48bdf802bの実装は、同じビット抽出を行いdelay_advanceを0にする。commitコメントはreference converterのmappingをmirrorsすると明記する。
- ValleyBellとの意味上の一致は仕様書の明示的定義で説明できる。実装コードも短いビットマスク・符号変換であり、今回のdiffではValleyBell関数の逐語コピーや大きな構造移植を確認しない。
- ただし、commitコメントはValleyBellのハンドラーを参照して実装した事実を示す。参照が仕様・挙動に限られるか、実際のコード表現も入力したかは会話履歴がないため直接確認できない。

### F6 Comment
- 固定したRCPFormat.txtは、RCP2 F6をCommentと定義し、p1/p2がテキスト文字であり、後続F7レコードが続くことを明記している。
- S-MU2000初期追加commit 3ecc743f883c097f9e6ff7469b83e7e244c5e2fbの実装は、F6レコードと直後のF7レコードからp1/p2を順に取り出す。独自の入力検証（開始位置がF6か、FEが存在するか）を追加している。
- この収集方法はRCPFormat.txtに記載されたレコード構造をそのまま処理する単純な走査であり、今回のdiffではValleyBellの具体的なコード表現を移植したとは確認できない。
- commitコメントはValleyBell RCP2 handlerをbased onと明記するため、実装時に同ハンドラーを参照したことは確認できる。ただし、それだけで著作権上保護される表現の複製・翻案を意味するものではない。

### 総合評価への影響
- 0x90..0x97 User SysEx、F5、F6は、主要な機能仕様・データ配置・ビット意味論がRCPFormat.txtに具体的に記載されている。これらの一致は仕様準拠の実装で生じ得るものであり、コード表現のコピーを示す証拠としての重みは限定的。
- ただしRCPFormat.txtはValleyBell/MidiConverters内で公開された資料であり、同資料を参考にした事実は維持する。ここでいう「仕様に基づく」は、資料の独立した公式性を意味しない。
- これまで確認した範囲では、ValleyBellのGPLコードの逐語的な複製、または大きなコード構造の移植を立証するdiffは得られていない。残る具体的な一致（特にRCP3末尾F7 trim）は短い機能処理であり、機能要件から独立に導ける可能性があるが、由来資料がないため断定しない。
- 技術的証拠の評価はBSD維持に肯定的な方向へ改善したが、ChatGPTの生成・編集過程を裏付ける履歴がなく、また法的な派生物該当性は事実関係と管轄法に依存する。よって「BSD維持可能」と確定する段階にはまだ至らない。

### 暫定結論
**違反を示す具体的証拠は現時点で確認できず、BSD 3-Clause維持に肯定的な材料が増えた。ただし法的な最終確認は未了であり、結論区分は「追加確認が必要」を維持する。** ライセンス表示を変える必要があるとの証拠も現時点ではない。

今回は公開仕様と対象ブランチ初期commit diffの静的読解、および調査ログの追記のみ。ソースコード変更、ビルド、テスト実行は行っていない。

## 2026-12-19 — E7・DD/DE/DF・RCP3 User SysEx trimの再照合

### E7 Tempo Modifier

- S-MU2000 `src/rcp.cpp` の `rcp2_tempo_us_per_quarter` は、BPMまたはscaleが0の場合に拒否し、分母をu64で計算したうえで `(60000000 * 64) / (BPM * scale)` を整数除算する。
- 固定したValleyBell `rcp2mid.c`（commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01`）の `Tempo2Mid` も、`div = bpm * scale` の後に `60000000U * 64U / div` を返す。丸めない整数除算であることもコメントに明記されている。
- 数式・丸め方は一致するが、式自体はテンポ変換の単純な算術関係であり、関数構造や周辺コードの一致は確認していない。S-MU2000には0値検査と64-bit分母計算がある。
- ValleyBellはE7のp2が0以外の場合に段階的テンポ変化の警告を出しつつ、即時テンポ値を出力する。S-MU2000はp2をgradualフィールドとして保持する。この点は同一処理ではない。
- 暫定評価: **仕様・数式レベルの一致。現状、コード表現の移植を示す証拠は弱い。**

### DD/DE/DF Roland GS parameter

- S-MU2000はDDでアドレス上位・中位、DFでdevice/modelを状態変数へ保存し、DEでSysExを生成する。DEのp1/p2をアドレス下位・データ値として出力する。
- ValleyBellは6 byteの`gsParams`配列を使い、DDでindex 2/3、DFでindex 0/1、DEでindex 4/5を更新してからSysExを生成する。
- 両者の生成データは、`F0 41 device model 12 address-high address-mid address-low parameter checksum F7`という同じ形式。checksum式の `(0x100 - sum) & 0x7F` と `(0x80 - (sum & 0x7F)) & 0x7F` は7-bit出力として同じ結果になる。
- RCPFormat.txtはDD/DE/DFの意味と生成されるRoland SysExの並びを明記している。S-MU2000は4つの状態変数とイベント内vector構築、ValleyBellは6 byte状態配列と一時bufferを使い、コード構造は異なる。S-MU2000には7-bit値検査とtick overflow検査もある。
- 暫定評価: **仕様に明記されたデータ形式・状態遷移の一致。確認した範囲では具体的なコード表現の移植を示す証拠は見つからない。**

### RCP3 User SysEx末尾F7 trim

- ValleyBellの汎用helper `GetTrimmedLength(dataLen, data, trimChar, leaveLast)` は、末尾からtrim対象byteを走査し、trimが発生していてleaveLastが真なら1 byteを戻す。RCP3 User SysEx slotでは長さ0x18、trim対象F7、leaveLast=1で呼び出す。
- S-MU2000 RCP3初回実装commit `9f90290347b96f7b5c02b96127b2fd6b12ffc436` は、payload長を0x18から始め、末尾F7をwhile loopで除去し、短くなった場合に1 byte戻す。全F7・末尾F7複数・F7なしを含め、ValleyBell helper callと同じ境界結果になる。
- ここはF7 paddingという一般的な仕様だけでなく、**末尾F7をtrimして最後の1 byteを残す具体的なアルゴリズムまで一致**する。RCPFormat.txtは18h bytesとF7 paddingを説明するが、このleave-one-trailing-F7アルゴリズムまでは記載していない。
- 一方、ValleyBellは汎用helperを呼び出し、S-MU2000はUser SysEx parser内に短いloopと条件分岐を直接記述している。確認したdiffに同じ関数名・同じコード断片・長い制御構造の複製はない。
- TiMidity++の比較対象は別段階でF7終端を正規化しており、同じ目的を別の実装構造で実現する例がある。ただし、それはS-MU2000がValleyBellを参照しなかったことの証明にはならない。
- 暫定評価: **今回の3項目中、最も由来確認が必要な類似。アルゴリズム一致は明確だが、短く機能的な処理であり、これだけで著作権法上の派生物やGPLコードコピーとは確定できない。**

### 総合評価の更新

- E7とDD/DE/DFは、仕様・機能・算術結果の一致で説明できる要素が強く、今回確認したコード構造は異なる。
- RCP3 User SysEx trimは仕様書にない具体的アルゴリズム一致が残るため、BSD-3-Clause維持判断の未解決事項として優先度を上げる。
- 当時のChatGPT会話履歴がなく、入力資料・生成コード・手修正の経緯は再構成できない。したがって、このアルゴリズム一致が独立に導かれたのか、参照実装を見て生成・編集されたのかは公開履歴だけでは決められない。
- 現時点で、GPLコードの逐語的コピーまたは長い構造的移植を立証する新たな証拠は確認していない。一方、RCP3 trimの由来リスクは解消していない。
- 実施内容は公開ソース・diffの静的読解のみ。S-MU2000のソースコード変更、ビルド、テスト実行は行っていない。


## 2026-12-19 — RCP3 User SysEx F7 trimの由来を追加確認

### ValleyBell実装との直接比較

- 固定したValleyBell `rcp2mid.c`（commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01`）では、8個のUser SysEx slotそれぞれについて、18h byteのpayloadに `GetTrimmedLength(0x18, data, 0xF7, 0x01)` を適用する。
- 同helperは末尾からF7を走査して除き、trimが発生しleaveLastが真なら長さを1 byte戻す。
- S-MU2000のRCP3初回実装commit `9f90290347b96f7b5c02b96127b2fd6b12ffc436` は、同じく18h byteのpayloadに対して、末尾F7をwhile loopで除去し、元長より短くなった場合に1 byte戻す。
- したがって、**入出力の境界条件・結果は一致する**。この一致は確認済み事実であり、単に「F7 paddingがある」というだけの一致より具体的である。
- ただし、ValleyBell側は既存の汎用helperを呼び出し、S-MU2000側は2行のloop/conditionとしてinlineで書いている。helper本体のコードを逐語的にコピーしたものではなく、同じ識別子・コメント・長い制御構造も確認していない。

### 仕様から独立に導けるか

- ValleyBellの `RCPFormat.txt` は、G36/RCP3のUser SysEx slotを「18h bytesの名前＋18h bytesのSysEx data、先頭F0なし、F7でpadding」と明記している。
- MIDI SysExとして出力する場合は終端F7を保持する必要がある。したがって「末尾のpadding F7を除去し、終端として1 byteを残す」という結果は、仕様のpadding規則とSysEx終端要件から自然に導ける。
- S-MU2000の処理はこの短い要件を直接実装したものと説明可能である。アルゴリズムは短く、仕様上の表現選択肢も限られるため、現時点ではこの2行だけを著作権で保護されるコード表現の複製と評価する根拠は弱い。
- ただし、開発者が当時ValleyBell実装を参照したこと自体は既知であり、ChatGPTへの入力内容・生成結果・手修正履歴は欠落している。従って「独立に考案された」と歴史的事実として証明することはできない。
- 同じ機能を持つ別実装として、TiMidity++はUser SysExを含むF7終端処理を別段階・別構造で処理している。rcm2smfはRCP2側の構造が中心で、RCP3の同じslot trimを直接比較できる実装とは確認できなかった。これらは代替実装可能性の参考であり、S-MU2000の独立性を直接証明するものではない。

### 初回コミットにある参照コメントの意味

- S-MU2000初回RCP3 parser commitには、track_countが0の場合の18-track fallbackについて `legacy default used by the reference converter` というコメントがある。
- これは初回実装時にreference converterの挙動を知っていたことを示す。ただし、そのコメントが直接指しているのはtrack_count fallbackであり、F7 trim algorithmの由来を明示するコメントではない。
- よって、参照実装を見た可能性は認めるが、このコメントだけからF7 trimのコード流用を推認することはできない。

### この項目の暫定判定

- 事実: 同じ境界動作・同じ結果となる短いアルゴリズムが存在し、初回commitから含まれる。
- 反対方向の事実: RCPFormat.txtにF7 paddingが明記され、1個の終端F7を残す動作は仕様から自然に導ける。コード表現は異なり、コピーされた長い表現は見つかっていない。
- 判断: **このF7 trimだけを理由にGPL派生物またはBSDライセンス違反と判定するのは妥当でない。現状の証拠では、機能要件の独立実装として扱う方が合理的。**
- ただし、ChatGPTへの入力資料が不明である以上、生成過程の独立性は証明できない。これは来歴の不確実性として残す。
- これまでの調査全体でも、具体的な逐語コピーまたは長いコード構造の移植を示す証拠は、今回の確認範囲では見つかっていない。全ファイルの網羅的な法的判定が完了したという意味ではない。


## 2026-12-19 — src/rcp.cpp の残余処理と初期実装diffの追加照合

### 調査範囲
- 対象ブランチの現行 `src/rcp.cpp`（blob `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`、1691行）を読み、参照実装に言及する箇所を抽出した。
- 主にFC参照展開、F8/F9ループ、DD/DE/DF、0x90..0x98 SysEx処理、E1/E2、E5/E6、ノート終了表現、同一tickイベント順序、トラック出力経路を確認した。
- 固定比較対象はValleyBell/MidiConvertersの `rcp2mid.c`（commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01`）および同commitの `RCPFormat.txt`。
- 対象ブランチの機能追加commit diffも確認した。特に `67258717d1aeefd4068f8b65e7fa0fcac6d4bb6e`（User SysEx 90..97）、`f5cfdbd91036dcd1d6c0b263e6f53221f534c52e`（DD/DE/DF）、`3ed9ef3ab1657f2923b4219ee93257d94e6fbed1`（FC展開）、`7788e6fa63e7623843595cdc078d528ce54e2e56`（E1/E2）、`0491baa8cf8bbb9d0bc27474ebf7de5b3d00bb26`（未知SysEx byte処理）。

### User SysEx 90..97 — アルゴリズム対応の具体性を再評価
- ValleyBellの `ProcessRcpSysEx` はテンプレートを先頭から走査し、上位bitが立つbyteをswitchで分類する。80/81/82はp1/p2/channelに置換、83はchecksum初期化、84はchecksum値を挿入、F7は出力して終了する。通常の7-bit byteおよび置換後の値は出力しchecksumへ加算する。
- S-MU2000の90..97処理もテンプレートを先頭から走査し、同じtokenを同じ順序で分岐し、checksumを更新し、F7で終端する。switchではなくif/else列で書かれ、S-MU2000側はF0付加、route状態、7-bit検査、未知置換byteのエラー化などを組み込む。
- これは単に同じ出力結果というだけでなく、**走査・token分岐・checksum更新・F7終端の処理手順に具体的な対応がある**。従来ログの「token意味論は仕様書に記載される」という説明だけでは、アルゴリズム上の近さを十分に表現していなかったため、ここで評価を補正する。
- 一方、固定したRCPFormat.txtは90..97を98と同じ前処理にかけること、80..84の意味、F7終端を明記している。従って、この処理手順には仕様上の強い制約があり、同じ機能を実装すれば自然に似る部分がある。
- 初回実装commit `67258717...` のdiffにはS-MU2000側の短いinline実装が追加されているが、ValleyBellの関数名・コメント・switch本体・連続したコード断片の逐語コピーは確認できない。後続commit `0491baa8...` では未知のhigh-bit byteをValleyBellと同じくskipするよう変更されたが、そのdiffは短い条件分岐の変更であり、既存の共通仕様・挙動への追従とも説明できる。
- 暫定評価: **本ファイル内で比較的具体的なアルゴリズム対応の一つ。由来リスクは無視しない。ただし、仕様に明記されたtoken体系と処理順序の制約、短い実装、異なる構文・追加検証を踏まえると、現時点でGPLコード表現の複製と断定する根拠には達していない。**

### FC参照展開・F8/F9ループ
- ValleyBellのFC処理はファイルbyte offset、measure position table、parentPos、measureIDを使い、FC chainをたどる。RCP2ではp1/p2のbit配置からmeasure IDとrepeat offsetを分離している。
- S-MU2000の `expand_fc_repeats` は4-byte record vector上のindexで処理し、track header 0x2Cを差し引いてindex化し、visited indexで循環を検出し、step/output上限を設ける。FC target位置ちょうどのFCをtail-callとして扱い、targetより後のFCまたは参照範囲内FDで復帰する。
- 両実装はFC chain、参照先、FDでの復帰という挙動が対応する。ただし、内部状態・データ構造・エラー処理・境界検査は異なる。RCPFormat.txtもFC chainと「最後の参照先処理後に最初のFC直後へ戻る」仕様を明記している。
- S-MU2000の初回FC実装commit `3ed9ef3...` のdiffには、ValleyBellの関数本体と同じコード断片や長い構造の移植は確認できない。後続の `552da055...`、`3bfb37c...` 等はFC chain復帰・境界挙動の修正であり、Git履歴上も独自vector処理の反復修正として追える。
- FC offsetの細部は別途機能仕様・互換性上の検証対象である。ライセンス類似性の評価と機能バグ判定は混同しない。
- F8/F9も、ValleyBellの固定長loop配列・再生カーソル処理に対し、S-MU2000は事前pairing用stackと独立した展開stackを用いる。有限loopのみを扱い、無限loop等は保留する設計で、構造は異なる。
- 暫定評価: **仕様・挙動の対応はあるが、コード構造の移植を示す材料は弱い。**

### DD/DE/DF、E1/E2、E5/E6、ノート終了
- DD/DE/DFは同じRoland GS SysEx形式とchecksum結果を生成する。ValleyBellは6 byte配列 `gsParams` を使い、S-MU2000はdevice/model/addressの個別状態変数とvector初期化を使う。出力データ形式はRCPFormat.txtに記載され、今回のdiffでコード構造のコピーは見つからない。
- E1/E2は同じCC/Program Changeの組み合わせを出すが、MIDI bank selectの意味と順序に沿った短い変換である。S-MU2000側の初期実装commit後に参照互換性の修正が複数あり、最終コードは仕様・参照挙動を反映する一方、ValleyBellのswitch case断片をそのまま移植したものではない。
- E5は両者ともMIDIイベントを生成せず、p0時間を進める処理。E6は1-based route値を0-basedへ変換し、port/channelまたは無効routeを扱う。機能的対応は明確だが、S-MU2000はroute-changeイベントとして保持する別構造である。
- ノート終了をNote On velocity 0で出す点は同じ。ただし、MIDI上で広く使われる表現であり、短い規格上の選択肢である。S-MU2000はnote gate展開・route保持・tick順序管理を独自の中間イベント構造で実装する。
- 同一tickのNote Off/controller順序は、S-MU2000の複数の修正commitを経て現行のsource order維持に至る。ValleyBellの出力結果を比較対象にしていることはcommit履歴に現れるが、同じアルゴリズムのコード移植は確認できない。
- 暫定評価: **機能・出力結果の一致が中心。短い標準的変換または仕様で説明でき、今回の確認範囲に具体的なコード表現のコピーはない。**

### この追加確認による総合評価
- `src/rcp.cpp` の参照コメントがある領域を追加確認した。FC展開、ループ、GS SysEx、bank select、channel route、note termination等に参照挙動との対応があるが、主要な実装構造はvector/index、独自状態変数、検証・エラー処理を用いており、ValleyBellの長いコードブロックをそのまま移植した痕跡は見つからなかった。
- User SysEx 90..97は、前回までのログよりも具体的なアルゴリズム対応があると評価を補正する。ただし、対応するtoken・処理順序はRCPFormat.txtが明記しており、現在確認できるコードは短く構文も異なる。これだけでGPL派生物と断定するのは適切でない。
- 今回の確認でも、逐語的な長文コピー、同一の特徴的な関数本体、または大規模な制御構造移植は特定していない。もっとも、当時のChatGPT会話履歴がないため、生成時にどのコードを入力したか、出力をどう編集したかは分からず、独立生成の歴史的証明にはならない。
- 現時点の証拠評価は「BSD 3-Clause維持を妨げる具体的なコードコピーの立証はできていない。一方、参照実装を知った上で同じ処理を実装した領域があるため、由来の不確実性は残る」。ライセンス違反を認定する証拠は不足しているが、すべての由来を証明したという意味ではない。
- 今回はソース・仕様・Git diffの静的読解と本ログの追記のみ。ソースコード変更、ビルド、テスト実行は行っていない。


## 2026-12-19 — src/rcp3.cpp / RCP3.0 structural parser の追加照合

### 調査範囲
- 対象ブランチの `src/rcp3.cpp`（blob `728d7beffd423aca83833864e65017f6320e2513`、110行）と `src/rcp3.h`（blob `e2fa05bbd5bb98c550d5f09fb7d2a1ebd73f23a1`）を全行確認。
- RCP3.0 parserの初回実装commit `1f42eecc1d65ed5b222f5da5530f034182e981d5`、track length修正 `cc50c1e26ec74ffa8b82c46724dff20e6745f5e2`、User SysEx追加 `e160c5e43aa73b4ecd261ac8e18ce67729aa0d5f`、空User SysEx修正 `60e0652d2ed568f22975983b559a253fd59c0755` のdiffを確認。
- 比較対象はValleyBell/MidiConverters `rcp2mid.c` と `RCPFormat.txt` の固定commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01`。

### RCP3.0固定ヘッダー
- S-MU2000はsignature `COME ON MUSIC RECOMPOSER RCP3.0`、title 0x020、comment 0x0A0、track count 0x208、ticks/quarter 0x20A、tempo 0x20C、拍子・key・play biasを順に読み取る。
- ValleyBellも同じsignatureを認識し、RCP3.0 headerで同じoffsetからtitle/comment/track count/tick resolution/tempo/time signature/key/transpositionを読む。
- これらのoffset・field orderはRCPFormat.txtのG36 header表（0x020、0x0A0、0x208～0x211）に明記されている。データ形式を読む以上、同じ位置を読むことは仕様に拘束される。
- S-MU2000は `inspect_header` と `parse_header` を分け、null・短いheader・signature mismatch・fixed header不足・36超track countを明示的に拒否する。ValleyBellは `GetFileVer` と `Rcp2Mid` 内で判定し、後続の変換処理へ進む構成。関数構造・エラー処理は異なる。
- ここでは同じ仕様値・offsetの利用を確認したが、著作権上のコード表現の移植は確認できない。

### Track count 0 -> 18 の既定値
- ValleyBellはtrack countが0なら18に設定し、コメントで「early RCP files」の互換動作と説明する。
- S-MU2000も0なら18に設定し、コメントは `legacy default used by the reference converter` と明示している。
- この点は単なる仕様書のoffset一致ではなく、**参照コンバーターが採用する互換動作を意識的に合わせたもの**と確認できる。ただし、処理は1条件・1代入の短い既定値処理であり、コードの長い表現や特徴的な制御構造を移植したものではない。
- RCPFormat.txtの表は通常値を12hまたは24hと記載するが、0の場合の18既定値はValleyBellソース側の説明が明確な根拠となっている。
- 暫定評価: 動作上の依存・参照関係は明白。これ自体は短く機能的な互換ルールであり、コード表現の複製を示す強い根拠ではない。

### User SysEx slot（0xB18）とF7 trim
- RCPFormat.txtはG36 User SysExを0xB18から8個、各0x30 byte、各slotを0x18 byte name + 0x18 byte dataと定義し、dataはleading F0なし、F7 paddingと明記する。
- S-MU2000は `fixed_header_size=0x0C98`、User SysEx offset `0x0B18`、slot stride `0x30`、name/data各 `0x18` として読む。これらはRCPFormat.txtの値と一致し、仕様に直接対応する。
- ValleyBellもheader parse後に0x30*8をskipし、各slotのdata 0x18 byteに `GetTrimmedLength(0x18, data, 0xF7, 0x01)` を適用する。
- 今回、ValleyBellの `GetTrimmedLength` 本体も再確認した。同関数は末尾からtrimCharの連続を数え、trimが発生していてleaveLastがtrueなら1 byteを戻す。S-MU2000の `while (length > 0 && payload[length - 1] == 0xf7) --length;` の後に `if (length < 0x18) ++length;` を行う処理は、F7について同じ後方trim＋1 byte保持アルゴリズムである。
- したがって、ここは単なる「最終出力が同じ」だけではなく、**短いアルゴリズムの処理順序まで対応する**と明確化する。前回ログの説明を補足する。
- ただしValleyBellは汎用trim helperを呼び出し、S-MU2000はUser SysExの読み込み箇所に短いloopと条件をinline実装している。関数名・汎用helper本体・コメント・周辺の長いコードを複製したものではない。処理対象・trim byte・leave-oneの要件はRCP3 User SysExのpaddingとMIDI SysEx終端から自然に導かれる。
- 初回追加commit `e160c5e...` は `length > 0` の条件付きで末尾F7を除去し、`length > 0` の場合だけ1 byte戻す。後続 `60e0652...` で空データの場合も1 byte保持するよう修正した。これはS-MU2000側の境界条件を自ら修正した履歴として確認できる。
- 暫定評価: **今回確認したRCP3領域で最も明確なアルゴリズム対応の一つ。** 由来上の注意点として残す。ただし、短い汎用的な末尾trim処理であり、仕様と終端要件による制約が強い。現時点でGPLコードの保護される表現を複製したと断定する材料には達していない。

### RCP3 track header / sequence record
- RCPFormat.txtはG36 track headerを0x2E byte（4-byte length fieldを含む）と定義し、sequence eventを6 byte、FEをTrack Endと定義する。
- S-MU2000は4-byte little-endian lengthを読み、track_id/rhythm_mode/channel/key/tick_offset/mute/nameを読み取る。track header sizeは0x2E。sequence parserは6 byte単位でcode/p2/p0/p1を抽出しFEで終了する。
- ValleyBellのRCP3 track readerも4-byte little-endian lengthを読み、length field後の0x2A byte headerを読み飛ばし、6-byte eventを処理する。全体のtrack header sizeは同じ0x2Eとなる。
- 同じrecord幅、field順序、FE終端はRCPFormat.txtに明記される。S-MU2000の実装は `parse_track_header` / `parse_sequence` / `parse_tracks` に分割し、vectorへ構造化して保持する。ValleyBellはファイルoffsetを進めながら変換・事前解析を行う。
- S-MU2000はtrack lengthの下限・上限、header不足、sequence recordの途中切れ、FE欠落を検出する。ValleyBellは別の位置管理とEOF処理を持つ。今回、長いコード断片や同一の特徴的な分岐構造は見つからなかった。
- 暫定評価: フォーマット上の同一性は明白だが、実装表現のコピーを示す材料は弱い。

### 総合評価の更新
- RCP3 parserは、固定header offset・G36 track header・6-byte sequence recordを仕様書に沿って構造的に読む独立した小規模parserであり、ValleyBellの変換器のコード構造をそのまま移した証拠は今回確認できなかった。
- ただし、track_count 0 -> 18はValleyBellのlegacy互換動作を意識的に採用したことがコメントから明らかであり、User SysEx F7 trimも短いアルゴリズムの順序まで一致する。これらは「ValleyBellを参照していない」と説明できるものではない。参照した上で機能的な互換性を実装した事実として扱う。
- 現時点では、上記2点とも短い機能的処理であり、RCPFormat.txtとMIDI/RCPのデータ要件による制約が強く、GPLコードの保護される表現の複製と認定するには不十分と評価する。
- 当時のChatGPT会話履歴がないため、生成時の入力資料や生成コードの由来を証明できない点は引き続き残る。今回のdiff履歴はS-MU2000側の段階的な実装・境界修正を示すが、ChatGPTの生成過程そのものを証明するものではない。
- 今回はsource/specification/Git diffの静的読解と本LOG追記のみ。ソースコード変更、ビルド、テスト実行は行っていない。


## 2026-12-19 — RCP2 interface header and shared SMF/MIDI output files review

### Scope
- Reviewed current `src/rcp.h` (blob `796cc773bb117cc6c009d1fafb4a51b83bfc70e5`) in full.
- Reviewed current `src/midisend.cpp` (blob `3583331aa253e2ac571a3824e18ff08152859b2e`), `src/smf.cpp` (blob `242df2131e68cfb87ee7a7da3758ef0edb8e2678`), and `src/smf.h` (blob `5d50274d7c521c082aff1be254eaa861a5e2a44b`).
- Retrieved path-specific history for `src/rcp.h` on `feature/rcp2-parser-skeleton`; the visible history spans Oct 14–28, 2026 and shows incremental interface additions from the parser scaffold through timeline, channel-event, tempo, SysEx, and routing declarations.
- This was a static source/history review only. No source code was changed; no build or tests were run.

### `src/rcp.h` — reference comments versus copied implementation
- The header contains explicit reference-origin descriptions:
  - `extract_comment_data`: “based on ValleyBell/MidiConverters' RCP2 handler”.
  - `trim_comment_trailing_spaces`: “matching the referenced converter's trailing-ASCII-space trim”.
  - F5 and E7 declarations: “based on ValleyBell/MidiConverters' RCP2 handler”.
  - Tempo helper: formula matching ValleyBell's `Tempo2Mid`.
  - Note transposition and route comments describe reference-compatible interpretation/behavior.
- These comments are evidence that the developer consciously documented reference-derived behavior. They should not be represented as a claim that ValleyBell was never consulted.
- The file is an interface/declaration header: structs, enums, function prototypes, parameter descriptions, and behavior comments. The reviewed header does not contain ValleyBell's corresponding function bodies or a copied block of executable implementation.
- The header's incremental path history is consistent with the RCP2 parser being expanded in stages from Oct 14 onward. The path history is useful for chronology but cannot establish what prompts or source excerpts were provided to ChatGPT.
- Assessment: the explicit reference comments increase confidence that certain behaviors were deliberately matched to the reference converter, but do not by themselves establish copying of GPL-protected code expression.

### `src/midisend.cpp`, `src/smf.cpp`, and `src/smf.h`
- `midisend.cpp` is a Windows MIDI-output utility. It loads an SMF through the project's `smf` API, schedules events by elapsed time, sends SysEx with the Windows long-message API, and sends channel messages with short-message calls.
- `smf.cpp` parses standard MIDI files: MThd/MTrk chunks, variable-length quantities, running status, meta events, tempo/signature metadata, SysEx, channel messages, and event-time conversion. It also implements track-name/port interpretation and state chasing.
- `smf.h` declares the generic SMF event and metadata interfaces and the port-mapping helpers.
- The reviewed code is concerned with standard MIDI file playback/output rather than RCP file parsing. In these files, no ValleyBell/MidiConverters attribution, RCP2-specific conversion helper, or distinctive code correspondence to the reviewed `rcp2mid.c` sections was identified.
- These files were reviewed for scope and obvious reference linkage; this does not constitute a byte-for-byte or exhaustive whole-repository similarity scan.

### Updated assessment
- The new review did not identify a new concrete code-copy indicator.
- The clearest known reference relationships remain the previously logged short algorithm/compatibility correspondences: RCP3 track-count fallback, RCP3 User SysEx F7 trimming, and RCP2 User SysEx token processing. `rcp.h` now confirms that the project explicitly described several RCP2 behaviors as reference-based; that is evidence of behavioral reference, not proof of GPL code transplantation.
- On the source and history examined so far, there is still no identified verbatim substantial block or long distinctive control-flow structure copied from ValleyBell. The evidence therefore continues to support the practical conclusion that maintaining BSD-3-Clause is reasonable; the record does not establish a GPL-derived work or a demonstrated BSD licensing violation.
- This is not proof of complete independent provenance or a guarantee about every file. The missing ChatGPT conversation history remains a genuine provenance gap, and only the reviewed scope can be assessed.


## 2026-12-19 — RCP implementation inventory and adjacent conversion-layer scope check

### Scope
- Enumerated all files in the target branch's `src/` directory.
- Confirmed the RCP-specific source/header set is `src/rcp.cpp`, `src/rcp.h`, `src/rcp3.cpp`, and `src/rcp3.h`.
- Re-fetched current `src/rcp.cpp` (blob `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`) and `src/rcp3.cpp` (blob `728d7beffd423aca83833864e65017f6320e2513`) as a consistency check against prior logged comparisons.
- Reviewed `src/m2a.cpp` (blob `d5cc6baae7923571881fbced9cf331ca522a4f7c`) and `src/m2a.h` (blob `36dddac5139de9f5273df5bf5fa3b38ff918ab2d`).
- Static review only. No source changes, build, or tests.

### RCP source inventory
- The RCP-specific implementation is confined to the four files listed above; no separate `rcp2.cpp`, RCP converter module, or additional RCP parser source was present in the enumerated `src/` directory.
- Prior entries already document direct review of the RCP2 parser/conversion implementation in `rcp.cpp`, its declarations and reference comments in `rcp.h`, and the RCP3 parser in `rcp3.cpp` / `rcp3.h`.
- The RCP2 file includes the parser, event interpretation, timeline expansion, loop/repeat expansion, note-gate handling, route mapping, tempo conversion, and MIDI event encoding layers. The prior comparison notes cover the reference-sensitive portions found during the full-file review, including SysEx, FC/FD, F5/F6/E7, GS parameters, note handling, and event ordering.
- The RCP3 implementation remains a structural parser; its header offsets, track layout, event record sizes, track-count fallback, and User SysEx F7 treatment are already separately recorded above.

### Adjacent `m2a` module
- `m2a.cpp` parses RIFF-based MU2000 sampling data, including LIST/wave chunks, PCM data, wsmp loop metadata, and sample names.
- `m2a.h` documents the M2A/RIFF sampling layout and exposes wave parsing/PCM conversion interfaces.
- This module does not implement RCP parsing or RCP-to-MIDI event conversion. No ValleyBell/MidiConverters or `rcp2mid.c` reference was identified in the reviewed files.
- It is therefore outside the relevant RCP licensing-comparison scope, rather than an unreviewed RCP implementation component.

### Scope conclusion
- The inventory did not reveal another RCP-specific source file that would materially change the previously recorded comparison scope.
- No new concrete code-copy indicator was identified in this pass.
- The existing assessment remains unchanged: reviewed RCP implementation shows deliberate reference-based behavior and several short algorithmic correspondences, but no identified verbatim substantial block or long distinctive control-flow transplant from ValleyBell. The available evidence continues to support BSD-3-Clause maintenance as a reasonable conclusion, without establishing complete independent provenance or providing a legal guarantee.


## 2026-12-19 — Initial RCP2 implementation diffs compared against ValleyBell

### Scope and method
- Inspected the initial target-branch implementation diffs for:
  - F6 comment collector: `3ecc743f883c097f9e6ff7469b83e7e244c5e2fb`
  - F5 key-signature decoder: `6f336595b89f128fe5c8aff9b8a36fc48bdf802b`
  - E7 tempo helper: `44414a4d72d3a7b305f84ac162e078a3227df0ea`
  - RCP2 User SysEx 90..97: `67258717d1aeefd4068f8b65e7fa0fcac6d4bb6e`
  - FC repeat expansion: `3ed9ef3ab1657f2923b4219ee93257d94e6fbed1`
  - Unknown high-bit User SysEx token handling follow-up: `0491baa8cf8bbb9d0bc27474ebf7de5b3d00bb26`
- Compared against ValleyBell/MidiConverters `rcp2mid.c` at fixed commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01`, blob `09f84edd986cbb9765230d63e54af1906a79ade7`.
- Static diff/source comparison only. No source changes, build, or tests.

### 0x90..0x97 User SysEx — strongest procedural correspondence
- ValleyBell dispatches 0x90..0x97 to generic `ProcessRcpSysEx()`. That helper scans the template and handles:
  - 0x80 -> parameter 1
  - 0x81 -> parameter 2
  - 0x82 -> MIDI channel
  - 0x83 -> checksum reset
  - 0x84 -> Roland checksum byte
  - F7 -> append terminator and stop
  - ordinary 7-bit bytes -> append and add to checksum
- S-MU2000's initial 0x90..0x97 implementation in commit `6725871...` scans the selected slot inline and handles the same token meanings in the same general order. It likewise updates the checksum for ordinary data and stops on F7.
- This is a clear procedural/algorithmic correspondence, not merely a shared output result. It should remain explicitly identified as one of the closest correspondences in the project.
- Differences observed:
  - ValleyBell uses a reusable generic helper with a switch statement and caller-owned output buffer.
  - S-MU2000 implements the scan inline with if/else branches and a per-event vector.
  - S-MU2000 adds missing-template checks, parameter 7-bit checks, template-length checks, route-enabled gating, and an explicit error for unknown high-bit template tokens in its initial implementation.
  - ValleyBell warns and skips unknown high-bit tokens; S-MU2000's later commit `0491baa...` changes this case to skip them too. This is a deliberate compatibility adjustment, but the change is a short branch behavior rather than transplantation of the helper.
  - S-MU2000 appends F0 in the later MIDI-encoding stage and ensures a final F7 if the template did not end; ValleyBell's caller writes the SysEx event and similarly appends F7 when needed.
- `RCPFormat.txt` documents the 0x80..0x84 substitutions, checksum behavior, and F7 termination. This provides a functional specification explaining why independent implementations must perform substantially the same operations.
- Assessment: retain as a meaningful residual provenance concern because of the detailed processing-order match. However, the compared source shows a different implementation structure and no copied function body, identifier, or long distinctive code block. The evidence does not currently establish copying of GPL-protected code expression.

### F6 comment collector
- Initial S-MU2000 implementation validates that the start record is F6, verifies an FE exists, then collects p1/p2 from the initial F6 and following F7 records.
- ValleyBell instead uses its generic multi-command size/read helpers over the raw file buffer.
- The record continuation semantics are format-defined; the implementations use different data access and validation structures.
- No matching helper body or distinctive long code sequence was found in the initial diff.

### F5 key signature and E7 tempo
- F5 initial implementation extracts the low three-bit accidental count, uses bit 3 for flat/sharp sign, and bit 4 for minor/major; it also treats the command's p0 as key data rather than delay.
- ValleyBell's `RcpKeySig2Mid` performs the same short mapping. The RCP format documentation specifies these bits, so the match is strongly constrained by the file format. No distinctive copied block was found.
- E7 initial helper uses the same integer tempo formula as ValleyBell's `Tempo2Mid`: `60000000 * 64 / (BPM * scale)`. The formula is a short arithmetic rule; S-MU2000 adds zero-input rejection. The initial S-MU2000 code used a 32-bit numerator, which is sufficient for the fixed numerator 3,840,000,000; the later implementation uses a 64-bit numerator. No copied helper structure was found.

### FC repeat expansion
- Initial S-MU2000 `expand_fc_repeats` uses sequence-vector indices, an explicit return position, a target index, a visited-FC list, and record/step limits.
- ValleyBell's FC handling uses raw file offsets, `parentPos`, `inPos`, and a measure-position lookup/chain traversal.
- Both implement the format's FC/FD repeat behavior, but the control-flow and state representation differ materially. The RCP format documentation describes the FC reference/return behavior.
- No long distinctive control-flow transplant was found in the compared initial diff.

### Updated assessment
- This pass strengthens the documentation that 0x90..0x97 User SysEx processing is algorithmically close to ValleyBell's helper. It should not be described as having no meaningful similarity.
- The functional specification explains the token meanings and required processing. The S-MU2000 implementation is inline and structurally different, with additional validation and a separate output pipeline.
- F6, F5, E7, and FC initial diffs did not reveal a substantial copied code block or long distinctive control-flow structure.
- Overall conclusion remains unchanged: the reviewed evidence does not establish a GPL-derived code copy or a demonstrated BSD-3-Clause licensing violation. Maintaining BSD-3-Clause remains a reasonable practical assessment, while the 0x90..0x97 algorithm correspondence and missing ChatGPT generation history remain disclosed residual uncertainties.


## 2026-12-19 — Trailing-space trimming and note-transposition provenance

### Compared target-branch initial diffs
- S-MU2000 trailing-space helper: `80122ab0add598666b552e26ba9004d605c04eb4` (2026-10-15).
- S-MU2000 note-transposition helper: `eadc09f4fe6e34c2eca9e3720f1a3df7c7873f76` (2026-10-21).
- S-MU2000 timeline integration: `fa5c5669eef066f7124c93ffc53393a7fa0ebcef` (2026-10-21).
- ValleyBell reference: `a73c748960d57bd194fb64931ce07d2c1fa1bd01`, blob `09f84edd986cbb9765230d63e54af1906a79ade7`.
- ValleyBell global-transposition history: `8fb515840f400694596d766d30755b0d8d197f4d` (2022-03-20).
- Static source/diff comparison only; no source edits, builds, or tests.

### Trailing comment-space trimming
- S-MU2000's first implementation is a short loop that removes trailing 0x20 bytes from a vector using `pop_back()`.
- ValleyBell uses generic `GetTrimmedLength(dataLen, data, trimChar, leaveLast)`, scanning backward and returning a length; its comment path calls it with space and `leaveLast=0`.
- Both perform the same elementary operation, but the S-MU2000 helper has a narrower interface and mutates its vector, while ValleyBell's helper is generic and non-mutating.
- This is a low-complexity, commonplace string operation. No distinctive multi-line expression or broader copied structure was found.

### Note transposition — explicit and meaningful algorithmic correspondence
- ValleyBell commit `8fb5158...` documents the track header's 7-bit signed semitone offset, the global PlayBIAS offset, and the special high-bit rhythm-track case. Its implementation:
  - ignores transposition when track byte bit 7 is set;
  - sign-extends the track's 7-bit value (bit 6 is the sign bit);
  - adds the signed global PlayBIAS value;
  - wraps the resulting note to 7 bits when emitting a note.
- S-MU2000 commit `eadc09f...` independently expresses the same rules:
  - bit 7 on the track value disables both offsets;
  - bit 6 controls sign extension of the track value;
  - the document-level byte is interpreted as signed 8-bit;
  - track and document offsets are added;
  - the note is wrapped into the 0..127 range.
- The later S-MU2000 timeline integration applies this helper to each note event.
- The mapping and behavior correspond closely and are explicitly described in S-MU2000's current code as reference-compatible. This should be recorded as a direct reference-derived algorithmic correspondence, not characterized as unrelated coincidence.
- The implementation expression is nevertheless short and differs in representation: S-MU2000 separates a checked helper from timeline application, uses explicit signed conversion and modulo normalization, and reports invalid source note values; ValleyBell keeps the track offset state in its track-conversion function and applies wrapping in note conversion.
- ValleyBell's public commit history shows the global-transposition interpretation being added to its own converter in 2022. That establishes the behavior in the fixed reference source, but does not establish that S-MU2000 copied its source text. S-MU2000's RCP format documentation and reference-converter comparison remain relevant functional/technical sources.
- Assessment: this is a stronger and more explicit behavioral correspondence than the trailing-space helper. It is still a compact format-specific arithmetic rule, and the reviewed diff does not show a copied function body, long code block, or distinctive surrounding control flow. It increases the documented reference-dependence but does not by itself establish copying of GPL-protected expression.

### Note termination representation
- S-MU2000 emits Note On with velocity zero for note termination, matching ValleyBell's output.
- This is a widely used MIDI representation for Note Off and is not a distinctive implementation expression. It is not treated as evidence of code copying.

### Updated licensing assessment
- The review now records three notable forms of reference correspondence separately:
  1. RCP2 User SysEx 0x90..0x97 token-processing sequence (previous entry).
  2. Track/global note-transposition semantics and arithmetic.
  3. RCP3 User SysEx trailing-F7 trim behavior (previous entry).
- The newly reviewed trailing-space trim and Note On/zero-velocity representation do not add meaningful code-expression evidence.
- The note-transposition match is explicit and should not be minimized, but the reviewed initial diff remains a short independently structured helper implementing the reference-described behavior.
- Overall assessment remains: no GPL-derived code copy has been demonstrated in the reviewed source/diffs; BSD-3-Clause maintenance remains a reasonable practical position, not a legal guarantee. Missing original ChatGPT conversation history remains an unresolved provenance limitation.


## 2026-12-19 — GS SysEx, bank/program commands, routing, and note-gate reference correspondence

### Scope
Compared the first target-branch diffs and relevant follow-up diffs for:
- GS parameter commands DD/DE/DF: `f5cfdbd91036dcd1d6c0b263e6f53221f534c52e`
- E1/E2 bank/program commands: `7788e6fa63e7623843595cdc078d528ce54e2e56`, followed by reference-alignment fix `b41cde8e577fb19edbcced9f6f7a00cc7cbd05bc`
- E6 route switching: `85a3c65f5ad644bcf88a84891ebddf25605f0338`
- Note gate / running-note expansion: `0a4d13239484e9e95ceb767aed7c86c78947e527`
- Note-off MIDI encoding reference adjustment: `dbcb413f1639826aa32fbad5cf241f9a12337470`, later corrected in `744a181bcff222c2ca813dd9dcda0b0b0422fff8`
- ValleyBell comparison source: `rcp2mid.c` at `a73c748960d57bd194fb64931ce07d2c1fa1bd01`, blob `09f84edd986cbb9765230d63e54af1906a79ade7`.
Static comparison only; no source edits, builds, or tests.

### DD/DE/DF — GS parameter SysEx
- ValleyBell keeps six GS state bytes in `gsParams[6]`: device, model, address high/low, and parameter bytes.
- DD updates the address pair; DF updates device/model; DE updates the parameter pair and emits Roland DT1 SysEx:
  `F0 41 device model 12 addressHi addressLo data1 data2 checksum F7`.
- ValleyBell computes checksum by summing the four address/data bytes, then taking the Roland 7-bit complement.
- S-MU2000's first implementation uses six separate scalar state variables, updates the same fields for DD/DF/DE, builds the same SysEx byte sequence, and calculates the same checksum from address high/low and p1/p2.
- The functional state machine and output sequence are therefore closely aligned with ValleyBell. This is an explicit reference-derived behavior and should not be described as an unrelated coincidence.
- The expression and organization differ: scalar state rather than an array, a direct four-term sum rather than a loop that copies four bytes while accumulating, an event object/vector rather than immediate writes to a MIDI file, and explicit 7-bit and tick-overflow validation.
- No long copied helper body or distinctive copied surrounding control flow was found. The checksum formula and Roland message layout are protocol-constrained operations.
- Assessment: meaningful procedural correspondence; not, on the reviewed evidence, proof of copying protected source expression.

### E1/E2 — bank and program selection
- The first S-MU2000 implementation in `7788e6f...` did not match ValleyBell's mapping: it treated E1/E2 as a common bank-MSB operation and emitted additional events for E2.
- Follow-up `b41cde8...` explicitly corrected the behavior to match the reference converter: E1 emits XG bank select CC32 using p2 and Program Change p1; E2 emits GS bank select CC0 using p2 and Program Change p1.
- The final mapping is reference-derived, but the history shows an initial incorrect interpretation followed by a behavior correction, rather than a copied initial code block.
- The emitted MIDI events are standard MIDI message constructions and the implementation uses S-MU2000's intermediate timeline objects and validation.

### E6 — dynamic MIDI routing
- ValleyBell subtracts one from the encoded route value, splits the result into port and channel, and handles the invalid/dummy route using converter-specific behavior.
- S-MU2000 also converts the one-based route value to zero-based, splits port/channel, and stores a route-change event. It applies that state later in the timeline-to-MIDI adapter.
- The route arithmetic is a short format-specific mapping. The larger implementation structures differ: ValleyBell mutates its current MIDI output state while traversing the file; S-MU2000 represents route changes as timeline events and updates an active mapping during later serialization.
- The route mapping is reference-compatible behavior, but no copied block or matching long control-flow structure was found.

### Note gate / running-note behavior
- ValleyBell checks running notes before each note, compares the incoming transposed pitch against active notes, updates the existing note's remaining end time on a same-pitch re-trigger, suppresses a new Note On in that case, and does not emit a note for duration zero.
- S-MU2000's initial `expand_note_gates` follows the same essential behavior: it expires ended entries, finds an active entry by pitch, moves its pending note-off event to the new end tick, suppresses the duplicate note, and skips a new note when duration is zero.
- This is a relatively detailed behavioral correspondence and is stronger than a simple MIDI convention match. The reference behavior is also documented in the RCP2 research/handoff material as a compatibility requirement.
- The code structures differ: ValleyBell uses global/static running-note state and a MIDI-delay callback/helper API; S-MU2000 uses a local vector of records containing pitch, output note-off index, and end tick, then stable-sorts generated timeline events.
- No verbatim helper body or distinctive long expression was identified in the reviewed initial diff. The same-pitch extension rule is a specific behavior that an independently implemented compatible converter must reproduce.
- Assessment: record as a meaningful reference-derived algorithmic correspondence; do not classify as evidence of code copying without expression-level evidence.

### Note-off encoding
- S-MU2000 initially selected conventional MIDI Note Off status, then changed to Note On with velocity zero in a commit explicitly titled “Match reference MIDI note-off encoding”; a later commit retained that result.
- Note On with zero velocity is a standard MIDI-compatible way to express note termination. Matching ValleyBell's choice is not, by itself, evidence of copying code expression.
- This is a deliberate compatibility choice, not an independent design coincidence.

### Updated assessment
- The review now identifies further reference-derived behaviors beyond User SysEx and transposition:
  1. DD/DE/DF GS state and Roland SysEx assembly.
  2. E1/E2 bank/program mapping.
  3. E6 route decoding.
  4. Same-pitch running-note extension and duration-zero suppression.
  5. Note termination encoded as Note On with zero velocity.
- These findings mean the implementation is behaviorally/reference-compatible in multiple places. The investigation should not claim that ValleyBell was only a superficial or incidental reference.
- At the same time, the reviewed diffs show S-MU2000's own intermediate-event architecture, scalar/vector state representations, validation paths, and separate serialization stages. The reviewed comparisons have not identified verbatim substantial blocks or long distinctive control-flow transplants.
- The strongest residual concerns remain the detailed SysEx token processing, same-pitch running-note behavior, and GS SysEx construction. They are specific behavioral correspondences, but no demonstrated GPL code-expression copy has been found in this pass.
- Overall practical assessment remains that BSD-3-Clause maintenance is reasonable on the reviewed evidence, not guaranteed. The unavailable ChatGPT conversation history prevents reconstruction of prompts, source excerpts, generated output, and subsequent manual edits.


## 2026-12-19 — MIDI channel command mapping and same-tick ordering follow-up

### Scope
Reviewed the initial and follow-up commits for ordinary MIDI channel commands, aliases, E5, track-header routing, and same-tick event ordering:
- EB/EC/EE decoder: `c4fd8de43040cbff2d6bd74b7eb08c7420384a72`
- D0/D2/D3 aliases: `002c796f6099dad901c9b52e29b70ce79827d8fe`
- EA/ED aftertouch: `a17d2aac156d341c9f24cb00705d0f93169c3189`
- E5 Key Scan: `b7de7999e7c79495638421121c7894d5d65ae036`
- track-header MIDI mapping: `27b583a981b1f2f474c5b5cebc05d197c495748e`
- note-gate implementation: `0a4d13239484e9e95ceb767aed7c86c78947e527`
- same-tick ordering iterations: `6a282050ea434e61549be83cf5ab44eed509fef7`, `2e21b522e1cf26cfe64818e5cb413b2ef0a1b3d0`, `caae7f0835fbb355f8b13665c2887509f9d5f880`, `478360780f8a6cb411cfb465cbb070ceefcfa226`, `d0761a04521bda02b8db3dfac8310edfb4c0e3f7`.
- Reference comparison: ValleyBell `rcp2mid.c` at `a73c748960d57bd194fb64931ce07d2c1fa1bd01`.
Static history/diff review only; no source edits, builds, or tests.

### Ordinary MIDI channel commands and aliases
- S-MU2000 maps RCP EB to Control Change, EC to Program Change, EE to Pitch Bend, EA to Channel Aftertouch, and ED to Polyphonic Aftertouch. The D0/D2/D3 aliases are mapped to the corresponding Pitch Bend/Control Change/Program Change event kinds.
- ValleyBell emits the same standard MIDI message families for these RCP commands.
- S-MU2000's decoder is a compact series of field copies and range checks; the MIDI status-byte construction is in a separate encoder. ValleyBell writes MIDI events directly during its file traversal.
- These are straightforward protocol mappings to standard MIDI message types. The fact that both converters produce the same MIDI messages is expected from the input command semantics and MIDI standard; no distinctive code expression or substantial shared block was identified.
- S-MU2000 adds explicit 7-bit validation and rejects unsupported special EC instrument values rather than silently treating them as ordinary Program Change. This is an implementation-specific safety/compatibility choice.

### E5 Key Scan
- ValleyBell treats E5 as a non-emitting command, while allowing its delay to advance the track clock.
- S-MU2000's later E5 handling does the same and documents the reference behavior.
- This is a short semantic rule with a straightforward implementation; no code-copy indicator was found.

### Track-header routing
- ValleyBell splits the track's MIDI route byte into port/device and channel and suppresses dummy/unrouted tracks.
- S-MU2000 implements the same bit/nibble interpretation, but expresses it as a separate mapping stage and later applies the mapping while encoding timeline events.
- This is a format-defined route interpretation and a compact mapping rule. The different architecture and explicit mapping structure do not suggest a copied function body.

### Same-tick ordering: important reference dependence
- The initial note-gate implementation added generated Note Off events and stable-sorted by tick. Follow-up commits then changed how same-tick Note Off, Note On, and controller events are ordered.
- Commit `6a28205...` explicitly attempted to match the reference converter's controller / Note Off / Note On ordering. Commit `2e21b52...` reverted an overbroad reordering after it disturbed unrelated event types.
- Commit `caae7f0...` tried prioritizing expired Note Offs relative to controllers; commit `4783607...` removed that fixed priority and restored source order, with a comment explaining that the reference's delay-processing behavior can emit a controller before a gate Note Off when expiration is reached later in delay processing.
- The final reviewed change `d0761a0...` further preserves explicit source Note Off ordering when a duration-zero same-pitch event moves an existing generated Note Off.
- This history shows deliberate behavioral comparison against ValleyBell and several iterations to reproduce edge-case ordering. It is a concrete form of reference dependence and must not be minimized.
- However, the reviewed changes are S-MU2000-specific ordering logic over its own intermediate event vector, including stable sorting, selective event repositioning, and index maintenance. The diffs do not show a copied ValleyBell helper body or a long copied code sequence.
- Assessment: strong evidence of reference-informed behavior and compatibility work, but not by itself evidence that GPL-licensed source expression was copied.

### Updated assessment
- The newly reviewed MIDI command conversions, aliases, E5 delay handling, and route mapping do not add meaningful evidence of source-code copying; they are compact mappings constrained by RCP/MIDI semantics.
- Same-tick note/controller ordering is a more substantial reference-derived behavior. Its commit history explicitly records repeated comparison and correction against the reference converter. It should remain in the list of significant reference correspondences alongside User SysEx processing, running-note extension, GS SysEx construction, and note transposition.
- Across the reviewed changes, S-MU2000 continues to use its own intermediate timeline/event architecture and validation model. No verbatim substantial code block or long distinctive control-flow transplant has been identified in this pass.
- Overall practical assessment remains unchanged: BSD-3-Clause maintenance is reasonable based on the reviewed evidence, but this is not a legal guarantee or proof of complete independent provenance. Missing ChatGPT conversation history remains an unresolved limitation.


## 2026-12-19 — Detailed running-note helper comparison

### Additional source-level comparison
The earlier running-note review compared the RCP event-handling call site in ValleyBell's `rcp2mid.c`. This follow-up also inspected the shared helper implementation in ValleyBell's `midi_utils.h` at the same reference commit.

- ValleyBell's `RUN_NOTE` state stores MIDI channel, note, Note Off velocity, and remaining duration.
- `AddRunningNote` appends a record to a bounded array.
- `CheckRunningNotes` processes the requested delay in chunks: it finds the nearest expiration, advances all remaining durations by that amount, reduces the pending delay, emits each expired Note Off, removes expired entries, and continues while another expiration falls within the delay window.
- ValleyBell's RCP caller checks running notes before extending a same-pitch note, then updates the existing note's remaining length instead of adding a second Note On. The matching is by MIDI channel and note.

S-MU2000's current `expand_note_gates` uses a different representation and processing model:
- It stores pitch, a route tuple (channel, port, enabled), generated Note Off vector index, and absolute end tick.
- It expires entries by comparing absolute end ticks with the next note's tick.
- It updates or relocates a generated Note Off event in its intermediate event vector instead of decrementing remaining durations through a MIDI delay callback.
- It preserves the route active at Note On, so a later E6 route change does not redirect that Note Off.
- Its generated events are stable-sorted by absolute tick and later merged/serialized through S-MU2000's own pipeline.

### Assessment
- The high-level behavior (same route/channel and pitch re-trigger extends the existing gate rather than creating a second Note On) is directly aligned with ValleyBell and is a substantial reference-derived behavior.
- The underlying helper algorithm and code expression differ materially: bounded array + remaining-duration countdown + delay callback + immediate MIDI writes in ValleyBell, versus vector + absolute end ticks + event-index updates + later timeline serialization in S-MU2000.
- S-MU2000's route tuple and preservation of the original route across E6 are additional behavior integrated with its own event model.
- This is stronger evidence of algorithmic/behavioral derivation than a simple standard MIDI mapping, but the source comparison still does not show copied helper code, copied data structure, or a long distinctive control-flow sequence.
- The distinction should be retained: reference-derived behavior is established; GPL-protected code-expression copying is not established by this comparison.

### Licensing conclusion
No change to the current practical conclusion. BSD-3-Clause maintenance remains reasonable on the reviewed evidence, with a clear record that the running-note behavior was intentionally matched to ValleyBell. This does not certify legal safety or reconstruct the unavailable ChatGPT generation/edit history.


## 2026-12-19 — F8/F9 and FC/FD loop-expansion implementation comparison

### Sources and implementation history
Compared ValleyBell's `rcp2mid.c` at `a73c748960d57bd194fb64931ce07d2c1fa1bd01` with S-MU2000's current `src/rcp.cpp` and the relevant implementation commits:
- S-MU2000 F8/F9 counted-loop expansion: `5ed603c220a131ad0fa2e39db308e668ec3a55ec` (2026-10-24).
- S-MU2000 FC repeat expansion: `3ed9ef3ab1657f2923b4219ee93257d94e6fbed1` (2026-10-24).
- Later F8/F9 continuation-record handling: `92b6d49cc013c224e19c49fca1b6d0e995da0dd5`.
- Later support for unclosed F9 track-level loop markers: `5ed603...` was subsequently refined in the current implementation; current code pre-pairs finite F9/F8 markers before expansion.

### F8/F9 counted loops
ValleyBell handles F8/F9 directly in the main `RcpTrk2MidTrk` record-processing switch:
- Uses fixed arrays `loopPPos[8]`, `loopPos[8]`, and `loopCnt[8]`, with `loopIdx` as nesting depth.
- F9 saves the current input position and parent position; F8 decrements nesting, increments the loop counter, and rewinds `inPos` when another pass is required.
- A count of zero or at least `0x7F` is treated as an infinite-loop form, bounded in practice by `trkInf->loopTimes`; this is integrated with pre-parsed track-loop metadata and MIDI loop markers.
- The same converter also supports loop-related options and track-level loop behavior.

S-MU2000's first counted-loop implementation in `5ed603...` is structurally different:
- It defines a `counted_loop_frame` with start index, total passes, and completed passes.
- It uses a dynamically sized stack and a separate pass over a vector of already-parsed sequence records.
- It writes an expanded record vector and then runs timeline conversion on that result; it does not rewind the parser's byte input position or emit MIDI while interpreting the loop.
- It explicitly rejects zero and >= `0x7F` counts as unresolved/infinite cases instead of adopting ValleyBell's track-loop policy.
- Later changes address RCP-specific unmatched F9 markers and keep F7 continuation records attached to their owning commands across expansion.

The two implementations necessarily share the loop's nesting/count semantics, but the data structures, state transitions, execution stage, output model, and supported infinite-loop policy differ. The S-MU implementation does not reproduce ValleyBell's fixed arrays or integrated MIDI-writing control flow.

### FC/FD measure repeats
ValleyBell handles FC/FD during both preparse and track conversion:
- Maintains a byte-oriented `inPos`, `parentPos`, and a `measurePos` table.
- Resolves the encoded measure/offset, follows consecutive FC references in a `do/while` chain, and returns to the saved parent position at FD.
- The RCP2 offset expression masks the low two bits of P1 when forming the byte offset; the main converter also uses the encoded measure ID and has format-version-specific record sizes.

S-MU2000's `expand_fc_repeats` was added as a separate sequence-vector transformation in `3ed9ef...`:
- Uses record indices (`pc`, `return_pc`, `target_index`) rather than file cursor/parent byte offsets.
- Resolves a target against the 44-byte track header and 4-byte sequence-record alignment, with bounds checks.
- Tracks visited FC indices to reject cycles and imposes explicit step/output-record budgets.
- Emits an expanded sequence for the later F8/F9 pass and timeline conversion.
- Its comments explicitly describe the intended compatibility behavior for FC chains and FD return handling; this is evidence of intentional behavioral reference, not evidence by itself of copied source expression.

### Distinction and residual issue
The FC and F8/F9 features are not independent inventions: their intended behavior was deliberately matched to the reference converter. The code-level comparison nevertheless shows separate implementations with different state representation and execution architecture; no substantial verbatim block, matching helper body, or distinctive long control-flow transplant was identified in these loop handlers.

A separate functional discrepancy remains worth tracking, not as a licensing indicator: ValleyBell masks P1's low two bits in the RCP2 FC byte-offset calculation, while S-MU2000's current `resolve_target` combines the full P1 byte with P2. This may produce different behavior for FC records with nonzero low P1 bits; it has not been tested here and no source change was made.

### Licensing assessment
This pass adds clear evidence of reference-derived loop semantics, especially FC chain/FD return behavior and counted-loop handling. It does not establish copying of GPL-protected code expression. No change to the practical conclusion: BSD-3-Clause maintenance remains reasonable on the reviewed evidence, while the unavailable ChatGPT prompt/output/edit history and the intentional behavioral correspondence remain provenance limitations. This is not a legal guarantee or a certification of complete independent provenance.


## 2026-12-21 — Note Gate provenance update and Git-history correction

### Correction to the earlier initial-commit attribution
The earlier note that treated 8ac4292698338f29a6629f4d4c9a8e1480eaf56f as the initial RCP2 commit for the current parser branch was incorrect. That commit has parent d474b279dd750dbf5ca4377dadbfa4400ea15205 and belongs to a divergent history. The current feature/rcp2-parser-skeleton lineage instead begins with 2286dca655dcebaceddbc8f1562adbfa14d9c833 (2026-10-14 12:11:25 UTC). Commit 0a4d132 is in the current branch ancestry.

### Note Gate first introduction
- 0a4d13239484e9e95ceb767aed7c86c78947e527 — 2026-10-22 11:46:46 UTC, feat: expand RCP2 note gates to note-off events.
- Parent: 9b4769d099083b871aaed1f24114f4bbac330774; parent src/rcp.cpp does not contain expand_note_gates().
- The commit adds expand_note_gates(), the note_off timeline kind, the integration point, and synthetic tests.
- The commit's FACTS.md/LOG.md changes explicitly identify ValleyBell's AddRunningNote / CheckRunningNotes behavior as the reference for same-channel/pitch extension.

### ChatGPT transcript provenance
The private transcript archive analysis/recomposer95-disasm/ChatGPTの履歴/conversations-000-RCP-only.txt records:
- In conversation RCP対応コミット調査 (6ac2fc8e-c784-83ee-8633-2e278cedd88e), ValleyBell rcp2mid.c lines 900–940 were requested and pasted. The snippet includes CheckRunningNotes(), same-pitch lookup, update of remLen, suppression of a new Note On, and duration-zero suppression.
- In a separate conversation s-mu2000 rcp対応 (6ad04633-ee08-83ee-8528-971955bbea08), ChatGPT described the reference-compatible Note Gate behavior and then stated that it had reflected the implementation in the feature branch, linking 0a4d132.
- The archive does not preserve the full raw conversation JSON, tool trace, or complete generated patch. The two items are separate conversations; whether the original GPL snippet was in the active context of the later implementation conversation is not established.

### Code comparison
ValleyBell uses a remaining-duration running-note array, CheckRunningNotes() timing helper, and immediate MIDI writes. S-MU2000 uses a vector of {pitch, note_off_index, end_tick}, absolute ticks, updates an already-generated Note Off event, and later stable-sorts the timeline. The core behavior (same-pitch active note extension, suppressing a new Note On, duration-zero suppression) corresponds closely, but no long verbatim block, identical helper body, or identical data structure was identified.

### Updated assessment
This is stronger provenance evidence than behavioral similarity alone: GPL source was presented in a ChatGPT conversation, and a later ChatGPT conversation reports implementing the same reference-compatible Note Gate behavior in the feature branch. It increases the concern that the implementation may be a reference-derived adaptation. It does not, by itself, establish that copyright-protected expression was copied or that the resulting work is legally a GPL derivative.

The previous practical conclusion that BSD-3-Clause maintenance remains reasonable is superseded for this issue. Note Gate is now a high-provenance-risk area; BSD-3-Clause clearance has not been established. This is not a legal conclusion that infringement occurred. Independent provenance review or legal review is needed before treating the BSD-only distribution as cleared.


## 2026-12-21 — GPT-assisted F8/F9 and FC implementation provenance

The private transcript conversation “s-mu2000 rcp対応2” (ID 6ad9fca1-76bc-83ec-a79f-9c567bda9b9a) records assistant messages reporting that it implemented the following features using the reference/design investigation:

- F8/F9 finite counted-loop expansion: commit 5ed603c220a131ad0fa2e39db308e668ec3a55ec, 2026-10-24 00:15:04 UTC.
- FC reference expansion: commit 3ed9ef3ab1657f2923b4219ee93257d94e6fbed1, 2026-10-24 02:51:30 UTC. The assistant explicitly cited JMPlayer's RCP notes and ValleyBell's reference converter.

The earlier transcript paste of ValleyBell rcp2mid.c lines 1390–1455 contains FE track-end and WOLFTEAM_LOOP handling, but does not include the FC handler around lines 1280–1390 or the F8/F9 handler body. Therefore the assistant's reference-based implementation report is confirmed, but direct pasting of those exact handler bodies is not.

The implementations are structurally distinct:
- ValleyBell F8/F9 uses fixed loop arrays and rewinds the input cursor; S-MU2000 uses a counted_loop_frame stack and a separate vector-expansion pass, rejecting infinite forms.
- ValleyBell FC uses byte positions, parentPos, and measurePos; S-MU2000 uses record indices, pc/return_pc/target_index, and a visited-index vector.

Assessment: F8/F9 and FC are GPT-assisted, reference-derived behavior with moderate provenance concern. Unlike Note Gate, direct exposure of the exact corresponding handler bodies is not established, and no long verbatim or identical helper body was found. This distinction does not establish BSD-3-Clause clearance.


## 2026-12-21 — Pre-existing independent-implementation policy

The S-MU2000-RCP2-research repository's README.md, PROGRESS.md, and doc/RCP2_FORMAT_NOTES.md were first committed together in commit 63f40ef3e5bdbfe4b17a8c33899f4a9108dbf38e (2026-10-14 05:11:10 UTC), before the Note Gate implementation commit 0a4d132 (2026-10-22 11:46:46 UTC).

These documents explicitly state that existing converters are behavioral references, code should not be copied, and any implementation should be independently written after checking licenses. The user's Discussion #150 also says to use ValleyBell for behavior reference only and not copy code. In conversation 6ad04633-ee08-83ee-8528-971955bbea08, ChatGPT says it reviewed Discussion #150 and the research repository before the later Note Gate implementation.

This is significant mitigating provenance evidence: the no-copy / independent-implementation rule predated the relevant implementation and was communicated to ChatGPT. The S-MU2000 implementations also use materially different data structures and processing stages. However, a stated policy and structural differences do not prove that the final code is legally independent. The complete generated patch and tool trace are unavailable. The updated assessment remains: Note Gate has higher provenance concern, F8/F9 and FC lower concern, no legal copying/derivative conclusion is established, and BSD-3-Clause clearance remains unresolved.


## 2026-12-21 追記 — Note Gate実装会話におけるno-copy方針

Note Gate実装を報告した会話（s-mu2000 rcp対応、ID 6ad04633-ee08-83ee-8528-971955bbea08）の冒頭で、ユーザーはDiscussion #150と調査リポジトリを提示し、ValleyBellは挙動確認の参考に限定し、コードを写さず独立実装するよう明示している。同じ会話内でChatGPTはDiscussion #150とREADME/PROGRESS/RCP2_FORMAT_NOTESを確認したと応答し、その後F-015のノートduration/gate挙動を整理してNote Gate実装commit 0a4d132を報告している。

GPLコードの具体的な貼り付けが記録された会話（RCP対応コミット調査、ID 6ac2fc8e-c784-83ee-8633-2e278cedd88e）は別会話である。Note Gate実装会話の確認範囲には、その生コード本文は再掲されていない。元の全conversation JSONやmemory/context状態は残っていないため、実装時に別会話の生コードが参照可能だったかは確定できない。

これは重要な緩和材料である。no-copy方針は実装前から存在し、同じ実装会話内で共有され、S-MU実装のデータ構造・時間管理もValleyBellとは異なる。従って「高い来歴懸念」は優先的に確認すべきという意味であり、侵害可能性が高いとの断定ではない。現時点で逐語コピーや著作権上の翻案を示す直接証拠は確認されていない。BSD-3-Clauseの法的クリアランスも取得済みとは言えないが、これはGPL違反の証拠があるという意味ではない。

## 2026-12-21 追加比較 — Note Gateの型名と状態管理

固定commit af54e53696698c2f49f205fc9ed9068f1a82306d のValleyBell midi_utils.hは typedef struct running_note を定義する。S-MU2000のNote Gate導入commit 0a4d132も関数内ローカル型を struct running_note と命名している。この型タグ名の一致は具体的なコード上の類似点として記録する。

ただし、フィールド構成は異なる。ValleyBellは midChn/note/velOff/remLen、S-MU2000は pitch/note_off_index/end_tick。ValleyBellは CheckRunningNotes と AddRunningNote でremaining-durationを逐次処理し、S-MU2000はabsolute tickとNote Off event indexをvectorで管理して最後にstable sortする。helper名・シグネチャ・長い逐語的一致は確認していない。

共通するのはactive pitchの検索、既存Note Off時刻の更新、新規Note Onの抑止という状態遷移である。running_noteは一般的な機能説明名であり、単独では保護表現の複製を示す強い根拠ではないが、単なる挙動一致より具体的な類似として来歴記録に残す。現時点でGPLコードの複製・派生物とは断定しない。

未確認点: 実装前のS-MU全履歴・他ファイルに同じ型名が存在したか、生成時に別会話のhelper名が参照可能だったかは確定していない。また、ValleyBellのrunning-note要素が保持するchannelに対し、初回S-MU構造体はchannel/portを保持しない。この点は互換性の別課題として調査する。


## 2026-12-22 — PR #244・現行ソース・履歴アーカイブの再確認

- `tarboh/S-MU2000#244` を再取得。open / draft のまま。2026-12-19のtarboh氏による来歴確認要求と、pikachu364による回答を確認。レビュー提出・inline review threadは取得結果上なし。
- PR作成者の回答は、ValleyBell/MidiConvertersの`rcp2mid.c`を参照・互換性検証に使ったこと、GPL-2.0であることを認識していたこと、直接コピー・まとまった移植はまだ確認できていないこと、ChatGPT履歴の照合が残っていることを説明している。
- S-MU2000 `feature/rcp2-parser-skeleton/src/rcp.cpp` を再取得。blob SHAは `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`。ValleyBell `rcp2mid.c` は固定commit `af54e53696698c2f49f205fc9ed9068f1a82306d`、blob SHA `09f84edd986cbb9765230d63e54af1906a79ade7` を比較基準として確認。ValleyBellのLICENSEはGPL Version 2, June 1991。
- F5のbit解釈、E7の整数式、SysExテンプレートの80..84置換について、ソース上の参照コメントと対応する処理を再確認。これらは参照実装との動作・数式上の対応を示すが、この再確認だけでコード表現の複製・翻案を確定しない。
- SysExの80..84置換はValleyBell側の`ProcessRcpSysEx()`とS-MU側の`0x98`処理で意味上対応する。ループ、状態管理、エラー処理等には実装差がある。完全な派生物判定には、生成時のプロンプト・出力・編集履歴と、仕様由来でない表現上の一致を追加確認する必要がある。
- private-dataの履歴ディレクトリには、来歴調査メモ2件、RCP抽出会話ファイル2件（`conversations-000-RCP-only.txt`、`conversations-001-RCP-only.txt`）が存在することを確認。既存メモのとおり、GPLコードの貼り付け会話とNote Gate実装会話は別会話であり、完全なraw JSON・tool trace・生成patchは現アーカイブから確認できない。
- 既存のFINDINGS/追補に記録済みの評価を維持する。Note Gateは来歴確認の優先度が高い。F8/F9・FC/FDはGPT支援の参照動作実装として別区分。いずれもGPL派生物と法的に確定していない一方、BSD-3-Clauseの法的クリアランスも未取得。
- 今回は公開ソース・PR・履歴の再確認と調査ログの追記のみ。製品ソース変更、ビルド、テスト実行、PRコメント投稿、PR状態変更は行っていない。

## 2026-12-22 — Note Gate実装差分と参照コードの追加比較

### 比較対象
- S-MU2000のNote Gate導入commit: `0a4d13239484e9e95ceb767aed7c86c78947e527`
- S-MU2000の親commit: `9b4769d099083b871aaed1f24114f4bbac330774`
- ValleyBell/MidiConverters: `rcp2mid.c`、固定commit `af54e53696698c2f49f205fc9ed9068f1a82306d`
- S-MU2000の現行ファイル取得SHA: `54adf7f86b378177934b3917bbf50977026bcfe9`

### commit差分で確認した事実
- 親commitの `src/rcp.cpp` には `expand_note_gates()` がなく、導入commitで関数・ローカル型 `running_note`・`note_off`イベント種別・呼び出し箇所・合成テストが追加された。
- ValleyBellは各RCPレコード処理前に `CheckRunningNotes()` を呼び、同じpitchのrunning noteを見つけると `remLen = current delay + duration` に更新し、`cmdDurat = 0` として新しいNote Onを抑止する。duration=0もNote Onを出さない。
- S-MU2000は `vector<running_note>` にpitch、生成済みNote Offのindex、絶対終了tickを保持する。同じpitchのactive entryを見つけると、既存Note Offイベントのtickを新しい終了tickへ変更し、新しいNote Onを追加しない。duration=0なら既存終了tickを現在tickへ更新してactive entryを消す。
- S-MU2000はNote Offイベントをtimelineへ追加し、最後にtick順でstable sortする。ValleyBellはremaining-duration管理とdelay callbackを用いて逐次MIDI出力する。
- 以上の比較では、同一pitchの再指定による既存gate延長・新規Note On抑止・duration=0抑止という状態遷移は対応する。一方、状態表現、時間管理、イベント生成・出力段階、関数構成は異なる。長い逐語的一致や同一helper本体は確認していない。

### 評価・留保
- 参照動作との意図的な対応は明確であり、単なる偶然の仕様一致ではない。
- ただし、今回の差分比較はコード表現の複製・翻案を立証しない。型名 `running_note` の一致は既存追補にも記録済みで、フィールド構成は異なる。
- GPT実装会話の前にno-copy方針が提示されていたことは緩和材料。ただしraw conversation JSON、tool trace、完全な生成patchが不足し、別会話に貼られたGPLコードが生成時に参照可能だったかは未確定。
- 結論は変更しない。GPLコードの複製・派生物とは断定できず、BSD-3-Clauseの法的クリアランスも未取得。Note Gateの来歴リスクを優先調査対象として維持する。

### 今回の作業範囲
- Note Gate導入commit、親commit、S-MU2000実装、固定commitのValleyBell実装を比較し、本ログを更新。
- 製品ソース変更、ビルド、テスト実行、PRコメント投稿、PR状態変更は行っていない。

## 2026-12-22 — G36 playback / c1bb09d provenance review

### Scope
- G36 note playback before and at commit `c1bb09d3dbfc1af93d0d67ae812e3037a8e38fd0`.
- Parent source read through ref `c1bb09d^`; changed file: `src/ui/player.cpp`.
- Commit date: 2026-10-31 22:19:05 UTC.
- Commit message: `G36: extend active notes on repeated pitches`.

### Confirmed source facts
- The parent of c1bb09d already contains G36 playback parsing and event generation in `load_events_from_memory()`. It emits a Note On and a corresponding Note Off for a valid nonzero-duration note.
- Commit c1bb09d modifies only the G36 note-emission block in `src/ui/player.cpp` in the retrieved diff. It adds local `active_note { note, off_event, end_tick }`, a vector of active notes, a same-pitch active-note search, updates the previously emitted Note Off event time, suppresses a repeated Note On, and removes an active entry when the repeated note has zero duration.
- The commit therefore adds repeated-pitch gate extension to an existing G36 playback implementation; it is not the initial G36 playback implementation.
- ValleyBell's `rcp2mid.c` V2/V3 note handling previously reviewed has analogous behavior: running notes are checked, a matching pitch has its remaining length replaced, and the new note duration is zeroed to suppress another Note On. The ValleyBell implementation uses `CheckRunningNotes`, `RunNotes`, `remLen`, `cmdDurat`, `WriteEvent`, and `AddRunningNote`; S-MU uses absolute end times and an index into its event vector.
- The observable behavior is strongly analogous, but the state representation, control flow, and event-output model differ. No distinctive long identical code expression has been established from this comparison.

### Conversation evidence status
- The private ChatGPT-history repository paths previously referenced in the investigation could not be fetched in this pass (GitHub connector returned 404 for the attempted paths/ref). Searches in that repository also returned no matching files.
- Consequently, this pass cannot establish whether the October 31 G36 implementation prompt instructed ChatGPT to consult existing RCP2 code, whether a ChatGPT-generated draft contained ValleyBell-specific expression, or what exact edits were made between draft and final commit.
- This is an access/evidence limitation, not evidence that such a conversation or instruction did not exist.

### Assessment
- Confirmed: the c1bb09d source change is a G36 repeated-pitch note-gate extension and has behavior corresponding to ValleyBell's RCP2/RCP3 handling.
- Not established: that the G36 code was copied or adapted from ValleyBell; that RCP2 source was supplied as prompt context; or that a generated code draft contained protected expression.
- Keep the overall licensing conclusion unchanged: no direct copying is proven, and BSD-3-Clause clearance remains unresolved.

### Work performed
- Compared `src/ui/player.cpp` at `c1bb09d^` with the c1bb09d commit diff.
- Rechecked the previously retrieved ValleyBell `rcp2mid.c` V2/V3 note handling.
- No product source, build, test, PR comment, or PR state was changed.


## 2026-12-22 — G36初期再生コミットの特定と10月31日の変更系列

### 初期再生実装の特定
- G36再生経路を最初に src/ui/player.cpp に追加したコミットは 82a53bbf1a4f14d96f3287158454ca9798da1563（2026-10-31 07:49:44 UTC、Add initial RCP3/G36 note playback path）。
- このコミットは rcp3.h をincludeし、load_events_from_memory() 内でRCP3.0ヘッダー・トラックを解析し、初期テンポ、mute、MIDI channel/port、transpose、Note On/Off、tick→seconds変換、安定ソートを追加した。
- 初期版のノート処理は、各G36 note recordからNote OnとNote Offをイベントvectorへ追加する単純な方式。active-note検索、同音高の延長、既存Note Off indexの更新は含まれない。
- この初期差分で確認した範囲には、ValleyBellの CheckRunningNotes() / AddRunningNote()、remLen / cmdDurat、WriteEvent() といった固有helper・変数・即時書き込み構造は現れない。これは当該差分に限定した観察であり、プロンプトや生成前後の会話内容を証明しない。

### 10月31日の後続変更系列（確認できた主要コミット）
- cffd9df27e0f05f1d0557590e8ceb1d82fb5e1be — 08:06:39 UTC: E2/E6/EA–EE等のMIDI channel/controller command処理を追加。
- 388401532c018fe27f426769e1479ce47eed97e6 — 08:06:54 UTC: G36のp0 delayを次イベントへ加算する位置を修正。
- ac8d019166e4efd19bde84a927854a715d19b780 — 08:32:55 UTC: F8/F9 finite loop展開を追加。
- dcb61aabe7fcc0de24818c4662b956e4d631f84b — 08:50:51 UTC: FC/FD measure-repeat処理を追加。
- e631edfc98b79fed3effe5ff733029bd36866f44 — 09:45:32 UTC: E7 tempo changeをtick→seconds変換へ反映。
- a2edc92bbfe3bc8152b2f82e1f503a07ab11118f — 10:07:18 UTC: tempo tickの型変換修正。
- 5207b30fa5ea6dfd741238e40fe52d2d687a4fce — 10:24:34 UTC: G36 player経路の合成回帰テストを追加。
- その後、Tick順序テスト、実サンプル診断、ループ予算検査、重複track ID検査などのテスト・診断コミットが続く。
- c1bb09d3dbfc1af93d0d67ae812e3037a8e38fd0 — 22:19:05 UTC: 既存G36再生経路にsame-pitch active-note extensionを追加。直前の親commitは 90504080e14a7cb3ad0128274f55eacc26182fb3（21:57:06 UTC）であり、その時点ですでにG36再生処理が存在する。

### 来歴評価
- これにより、10月31日のG36初期再生実装は 82a53bb と特定でき、c1bb09d は初期実装ではなく、約14時間半後のNote Gate追加であることが確定した。
- 初期再生コミットの差分には、ValleyBellのNote Gate固有helper・状態表現の痕跡は見つからない。後日の c1bb09d のNote Gate処理は別途記録済みのとおり、ValleyBellと動作上の対応があるが、データ構造と処理段階は異なる。
- 未確認: 10月31日の初期再生実装promptがRCP2コード参照を指示したか、ChatGPT生成案にValleyBell由来の表現が含まれたか、生成案から 82a53bb までの手修正履歴。private transcriptの原文・raw JSON・tool trace・生成patchは今回も取得できていない。
- 結論は変更しない。G36初期再生差分にValleyBell固有コード表現は確認できず、直接コピーは立証されていない。一方、会話原文との照合ができないためBSD-3-Clauseの法的クリアランスは未確定。

### 作業範囲
- c1bb09d から親commitを遡り、G36初期再生commitと主要な後続変更のdiff・日時を確認した。
- 調査ログのみ更新。製品ソース変更、ビルド、テスト実行、PRコメント投稿、PR状態変更は行っていない。


## 2026-12-22 — G36/RCP3.0 parser interface・構造解析器と参照converterの照合

### 追加で特定したコミット
- ブランチ feature/rcp2-parser-skeleton の src/rcp3.h 履歴: f42c4bd3f5ac81a0fb1cc7964e7791e97f0f58ec（2026-10-31 07:12:28 UTC、Add RCP3.0 parser interface）。
- src/rcp3.cpp の初回追加: 1f42eecc1d65ed5b222f5da5530f034182e981d5（07:12:31 UTC、Add RCP3.0 structural parser）。
- その後の最初の修正: cc50c1e26ec74ffa8b82c46724dff20e6745f5e2（07:13:09 UTC、track length下限を 4 + track_header_size から track_header_size に修正）。
- G36初期再生経路追加: 82a53bbf1a4f14d96f3287158454ca9798da1563（07:49:44 UTC）。したがって parser interface → parser implementation → track-length correction → player integration の順。

### 参照実装との明示的な接点
- 1f42eecc の src/rcp3.cpp には、track_count が0の場合18へ補う処理とコメント「legacy default used by the reference converter」がある。
- ValleyBell/MidiConverters の固定commit af54e53696698c2f49f205fc9ed9068f1a82306d の rcp2mid.c も、RCP3 headerのtrack countを読み、0の場合18へ補う（Rcp2Mid内の共通処理）。同ファイルのRCP3分岐はheader offsets 0x208/0x20A/0x20C/0x20E..0x211を読む。
- 同commitの RCPFormat.txt はG36 header fixed end 0xC98、track header 0x2E、sequence record 6 bytes、FE terminator、各header field offsetsを記述する。S-MUのrcp3.h/cppの定数・offset・record layoutはこの仕様情報と一致する。
- したがって「G36 parserがreference converterの知見を参照した」ことはソースコメントから明示的に確認でき、少なくともtrack_count==0→18という挙動はreference converterと一致する。reference converterがValleyBell/MidiConvertersを指す可能性は高いが、コメント単独では名称を一意に特定しないため、ログでは固定した比較対象との一致として記録する。

### コード表現の比較
- ValleyBell側はRCP_INFOにfieldを格納し、Rcp2Mid内でoffsetを直接読み、PreparseRcpTrack/RcpTrk2MidTrkがtrack length・header・sequenceを逐次処理する。G36 sequenceはcmdType/cmdP2/ReadLE16(delay)/ReadLE16(duration)として読む。
- S-MU側はheader_info / track_header / sequence_eventを分け、le16/le32、parse_header、parse_track_header、parse_sequence、parse_tracksの独立関数で構造を検証し、vectorへ格納する。track_header_size=0x2Eは4-byte lengthを含む全体長として扱う。
- 両者はformat-defined signature、offset、field order、record width、terminator、track-count fallbackなどの事実・挙動を共有する。一方、今回の比較範囲で長い逐語一致、同一のhelper body、同じ制御フローのまとまった移植は確認していない。
- S-MUのparserは境界チェック、エラー文字列、型付き構造体、vector、段階別parse APIを用いる。ValleyBellのconverterは一体型の変換器内でoffsetを進め、既存のRCP_INFO/TRK_INF構造と処理関数を使う。実装表現は明確に異なる。

### 来歴・ライセンス評価
- 更新点: 以前は「G36 parserがreference converterを参照したか」は未確認としていたが、1f42eeccのコメントにより、少なくともreference converterの互換挙動を明示的に参照したことが確認できた。
- ただし、format facts・offsets・record layout・legacy compatibility behaviorの一致は、それだけで著作権保護されるソースコード表現の複製を示さない。
- 現時点で確認できるのは参照・互換挙動の採用。GPLコードの直接コピーまたは翻案を立証するだけの表現上の一致は確認していない。
- 未確認: 当時のChatGPT prompt/contextにValleyBellのRCPFormat.txtやrcp2mid.cが添付・貼付されたか、生成コードの原案がどうだったか、作者がreference converter以外の情報源も使ったか。
- 結論: BSD-3-Clauseクリアランスは引き続き未確定。評価は「reference converterへの明示的な挙動参照あり、直接コード複製は未立証」に精緻化する。

### 作業範囲
- branch-scoped GitHub commit historyでrcp3.h/cppの初回追加と修正を確認。
- ValleyBell固定commitのrcp2mid.cとRCPFormat.txtを取得し、G36 header/track/sequence parsingの構造を比較。
- 調査ログのみ更新。製品コード、ビルド、テスト、PRコメント、PR状態は変更していない。

## 2026-12-22 — G36/RCP3 parser implementation conversation recovered

### Primary-source conversation evidence
- Retrieved the private-history archive on branch `analysis/recomposer95-disasm`, file `analysis/recomposer95-disasm/ChatGPTの履歴/conversations-000-RCP-only.txt`.
- Relevant conversation title: `S-mu2000 rcp対応9`; conversation ID: `6ae58a16-e034-83e8-8cf1-3efcfd2e49a0`.
- Relevant transcript region: approximately lines 132197–132305.
- The user explicitly supplied the ValleyBell/MidiConverters repository and named both `RCPFormat.txt` and `rcp2mid.c` as references.
- The assistant then described the G36/RCP3.0 header, 0x2E-byte track header, 6-byte sequence records, and differences from RCP2. It explicitly noted the reference repository's GPL-2.0 status and stated that `rcp2mid.c` should not be copied into the BSD-licensed S-MU2000; the implementation should be independently written from the format/reference behavior.
- The user then directed source changes to `feature/rcp2-parser-skeleton` and asked the assistant to proceed.
- The transcript subsequently reports addition of `src/rcp3.h` and `src/rcp3.cpp`, consistent with the public commits `f42c4bd3f5ac81a0fb1cc7964e7791e97f0f58ec` (07:12:28 UTC) and `1f42eecc1d65ed5b222f5da5530f034182e981d5` (07:12:31 UTC), 2026-10-31.

### What this establishes — and what it does not
- Confirmed: both ValleyBell reference files were explicitly named and linked in the implementation conversation before the parser was added.
- Confirmed: the assistant explicitly articulated a no-copy / independent-implementation constraint after identifying the GPL-2.0 issue.
- Not shown in the retrieved visible transcript: pasted source text from `rcp2mid.c`, a generated parser draft copied from it, or a line-by-line translation instruction.
- The user-provided links establish source awareness and likely availability as reference material; they do not, by themselves, establish that the full C source was loaded into the model context or that protected expression was copied. The available transcript does not preserve complete tool traces or model context.
- The parser's `track_count == 0 -> 18` fallback is consistent with ValleyBell's `Rcp2Mid()` behavior. The RCPFormat.txt header table itself says G36 track count should be 0x12 or 0x24 and does not document the zero fallback. This makes the fallback a specific reference-converter compatibility choice, not merely a value directly specified in that table.
- The structural parser's implementation representation remains materially different from ValleyBell's converter: typed C++ structures, separate parse functions, vector-backed records, and explicit bounds/errors versus ValleyBell's integrated C conversion pipeline and cursor-based parsing. No long verbatim match or copied helper body was established in the comparison performed so far.

### Updated provenance assessment
- This changes the evidence status from “implementation conversation unavailable” to “implementation conversation recovered; both reference files explicitly supplied; independent implementation/no-copy direction explicitly stated.”
- This is meaningful mitigating provenance evidence, but not conclusive proof of clean-room implementation. The missing raw tool trace, full model context, generated draft, and edit history still prevent a definitive statement about what source text was actually ingested or whether any protected expression entered an intermediate draft.
- Current conclusion remains: reference use is confirmed; direct GPL code copying/adaptation is not established by the evidence reviewed; BSD-3-Clause clearance remains unresolved pending stronger source-expression and generation-history evidence.

### Work performed
- Retrieved and searched both private RCP-only transcript files on the specified archive branch; extracted the exact G36 implementation conversation and surrounding messages.
- Rechecked the public parser commits and fixed ValleyBell reference commit.
- This is documentation/provenance work only. No product source, build, test, PR comment, or PR state was changed.

## 2026-12-22 — G36 User SysEx follow-up: reference-behavior lineage

### Additional primary-source transcript evidence
- In the same recovered conversation `S-mu2000 rcp対応9` (ID `6ae58a16-e034-83e8-8cf1-3efcfd2e49a0`), the later G36 User SysEx discussion appears around transcript lines 134820–135060.
- The assistant reported finding `0x90`, `0x92`, and `0x93` in `EVA3_22D.G36`, identified eight header User SysEx slots, and stated that the reference converter processes `0x90–0x97` as header-defined SysEx sends.
- The assistant then stated that it had checked the reference converter's processing and described substitution of `p1`, `p2`, MIDI channel, and Roland checksum controls `0x83/0x84`; it then reported implementing the feature and regression tests.
- This is stronger evidence than mere link availability: the implementation discussion explicitly says the converter's processing behavior was examined before the G36 SysEx feature was implemented.
- Unlike the earlier structural-parser discussion, this later segment does not repeat an explicit no-copy / independent-implementation statement. The earlier no-copy statement is clear evidence of intent for the parser task, but should not be silently treated as a complete audit of every later feature.

### Relevant implementation commits
- `e160c5e43aa73b4ecd261ac8e18ce67729aa0d5f` — 2026-11-01 04:41:53 UTC, `Parse G36 user SysEx header slots`. Adds parsing of eight slots at offset `0x0B18`, each `0x30) bytes: `0x18) name plus `0x18) template bytes.
- `a28b0b829c1527a15ef998216b204db3b016e3f4` — 2026-11-01 04:42:14 UTC, `Convert G36 user SysEx commands to MIDI events`. Adds the `0x90–0x97` event conversion, `0x80–0x84` substitutions, F7 termination, and skipping unknown high-bit template controls. The source comment explicitly says the unknown-control behavior matches the reference converter.
- `60e0652d2ed568f22975983b559a253fd59c0755` — 2026-11-01 04:42:30 UTC, `Preserve empty user SysEx terminator semantics`. Adjusts slot extraction so an empty template still retains one F7 terminator.
- `00d6ea4661cf075c56a4f91854e1267ce464a0d9` — 2026-11-01 04:42:53 UTC, `Match G36 user SysEx checksum substitution semantics`. Refactors substitution so the computed/replaced value is appended and included in the running checksum, matching the reference converter's checksum progression.
- The changes were made within minutes of one another, following the transcript's reference-converter analysis.

### Comparison with the fixed ValleyBell source and format document
- Fixed reference: `ValleyBell/MidiConverters` commit `af54e53696698c2f49f205fc9ed9068f1a82306d`; `rcp2mid.c` blob `09f84edd986cbb9765230d63e54af1906a79ade7`.
- `RCPFormat.txt` explicitly documents the G36 User SysEx table at `0xB18`, eight `0x30`-byte slots, each containing an `0x18`-byte name and `0x18`-byte SysEx template without leading F0, padded with F7. It also explicitly documents commands `0x90–0x97` and token meanings `0x80) (p1), `0x81) (p2), `0x82) (current MIDI channel), `0x83) (reset Roland checksum), and `0x84) (emit checksum), plus F7 termination.
- ValleyBell's `ProcessRcpSysEx()` implements these tokens by iterating the template, switching on high-bit control bytes, substituting p1/p2/channel, resetting/emitting checksum, terminating on F7, and adding emitted 7-bit bytes into the checksum.
- S-MU's G36 player uses a different C++ representation and output path (`std::vector<u8>`, local `payload`, event-vector insertion), but the processing sequence is behaviorally close: token loop, switch over the same token values, p1/p2/channel substitutions, checksum reset and emission, F7 termination, then append/update checksum. Unknown high-bit controls are skipped, with an explicit comment tying that choice to the reference converter.
- S-MU's pre-existing RCP2 implementation in `src/rcp.cpp` also implements the same token mapping, but expresses it differently (if/else chain, typed timeline SysEx event, explicit rejection of unknown replacement codes in the User SysEx path). The G36 implementation is not a verbatim reuse of that RCP2 helper; it is a separate local conversion block.
- No long verbatim source passage, copied function body, identical variable naming, or identical data structure from ValleyBell was identified in this review. However, the algorithmic behavior and order of operations are intentionally aligned with the reference converter, and the G36 implementation discussion explicitly records that the reference converter's processing was checked.
- Important nuance: the core token meanings and table layout are expressly stated in `RCPFormat.txt`, so agreement on those facts and transformations is expected from an implementation of the documented format. The choice to skip unknown high-bit controls is specifically described as matching the converter and is a reference-compatibility decision, not a rule explicitly stated in the format table.

### Updated provenance assessment
- Structural parser: the recovered pre-implementation conversation explicitly states the no-copy / independent-implementation constraint; no direct copied parser code has been established.
- G36 User SysEx feature: reference-converter behavior was expressly examined before implementation. The resulting code is behaviorally aligned with `ProcessRcpSysEx()`, but the relevant substitutions/checksum rules are also directly documented in `RCPFormat.txt`. The evidence supports deliberate behavior-level compatibility; it does not by itself prove copying of protected source expression.
- This feature deserves separate review from the structural parser. The earlier no-copy statement is mitigating context, but the transcript does not separately document a clean-room procedure for this later SysEx code.
- Overall status remains: direct GPL source copying/adaptation is not established by the reviewed diffs; the evidence of close reference-behavior alignment is stronger than before; BSD-3-Clause clearance remains unresolved. A more conclusive assessment would require the exact model/tool context and generated intermediate code for the SysEx implementation, or an independent rewrite based only on the published format description followed by a fresh expression-level comparison.

### Work performed
- Recovered the later User SysEx segment of the implementation conversation.
- Retrieved the exact diffs for the four G36 User SysEx commits and compared them with fixed-commit `RCPFormat.txt`, ValleyBell's `ProcessRcpSysEx()`, and S-MU's existing RCP2 User SysEx path.
- Documentation/provenance work only; no product source, build, tests, PR comments, or PR state changed.


## 2026-12-22 — G36 User SysEx checksum lineage: pre-existing RCP2 implementation and boundary difference

### New chronological evidence
- The RCP2 User SysEx checksum correction predates the G36 feature: commit `d6e63fe1756756affaa072e4127308d2db32c7b6` was created 2026-10-24 21:06:54 UTC, titled `rcp: match SysEx checksum substitution semantics`.
- That RCP2 commit introduced an `append_data(value)` helper which both appends the emitted value and adds it to the running checksum. It is part of S-MU's own `src/rcp.cpp` implementation and predates the G36 User SysEx commits of 2026-11-01 by about seven days.
- The G36 implementation commit `a28b0b829c1527a15ef998216b204db3b016e3f4` initially did not add substituted p1/p2/channel values or the emitted checksum value to the running checksum; its initial code only accumulated literal template bytes.
- Commit `00d6ea4661cf075c56a4f91854e1267ce464a0d9` then refactored the G36 loop to a `value` variable, appended that value, and added it to the checksum. This is behaviorally consistent with ValleyBell's `ProcessRcpSysEx()` and also follows the same checksum-state rule already present in S-MU's earlier RCP2 `append_data` helper.
- Therefore, the checksum correction has at least two plausible technical lineages: direct comparison with the reference converter (which the transcript says was examined) and reuse of an already established internal RCP2 behavior. The available record cannot determine which was the operative source for the G36 correction, or whether both informed it.

### Detailed semantic comparison
- In ValleyBell's fixed-source `ProcessRcpSysEx()`, p1/p2/channel substitutions and the 0x84 checksum result flow through a common post-switch path. Only values with bit 7 clear are emitted and accumulated into the checksum. 0x83 resets the checksum; 0xF7 is emitted as the terminator and returns immediately.
- S-MU's RCP2 implementation uses `append_data` for literals, p1/p2/channel substitutions, and the computed 0x84 value. Its User SysEx path separately rejects p1/p2 values above 0x7F before processing, so for accepted 7-bit parameters its checksum progression matches ValleyBell's behavior.
- S-MU's G36 implementation also appends and accumulates every substituted/computed value after `00d6ea4`, but the reviewed G36 path does not show the same explicit p1/p2 <= 0x7F validation. For malformed or out-of-range values with bit 7 set, ValleyBell's post-switch condition omits the value while G36 currently appends and accumulates it. This is a boundary-condition difference; no evidence reviewed establishes whether such values occur in valid G36 files.
- The G36 unknown-high-bit-control behavior remains a separate reference-derived compatibility choice: commit `a28b0b8` explicitly comments that unknown template controls are ignored to match the reference converter. S-MU's pre-existing RCP2 User SysEx path instead rejects unknown replacement codes. Thus, the G36 choice to skip unknown controls is not simply inherited from the earlier RCP2 User SysEx path.
- The visible transcript records that the reference converter's processing was checked before implementation, but the retrieved transcript excerpt contains no pasted `ProcessRcpSysEx()` body or source quotation. Raw tool traces and the exact model context remain unavailable.

### Updated provenance assessment
- New mitigating evidence: a semantically equivalent checksum accumulation helper already existed in S-MU's own RCP2 implementation one week before the G36 change. This provides a plausible internal precedent for the checksum correction and weakens any inference that the checksum update itself must have been copied from ValleyBell.
- New adverse/lineage evidence: the G36 feature discussion explicitly reports checking the reference converter; the G36 unknown-control skip is explicitly attributed in source comments to reference compatibility; and the G36 parser's F7 padding handling remains closer to ValleyBell than S-MU's earlier RCP2 trim-and-reappend approach.
- No long verbatim source match, copied function body, or identical data structure was established. The G36 token loop is a separate local C++ block, while the prior RCP2 path is an if/else chain using a local append lambda and ValleyBell uses a separate C helper with cursor-based output.
- Conclusion remains unchanged in legal status: reference-behavior use is confirmed; direct GPL source copying/adaptation is not established by the evidence reviewed; BSD-3-Clause clearance remains unresolved. The checksum correction should not be treated as proof of copying because an earlier internal implementation already used the same semantic rule.

### Work performed
- Retrieved the full private transcript archive and located the G36 User SysEx implementation discussion around lines 134837–134868.
- Retrieved the 2026-10-24 RCP2 checksum commit diff and timestamp, the 2026-11-01 G36 SysEx commit diffs, current RCP2 User SysEx implementation, and the fixed ValleyBell `ProcessRcpSysEx()` source.
- Documentation/provenance work only; no product source, build, tests, PR comments, or PR state changed.


## 2026-12-22 — G36 User SysEx F7 padding semantics and regression-test coverage

### F7 padding behavior confirmed from code and fixed-source reference
- G36 User SysEx templates are fixed at 0x18 bytes and the format document describes unused/padding bytes as F7.
- In S-MU commit `e160c5e43aa73b4ecd261ac8e18ce67729aa0d5f`, the initial parser stripped trailing F7 bytes but only restored one terminator when the stripped length was both below 0x18 and greater than zero. An all-F7 slot therefore became an empty vector.
- Commit `60e0652d2ed568f22975983b559a253fd59c0755` removed the `length > 0` condition. The current parser now retains exactly one F7 even when all 0x18 template bytes are F7.
- For a template containing data followed by F7 padding, the parser keeps the meaningful prefix and one F7 terminator. For a full 0x18-byte template with no F7, it keeps all bytes; the G36 player appends F7 after processing if the template did not contain one.
- S-MU's player stops processing at the first F7 and only emits a SysEx event when the resulting payload contains more than the terminator. Therefore an all-F7/empty slot is suppressed as an empty SysEx.
- In the fixed ValleyBell source, `ProcessRcpSysEx()` also stops at the first F7 and returns it in the output. Its G36 User SysEx caller appends F7 when missing and writes an event only when `syxLen > 1`; otherwise it prints an empty-User-SysEx warning. The observable empty/nonempty and missing-terminator behavior is therefore aligned.
- The exact parser normalization is not identical in implementation form: S-MU strips trailing padding during header parsing, while ValleyBell processes bytes until the first F7 at conversion time. Given the format's F7 padding rule, both produce the same meaningful prefix and one terminator for ordinary padded templates.

### Existing G36 regression test scope
- The current `src/verify.cpp` has one synthetic end-to-end G36 User SysEx case in `check_rcp3_player()`.
- It constructs a synthetic template `41 10 82 80 81 83 01 02 84 F7`, invokes User SysEx command `0x90` with p1=22 and p2=33, and checks the emitted event equals `F0 41 10 00 16 21 01 02 7D F7`.
- This verifies slot selection, p1/p2 substitution, channel substitution, checksum reset, literal-byte accumulation, checksum emission, F7 termination, and player event output for that one valid 7-bit example.
- It does not currently establish coverage for: an all-F7 slot; a template with no F7 in all 0x18 bytes; repeated F7 padding; embedded F7 followed by non-padding bytes; p1/p2 values above 0x7F; unknown high-bit controls; or a second checksum token after an emitted 0x84 value. In particular, the last case would directly exercise whether the emitted checksum byte is included in the subsequent running checksum.
- `tests/verify.txt` reports the synthetic G36 User SysEx check as passing. This is not evidence that the private real-world G36 sample files were tested for these edge cases.

### Real-sample evidence boundary
- The recovered transcript records that `EVA3_22D.G36` contains commands `0x90`, `0x92`, and `0x93`, but the material retrieved in this pass does not expose the actual binary header slots or the corresponding event p1/p2 values.
- Searches of the connected repository index for the sample filename and G36 SysEx sample data returned no matching indexed files. The private sample bytes therefore remain unavailable for direct byte-level inspection in this pass.
- Consequently, it remains unverified whether real G36 samples contain high-bit p1/p2 values, empty/all-F7 templates, templates without a terminator, or any of the other boundary cases above.

### Updated assessment
- F7 handling is behaviorally consistent with the fixed ValleyBell converter and is also a natural implementation of the documented F7-padded template format. The source-level algorithm differs in where padding is normalized (header parse versus stream conversion); no protected-expression copying is established by this similarity.
- The added regression test is useful but narrow: it verifies one synthetic valid case, not the full edge-case matrix and not the private real-world sample set.
- Provenance conclusion remains: reference-behavior use is confirmed; direct GPL source copying/adaptation is not established by the evidence reviewed; BSD-3-Clause clearance remains unresolved.

### Work performed
- Compared the initial and corrective G36 header-slot parser commits, current `src/rcp3.cpp`, the G36 player path, the fixed ValleyBell `ProcessRcpSysEx()` and its caller, `src/verify.cpp`, and `tests/verify.txt`.
- Attempted to locate the private real-sample bytes through the connected repository search; no indexed sample file was returned. No binary sample contents were inspected.
- Documentation/provenance work only; no product source, build, tests, PR comments, or PR state changed.


## 2026-12-22 — G36 User SysExの7-bit境界とテスト実体を追加確認

### 置換値の7-bit境界差
- 固定したValleyBell commit `af54e53696698c2f49f205fc9ed9068f1a82306d` の `ProcessRcpSysEx()` を再確認。0x80/0x81/0x82/0x84で得た値は、共通処理でbit 7が0の場合に限り出力され、同時にchecksumへ加算される。bit 7が1の値は出力もchecksum加算もされない。
- S-MU G36の現行 `src/ui/player.cpp` は、0x80/0x81で得た値をそのままpayloadへ追加し、checksumにも加算する。G36経路にはRCP2 User SysEx経路と同様のp1/p2 7-bit事前検証が見当たらない。
- したがって、p1またはp2の下位byteが0x80..0xFFの場合、ValleyBellはその置換byteをSysEx payload/checksumから除外する一方、S-MU G36はbyteを出力・加算する。MIDI SysExのdata byteとしては7-bit制約に反する入力での境界動作差である。
- G36 sequence recordのp1は16-bit fieldだが、ValleyBellは置換用cmdP1としてrecord内の下位byteを読み、S-MUも置換時にu8へ変換するため、今回の差は上位byteの扱いではなく、置換後byteのbit 7フィルタ有無にある。
- RCPFormat.txtはp1/p2をSysEx streamに使うdata bytesと記述するが、今回確認した記述だけでは不正なhigh-bit値の実データ出現頻度は分からない。実サンプルのp1/p2値は未取得のため、有効ファイルでこの差が顕在化するかは未確認。

### 0x84 checksumと回帰fixtureの確認
- G36プレイヤーの回帰fixtureは、テンプレート `41 10 82 80 81 83 01 02 84 F7`、p1=22、p2=33を使い、出力 `F0 41 10 00 16 21 01 02 7D F7` を検査する。
- このfixtureは0x84を1回だけ使用する。したがって、0x84で出力したchecksum byteを次の0x84の計算へ加算する性質は、現在のG36 fixture単体では直接検査していない。実装commit `00d6ea4661cf075c56a4f91854e1267ce464a0d9` の差分では、出力値を共通のappend/checksum経路に通すことを確認した。
- `tests/verify.txt` の `RCP3/G36 User SysEx` 行は上記の単一合成例の成功を示す。別のG36 User SysEx専用caseや実サンプルのbyte-level検査がこの結果に含まれるとは確認できない。
- 現時点で直接不足している回帰条件は、p1/p2の0x7F/0x80境界、連続した0x84、0x83によるchecksum再初期化、全F7 slot、F7なし24-byte slot、埋め込みF7後の無視、未知high-bit control、空SysEx抑止である。

### 出典・評価
- G36 User SysExのtoken定義とslot配置はRCPFormat.txtにも記載される。checksumの0x84出力値を次のchecksumへ含める処理はValleyBell実装で確認でき、S-MU側には先行するRCP2実装の内部precedentもある。
- 今回の7-bitフィルタ差は境界入力での動作差であり、コードコピーの証拠ではない。未知high-bit controlをskipする設計と、通常の7-bit置換・checksum処理が参照実装に近いことは引き続き区別する。
- 結論は変更しない。参照動作の確認・互換性意図は記録されているが、直接GPLコードのコピー/翻案は今回も立証されていない。BSD-3-Clauseでのライセンスクリアランスは未解決。

### 作業範囲
- S-MU G36 player、RCP3 parser、verify.cppのG36 fixture、tests/verify.txt、RCPFormat.txt、および固定ValleyBell rcp2mid.cの該当処理を静的比較。
- 今回は資料のみ更新。製品ソース、build、tests、PR comment/stateは変更していない。


## 2026-12-22 — private-data内の実G36サンプル4件をbyte-level確認

### サンプルの所在と対象
- これまで未取得としていたG36実サンプルを、`pikachu364/S-MU2000-private-data` の `analysis/recomposer95-disasm` ブランチ直下 `G36_DATA/` から確認した。
- 対象ファイルとblob SHA:
  - `G36_DATA/EVA3_22D/EVA3_22D.G36` — `1af5ca8b7ef99393f8ac214884bae5f75ee2798c`（19,650 bytes）
  - `G36_DATA/85SO018A/85SO018A.G36` — `3a3e9de58c547d0ca221aebc6940d3a55350f700`（59,396 bytes）
  - `G36_DATA/SAKURA/SAKURA.G36` — `cb2ee8384fe87755a65be332253b56fff6fccdb6`（37,110 bytes）
  - `G36_DATA/TAKARAJI/TAKARAJI.G36` — `02f11e2a286759515a027f7a468811ac839803d9`（105,638 bytes）
- GitHub Contents APIから各ファイルをbase64として取得し、RCP3 headerのUser SysEx領域（0xB18、8 slots、各0x30 bytesのname+template）と、fixed header end 0xC98以降のtrack record（6 bytes）を静的に解析した。ファイル本体は変更していない。

### 実際のUser SysEx commandとp1/p2
- `EVA3_22D.G36` では3件:
  - track 0 / command 0x93 / slot 3 / p1=0x00 / p2=0x00
  - track 0 / command 0x90 / slot 0 / p1=0x00 / p2=0x7F
  - track 0 / command 0x92 / slot 2 / p1=0x00 / p2=0x40
- `TAKARAJI.G36` では1件:
  - track 10 / command 0x90 / slot 0 / p1=0x00 / p2=0x00
- `85SO018A.G36` と `SAKURA.G36` では、全trackを走査した範囲で0x90..0x97 command recordを確認しなかった。
- 4ファイルで検出したUser SysEx commandは合計4件。全件でp1/p2は0x00..0x7F内、p1の16-bit fieldも全件0x0000だった。したがって前項の「置換値が0x80以上の場合のS-MU/ValleyBell差」は、この4ファイルの実際に呼び出されたUser SysEx commandでは発生しない。
- ただし4サンプルという限定された集合の観測であり、全G36ファイル一般の入力制約・分布を証明しない。

### 実テンプレートのpadding・空slot
- 4ファイルの8 slotすべての24-byte templateを確認。通常の有効slotはF7終端後にF7 paddingが続く。
- 全F7のslotは以下のとおり確認:
  - EVA3_22D: slot 6
  - 85SO018A: slot 7
  - SAKURA: slot 0..7（全8 slot）
  - TAKARAJI: slot 3..6
- これにより、全F7/空User SysEx slotは単なる合成境界ケースではなく、実サンプルにも実在することが確認できた。ただし今回の4ファイルでは、全F7 slotを呼び出す0x90..0x97 commandは検出されなかった。
- EVA3_22D slot 7は `F7` が先頭にあり、byte 22に `00`、byte 23に `F7` がある特殊な24-byte列だったが、slot 7を参照するUser SysEx commandは見つからなかった。したがって実際の出力動作を示す例ではなく、未使用slotの格納状態としてのみ記録する。
- 実際に呼び出されたEVA3_22D slot 0/2/3、TAKARAJI slot 0のテンプレートはいずれもF7 padding形式で、各テンプレート内の0x84 tokenは1回。今回の実サンプルでは連続0x84によるchecksum再計算ケースは確認できなかった。
- 今回確認したtemplate内の有効な高位tokenは0x81/0x83/0x84等の定義済みtokenであり、未知の高位制御値の実例は見つからなかった。

### 評価の更新
- 7-bit境界差については、4件の実User SysEx commandのp1/p2がすべて7-bit内だったため、今回の実データでは影響なし。未確認の他ファイルまで一般化しない。
- 全F7 slotは実データに存在するため、空slotの回帰テスト優先度は上がる。一方、今回のサンプルではそのslotを呼び出すイベントがなく、空slot抑止の実イベント挙動までは検証できていない。
- 連続0x84、未知high-bit control、p1/p2 high-bitの実例は今回の4サンプルでは確認できなかった。これらは引き続き境界テスト候補であり、実データ上の必須ケースとは言えない。
- 参照動作の確認・互換性意図は確認済み。今回の実サンプル解析は入力分布と境界条件の現実性を補足するものであり、コードの由来やGPLコードコピーの有無を証明するものではない。BSD-3-Clauseでのライセンスクリアランスは未解決のまま。

### 作業範囲
- private-dataのG36_DATA内4ファイルをbase64取得し、header slotsとtrack command recordを静的byte-level解析。
- 製品ソース、サンプルファイル、build、tests、PR comment/stateは変更していない。


## 2026-12-22 — 実G36 User SysEx 4イベントの生成byte列を参照実装と照合

### 生成byte列の静的再構成
- 前節で特定した実イベント4件について、各slotのtemplate、track headerのMIDI channel、イベントp1/p2、0x83 checksum reset、0x84 checksum emissionを順に適用し、MIDI SysEx出力を再構成した。
- 今回の4イベントはすべてtrack headerのMIDI channel fieldが0で、該当commandより前にchannelを変更するE6 recordもなかった。各templateに0x82 channel substitutionは含まれない。
- 再構成結果:
  - EVA3_22D track 0 / record 20 / command 0x93 / slot 3: `F0 10 42 12 40 00 7F 00 41 F7`
  - EVA3_22D track 0 / record 33 / command 0x90 / slot 0: `F0 10 42 12 40 00 04 7F 3D F7`
  - EVA3_22D track 0 / record 46 / command 0x92 / slot 2: `F0 10 42 12 40 00 06 40 7A F7`
  - TAKARAJI track 10 / record 24 / command 0x90 / slot 0: `F0 10 42 12 40 00 7F 00 41 F7`
- 各値は、S-MU現行 `src/ui/player.cpp` のUser SysEx処理を静的に追った結果と一致する。

### ValleyBellとの照合
- 固定ValleyBell commit `af54e53696698c2f49f205fc9ed9068f1a82306d` の `rcp2mid.c` / `ProcessRcpSysEx()` を再取得し、該当token処理を確認した。
- 0x80/0x81/0x82置換、0x83 checksum reset、0x84 checksum生成、F7での終了、およびchecksum生成byteを通常data byteとして出力・checksum加算する流れは、今回のtemplateと7-bit以内の置換値ではS-MUの処理と同じ結果になる。
- 今回の実イベント4件ではp1/p2がすべて7-bit内であり、前節で記録したbit7-set置換値の差は発生しない。実際の出力byte列は上記4件すべて同じになると静的に再構成できた。
- ただし、ValleyBell converterとS-MUを実行してMIDIファイルを生成し、出力ファイルをbyte-for-byte比較したわけではない。これはソースコードとサンプルbytesに基づく独立した静的再構成であり、実行時の全経路や他ファイルでの一致を証明しない。

### 証拠上の意味と限界
- 実サンプルのUser SysEx commandに対して、互換動作の具体的な出力例を4件追加できた。これにより、単なるtoken仕様の類似だけでなく、実際の呼び出し値・slot内容から得られるpayloadも一致することを確認した。
- 一方、同じ出力を生むことは参照実装を見ていた事実や互換性意図と整合するが、直接のソースコードコピー/翻案を立証するものではない。また、独立実装だったことを証明するものでもない。
- provenanceの結論は変更しない。参照動作の確認・互換性意図は確認済み、直接GPLコードのコピー/翻案は未立証、BSD-3-Clauseでのライセンスクリアランスは未解決。

### 作業範囲
- private-data内の実G36サンプル4件と、S-MU `src/ui/player.cpp`、ValleyBell固定commitの `rcp2mid.c` を静的に照合。
- 製品ソース、サンプルファイル、build、tests、PR comment/stateは変更していない。


## 2026-12-22 — G36 User SysExの空slot・F7境界処理を追加確認

### S-MU側のheader normalization
- 現行 `src/rcp3.cpp` のUser SysEx slot解析では、24-byte templateの末尾に連続するF7を後ろから取り除き、取り除いたbyteがあれば長さを1 byte戻して終端F7を保持する。
- そのため、24 byte全体がF7のslotは空vectorにはならず、先頭のF7 1 byteを持つtemplateとして保持される。
- 24 byte内にF7がない場合は24 byteすべてを保持する。末尾にF7を追加する処理はplayer側にある。

### S-MU側のplayer動作
- `src/ui/player.cpp` の0x90..0x97処理は、template tokenを先頭から処理し、最初のF7をpayloadへ追加した時点でloopを終了する。
- loop終了後、payload末尾がF7でなければF7を追加し、payload sizeが1 byteより大きい場合に限り先頭へF0を挿入してMIDI eventを生成する。
- よって:
  - 全F7 slot: parserが保持したF7 1 byteで停止し、payload size=1のためイベントを生成しない。
  - 先頭F7のslot: 直ちに停止し、イベントを生成しない。後続byteがあっても無視される。
  - template途中のF7: そのF7までを出力対象とし、後続byteは無視される。
  - 24 byteにF7がないtemplate: 24 byteを処理し、playerが末尾F7を追加してイベントを生成する（payloadが空でない場合）。
- したがって、EVA3_22D slot 7で観測した「先頭F7、その後ろに00、末尾F7」という未使用templateは、呼び出された場合、S-MUでは最初のF7だけが残り、SysEx eventは生成されない。ただし実サンプルではslot 7を参照するcommandは確認されていないため、これは実装から導く条件付き評価であり、実データの再生結果ではない。

### ValleyBell側との照合
- 固定ValleyBell commitの `ProcessRcpSysEx()` は最初のF7を出力へ含めて即時returnする。User SysEx callerは、戻り値が1 byteで最後がF7なら追加F7を行わず、`syxLen > 1` の場合に限りMIDI eventを出力する。
- このため、全F7 template、先頭F7 template、途中F7の後ろにデータが残るtemplateはいずれも、最初のF7までの出力長が1 byteならイベントを出力しない点でS-MUと整合する。
- F7を含まない24-byte templateについては、ValleyBell callerが戻り値の末尾にF7を補い、S-MU playerも末尾にF7を補う。通常の7-bit data templateであれば両者の終端処理は整合する。
- これはコードの静的比較であり、これらの境界templateを実ファイルから再生・変換して両プログラムの出力ファイルを比較した結果ではない。

### 回帰テストの現状と不足
- 現行 `src/verify.cpp` のG36 player回帰テストは、slot 0に通常のtemplate `41 10 82 80 81 83 01 02 84 F7` を設定し、0x90 commandで期待SysExを検査する。
- このG36 player test自体には、全F7 slot、先頭F7＋後続data、途中F7＋後続data、F7なし24-byte templateを使う個別caseは確認できなかった。
- RCP2側にはUser SysExのdummy抑止を含む別テストがあるが、それはG36 player経路の境界条件を直接検証するものではない。
- 実データ4ファイルでは全F7 slotが存在する一方、そのslotを参照するcommandは見つからなかった。したがって、空slotの実データ存在は確認済み、呼び出し時の実サンプル挙動は未確認、実装から予測されるイベント抑止は静的に確認、という区別を維持する。

### 評価
- 今回確認した空slot/F7境界について、S-MUと固定ValleyBell実装の処理結果に明確な差は見つからなかった。
- 実装上は空slotとF7終端の扱いが合理的に整合しているが、G36専用回帰テストが不足している。特に実データで存在を確認した全F7 slotを使ったplayer-level testは、低コストで追加価値のある候補。
- provenance結論は変更しない。参照動作の確認・互換性意図は確認済み、直接GPLコードのコピー/翻案は未立証、BSD-3-Clauseでのライセンスクリアランスは未解決。

### 作業範囲
- S-MU `src/rcp3.cpp`, `src/ui/player.cpp`, `src/verify.cpp` と固定ValleyBell `rcp2mid.c`, `RCPFormat.txt` を静的に比較。
- 製品ソース、build、tests、サンプルファイル、PR comment/stateは変更していない。


## 2026-12-22 — G36 User SysEx回帰テストの検証強度を追加確認

### 既存テストの検査粒度
- 現行 `src/verify.cpp` の `check_rcp3_player()` は、期待するSysEx byte列と一致するeventが少なくとも1件存在するかを `user_sysex_ok` で判定する。
- ただし、SysEx eventの総数や期待byte列と異なる余分なSysEx eventの有無は検査していない。そのため、期待eventが重複出力された場合や、別の不正SysEx eventが追加された場合でも、当該判定だけでは検出できない。
- これは現行コードのテスト判定条件から分かる検査範囲の制限であり、実装に重複出力等の不具合が存在することを示すものではない。

### 境界テストの期待値と検査方法
- 既存の `check_rcp3_player()` は固定headerを構築し、slot 0のtemplateを `0x0B18 + 0x18` に配置し、track sequenceに0x90 commandとFE終端を置いて `ui::player::add_from_memory()` を呼ぶ。新しい境界caseも同じ公開player APIを使う構成が可能。
- ケースごとの期待結果:
  - 全F7 template: SysEx event 0件。
  - 先頭F7の後ろにdataを置くtemplate: 最初のF7で停止するためSysEx event 0件。
  - dataの後ろに途中F7、その後ろにもdataを置くtemplate: 最初のF7までを出力し、例えば `41 F7 01 02` なら `F0 41 F7` のevent 1件。
  - F7を含まない24-byte template: 24 byteを出力し、末尾F7を追加したevent 1件。
- 各caseは、単に期待byte列の存在を探すのではなく、SysEx eventを抽出して件数とbyte列全体を比較する方が強い。イベントなしcaseでは0件、出力caseでは1件を明示的に検査する。
- これらは現行実装と既存fixture構造から導いたテスト設計案であり、まだ追加・実行していない。

### テスト統合上の観察
- `check_rcp3_player()` は通常Note On/Offの検査とUser SysEx検査を同じfixtureで行い、global test flagsを通じてverify終了statusへ反映する。
- `check_rcp3_tick_order()` にはローカルのG36 fixture builderがあるが、現状のrecord配列はsequence recordを表し、headerのUser SysEx slotを設定する引数はない。
- したがって境界テストを追加する場合、単純にtick-order builderを流用するだけではslot templateを設定できない。専用の小さなfixture builderを作るか、builderにslot templateを明示的に渡せる形へ拡張する必要がある。
- 今回の調査では、専用builderの方が変更範囲を限定しやすいと判断した。ただし、実装変更は行っていない。

### 評価と作業範囲
- G36 User SysExのF7境界動作について、S-MUと固定ValleyBell実装の静的比較結果は前節から変更なし。新たに確認したのは、現行回帰テストの判定がevent存在確認に留まり、余分な出力を検出しない点。
- 参照動作の確認・互換性意図は確認済み、直接GPLコードのコピー/翻案は未立証、BSD-3-Clauseでのライセンスクリアランスは未解決。今回のテスト検査粒度の分析は、コード由来に関する証拠を追加するものではない。
- `src/verify.cpp` と関連ソースを読み取り、既存fixture構造・test flags・終了statusへの接続を確認。製品ソース、tests、build、サンプルファイル、PR comment/stateは変更していない。


## 2026-12-22 — G36 User SysExの置換値・連続checksum tokenを追加比較

### p1/p2が7-bit範囲外の場合
- S-MU現行 `src/ui/player.cpp` はtemplate token 0x80/0x81を `e.p1` / `e.p2` で置換し、値のbit7を検査せずpayloadへ追加し、checksumにも加算する。
- 固定ValleyBell commit `af54e53696698c2f49f205fc9ed9068f1a82306d` の `ProcessRcpSysEx()` は置換後の値を共通の7-bit判定へ通す。bit7が立っている場合はpayloadにもchecksumにも追加しない。
- よってp1/p2が0x80以上の場合、templateに0x80/0x81が含まれると両実装の出力byte列および後続checksumが異なり得る。S-MU側はSysEx payload内にbit7-set data byteを出力する可能性があり、通常のMIDI SysEx data byteの7-bit制約にも反する。
- `RCPFormat.txt` はp1/p2をSysEx streamで使用する「data bytes」と記述するが、この箇所にp1/p2の上限値を明示した記述は見つからなかった。MIDI SysEx data byteの7-bit制約からは0x00..0x7Fが妥当な入力範囲と考えられるが、G36 command recordのp1/p2フィールド自体が常に7-bit値に制限されることを、この資料だけで証明したわけではない。
- 4件の実G36 User SysEx callではp1/p2はすべて7-bit内であり、この差は観測されていない。今回の差は境界/不正入力時の実装差として扱い、通常ファイルで発生する既知不具合とは評価しない。

### 連続0x84 checksum token
- S-MUは `unsigned int checksum` を使い、0x84で `(0x100 - checksum) & 0x7f` を生成した後、その出力値もchecksumへ加算する。
- ValleyBellは8-bit `UINT8 chkSum` を使うが、0x84で同じ式の値を作り、共通の7-bit data処理で出力後にchecksumへ加算する。
- ValleyBell側の8-bit wrapとS-MU側の非wrap累積は、最終出力式が下位7-bitだけを見るため、0x84の出力値に関して合同となる。両者ともchecksum byte自身を次のchecksum計算へ加算する。
- したがって0x84が連続する場合も、同じ先行data列に対する出力は一致する。例えばchecksumが0x01の状態なら最初の0x84は0x7F、これを加算した後の次の0x84は0x00となる。これはコードの式からの静的導出であり、専用fixtureを実行した結果ではない。
- 0x83は両実装ともchecksumを0へ戻す。0x83を0x84の間に置いた場合も、それ以降はリセット後の値から再計算される。

### 未知high-bit token
- 0x80..0x84以外のhigh-bit token（F7を除く）について、S-MUは明示的にcontinueし、ValleyBellはdefault分岐後に共通7-bit判定で出力対象外となる。
- 出力byte列とchecksumへの影響はどちらも「無視」で一致する。違いはS-MUが無言でskipする一方、ValleyBellはunknown commandの診断メッセージを出す点。
- 今回の4実サンプルでは未知high-bit token、連続0x84、bit7-set p1/p2 callはいずれも確認できていない。

### 評価・作業範囲
- 新たに確認した具体的な動作差は、p1/p2のbit7-set置換値に対する7-bit filteringの有無。連続0x84と未知high-bit tokenの出力意味論は一致する。
- これらは参照実装との挙動比較であり、ソースコードの直接コピー/翻案を示す証拠ではない。参照動作の確認・互換性意図は確認済み、直接GPLコードのコピー/翻案は未立証、BSD-3-Clauseでのライセンスクリアランスは未解決のまま。
- S-MU `src/ui/player.cpp`、ValleyBell固定commitの `rcp2mid.c`、同commitの `RCPFormat.txt`、既存G36回帰テストを読み取り比較。製品ソース、tests、build、サンプルファイル、PR comment/stateは変更していない。


## 2026-12-22 — G36 User SysEx p1の16-bit recordと8-bit command parameterを区別

### G36 record layoutとS-MU parser
- 固定ValleyBell commitの `RCPFormat.txt` はG36 sequence recordを6 byteとし、byte 0=command、byte 1=p2、byte 2..3=p0（16-bit delay）、byte 4..5=p1（16-bit note duration/param1）と記載する。
- S-MU `src/rcp3.cpp` は同じ配置を読み、`sequence_event.p1` を `u16` として保持する。したがってparser段階ではp1の上位byteも保持され、7-bit validationは行わない。
- S-MU `src/ui/player.cpp` のUser SysEx置換では `u8 value = token` に対して `value = e.p1` を行うため、C++の整数変換によりp1の下位8-bitだけが使われる。p2はrecord上も8-bitである。

### ValleyBellとの厳密な比較
- 固定ValleyBell `rcp2mid.c` はG36 record読み込み時に `cmdP1 = rcpData[inPos + 0x04]` とし、同時にnote duration用の `cmdDurat = ReadLE16(&rcpData[inPos + 0x04])` を別に保持する。
- User SysExの `ProcessRcpSysEx()` は `UINT8 param1` を受け取る。つまりG36 p1の下位8-bitがSysEx parameterとして渡される。S-MUの `u16` から `u8` への変換と同じ下位8-bit semanticsであり、p1の上位byteをSysEx parameterとして使う差は確認されない。
- よって、前節の7-bit境界差は「16-bit p1全体の扱い」の差ではなく、p1の下位byte（および8-bit p2）が0x80..0xFFの場合に、S-MUがbit7-set byteを出力・checksum加算し、ValleyBellがそれを除外する差である。
- p1が例えば0x0180の場合、両実装ともUser SysEx parameterとしては0x80を受け取る一方、note durationとしては0x0180を保持する。これはG36 recordの同じ2-byte fieldをcommandごとに異なる幅で解釈する設計であり、両実装で一致する。
- RCPFormat.txtのp1/p2説明はSysEx内で使用するdata bytesとしているが、G36のcommand parameter低位byteに対する明示的なvalidation ruleは確認できなかった。従って0x80..0xFFを「仕様上必ず不正」と断定せず、MIDI SysEx data byteの7-bit制約に照らした互換性/入力検証上の境界差として扱う。

### 評価・作業範囲
- G36 p1のrecord storage widthは16-bit、User SysEx parameter widthは8-bit。S-MUとValleyBellの切り出し方は一致し、差は切り出した8-bit値への7-bit filteringの有無に限定される。
- 既存の実サンプル4件ではUser SysEx呼び出しのp1/p2はすべて7-bit内で、この差は発生していない。
- S-MU `src/rcp3.cpp`, `src/rcp3.h`, `src/ui/player.cpp`、ValleyBell固定commitの `rcp2mid.c` / `RCPFormat.txt` を静的に比較。製品ソース、tests、build、サンプルファイル、PR comment/stateは変更していない。provenance評価は変更しない。


## 2026-12-22 — 4件の実G36ファイル全体でp1の幅・用途を集計

### 走査対象と完全性
- private-data repositoryのbranch `analysis/recomposer95-disasm` にある以下4ファイルをGitHub Contents APIからbase64で取得し、メモリ上でdecodeして走査した。
  - `G36_DATA/EVA3_22D/EVA3_22D.G36` — SHA `1af5ca8b7ef99393f8ac214884bae5f75ee2798c`、19,650 bytes、18 tracks。
  - `G36_DATA/85SO018A/85SO018A.G36` — SHA `3a3e9de58c547d0ca221aebc6940d3a55350f700`、59,396 bytes、36 tracks。
  - `G36_DATA/SAKURA/SAKURA.G36` — SHA `cb2ee8384fe87755a65be332253b56fff6fccdb6`、37,110 bytes、36 tracks。
  - `G36_DATA/TAKARAJI/TAKARAJI.G36` — SHA `02f11e2a286759515a027f7a468811ac839803d9`、105,638 bytes、36 tracks。
- 固定headerのtrack count、track headerのencoded length、6-byte sequence recordを使って全trackを走査。各trackでFE recordまで読み、4ファイル合計126 tracks / 33,839 recordsを確認した。宣言track数分を走査でき、track lengthの範囲外やFE終端欠落は検出されなかった。

### p1上位byteの用途別集計
- 33,839 records中、note event（command byte 0x00..0x7F）は21,904件。そのうちp1の上位byteが0以外のものは4,785件。
- command event（0x80..0xFF）は11,935件。そのうちp1上位byteが0以外のものは5,269件。ただし、この値をそのまま16-bit command parameter利用と解釈してはいけない。
- うちF6/F7 comment/continuation recordsは5,253件で、p1上位byteが0以外のものは5,251件。RCPFormat.txtではG36 F6 commentの5 parameter bytesを文字データとして使い、F7はcontinuationと説明されるため、これらはnote durationのような数値p1とは意味が異なる。
- F6/F7以外のcommand recordsでp1上位byteが0以外のものは18件。commandごとの意味が異なるため、個別のparameter semanticsを確認せず一律に16-bit利用または不正値とは判定できない。

### User SysExへの限定結果
- User SysEx command 0x90..0x97は4ファイル合計4件。p1上位byteが0以外のcallは0件、p2が0x80以上のcallも0件。
- したがって、今回の実サンプル全record走査でも、User SysEx callにおいてS-MUとValleyBellの7-bit filtering差が実際に発生する入力は見つからなかった。
- ただし4ファイルという限定サンプルの結果であり、G36全体の仕様制約や全ファイルでの不在を証明しない。

### 評価・作業範囲
- p1上位byteの出現頻度を単純にUser SysEx parameterの幅へ一般化できないことを確認した。note recordsでは16-bit duration、F6/F7ではcomment text/continuationなど、record fieldの用途はcommand依存である。
- 4実ファイルでのUser SysEx parameterはすべて7-bit範囲内という既知結果を、全record走査でも再確認した。前節のS-MU/ValleyBell境界差の評価は変更しない。
- 調査対象は上記4 sample、S-MUのG36 record parser、固定ValleyBell RCPFormat.txt。ファイルは読み取りのみ。製品ソース、tests、build、sample files、PR comment/stateは変更していない。
- provenance評価は変更しない。参照動作の確認・互換性意図は確認済み、直接GPLコードのコピー/翻案は未立証、BSD-3-Clauseでのライセンスクリアランスは未解決。


## 2026-12-22 — G36全record集計のTrack End除外に関する訂正

### 前回集計の訂正
- 前節で「F6/F7以外のcommand recordsでp1上位byteが0以外のものは18件」と記載したが、個別レコードを再抽出したところ、この18件はすべてcommand byte 0xFE（Track End）だった。
- 走査集計ではFE recordを集計へ加算した後にtrack走査を終了していたため、Track Endの終端markerが通常commandの集計に混入していた。
- よって「F6/F7以外の実コマンドにp1上位byteが0以外のものが18件」という前回記述は誤り。Track Endを除外すると、この4ファイルでは該当する実コマンドrecordは0件。
- 4ファイルのUser SysEx 0x90..0x97が4件で、p1上位byte非zero / p2 bit7-setがいずれも0件という結果には影響しない。

### 修正後の評価
- note eventのp1上位byte非zeroは16-bit note durationとして現れる。
- F6/F7の高bit parameter領域はcomment text/continuationとして現れる。
- User SysExを含むF6/F7以外の実commandでは、今回の4ファイルにp1上位byte非zeroの例は確認されなかった。
- これは4ファイルの実データに限定した観測であり、G36仕様全体の制約を証明するものではない。
- 前回の集計誤りを訂正するもので、provenance評価（参照動作の確認・互換性意図は確認済み、直接GPLコードのコピー/翻案は未立証、BSD-3-Clauseでのライセンスクリアランスは未解決）は変更しない。
- private sample filesを読み取り再走査し、個別のFE record 18件を確認。製品ソース、tests、build、sample files、PR comment/stateは変更していない。


## 2026-12-22 — G36 User SysExの実装コミット時系列とchecksum修正過程

### 対象コミットと順序
- `e160c5e43aa73b4ecd261ac8e18ce67729aa0d5f`（2026-11-01 04:41:53 UTC）: G36 headerの8 User SysEx slotをparseする変更。
- `a28b0b829c1527a15ef998216b204db3b016e3f4`（04:42:14 UTC）: command 0x90..0x97をMIDI SysEx eventへ変換する初期実装。
- `60e0652d2ed568f22975983b559a253fd59c0755`（04:42:30 UTC）: all-F7/empty slotで終端F7を1 byte保持するようparser条件を修正。
- `00d6ea4661cf075c56a4f91854e1267ce464a0d9`（04:42:53 UTC）: User SysEx token置換値とchecksumの処理を共通化し、置換後の値もchecksumへ加算するよう修正。commit messageは `Match G36 user SysEx checksum substitution semantics`。

### 初期実装からの具体的な修正点
- `a28b0b8` の初期コードでは、literal tokenだけをpayloadへ追加しchecksumへ加算していた。0x80/0x81/0x82の置換値はpayloadへ直接pushするだけでchecksumへ加算されず、0x84で生成したchecksum byteも次のchecksum状態へ加算されていなかった。
- `00d6ea4` では `u8 value` にliteral/置換値/0x84生成値を集約し、0x83とunknown high-bit tokenはcontinueで除外したうえで、共通処理 `payload.push_back(value); checksum += value;` を適用する形へ変更された。
- 固定ValleyBell `ProcessRcpSysEx()`（commit `af54e53696698c2f49f205fc9ed9068f1a82306d`）も、token置換後に7-bit判定を行い、出力したdata byteをchecksumへ加算する。0x84の生成値も同じ共通経路で加算される。したがって、`00d6ea4` は実際にValleyBellのchecksum意味論との不一致を修正したものとコード差分から確認できる。
- S-MU側はvector payload、range-for、u8 value、C++ switch/continueを使用し、ValleyBell側は入力/出力bufferのindex、for loop、data変数、7-bit判定を使用する。token種別と必要な演算が一致するのはformat/reference semanticsに由来する。一方、アルゴリズムの共通化後の制御構造には類似性があるため、「処理構造が完全に独立」とまでは評価しない。
- `60e0652` はpayloadが全F7でlengthが0になるケースも1 byte保持する修正。初期条件 `length > 0` を外した変更であり、実データでall-F7 slotが存在することは別調査で確認済み。ただし、そのslotが呼び出された実例は4サンプルでは確認していない。

### Provenance評価
- これらのコミット履歴は、G36 User SysEx実装が一度で完成したのではなく、初期実装後にchecksum semanticsとempty-slot semanticsを修正した経緯を示す。
- `00d6ea4` のcommit titleと差分は、ValleyBell reference semanticsに合わせる意図を強く示す。これはreference behaviorの利用・互換性確認の証拠であり、GPLソースの直接コピー/翻案を単独で証明するものではない。
- 現在の差分で長い逐語的一致は確認していないが、token switchとchecksum処理は同一仕様を実装するため自然に対応する部分であり、構造類似性を過小評価しない。
- 結論は変更なし：reference behaviorの利用・互換性意図は確認済み。直接GPLコードのコピー/翻案は未立証。clean-room independenceも未証明。BSD-3-Clauseでのライセンスクリアランスは未解決。

### 作業範囲
- S-MU上記4 commitのmetadata/diffと、ValleyBell固定commitの `ProcessRcpSysEx()` を静的比較した。
- 製品ソース、tests、build、sample files、PR comment/stateは変更していない。今回の変更はこのLOG追記のみ。


## 2026-12-22 — G36 User SysEx実装直前の会話履歴確認

### 履歴上の実装判断
Private history `analysis/recomposer95-disasm/ChatGPTの履歴/conversations-000-RCP-only.txt` のG36実サンプル診断からUser SysEx実装に移る箇所（当該ファイルの134831行付近）を確認した。

記録されている順序：
1. 4つのG36実データをコマンド単位で調査。
2. `EVA3_22D.G36` に `0x90`、`0x92`、`0x93` が各1件あり、headerに8個のUser SysEx slotがあると報告。
3. slot 0/2/3の名称（GS MASTER VOLUME / GS MASTER PANPOT / GS SYSTEM RESET）を確認したと記録。
4. ValleyBell reference converterも `0x90..0x97` をheader-defined SysExとして扱うと記録。
5. 次の作業として8 slot parsing、p1/p2 replacement、Roland checksum、実データ回帰テストを列挙。
6. 続くassistant記録では、reference converterの処理を確認し、p1/p2/channel置換および `0x83`/`0x84` checksum tokenを実装方針に含めたと説明。
7. その後、実装と回帰テストをbranchへ反映したと記録し、CI #729へ進んでいる。

### 会話履歴から確認できること／できないこと
- 確認できる：User SysEx実装前に、実サンプルに現れるコマンドとheader slotを調べ、ValleyBellの動作を参照して実装範囲を決めたという作業経緯。
- 確認できる：会話記録のこの実装直前区間には、ValleyBellの `ProcessRcpSysEx()` のソース本文をそのまま貼り付けた発言は見当たらない。また、この区間にはUser SysEx実装について明示的に「コードをコピーせず独立実装する」と再確認した発言も見当たらない。
- 確認できない：この会話区間に表示されていないツール取得・別会話・モデルに渡されたソースコンテキストの全範囲。したがって、履歴にコード貼付が見えないことを、参照ソースを見ていない証拠として扱わない。
- 確認できない：実装コードを生成する際に、参照ソースの本文がモデル入力に含まれていたか、どの程度逐語的な内容がモデルに提示されていたか。

### Provenance評価への影響
この履歴は、G36 User SysExが単なる一般仕様だけでなく、ValleyBell converterの具体的な処理動作を調査・参照したうえで実装されたことを補強する。一方、コード本文の直接提示・コピー・翻案を裏付ける証拠はこの履歴区間からは得られない。実装時点の明示的な独立実装宣言も確認できないため、G36 parser初期会話にあったno-copy方針をUser SysEx実装へ自動的に拡張してはならない。

従来の結論を維持：reference behaviorの利用・互換性意図は確認済み。直接GPLコードのコピー/翻案は未立証。clean-room independenceも未証明。BSD-3-Clauseでのライセンスクリアランスは未解決。

### 作業範囲
- Private historyの該当会話区間を読み、発言順序と記載内容を確認。
- 公開repoの製品コード・テスト・ビルド・サンプル・PR状態は変更していない。今回の変更はこのLOG追記のみ。


## 2026-12-22 — G36全体の事前no-copy方針とUser SysEx差分の再評価

### 追加で確認した会話履歴
Private history `conversations-000-RCP-only.txt` のG36パーサー着手時（132202–132250行付近）に、ユーザーがValleyBell/MidiConverters、`RCPFormat.txt`、`rcp2mid.c` を参考資料として提示している。その後のassistant記録には、MidiConvertersがGPL-2.0であることを認識し、`rcp2mid.c` のコードをBSDライセンスのS-MU2000へそのままコピーせず、仕様を参考に独立実装する方針が明記されている。

この方針はUser SysExの個別実装より前に示されたG36作業全体の方針である。したがって、User SysExの履歴に同じ宣言が繰り返されていないことだけをもって、独立実装方針が適用されなかったと解釈するのは適切でない。一方、この宣言だけで後続コードが実際に独立実装されたと証明されるわけでもない。

### 初期User SysEx実装とValleyBell関数の差分を再確認
S-MU commit `a28b0b829c1527a15ef998216b204db3b016e3f4` の初期実装と、ValleyBell固定commit `af54e53696698c2f49f205fc9ed9068f1a82306` の `ProcessRcpSysEx()` をソース本文で比較した。

共通する意味論・処理単位：
- token `0x80` / `0x81` / `0x82` をp1/p2/MIDI channelへ置換。
- `0x83` でchecksumを0に戻す。
- `0x84` で `(0x100 - checksum) & 0x7f` を生成。
- `0xF7` で終端し、生成データにF7を含める。
- literal/置換値をSysEx payloadへ出力し、checksumへ反映する（初期S-MU実装では置換値のchecksum加算が欠け、後続commitで修正）。

構造上の差異：
- ValleyBellは `UINT16 inPos/outPos` と `UINT8 data` を用いたfor-loopで、bit7判定の内側にswitchを置き、7-bit dataだけを出力・checksum加算する。
- S-MUはrange-forでtemplateを走査し、F7をswitch外で先に処理し、token switchとvectorへのpushを用いる。
- S-MUは `0x83` と未知high-bit tokenで `continue` する共通value処理へ後続修正した。ValleyBellは `0x83` の後も共通のbit7判定へ進み、未知high-bit tokenは警告後に出力されない。
- S-MUはplayer側でF7欠落時にF7を補う。ValleyBell側は関数return後のcallerがF7を補う。
- 初期S-MU実装の未知high-bit tokenコメントは「matching the reference converter」と明示し、参照挙動を意識している。

### Provenance評価の更新
- G36着手時にGPL-2.0を認識し、no-copy・独立実装方針を事前に明示していたという緩和材料が追加された。これはUser SysExにもプロジェクト方針として関係するが、実際のコード生成過程を証明するものではない。
- ソース比較では、トークン対応とchecksum演算は仕様上必須の意味論として一致する。初期S-MU実装にはchecksum加算の欠落があり、後続commitで独自のC++構造により修正された履歴がある。現時点で長い逐語的一致、同じ関数本体、同じ変数配置・制御フローは確認していない。
- ただし、S-MU実装者がValleyBellの具体的な関数挙動を確認し、未知tokenの扱いまで参照converterに合わせようとしたことは明白である。参照ソースへのアクセス・知識の独立性（clean-room）は主張できない。

結論の精度を更新：G36全体に事前no-copy方針があったことは確認済み。User SysExはValleyBellの具体的な動作を参照して実装された。直接コピー・実質的翻案を示す証拠は現時点で確認していないが、clean-room独立性は未証明。BSD-3-Clauseでのライセンスクリアランスは、法的評価なしには確定できない。

### 作業範囲
- Private historyのG36着手時記録、S-MU User SysEx関連4 commitのdiff、ValleyBell固定commitの `ProcessRcpSysEx()` 本文を静的比較。
- 製品ソース・テスト・build・sample・PR状態は変更していない。今回の変更はLOG追記のみ。


## 2026-12-22 — G36 User SysEx実装前のProcessRcpSysEx調査履歴を追加確認

### 実装前のRCP2調査履歴
Private history `analysis/recomposer95-disasm/ChatGPTの履歴/conversations-000-RCP-only.txt` で、G36パーサー着手より前のRCP2 SysEx調査区間を再確認した。

- `ProcessRcpSysEx()` がValleyBellの `rcp2mid.c` にある関数として明示されている。
- 関数の動作として、`0x80`〜`0x84` と `0xF7` の処理、および未知のhigh-bit byteを警告してスキップする処理が説明されている。
- この説明は参照ソースの確認結果として記録され、固定commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01` のURLも示されている。
- したがって、G36 User SysEx実装開始前から、同じ関数の具体的な動作を調査・把握していたことは確認できる。

### 証拠の限界
- 今回確認した会話履歴には、`ProcessRcpSysEx()` の関数本体全体を会話本文へ貼り付けた記録は見つからなかった。
- ただし、本文の貼り付けがないことは、GitHub閲覧・ツール取得など別経路でソースを参照できなかったことを意味しない。
- また、関数の動作を事前に知っていたことは確認できるが、2026-11-01のUser SysEx実装コミット生成時に関数本文がモデル入力コンテキストへ含まれていたかは確認できない。
- 履歴のエクスポートには、当時のモデル入力全体・ツール呼び出しの完全なトレースが含まれていないため、入力コンテキストの厳密な再構成はできない。

### Provenance評価
- G36着手時のno-copy・独立実装方針は、User SysEx実装より前に明示されていた。
- User SysEx実装前に、ValleyBellの `ProcessRcpSysEx()` の具体的な動作を調査していたことも確認できる。
- これはreference behaviorへの意識的な依存を示す一方、ソースコードの直接コピー・実質的翻案を証明するものではない。
- 逆に、関数本文が履歴に貼られていないことだけで、実装時に参照ソース本文を利用していないとも証明できない。

結論：reference behaviorの利用・互換性意図は確認済み。G36作業全体のno-copy方針も確認済み。直接GPLコードのコピー/翻案は未立証。clean-room independenceは未証明。BSD-3-Clauseでのライセンスクリアランスは未解決。

### 作業範囲
- Private historyのRCP2 SysEx調査区間、G36着手時の会話、User SysEx関連コミット時系列を照合。
- 今回はこのLOG追記のみ。製品ソース、tests、build、samples、PR comment/stateは変更していない。


## 2026-12-22 — 実装前履歴に残るrcp2mid.c呼び出し側ソース断片を確認

### 追加で確認した会話記録

Private history `analysis/recomposer95-disasm/ChatGPTの履歴/conversations-000-RCP-only.txt` の約28,891〜29,283行（G36 User SysEx実装より前）を再確認した。

- 先行するassistant発言で、`/tmp/rcp2mid.c` の `sed -n '840,1010p'` と `sed -n '1530,1640p'` を実行して出力を貼るよう依頼している。
- その直後のuser発言に、実際のソース断片が貼られている。
- 840〜1010行の断片には、ValleyBellのトラックイベント処理中の `0x90..0x97` 分岐が含まれ、`ProcessRcpSysEx(usrSyx->dataLen, usrSyx->data, tempArr, cmdP1, cmdP2, midChn)` の呼び出し、F7補完、空イベント抑止が見える。
- 同じ断片には `0x98` SysExの処理でも `ProcessRcpSysEx()` を呼び出す箇所が含まれる。
- 1530〜1640行の別断片には、イベントレコードの読み取りやF8/F9等の処理が含まれる。

### 重要な区別

この記録により、G36 User SysEx実装より前に、`rcp2mid.c` の実ソース断片（少なくとも関数呼び出し側と周辺処理）が会話へ貼られていたことは確認できる。単にURLや関数名、動作説明だけが共有されていたという前回の記述より、参照ソースへの具体的な接触を示す証拠が一段強くなった。

ただし、今回確認した貼付範囲は `ProcessRcpSysEx()` の**呼び出し側**であり、関数定義・関数本体ではない。置換処理やチェックサム計算の内部実装がこの断片に含まれていたとは言えない。

また、この履歴が示すのは当該ソース断片が会話に現れたことまでであり、2026-11-01のG36 User SysExコード生成時にモデル入力へ含まれたコンテキスト全体や、別の取得経路の有無までは復元できない。

### Provenance評価への影響

- 実装前にValleyBellの呼び出し側コードとF7補完・空イベント抑止の具体的な実装を見ていたことは確認済み。
- 実装前に `ProcessRcpSysEx()` の呼び出し契約（引数、戻り値、呼び出し箇所）を見ていたことも確認済み。
- 関数本体の直接提示・コピーを示す証拠は、この該当履歴断片からは確認できない。
- 以前から確認済みの関数動作の説明・固定commit参照と合わせると、ValleyBellの具体的なUser SysEx挙動を知った状態で実装に進んだことは、より明確になった。
- これは参照・挙動依存の証拠であり、GPLコードの直接コピーまたは実質的翻案を単独で立証するものではない。no-copy方針の存在も、実装の独立性を自動的に証明しない。

結論：参照ソースの具体的な呼び出し側コードを実装前に閲覧していたことを追加確認。関数本体の貼付・直接コピーは未立証。clean-room independenceは未証明。BSD-3-Clauseでのライセンスクリアランスは引き続き未解決。

### 作業範囲

- Private historyの約28,891〜29,283行を読み、ソース断片の内容とUser SysEx実装との時系列を照合。
- 今回の変更はこのLOG追記のみ。製品ソース、tests、build、samples、PR comment/stateは変更していない。

## 2026-12-22 — ProcessRcpSysEx関数定義位置と履歴中のソース抜粋範囲を照合

### 参照ソース上の関数定義

固定commit `af54e53696698c2f49f205fc9ed9068f1a82306` の `rcp2mid.c`（blob `09f84edd986cbb9765230d63e54af1906a79ade7`）を再取得し、`ProcessRcpSysEx` の全出現位置を確認した。

- 148行目：関数プロトタイプ宣言。
- 947行目および977行目：User SysEx／通常SysEx処理からの呼び出し。
- 1832行目：関数本体の定義開始。

関数本体は1832行目から始まり、`0x80`〜`0x84` の置換、checksum更新、F7終端、未知high-bit値の警告・スキップを含む。

### Private history内のコード貼付範囲との照合

`conversations-000-RCP-only.txt` に残る `sed -n` コマンドを全件抽出し、ValleyBellの `/tmp/rcp2mid.c` を対象とした実行・出力範囲を照合した。

確認できた主要なソース貼付範囲：
- 840〜930行、840〜1010行：トラックイベント処理。947行・977行の `ProcessRcpSysEx()` 呼び出し側を含む。
- 1360〜1445行：トラック変換処理の後半。
- 1450〜1535行、1530〜1640行、1460〜1680行：事前解析処理など。

これらの最大行は1680行であり、関数本体の開始位置1832行には届かない。履歴内で `ProcessRcpSysEx` を含む記録も全件確認したが、関数定義本文の貼付は見つからなかった。また、関数本体の内部実装を直接表示する `grep -A` 等のコマンド記録も見つからなかった。

### 判定と限界

- **確認済み：** 実装前に、参照ソースの関数プロトタイプ・呼び出し側・引数・戻り値の利用方法を含む実コード断片が会話に貼られていた。
- **確認済み：** 今回確認したPrivate historyのソース抜粋コマンド／出力には、関数本体の定義（1832行目以降）は含まれていない。
- **確認済み：** 別の実装前調査履歴では、関数内部の動作（置換コード、F7、未知high-bit値の扱い）が文章で具体的に説明されていた。
- **未確認：** 会話履歴に記録されていないGitHub閲覧・ツール取得・別会話など、別経路で関数本体を参照したかどうか。
- **未確認：** 実装時点のモデル入力コンテキスト全体。履歴エクスポートだけでは、当時の入力内容を完全には再構成できない。

したがって、「保存された会話履歴に関数本体の貼付は見つからない」は強く確認できたが、「実装時に関数本体を見ていなかった」とまでは結論できない。関数内部の動作を知っていたことと、関数本体の表現を参照したことは区別する。

### Provenance評価

前回までの結論を維持する。ValleyBellの具体的な処理動作・呼び出し契約を実装前に調査・参照していたことは確認済み。関数本体の直接貼付・直接コピー・実質的翻案は、今回の履歴証拠からは立証されない。clean-room independenceは未証明。BSD-3-Clauseでのライセンスクリアランスは未解決。

### 作業範囲

- ValleyBell固定commitの関数出現位置と定義本文を確認。
- Private historyの `sed -n` コマンド312件および `ProcessRcpSysEx` 出現箇所を再検索し、関数定義行との範囲照合を実施。
- 今回の変更はこのLOG追記のみ。製品ソース、tests、build、samples、PR comment/stateは変更していない。


## 2026-12-22 — G36 F8/F9ループ回数の参照仕様とプレイヤー実装を照合

### 参照仕様・実装

ValleyBell固定commit `af54e53696698c2f49f205fc9ed9068f1a82306` の `RCPFormat.txt` と `rcp2mid.c` を照合した。

- `RCPFormat.txt` 196〜197行：F8は `p0` がループ回数（0は無限）、F9の `p0` は常に1。ループは入れ子可能。
- 同仕様書212行：F0〜FFコマンドの `p0` は遅延時間としては無視。
- `rcp2mid.c` 1541〜1570行：G36を含むRCP3形式のトラック処理で、F9時にループ開始位置・tick・カウンタを保存し、F8時にF8自身の `cmdP0Delay` を判定に使う。有限回数なら開始位置へ戻り、`cmdP0Delay == 0` ならループ位置/tickを記録してトラック走査を終了する。

### S-MU G36プレイヤー実装

対象：`src/ui/player.cpp`（branch `feature/rcp2-parser-skeleton`、blob `94b4782cd0957e04bb863aec8fedfb08772b9d7a`）

- `rcp3.cpp` 75〜76行で、各6バイトレコードの `p0` はレコード自身のオフセット+2から16bitで読み取られる。
- `player.cpp` 280〜283行のF9処理は、F9レコード自身の `e.p0` を `loop_frame.limit` に格納する。
- `player.cpp` 269〜278行のF8処理は、F8自身の `e.p0` を読まず、F9で保存した `frame.limit` と完了回数を比較する。

仕様どおりF9の `p0=1` であれば、F8に指定されたループ回数にかかわらず、最初のF8で `completed == limit == 1` となり、ループを終了する。このため、F8の `p0=2` などの有限ループを複数回展開できない可能性が高い。さらにF8の `p0=0`（無限ループ）も、参照実装のようなループ位置記録・走査終了ではなく、保存済みlimitに従う処理となる。

### テスト範囲の区別

- `src/verify.cpp` の `check_rcp_counted_loops()`（約1785〜1910行）にはF8/F9の有限ループテストがあるが、これはRCP2側の `rcp::sequence_event` / `expand_note_key_signature_tempo_timeline()` を対象とする。
- G36側の `check_rcp3_player()`（約2646行以降）は通常ノート・User SysExを確認するが、F8/F9のループ展開を検証していない。
- よって、RCP2側のループテスト成功をG36プレイヤーのF8/F9動作の裏付けとして扱ってはならない。

### Provenance評価

今回確認したのは、G36のループ処理に関する仕様・参照実装とS-MU実装の対応および互換性差である。S-MUのループ処理は、F9開始位置を保存しF8で戻るという大枠の構造は参照実装と共通するが、ループ回数を取得するレコードが仕様・参照実装と異なる。これは動作上の不一致を示すものであり、コードのコピー/翻案を示す証拠ではない。

実装前の会話履歴にF8/F9参照関数本体が貼られていたか、実装時のモデル入力に含まれていたかは、今回確認できていない。clean-room independenceの判断材料にはしない。

### 作業範囲

- RCPFormat.txtのF8/F9仕様、ValleyBell rcp2mid.cのG36トラック処理、S-MU G36 parser/player、verify.cppのRCP2/G36テスト境界を照合。
- LOG.md以外の製品ソース、tests、build、samples、PR comment/stateは変更していない。


## 2026-12-22 — G36 FC/FD小節リピート処理の参照実装・仕様・テスト範囲を照合

### 仕様上のG36 FCレコード

ValleyBell固定commit `af54e53696698c2f49f205fc9ed9068f1a82306` の `RCPFormat.txt` 199〜209行を確認。

- FCの `p0`：繰り返す小節番号（0は先頭、1は最初のFD後など）。
- G36のFCの `p1`：小節内の先頭コマンド番号。最初のコマンドIDは `0x30`。
- G36のジャンプ先オフセット：`0x2E + (p1 - 0x30) * 6`。
- FCが別のFCを指す連鎖があり、最終FCの参照先の処理後は最初のFC直後へ戻る。
- FDは小節終端。
- F0〜FFコマンドではp0の遅延としての意味は無視。

### パーサーのフィールド対応

S-MU `src/rcp3.cpp` 75〜76行は、6バイトレコードを `p2=data[pos+1]`、`p0=LE16(data+pos+2)`、`p1=LE16(data+pos+4)` として読む。仕様どおりのフィールド配置であり、p0/p1の取り違えは確認されない。

### ValleyBell参照実装

`rcp2mid.c` のG36トラック処理（固定commit内のPreparseRcpTrack/トラック処理。FC/FDの該当箇所は約1574〜1640行）：

- トラック開始時に `measPosCount=0` とし、先頭コマンド位置を `measurePos[0]` に記録してカウントを1にする。
- FCのG36分岐で、p0を小節番号、p1をコマンドIDとして読む。
- p1から `0x002E + (p1 - 0x0030) * 6` の相対バイト位置を算出。
- `parentPos` がなければFC直後の位置を保存し、FC連鎖をたどる。参照先がFCでなくなるまで連続処理する。
- 参照先のFDに到達すると、`parentPos` に戻して親側の処理を続け、FD位置を小節位置配列へ追加して小節数を進める。
- FCが既にリピート処理中に現れた場合は、親位置へ戻る。
- 無効な小節番号や自己参照相当のケースは、主に警告/ループ終了として処理を継続する。

### S-MU G36プレイヤー実装

対象：`src/ui/player.cpp`（branch `feature/rcp2-parser-skeleton`、blob `94b4782cd0957e04bb863aec8fedfb08772b9d7a`）、実装commit `dcb61aabe7fcc0de24818c4662b956e4d631f84b`（2026-10-31）。

- `measure_count` を1から開始し、FDごとに増やす。
- FCでは `e.p0` を小節番号として `measure_count` と比較し、`e.p1` から `0x30` を引いてシーケンス配列インデックスを得る。
- `repeat_return` に最初のFC直後のイベントインデックスを保存。
- `following_fc_chain` が真である間は、FC連鎖中として親位置への復帰を保留し、FCからFCへの連鎖をたどる。
- 参照先のFDでは保存済みの `repeat_return` に戻り、カウントを進める。
- FCがリピート処理中に再出現した場合（FC連鎖の継続中を除く）は、保存した親位置へ戻る。
- 不正な小節番号、ID範囲外、FE参照、自己参照をエラーとしてトラック変換を拒否する。
- `steps_left = sequence.size() * 128 + 1` によって展開処理の上限を設ける。

### 対応関係と実装上の差

**意味・状態遷移上の対応**
- S-MUの `repeat_return` は参照実装の `parentPos` に対応する。
- `following_fc_chain` は参照実装の「FC -> FC -> ... を親復帰せず追跡する」処理を明示的な状態フラグに分けたものと読める。
- FCのp0/p1、G36コマンドID変換、FDでの親位置復帰は、仕様・参照実装と整合する。
- よって、前回の調査開始時に示した「p0/p1の対応が違う可能性」は否定された。フィールド対応の不一致は確認されない。

**内部表現・エラー処理の差**
- ValleyBellは生ファイルのバイト位置 `inPos/parentPos` と `measurePos[]` を使う。S-MUは解析済みレコードの配列インデックスと `repeat_return` を使う。
- ValleyBellは小節位置配列を保持し、FCのp0を配列件数と比較する。S-MUは `measure_count` で件数だけを保持し、p1から直接配列インデックスを算出する。
- ValleyBellは無効な参照を警告してそのFC処理を抜けるケースがある。S-MUは不正参照をエラーとして変換全体を拒否する。
- S-MUは展開ステップ上限を持つ。今回確認した参照箇所には同等の一般的なステップ予算は見られない（参照側には個別の再帰/オーバーフロー防止条件あり）。
- `repeat_return` と `following_fc_chain` の組み合わせは、`parentPos` とFC連鎖ループを別状態に分けた実装であり、表現・制御構造は同一ではない。

### テスト範囲

`src/verify.cpp` のFC/FD詳細テスト（`check_rcp_fc_repeats()`、約1990行以降）と、FD復帰・FC連鎖・不正参照のテスト（約2020〜2090行）はRCP2側の `rcp::sequence_event` / `expand_note_key_signature_tempo_timeline()` を対象とする。

G36側の `check_rcp3_player()` は通常ノートとUser SysExを検証するが、今回確認した範囲ではG36 FC/FDの合成シーケンスを通す回帰テストは見つからなかった。後半のG36サンプル統計処理はFC/F8/F9/FEの件数を数えるだけで、展開結果を検証するものではない。

したがって、RCP2側のFC/FDテストをG36側の実装検証として扱わない。G36のFC連鎖、FD復帰、不正ID、循環参照、展開上限は専用テストが必要。

### Provenance評価と限界

- 参照実装とS-MU実装には、FC連鎖・親位置保存・FDでの復帰という同じ仕様上の状態遷移がある。
- S-MUの変数名・データ構造・インデックス表現・エラー処理は参照実装と異なる。
- これらの差は独立した実装と整合する要素だが、アルゴリズムの対応関係が強いこと自体は否定できない。
- 直接コピー/実質的翻案を立証する長い一致コード片は、今回の差分・該当関数比較では確認していない。
- Private historyは今回の取得で404となり、FC/FD実装前の会話に参照関数本体や具体的ソース断片が提示されていたかを新たに監査できなかった。実装時のモデル入力コンテキストも復元できない。
- よって、参照挙動を知っていた可能性とソース表現を直接参照したかどうかを区別する。clean-room independenceは未証明、BSD-3-Clauseでのライセンスクリアランスは未解決。

### 作業範囲

- RCPFormat.txtのFC/FD仕様、ValleyBell固定commitのG36 FC/FD処理、S-MU G36 parser/player、verify.cppのRCP2/G36テスト境界を照合。
- 今回の変更はLOG.mdの追記のみ。製品ソース、tests、build、samples、PR comment/stateは変更していない。


## 2026-12-22 — G36 E7テンポ倍率の計算方向と補間対応を照合

### 仕様

ValleyBell固定commit `af54e53696698c2f49f205fc9ed9068f1a82306` の `RCPFormat.txt` E7定義を確認。

- p1はテンポ倍率：`0x20=50%`、`0x40=100%`、`0x80=200%`。
- p2=0は即時変更。
- p2=1..0xFFはp2 ticksにわたる補間。

したがって、基準BPMをB、p1をSとすると、変更後BPMは `B*S/64`。MIDIの四分音符あたりマイクロ秒は `60,000,000*64/(B*S)`。

### ValleyBell参照実装

`rcp2mid.c` のE7処理（固定commitの約1150行）：
- p2が0以外なら「Gradual Tempo Change」の警告を出す。
- `Tempo2Mid(rcpInf->tempoBPM, cmdP1)` を呼び、MIDI Set Tempo meta eventを出力する。
- p2に応じた補間処理は見当たらず、p2は警告以外に使われない。
- `Tempo2Mid` 定義（約1781行）は `60000000U * 64U / (bpm * scale)`。これは仕様の倍率を正しい方向でMIDIテンポ値に変換する式。
- p1=0の場合、参照関数の分母が0になる。今回の調査では参照側の明示的なゼロ値ガードは確認できないため、正常入力として扱えるとは結論しない。

### S-MU G36実装

対象 `src/ui/player.cpp`（blob `94b4782cd0957e04bb863aec8fedfb08772b9d7a`）、導入commit `e631edfc98b79fed3effe5ff733029bd36866f44`（2026-10-31）。

- E7でp1=0を検出すると変換エラーにする。
- それ以外は `bpm = base_bpm * 64 / p1` としてtempo_changesに登録する。
- p2は参照せず、補間しない。
- tempo_changesをtick順に並べ、テンポマップを構築してtickから秒への変換に利用する。
- p2!=0でも即時変更として扱い、参照実装と同様に補間は未対応。ただし参照実装のような警告出力は今回確認したコードにはない。

### 計算方向の不具合

S-MUのBPM式は仕様の倍率方向と逆。正しくは `base_bpm * p1 / 64`。

基準BPM=120の例：

| p1 | 仕様 | 正しいBPM | 現行S-MU |
| --- | ---: | ---: | ---: |
| 0x20 | 50% | 60 | 240 |
| 0x40 | 100% | 120 | 120 |
| 0x80 | 200% | 240 | 60 |

したがって、0x40以外では倍率が逆になる。これはG36 E7の具体的な互換性/再生速度不具合であり、ソース由来の証拠ではない。

### 回帰テストの問題

`src/verify.cpp` のG36 tick-order test（約2824〜2835行）は、E7 p1=128を「120*64/128=60 BPM」とコメントし、tick 24以降の時間が0.75秒になることを期待する。これは現行S-MU式の挙動を固定するテストであり、仕様上の200%=240 BPMとは逆。よってこのテストは仕様適合性を保証せず、誤った期待値を回帰テストとして固定している。

同ファイルのRCP2側 `rcp2_tempo_us_per_quarter()`（`src/rcp.cpp` 約338行）は `60000000*64/(bpm*scale)` を正しく計算し、120/32=1,000,000us（60 BPM相当）を検証する。RCP2側の式とG36側のBPM換算式の違いが、今回の不具合の具体的な所在を示す。ただしRCP2側テストはG36 E7の正しさを証明しない。

### 補間とテスト範囲

- ValleyBellもS-MUも、今回確認したE7処理ではp2の段階的補間を実装していない。参照側は警告、S-MU側は即時適用。
- G36のE7テストはp1=128の単一ケースで、倍率の基準ケースp1=64以外の正しい方向を検証していない。
- p1=32/64/128の表形式テスト、p1=0、p2!=0の動作、複数E7変更、同tickの順序は専用テストが必要。
- 今回は実サンプル内のE7 p1/p2分布を新たに取得していない。既存のverify.cppには実サンプル診断用にE7 p1/p2ペアを集計する処理があるが、その出力結果は今回の証拠に含めない。

### Provenance評価

- 参照側のTempo2Mid式とS-MU側のコメントには同じ定数・倍率概念が現れるが、これは仕様/計算式の対応を示すもので、直接コードコピーの証拠ではない。
- RCP2側のS-MU関数は参照式と一致する一方、G36側はBPMへ変換する段階で倍率を逆にしている。少なくとも現行コードは参照実装の式をそのまま正しく移植したものではない。
- ただし、この不具合だけで独立実装を証明することもできない。
- Private historyの該当会話ファイルは今回もGitHub Contents APIで404となり、E7実装前のソース提示範囲は追加監査できなかった。実装時のモデル入力コンテキストも復元できない。
- clean-room independenceは未証明。BSD-3-Clauseでのライセンスクリアランスは未解決。

### 作業範囲

- RCPFormat.txt E7仕様、ValleyBell Tempo2Mid/E7処理、S-MU G36 E7、RCP2テンポ計算関数、G36 E7回帰テストを照合。
- 今回の変更はLOG.md追記のみ。製品ソース、テスト、ビルド、サンプル、PR comment/stateは変更していない。


## 2026-12-22 — G36 E2/E6/EA〜EEのMIDI変換と拡張音色処理を照合

### 仕様・参照実装

ValleyBell固定commit `af54e53696698c2f49f205fc9ed9068f1a82306` の `RCPFormat.txt` と `rcp2mid.c` を照合した。

- E2：Bank MSBはp2、Instrument/Programはp1。
- E6：0はmute、1..16はport A channel 0..15、17..32はport B channel 0..15。
- EA：Channel Aftertouch。
- EB：Control Change（p1=controller、p2=value）。
- EC：Instrument。
- ED：Note Aftertouch（Polyphonic Key Pressure）。
- EE：Pitch Bend（14-bit、p1=low 7 bits、p2=high 7 bits）。
- 参照実装の `rcp2mid.c` 約1100〜1200行では、E2をCC0→Program Change、E6をport/channel変更、EA/EB/EC/ED/EEをそれぞれ対応するMIDI eventへ変換する。

### S-MU G36実装

対象：`src/ui/player.cpp`（branch `feature/rcp2-parser-skeleton`、blob `94b4782cd0957e04bb863aec8fedfb08772b9d7a`）。

- E2：CC0（p2）を出力後、Program Change（p1）を出力。
- E6：p1=0でchannel_muted=true。1..32は1-based値を0-based port/channelへ変換し、以降のイベントに適用。33以上は状態を変更しない。
- EA：Channel Aftertouch。
- EB：Control Change。
- EC：Program Changeとしてp1の下位7bitを出力。
- ED：Polyphonic Key Pressure。
- EE：p2/p1を14-bit値として組み立て、LSB/MSBの7bitに分けてPitch Bendを出力。
- emit lambdaはchannel_muted時にイベントを抑制し、各イベントに現在のportを付与する。

### 互換性差・境界

**標準範囲**
- E2、EA、EB、ED、EEは、仕様で定義された通常の値の範囲では参照実装と同じMIDIメッセージ意味論になる。
- E6の0..32も、muteまたはport/channel変更という意味で一致する。
- E6はS-MUがイベントごとにportを保持する一方、参照実装はMIDI Port Prefix/Channel Prefix meta eventと内部状態を更新する。表現方法は異なるが、後続イベントの宛先という意味は対応する。

**ECの拡張値**
- 参照実装はp1<0x80なら通常のProgram Changeを出力する。
- p1が0x80..0xBFで、MIDI channelが1..8の場合は、MT-32 user-bank instrument変更用のRoland SysExを生成する。参照コードには「Granada X68000由来のRCPファイルで使用」とするコメントがある。
- S-MUはECを常にProgram Changeとして扱い、p1の下位7bitを出力するため、この拡張値では参照実装と互換にならない。
- RCPFormat.txtのEC説明は単にInstrument p1であり、このMT-32 user-bank拡張条件は記載されていない。したがって標準仕様との差ではなく、参照実装固有の追加対応として扱う。

**E6の範囲外値**
- 参照実装はp1を1減算後、bit7が立っている場合にmute相当として扱う。
- S-MUはp1=0または1..32だけを処理し、その他の値は無視する。
- 仕様上の有効値は0..32であるため、0x80以上の値の差は現段階では範囲外入力の互換性差とする。通常入力での不一致とは扱わない。

### テスト範囲

`src/verify.cpp` の `check_rcp3_tick_order()`（約2760〜2840行）では、G36合成fixtureにE2を置き、同tickでCC→Bank MSB→Program Changeの順序を検査する。これはE2の出力と同tick順序を検査する具体的なG36テストである。

今回確認した範囲では、E6のport/channel切替、EA/EB/EC/ED/EEの個別変換、およびECのMT-32拡張値を検証するG36専用fixtureは見つからなかった。テスト不足は実装の誤りやコード由来を直接示すものではない。

### Provenance評価

- コマンドの意味とMIDIメッセージ対応はRCPFormat.txtに明記され、短い変換処理は仕様から直接導ける。
- S-MUと参照実装には同じコマンド→MIDIメッセージ対応があるが、S-MUはemit lambda・event vector・port付きイベントを使用し、参照側はWriteEventとMIDI Port/Channel Prefixを使用する。今回の比較で長い逐語一致やhelper本体の複製は確認していない。
- ECのMT-32 user-bank拡張は参照実装に固有の追加動作であり、S-MUがその挙動を実装していないことは、参照コードをそのまま移植したとの説明とは整合しない。ただし、これだけで独立実装を証明するものではない。
- Private historyによる各コマンドの実装前ソース閲覧範囲は今回確認していない。実装時のモデル入力コンテキストも復元できない。
- clean-room independenceは未証明。BSD-3-Clauseでのライセンスクリアランスは未解決。

### 作業範囲

- RCPFormat.txt、ValleyBell固定commitのE2/E6/EA〜EE処理、S-MU G36 player、G36回帰テストを静的照合。
- 今回の変更はLOG.md追記のみ。製品ソース、tests、build、samples、PR comment/stateは変更していない。


## 2026-12-22 — G36 C0〜DFメーカー固有コマンドの未実装範囲を照合

### 仕様

ValleyBell固定commit `af54e53696698c2f49f205fc9ed9068f1a82306` の `RCPFormat.txt` に記載されたG36コマンド定義を確認。

- C0：DX7 Function
- C1：DX Parameter
- C2：DX RERF
- C3：TX Function
- C5：FB-01 P Parameter
- C6：FB-01 S System
- C7〜C9：TX81Z VCED/ACED/PCED
- CA〜CB：TX81Z System/Effect
- CC〜CF：DX7-2 Remote SW/ACED/PCED、TX802 PCED
- D0〜D3：Yamaha base address、device/model data、address/parameter、XG address/parameter
- DC：MKS-7
- DD〜DF：Roland base address、parameter、device/model data

C4、D4〜DB等はこのコマンド一覧に定義されていない。ここでは未定義値の意味を推測しない。

### ValleyBell参照実装

固定commitの `rcp2mid.c` 約930〜1110行を確認。

- C0〜C3、C5、C7〜C9、CC〜CFはYamaha SysExを生成する共通処理にまとめられ、command IDからYamaha parameter番号を選択する。
- C6はFB-01向けのYamaha SysExを個別生成する。
- CA/CBはTX81Z向けのSystem/Effect parameterを生成する。
- D0/D1はYamaha address/device/model情報を状態配列へ保存し、D2/D3でaddress/parameter情報を補完してSysExを生成する。
- DCはMKS-7向けRoland SysExを生成する。
- DD/DFはRoland device/address情報を状態配列へ保存し、DEでaddress/parameter、checksum、F7を含むSysExを生成する。
- 出力先がdummy channel（midiDev==0xFF）の場合、メーカー固有SysExの出力を抑止する。
- D0〜D3およびDD〜DFは複数レコードにまたがる状態を使うため、単独コマンドの変換ではない。

### S-MU G36プレイヤー

対象：`src/ui/player.cpp`（branch `feature/rcp2-parser-skeleton`、blob `94b4782cd0957e04bb863aec8fedfb08772b9d7a`）。

- G36 event switchにC0〜DFの個別caseは存在しない。
- 90〜97、E2、E6、E7、EA〜EE、FC〜FE等は個別処理されるが、それ以外はdefault分岐へ進む。
- default分岐のコメントは「SysEx and vendor-specific commands require dedicated stateful handling; never guess their meaning」とし、推測で処理せず無視する方針。
- よって、仕様で定義されたC0〜C3、C5〜CF、D0〜D3、DC〜DFのメーカー固有イベントは、現行G36 playerではSysEx出力されない。
- D0〜D3/DD〜DFのような状態を保持するコマンドも未実装であり、単なる出力行の不足ではなく状態管理を含む機能ギャップである。

### テスト範囲

今回確認した `src/verify.cpp` のG36 player fixture（`check_rcp3_player()`）とtick-order fixtureには、C0〜DFのメーカー固有コマンドを入力し、期待SysEx列や状態連鎖を検証するテストは見つからなかった。RCP2側のDD/DE/DF処理テストやSysExテストが存在しても、G36 playerの未実装を補うものではない。

必要なG36専用fixtureの候補：
- C0/C6/CA等の単独メーカー固有SysEx生成。
- D0→D1→D2、D0→D3の状態連鎖。
- DF→DD→DEのRoland状態連鎖とchecksum。
- E6によるport/channel切替後のSysEx channel field。
- mute/null device時の出力抑止。
- 同tickで複数の状態設定・生成コマンドが並ぶ場合の順序。

### Provenance評価

- RCPFormat.txtにコマンド名とSysExの概略byte構成が記載されているため、基本的なbyte配列は仕様から導ける。
- ValleyBell実装にはコマンドIDからYamaha parameterを選択する表、状態配列、Roland checksum生成などの具体的な実装がある。
- S-MU G36はこの領域を実装しておらず、今回の比較では対応するコード片、helper、状態配列の移植・翻訳を確認する対象自体が存在しない。
- これは当該コマンド群の現行実装が参照実装のコード移植であるとの主張を支持しないが、他のRCP機能の由来や開発時の参照履歴を証明するものではない。
- RCPFormat.txt自体がValleyBellリポジトリ内の第三者解析資料であり、公式仕様と独立した一次資料であるとは扱わない。
- 実装前のprivate historyおよび実装時のモデル入力コンテキストは今回確認していない。clean-room independenceは未証明。BSD-3-Clauseでのライセンスクリアランスは未解決。

### 作業範囲

- RCPFormat.txtのC0〜DF定義、ValleyBell固定commitの該当処理、S-MU G36 player switch、G36 regression fixtureを静的照合。
- 今回の変更はLOG.md追記のみ。製品ソース、tests、build、samples、PR comment/stateは変更していない。


## 2026-12-22 — RCP2 D0〜D3 / DD〜DFの状態処理・互換性差を照合

### 対象と固定ソース

- S-MU2000 src/rcp.cpp（branch feature/rcp2-parser-skeleton、blob eefbb927f86cbfecabaeb4edd7e6aa30fae90dce）および src/verify.cpp（blob 58792f729835e5eb0ab16da4d082fed2a8117ffb）。
- ValleyBell/MidiConverters rcp2mid.c（commit af54e53696698c2f49f205fc9ed9068f1a82306、blob 09f84edd986cbb9765230d63e54af1906a79ade7）および RCPFormat.txt（blob be56c5f7953e8529ccd583d34c12ba47f6cd4ed8）。

### DD〜DF：Roland GS

- RCPFormat.txtではDD=Roland base address、DE=Roland parameter、DF=Roland device/model data。
- ValleyBellはトラック処理開始時に6-byte gsParamsをゼロ初期化。DFがdevice/model、DDがaddress high/mid、DEがaddress low/parameterを設定し、DEでF0 41 rDev rMod 12 raH raM raL rPar checksum F7を生成する。
- S-MUもtimeline展開関数内でdevice/model/address stateをゼロ初期化し、DF/DDで保存、DEで同じRoland DT1のbyte構成を生成する。checksumは4 data bytesの合計に対する7-bit補数。
- S-MUのverify.cppにはDF→DD→DEの合成fixtureがあり、期待SysEx byte列・tick進行を確認する。7-bit範囲外値の拒否テストもある。
- ただし、S-MUのDD/DE/DF分岐にはcurrent_route_enabledによる出力抑止がない。E6でdummy/mute状態にした後もGS SysExをtimelineへ追加する経路になっている。一方、ValleyBellはDE処理でmidiDev == 0xFFを確認してSysEx出力を抑止する。S-MUの既存GS fixtureはmute状態を検査していない。
- S-MUはDD/DF/DEの各レコードのp0をtickへ加算する。ValleyBellはこれらのcase後も共通ループでcmdDelayを加算する。通常の非オーバーフロー範囲では時間進行の考え方は対応する。

### D0〜D3：Yamaha系とMIDI aliasの不一致

- RCPFormat.txtはD0=Yamaha base address、D1=device/model data、D2=address/parameter、D3=XG address/parameterと定義する。
- ValleyBellのRCP2 switchはD0/D1でYamaha状態を保存し、D2で通常Yamaha SysEx、D3でXG parameter SysExを生成する。状態配列xgParamsはトラック開始時にゼロ初期化される。
- S-MUのdecode_midi_channel_event()はD0をPitch Bend、D2をControl Change、D3をProgram Changeとして扱う。時間展開側もこれらを通常MIDI channel eventとして通す。D1のYamaha状態保存処理は今回確認したRCP2 timeline expander内にない。
- verify.cppはD0/D2/D3を「legacy aliases」とするコメント付きで、それぞれPitch Bend/CC/Program Changeとして検証している。したがって現状は偶発的な分岐漏れだけでなく、少なくともテスト上はalias意味論を意図した実装として固定されている。
- ただし、RCPFormat.txtのYamaha定義およびValleyBellのRCP2実装とは意味が異なる。どのRCPファイル群・互換方針に基づいてaliasを採用したかは今回の資料だけでは確定しない。D0〜D3のYamaha互換が必要な入力では現行経路は互換にならない可能性が高い。

### テスト範囲

- RCP2テストにD0/D2/D3 aliasのdecode・timeline展開fixtureがある。
- DD/DF/DEの状態連鎖、checksum、tick、7-bit拒否fixtureがある。
- 今回確認したfixtureには、D0→D1→D2またはD0→D3のYamaha SysEx chain test、E6 mute/dummy後のDD/DE/DF抑止testがない。
- RCP2のテスト結果をG36プレイヤーの検証として扱わない。G36 C0〜DFは前項の通り別途未実装範囲。

### Provenance評価と限界

- DD/DE/DFのbyte構成・checksumはRCPFormat.txtに記載された意味論と整合し、仕様に沿う共通実装で説明できる。S-MUとValleyBellでは状態配列/ローカル変数、timeline event/即時MIDI書き込みなど内部表現が異なる。今回の該当範囲で長い逐語一致コード片は確認していない。
- D0〜D3はS-MUとValleyBellで意味論が異なり、同じYamaha SysEx処理の移植を示す対応コードは確認できない。ただし、差異だけで開発時の独立性を証明することもできない。
- 今回は公開ソース・既存fixtureの静的読解。private history、実装前のモデル入力コンテキスト、実サンプルでのD0〜D3出現状況は追加確認していない。
- clean-room independenceは未証明。BSD-3-Clauseでのライセンスクリアランスは未解決。

### 作業範囲

- RCP2 D0〜D3/DD〜DFの仕様、ValleyBell固定commit、S-MU timeline expander、verify.cppを静的照合。
- 今回の変更はLOG.md追記のみ。製品ソース、tests、build、samples、PR comment/stateは変更していない。


## 2026-12-22 — RCP2 D0/D2/D3 aliasの導入履歴・根拠記録を追跡

### 確認した公開commit

- `002c796f6099dad901c9b52e29b70ce79827d8fe`（2026-10-24 09:45:16Z、message: Support RCP2 D0 D2 D3 MIDI command aliases）は `src/rcp.cpp` のみを変更。D2をEB(Control Change)、D3をEC(Program Change)、D0をEE(Pitch Bend)と同じdecode pathへ追加した。差分は5 additions / 5 deletions。
- `a546112f311e2331324ed1c6688ae5cf68aeabe5`（2026-10-24 09:45:34Z、message: Test RCP2 D0 D2 D3 MIDI aliases）は `src/verify.cpp` のみを変更。テストコメントに「D0/D2/D3 are documented legacy aliases」と記載し、decodeとtimeline tickを合成fixtureで検査する。
- 上記テスト差分には、当該「documented」の出典URL、文書名、版、引用箇所は含まれない。
- これらのcommitの親は5131a780...であり、feature/rcp2-parser-skeletonの初回parser commit `8ac4292698338f29a6629f4d4c9a8e1480eaf56f`（2026-10-27）とは異なる履歴線。両者の比較結果はdivergedで、共通祖先は5d9a87d31bfdeecb5b4648c1d19fd46d0b1240bb。したがって002c796を8ac429の祖先commitとは扱わない。
- ただし、8ac429の初回追加 `src/rcp.cpp` にも同じD0/D2/D3 alias decodeが含まれ、同時追加の `src/verify.cpp` にも同じ「documented legacy aliases」コメントと合成テストがある。feature branchの初回公開状態ですでにaliasが存在したことは確認できる。

### Private conversation historyの照合

対象は `pikachu364/S-MU2000-private-data:analysis/recomposer95-disasm` の以下2ファイル。正しいpathは `analysis/recomposer95-disasm/ChatGPTの履歴/` 以下である。

- conversations-000-RCP-only.txt、blob `c48316b42cfe758500d9ec20a0ea1005a2df1442`（165,756 lines）
- conversations-001-RCP-only.txt、blob `485ea211324d034ece681cef2333662fb6f9cafb`（42,752 lines）

conversations-000内の `S-mu2000 rcp対応3`（line 91088〜92871）には、上記002c796/a546112のcommit linkと、D0=Pitch Bend、D2=Control Change、D3=Program Changeの実装報告がある。該当conversation範囲を検索したところ、alias追加前にその割当の根拠文書を特定する記述は見つからず、「documented legacy aliases」という表現はテストコードのコメントとして現れる。これは当該conversation範囲に限った結果であり、他の会話・資料・開発者の外部知識に根拠がなかったことまでは示さない。
 
conversations-000内の別conversation「RCP対応コミット調査」では、D0〜D3をYamaha系SysEx関連と分類する記述が複数ある（例：line 3877、37914、43689）。ただし、そのconversationが対象とする `rcpTrack.cpp` 等の別実装と、S-MU RCP2のイベント定義が同一であることは確認していないため、これをS-MUのD0 alias根拠とは扱わない。

conversations-001内のRecomposer 98 V3調査では、ValleyBell RCPFormat.txtとrcp2mid.cがD0〜D3をYamaha系として定義し、D1/D2の割当についてrcm2smf等と不一致があると記録している。また、その調査範囲では公式マニュアル・公式Recomposer由来と確認できる実ファイルを見つけられなかったと記録している。これはRecomposer 98の内部イベント調査とRCP2ファイルイベントの意味を混同しないための留保であり、S-MUのlegacy aliasの存在を否定する一次資料ではない。

### 評価

- D0/D2/D3 aliasは、少なくとも2026-10-24の先行commitと2026-10-27のfeature branch初回parser実装の両方に現れる。後日の偶発的な変更ではない。
- 一方、「documented legacy aliases」というテストコメントを裏付ける具体的な文書・出典は、今回確認した2つのconversation全文とcommit差分からは特定できなかった。
- ValleyBell固定commitのRCPFormat.txt/rcp2mid.cはD0〜D3をYamaha SysEx構築コマンドとして扱うため、S-MU aliasと意味論が異なる。仕様資料の記述だけでaliasを誤りと断定せず、legacyとされる別形式・実ファイル・一次資料が未特定であることを記録する。
- 現在のaliasテストは合成入力のみ。実RCP2サンプルにD0/D2/D3が存在するか、そのイベントが実際にalias動作を意図しているかは今回検証していない。
- この差異はValleyBellコードの移植を示す証拠ではない。clean-room independenceは未証明、BSD-3-Clauseでのライセンスクリアランスは未解決。

### 作業範囲

- 公開commit差分・親commit・履歴分岐、private conversation 2ファイルの該当範囲、ValleyBell固定commitのRCPFormat.txtを静的照合。
- 今回の変更はLOG.md追記のみ。製品ソース、tests、build、samples、PR comment/stateは変更していない。


## 2026-12-22 — 実RCP2サンプル4曲でD0〜D3 aliasの出現有無を確認

### 対象データ

private-data branch `analysis/recomposer95-disasm` の `RCP_DATA` にある実RCP2ファイルと、既存のsample-30 raw-record dumpを照合した。今回の確認は既存dumpの静的集計であり、RCP parserの再実行ではない。

- sample-01：`private-data/RCP_DATA/BUTTFLY/BUTTFLY.RCP`、raw dump blob `4a24a06a8412543d77cd85fbfb49f602ce5f3639`。
- sample-02：`private-data/RCP_DATA/FC/FC.RCP`、raw dump blob `1bb45b491cdfbe1961903ebaa4be752a0f181e8f`。
- sample-03：`private-data/RCP_DATA/WINGS_55/WINGS_55.RCP`、raw dump blob `482506bf0ecebe162bbf44d15d16c2728b420f4e`。GitHub Contents UTF-8取得ではdecode errorとなったため、base64取得後にASCII record行を抽出して集計。
- sample-04：`private-data/RCP_DATA/L_WING88/L_WING88.RCP`、raw dump blob `e0248f62c6c8669e0d25edd66871e30fc3658f13`。

### コマンド出現数

`raw_record: ... code=XX` のrecord codeフィールドを対象に集計。file_offset内の同じ16進文字列は数えていない。

| Sample | D0 | D1 | D2 | D3 | DD | DE | DF |
|---|---:|---:|---:|---:|---:|---:|---:|
| BUTTFLY.RCP | 0 | 0 | 0 | 0 | 5 | 16 | 4 |
| FC.RCP | 0 | 0 | 0 | 0 | 6 | 40 | 3 |
| WINGS_55.RCP | 0 | 0 | 0 | 0 | 74 | 86 | 8 |
| L_WING88.RCP | 0 | 0 | 0 | 0 | 0 | 0 | 0 |

- 4ファイルすべてでD0/D1/D2/D3は0件。
- 3ファイルでDD/DE/DFのRoland系recordが存在。特にWINGS_55.RCPではDD=74、DE=86、DF=8。
- よって今回の4曲はD0/D2/D3 aliasの意味を実証する入力ではない。一方、DD/DE/DFの実データ上の利用は確認できる。
- これは4サンプルに限定された観測であり、RCP2全体でD0〜D3が使われないことや、legacy aliasが存在しないことを意味しない。
- 実ファイル本体の再取得・再パース・再変換は今回実施していない。既存raw-record dumpに対する集計として扱う。

### Provenance評価への影響

- D0/D2/D3のalias根拠は引き続き未特定。今回の4曲ではalias使用を裏付ける実例が得られなかった。
- D0〜D3を含む別の実RCP2サンプル、Recomposerの一次資料、legacy形式を明示する資料の確認が必要。
- DD/DE/DFは実サンプルで使用されるため、S-MUの状態連鎖・checksum・mute経路の互換性検証を優先する価値がある。

### 作業範囲

- private-dataのsample-30 raw-record dump 4件を読み取り、record codeの件数を集計。
- 今回の変更はLOG.md追記のみ。製品ソース、tests、build、samples、PR comment/stateは変更していない。


## 2026-12-22 — RCP2 D0〜D3 aliasの実ファイル13曲スキャンを拡張

### 追加調査の方法

- private-data branch `analysis/recomposer95-disasm` の `RCP_DATA` にある13個の実RCP2ファイルを対象とした。
- 前回確認済みの4曲（BUTTFLY、FC、WINGS_55、L_WING88）は既存raw-record dumpのrecord code欄を集計した結果を引き継いだ。
- 今回は残る9曲（CHISA140、DAISEI92、DINA、D_TO_D、JUPITER、MIND、RFANKAMX、SEKIJITU、SOLID_GS）について、RCPファイル本体をbase64で取得し、RCP2ヘッダーの後から18トラックを走査した。
- 各トラックの長さは先頭2 byteの通常長とbits 0-1を上位長bitへ移す拡張規則で解釈し、44-byte track headerの後を4-byte record単位で走査した。ファイル署名は `RCM-PC98V2.0(C)COME ON MUSIC\r\n\0\0` と一致し、9ファイルすべてで18トラックの境界を読み取れた。
- 集計対象はrecord先頭byteのcode値。p0/p1/p2やfile offset内に偶然現れる同じ値は数えていない。

### 追加9曲の出現数

| File | D0 | D1 | D2 | D3 | DD | DE | DF |
|---|---:|---:|---:|---:|---:|---:|---:|
| CHISA140.RCP | 0 | 0 | 0 | 0 | 2 | 16 | 1 |
| DAISEI92.RCP | 0 | 0 | 0 | 0 | 6 | 7 | 1 |
| DINA.RCP | 0 | 0 | 0 | 0 | 15 | 97 | 5 |
| D_TO_D.RCP | 0 | 0 | 0 | 0 | 21 | 115 | 1 |
| JUPITER.RCP | 0 | 0 | 0 | 0 | 21 | 36 | 1 |
| MIND.RCP | 0 | 0 | 0 | 0 | 6 | 38 | 2 |
| RFANKAMX.RCP | 0 | 0 | 0 | 0 | 11 | 150 | 3 |
| SEKIJITU.RCP | 0 | 0 | 0 | 0 | 16 | 58 | 6 |
| SOLID_GS.RCP | 0 | 0 | 0 | 0 | 48 | 60 | 43 |

### 結果と評価

- 追加9曲でもD0/D1/D2/D3はすべて0件。前回の4曲と合わせ、`RCP_DATA` の実RCP2ファイル13曲すべてでD0〜D3は未検出となった。
- 追加9曲ではDD=146、DE=577、DF=63。Roland系のDD/DE/DFは複数の実ファイルで繰り返し使われており、少なくともこのサンプル集合では実用されるコマンド群であることが強く裏付けられる。
- 13曲全体ではD0〜D3は未検出。ただし、サンプル集合の網羅性や出所・年代の偏りは別問題であり、RCP2全体でD0〜D3が使われない、またはlegacy aliasが存在しないとは結論しない。
- 今回の走査は実ファイルのバイト列を直接読む静的解析であり、S-MUのparser/playerを実行したものではない。D0〜D3の一次資料・legacy形式の実例は引き続き未特定。
- 既存4曲のraw-record dump集計と今回の9曲の本体直接走査は方法が異なるため、全13曲のDD/DE/DF合算値は本節では提示しない。

### 追加9曲のGit blob

- CHISA140.RCP: `1bb21682454928f481430658e2f1df475f2085bb`
- DAISEI92.RCP: `da509b7c981e1db413ddd0dd9afdfe9deed827f3`
- DINA.RCP: `835eb433e953c8b30fc902c27d1dda740bf5aabc`
- D_TO_D.RCP: `cbcd7aa4f5e7d74b8d8f91ecf0fc2adb3072e8b8`
- JUPITER.RCP: `639003027b196b7639f011056b720907dd9f3929`
- MIND.RCP: `1fe210cef3982cdb87ecd0a8564d629ed38a6441`
- RFANKAMX.RCP: `040cfd52eac496301bc3111d5ac4dd3ea61ffaf4`
- SEKIJITU.RCP: `c8f18814f5b5cbec516a8832fd1b828d8c76ec83`
- SOLID_GS.RCP: `a3a124696f7998e7e503a98f39e31000a8d6d2ee`

### 作業範囲

- private-dataの実RCP2ファイル9件をbase64取得し、ヘッダー・トラック境界・4-byte record codeを静的走査。
- 今回の変更はLOG.md追記のみ。製品ソース、tests、build、samples、PR comment/stateは変更していない。


## 2026-12-22 — D0〜D3の独立コンバーター実装と仕様差を追加照合

### 追加で確認した公開実装

TiMidity++のRCP reader `timidity/rcp.c` をDebian Sourcesの2つのソース版で確認した。

- TiMidity++ 2.10.4-2.2（Debian woody source）：`rcp_cmd_name()` はD0=YamahaBase、D1=YamahaPara、D2=YamahaDevice、D3=XGParaと命名。track switchでもD0がbase address保存、D1がYamaha parameter SysEx生成、D2がdevice/model保存、D3がXG parameter扱いとなっている。
- TiMidity++ 2.14.0-8（Debian bullseye/buster source）：同じD0/D1/D2/D3の命名と処理順を確認した。
- 両版ともD0/D1/D2/D3をPitch Bend/Control Change/Program Change aliasとして扱っていない。D0〜D3をYamaha関連コマンド群として解釈する独立実装の追加証拠となる。

参照:
- https://sources.debian.org/src/timidity/2.10.4-2.2/timidity/rcp.c/
- https://sources.debian.org/src/timidity/2.14.0-8/timidity/rcp.c/

### ValleyBell RCPFormat.txtとの重要な差

固定commit `af54e53696698c2f49f205fc9ed9068f1a82306` の `RCPFormat.txt`（blob `be56c5f7953e8529ccd583d34c12ba47f6cd4ed8`）を原文で再確認した。

- D0 = YAMAHA Base Address（p1=high、p2=mid）
- D1 = YAMAHA Device Data（p1=Device ID、p2=Model ID）
- D2 = YAMAHA Address / Parameter（p1=address low、p2=parameter）
- D3 = YAMAHA XG Address / Parameter（p1=address low、p2=parameter）

したがって、TiMidity++ 2.10.4/2.14.0のD1/D2解釈は、このValleyBell文書のD1/D2定義と入れ替わっている。これは単純な表記ゆれではなく、TiMidity++実装上はD1でparameterを出力し、D2でdevice/modelを設定するという処理差である。どちらがRecomposerの全バージョンに対して正しいかを決める公式一次資料は、今回の調査では確認できていない。

ValleyBellの固定commit `rcp2mid.c` はRCPFormat.txtの定義どおり、D0/D1をxgParamsに保存し、D2で通常Yamaha parameter SysEx、D3でXG parameter SysExを生成している。

### S-MUのalias説への影響

- S-MUのD0=Pitch Bend、D2=Control Change、D3=Program Changeという解釈は、今回確認したValleyBellおよびTiMidity++の各実装とは一致しない。
- TiMidity++はD1/D2の順序でValleyBellと相違するため、D1/D2の仕様詳細には実装間差がある。ただし、両者ともD0〜D3をYamaha関連の状態/parameterコマンド群として扱っており、MIDI channel event aliasという解釈の裏付けにはならない。
- 13曲の実RCP2サンプルでD0〜D3が未検出という前回結果も変わらない。aliasの存在を否定する材料ではないが、現時点で実ファイルによる積極的な裏付けはない。
- private conversationのGitHub code searchではTiMidity/YamahaPara/YamahaDeviceに一致する記録は得られなかった。ただし、巨大な会話ログの全文検索として完全性が保証された検索ではなく、未言及の証明には使わない。
- 「documented legacy aliases」の出典文書・版・該当箇所は引き続き未特定。現状の根拠はS-MUのテストコメントと初期実装履歴に限られる。

### Provenance上の位置づけ

- TiMidity++のソースはD0〜D3に関する独立した公開実装比較資料であり、ValleyBell文書の仕様詳細に対して実装差が存在することを示す。
- これらの資料がS-MU実装前に参照された証拠は確認していない。したがって、S-MUのalias実装の直接の由来を示す資料ではない。
- clean-room independenceは未証明。BSD-3-Clauseでのライセンスクリアランスは未解決。

### 作業範囲

- ValleyBell固定commitのRCPFormat.txt/rcp2mid.c、TiMidity++ 2.10.4/2.14.0のDebian Sourcesを静的照合。
- 今回の変更はLOG.md追記のみ。製品ソース、tests、build、samples、PR comment/stateは変更していない。


## 2026-12-22 — TiMidity++ RCP readerの最古の確認可能なGitスナップショットを調査

### Git履歴で確認できたこと

- 公開ミラー `geofft/timidity` の `timidity/rcp.c` に対するGitHub上の最古の確認可能なコミットは `49a79b4f06003ae385d8880e37701e5fee748782`。
- コミット日時は2002-10-09 10:30:19 UTC、メッセージは `Initial revision`。このコミットはroot commitで、親コミットはない。
- この初期スナップショットに、すでにD0=Yamaha base、D1=Yamaha para、D2=Yamaha device、D3=XG paraの処理が存在する。
- D0はa/bをYamaha base addressとして保存。D1はbase addressとdevice/model IDを使ったYamaha parameter SysExを生成。D2はa/bをdevice/model IDとして保存。D3はXG paraとコメントされ、同じくYamaha SysExを生成する。
- 同じファイル冒頭の著作権表示はMasanao Izumo 1999-2002等を示すが、個々のD0-D3処理の導入日・原典・仕様書は記載していない。
- D3処理の直前には `/* ?? */` コメントがある。これは当該コードの実装者がこの部分に疑問を残していたことを示す可能性はあるが、コメントの意味や対象は確定できず、仕様全体が不明だった証拠とは扱わない。

参照:
- https://github.com/geofft/timidity/commit/49a79b4f06003ae385d8880e37701e5fee748782
- https://github.com/geofft/timidity/blob/49a79b4f06003ae385d8880e37701e5fee748782/timidity/rcp.c

### 評価と限界

- TiMidity++でD0〜D3をYamaha系として扱う実装は、少なくとも2002-10-09のGitHub上の初期スナップショット時点で存在した。
- ただしroot commitの `Initial revision` は既存ソースの初回取り込みであり、実装の初出日や開発開始日を示さない。著作権表示の1999-2002も個別コードの導入日を確定しない。
- この履歴からはTiMidity++が参照したRecomposerマニュアルや仕様書は判明しない。したがって、TiMidity++のD1/D2順序がValleyBellより古い仕様なのか、TiMidity++側の解釈差なのかは未解決。
- 今回の調査でもS-MUのD0=Pitch Bend、D2=Control Change、D3=Program Changeというalias定義の出典は特定できなかった。

### 作業範囲

- `geofft/timidity` の `timidity/rcp.c` のGit履歴・root commit・当該コードを確認。
- 今回の変更はLOG.md追記のみ。製品ソース、tests、build、samples、PR comment/stateは変更していない。


## 2026-12-22 — Note Gate会話アーカイブのコンテキスト分離確認

### 確認対象と方法

private-data branch `analysis/recomposer95-disasm` の会話アーカイブを再取得し、会話境界（TITLE / conversation ID）を基準にNote Gate実装前後の記録を分けて確認した。

- `analysis/recomposer95-disasm/ChatGPTの履歴/conversations-000-RCP-only.txt`
  - blob: `c48316b42cfe758500d9ec20a0ea1005a2df1442`
- `analysis/recomposer95-disasm/ChatGPTの履歴/conversations-001-RCP-only.txt`
  - blob: `485ea211324d034ece681cef2333662fb6f9cafb`

### GPL側ノート処理コードが貼られた会話

- title: `RCP対応コミット調査`
- conversation ID: `6ac2fc8e-c784-83ee-8633-2e278cedd88e`
- ユーザーが貼った `rcp2mid.c` の通常ノート処理抜粋には、`CheckRunningNotes()`、pitch一致検索、`remLen`更新、`cmdDurat = 0`による新規Note On抑止、duration=0の抑止が含まれる。
- この抜粋はValleyBellのNote Gate動作を具体的に示す。ただし、`CheckRunningNotes()` helper本体の実装全体を貼ったこととは区別する。

### S-MU Note Gate実装を報告した会話

- title: `s-mu2000 rcp対応`
- conversation ID: `6ad04633-ee08-83ee-8528-971955bbea08`
- この会話で、ChatGPTはduration=0抑止、同一トラック・同音高の再指定による既存Note Off延長を説明し、commit `0a4d13239484e9e95ceb767aed7c86c78947e527` の実装を報告した。
- 同会話のアーカイブ本文を検索した範囲では、`CheckRunningNotes`、`AddRunningNote`、`RUN_NOTE`、`remLen`、`running_note`、`ValleyBell note-handler` の文字列・コード断片は見つからなかった。
- 実装会話の冒頭には、ValleyBellを挙動確認の参考に限定し、コードを写さず独立実装するという事前のno-copy方針がユーザーから提示されている。ChatGPTも同会話内でその方針を確認している。

### 会話境界から言えること／言えないこと

**確認できた事実**
- GPL側のNote Gate handler抜粋が貼られた会話と、S-MU Note Gate実装を報告した会話は別のconversation IDである。
- S-MU実装会話の保存テキストには、GPL側handler本文の直接貼り付けは確認できない。
- 実装会話には事前のno-copy指示が存在する。
- 実装commit `0a4d132` はValleyBellと対応する挙動を意図的に実装したと会話上で説明されている。

**未確認**
- アーカイブは抽出テキストであり、完全な元conversation JSON、tool trace、添付ファイル、モデルに渡された全コンテキストを保持していない。
- ChatGPT Project等の共有ファイル・別途アップロード・会話間でユーザーが渡した要約が、実装時の入力に含まれたかはこのアーカイブだけでは確定できない。
- 生成された中間コード、最初のpatch、生成後の編集履歴は残っていない。

### 評価への影響

前の記録にある「GPLノート処理コードがChatGPT会話に提示され、その後GPT支援でNote Gateが実装された」という時系列自体は維持する。ただし、**GPLコード提示会話と実装会話が別であり、実装会話の保存テキストにはhandler本文が存在しない**点を明示する必要がある。

この確認は、GPLコードがNote Gate実装時の直接のプロンプト文脈に含まれていたとする根拠を弱める。一方、別会話の内容が共有コンテキスト等を通じて利用可能だったかは不明であり、コード表現の独立性を証明するものではない。従ってNote Gateを優先的な来歴確認対象に残すが、「GPL本文が実装会話に直接貼られていた」とは記述しない。

従来どおり、ValleyBellとS-MUの状態表現・時間管理・出力段階には明確な差があり、長い逐語的一致や同一helper本体は確認していない。GPL派生物と法的に確定する証拠はない一方、BSD-3-Clauseの法的クリアランスも取得済みとは扱わない。

### 作業範囲

- 2つのRCP-only transcript archiveを会話ID単位で照合し、Note Gate関連の記録を再確認。
- 今回の変更はライセンス調査ログのみ。製品ソース、build、test、sample、PRは変更していない。


## 2026-12-22 — RCP2 User SysEx実装前の呼び出し側コード露出とdummy-route境界差

### 実装前会話に提示されたValleyBellソース範囲

private-dataの会話アーカイブ `analysis/recomposer95-disasm/ChatGPTの履歴/conversations-000-RCP-only.txt`（blob `c48316b42cfe758500d9ec20a0ea1005a2df1442`）の初期RCP2 parser調査区間を再確認した。

- ユーザーが貼り付けた `sed -n '840,1010p' /tmp/rcp2mid.c` の出力には、ValleyBellの `case 0x90..0x97` が含まれる。
- 具体的には、`midiDev == 0xFF` の場合に先にskipすること、`usrSyx[cmdType & 0x07]` からslotを選ぶこと、`ProcessRcpSysEx(..., cmdP1, cmdP2, midChn)` を呼ぶこと、末尾F7を補うこと、`syxLen > 1` の場合だけMIDI SysExを出すことが表示されている。
- 固定したValleyBell `rcp2mid.c` commit `af54e53696698c2f49f205fc9ed9068f1a82306` では、`ProcessRcpSysEx` の定義は1832行から始まる。貼り付け範囲は最大1010行であり、関数本体の置換・checksum処理は含まれていない。
- この会話はRCP2 parserの初期scaffold・ローダー検討区間に属し、RCP2 User SysEx機能追加commit `67258717d1aeefd4068f8b65e7fa0fcac6d4bb6e`（2026-10-24 21:06:41 UTC）より前に位置する。ただし、抽出 transcript に個々のmessage timestampは残っていないため、日付の細部はGit履歴との前後関係による確認として扱う。

### RCP2 User SysEx実装commitの初期状態と修正履歴

対象branchのcommit diffを確認した。

- `67258717d1aeefd4068f8b65e7fa0fcac6d4bb6e`（2026-10-24 21:06:41 UTC）で、RCP2 headerの8 slot読込と90..97のtimeline処理を追加。
- この初期diffでは、p1/p2/channelの置換値と0x84 checksum値は出力vectorへ追加されるが、checksum accumulatorへは加算されない。checksum加算はliteral byteのみに行われていた。また、SysEx先頭F0はまだ追加されていなかった。
- 子commit `d6e63fe1756756affaa072e4127308d2db32c7b6`（2026-10-24 21:06:54 UTC）は `append_data(value)` を導入し、literal、p1/p2/channel置換値、0x84の計算値のすべてについて「出力へ追加し、checksumへ加算する」経路に統一した。
- `9d8b1cad6ec0d6786889d958e0da2cd26ac087f9`（2026-10-24 21:07:39 UTC）はUser SysEx出力にF0を追加した。
- `0491baa8cf8bbb9d0bc27474ebf7de5b3d00bb26`（2026-10-28 11:41:11 UTC）は未知high-bit template byteをエラーにせずskipするよう変更し、diffコメントでreference converterとの一致を明記した。

この履歴は、RCP2 User SysEx実装が一度に完成形で追加されたのではなく、checksum更新、F0開始byte、未知tokenの扱いを後続commitで修正したことを示す。特に `0491baa8` は、少なくとも未知token処理についてValleyBellの参照動作へ明示的に合わせた記録である。一方、初期版のchecksum処理に不足があり後続で修正されたことは、初回実装がProcessRcpSysEx本文の逐語移植だったという説明とは整合しにくい。ただし、これだけで独立実装を証明するものではない。

### E6で出力無効となった後の90..97境界動作

固定ValleyBell commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01` のRCP2イベント処理（`rcp2mid.c` 930–965行）と、S-MU現行 `src/rcp.cpp`（blob `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`、90..97分岐は約1004行以降）を比較した。

**ValleyBell**
- 90..97分岐の先頭で `midiDev == 0xFF` を検査し、該当すれば `break` する。
- そのためdummy/unrouted状態では、slot参照、p1/p2の置換処理、`ProcessRcpSysEx` 呼出し、F7補完をすべて行わない。
- E6 handlerはdummy routeを受けた場合、`KEEP_DUMMY_CH` が無効なら `midiDev = 0xFF` に設定する（同ファイル約1126–1142行）。

**S-MU2000**
- 90..97分岐では `user_sysex == nullptr`、p1/p2の7-bit範囲、slot長を先に検証する。
- その後で初めて `current_route_enabled && !slot.data.empty()` を条件にtemplate展開・SysEx生成を行う。
- E6でrouteを無効にした場合、template展開と出力は抑止されるが、p1/p2検証は抑止条件の外にある。

**差**
- E6で出力無効となった状態で、後続90..97のp1またはp2が0x80以上の場合、ValleyBellはコマンド全体を先にskipするのに対し、S-MUは7-bit範囲エラーで変換を中止する。
- p1/p2が有効範囲なら、両者ともSysExイベントを出さない。
- 通常のparse_header経由ではslot長は最大0x18であり、null pointerも通常呼出しでは渡されないため、実ファイル入力で現実的な差として確認できたのはp1/p2範囲検査の順序である。

これは互換性上の分岐順の差であり、GPLコードのコピーを示すものではない。S-MUの事前検証・独自エラー処理はコード表現の差を示す一方、独立性の法的証明にはならない。

### Provenance評価への影響

- 実装前会話でValleyBellの90..97 **呼び出し側**コードが提示されていたことを確認した。これは単なるURLやコマンド定義だけより具体的なソース接触の証拠である。
- ただし、`ProcessRcpSysEx` の関数本体は貼付範囲外であり、token loop・checksum処理の直接提示は確認できない。
- その後のS-MU実装は、slot選択・F7補完・空出力抑止など呼出側の機能を実現しているが、ValleyBell callerの変数名・関数呼出し構造をそのまま再現していない。checksum処理も初期実装後に別のappend lambdaへ修正されている。
- 以上は、ValleyBellの呼び出し側実装に事前接触した来歴を補強するが、ProcessRcpSysEx本体のコピー・翻訳・実質的翻案を立証しない。clean-room independenceも立証しない。
- ライセンス評価は変更しない。reference behaviorの利用は確認済み、直接GPLコードのコピー/翻案は未立証、BSD-3-Clauseでの法的クリアランスは未解決。

### 作業範囲

- private transcriptの初期RCP2調査区間、ValleyBell固定commitの呼出側とhelper定義位置、S-MUの初回User SysEx commitと後続修正commit、E6 route分岐を静的照合。
- 今回はLOG追記のみ。製品ソース、tests、build、sample、PR comment/stateは変更していない。

 
## 2026-12-22 — RCP2 0x98 caller code exposureの確認とcontinuation処理構造の比較

### 会話アーカイブの貼付範囲を再確認した結果

前節「RCP2 User SysEx実装前の呼び出し側コード露出」では、貼付範囲の説明を90..97中心に記載していた。会話アーカイブの実際の出力を再読したところ、同じ sed -n '840,1010p' /tmp/rcp2mid.c の出力には、**0x98 case（rcp2mid.c 962–979行付近）の呼び出し側処理も含まれていた**。前節の範囲説明をここで補正する。

提示されていた0x98 callerの内容:

1. GetMultiCmdDataSize(..., inPos, MCMD_INI_EXCLUDE | MCMD_RET_DATASIZE) で後続F7レコードのデータbyte数を先に算出。
2. 必要なら txtBuffer を16-byte境界へround-upして realloc。
3. ReadMultiCmdData(..., &inPos, txtBufSize, txtBuffer, MCMD_INI_EXCLUDE) で継続データをbufferへ収集し、入力位置を進める。
4. 収集後に midiDev == 0xFF を確認して出力をskip。
5. ProcessRcpSysEx(syxLen, txtBuffer, txtBuffer, cmdP1, cmdP2, midChn) でtemplateを展開し、WriteLongEvent(..., 0xF0, syxLen, txtBuffer) で出力する。

この貼付範囲はhelperの宣言・呼び出し側を含むが、GetMultiCmdDataSize（定義1671行付近）、ReadMultiCmdData（1695行付近）、ProcessRcpSysEx（1832行付近）の**関数本体は含まない**。従って、size/readの走査実装、token loop、checksum accumulatorの内部実装が会話に提示されたとは記載しない。

この会話区間はS-MUの0x98実装commit 52591cef7debbd183a3505c790ec058896fae363（2026-10-24 21:28:04 UTC）より前に位置する。アーカイブには個々のmessage timestampがないため、正確な貼付時刻は確定しないが、初期parser調査会話でcaller codeに事前接触した事実は確認できる。

### ValleyBellとS-MUの実装構造の差

固定ValleyBell commit a73c748960d57bd194fb64931ce07d2c1fa1bd01 とS-MU現行 src/rcp.cpp blob eefbb927f86cbfecabaeb4edd7e6aa30fae90dce、および関連commitを比較した。

- ValleyBellは、継続レコード数/byte数の算出と実データ読み込みを2関数に分け、可変bufferを確保してから共通 ProcessRcpSysEx に渡す。
- S-MUのcommit 52591cef は、loop展開後の expanded_sequence を走査し、隣接するF7 recordのp1/p2を std::vector<u8> に直接追加する。その後同じtimeline処理ブロック内でtoken展開を行う。size計算pass、read pass、txtBuffer、ProcessRcpSysEx呼出しはない。
- S-MUのcommit b9a3e37e2a100f912eaeaa7c7eafa80a6de2af2b は、0x98/F6と後続F7をloop展開時に一まとまりとして保持する処理を追加した。commit 1632352660a246bb4cb633b4daf970e8d0f1d7b4 はownerのない孤立F7をloop展開前に捨てる処理を追加した。これはloop境界をまたいでF7が別の0x98へ誤接続されるのを防ぐためのS-MU固有のsequence/vector設計である。
- ValleyBell側はイベントループ中に0x98を処理し、その場でsize/read関数に入力cursorを進めさせる。S-MU側は先にloop展開したsequenceを後段で走査する。処理目的は共通するが、データ構造と処理段階が異なる。

### 0x98の境界・出力動作差

- ValleyBell callerはReadMultiCmdData後にdummy routeを検査する。S-MUもF7 continuation収集後にcurrent_route_enabledを検査するため、route無効時にも継続レコードを消費するという大枠の順序は対応する。
- S-MUはF7 continuation収集前に初期recordのp1/p2を7-bit検査し、範囲外ならエラーにする。ValleyBell callerに同等の事前検査はなく、ProcessRcpSysExは置換値がhigh-bitならその値を出力せずchecksumにも加えず続行する。この差は既存FINDINGS section 28の評価を維持する。
- S-MUはpayload末尾のF7 paddingをすべて取り除いた後、SysEx終端F7を1個だけ付加する。ValleyBellはProcessRcpSysExが最初のF7を検出するとそれを出力してreturnする。通常の末尾F7/F7 paddingでは最終出力は1個のF7となり、結果は一致する。
- **空またはF7だけのcontinuation**では差がある。S-MUはtrim後payloadが空ならSysExを出力しない。ValleyBell callerは0x98 caseでsyxLenの空/終端のみチェックをせず、ProcessRcpSysExの戻り値をそのままWriteLongEventへ渡す。従って空入力ではlength 0、F7のみではlength 1の出力呼出しになる。MIDI writerがそれらをどう処理するかは今回未確認であり、実際のMIDI byte列差まで断定しない。
- ValleyBellの0x98 callerは、90..97 callerと異なり、ProcessRcpSysEx後にF7を補完する処理を持たない。S-MUはpayloadにF7がなければ終端F7を追加する。RCPFormat.txt上の正常な0x98 templateが必ずF7を含むか、実サンプルで欠落例があるかは別途確認が必要。現時点で欠落入力時の差はコード上の条件付き差として記録し、通常ファイルで発生すると一般化しない。

### Provenance評価への影響

- **訂正後の確認事実:** 実装前の会話アーカイブには90..97だけでなく、0x98 callerのsize計算・buffer確保・continuation読込・route判定・helper呼出し・MIDI出力までが提示されていた。これは0x98実装前の具体的なGPLソース接触の証拠であり、従来記録より来歴上の懸念を強める。
- **確認されていないこと:** helper本体、特にGetMultiCmdDataSize/ReadMultiCmdDataの実装とProcessRcpSysExのtoken/checksum loopは貼られていない。S-MUはcallerの二段階buffer方式を再現せず、loop展開後のvector収集とinline展開を採用している。長い逐語的一致やhelper本体の移植は確認していない。
- caller codeへの事前接触と、後のreference-compatibleな機能実装は確認できるが、それだけで著作権上保護される表現の複製・翻案、GPL派生物該当性を法的に確定しない。clean-room independenceも証明しない。
- 総合評価は変更しない。0x98の来歴懸念は従来より具体化したため追加確認対象として扱う。GPLコードの直接コピー/翻案は未立証、BSD-3-Clauseの法的クリアランスは未解決。

### 作業範囲

- 会話アーカイブの実際の貼付出力、ValleyBell固定版の0x98 caller/helper定義位置、S-MU 0x98導入・loop境界修正commit、現行0x98処理を静的照合。
- 今回は調査文書のみ。製品ソース、test、build、sample、PRは変更していない。


### 追加確認 — ValleyBell WriteLongEventのlength 0/1出力（2026-12-22）

前記の0x98空continuation差について、固定commit af54e53696698c2f49f205fc9ed9068f1a82306d のmidi_funcs.hにあるWriteLongEvent本体（142–155行）を確認した。関数はdelay、event status、variable-length dataLenを出力し、その後memcpyでdataLen byteをコピーする。従って0x98 callerからlength 0が渡された場合はF0 status + length 0のイベント、F7だけでlength 1が渡された場合はF0 status + length 1 + F7 byteのイベントをMIDI track bufferへ書く。先の「MIDI writerがどう扱うか未確認」という記述をこの確認で更新する。なおlength 0時のdata pointerはNULLとなり得るため、memcpyの0-byte呼出しに関するC規格上の適否までは今回評価しない。

S-MUの現行0x98処理はpayload末尾F7をtrimし、payloadが空ならsysex event自体を追加しない。よって空continuationとF7-only continuationについては、writer出力段階でも差がある。これはコード上の境界差であり、実サンプルでの発生を示すものではない。

実サンプル確認済みのDINA.RCPの0x98は、直後に13件のF7 continuation record（26 byte）があり、末尾2 byteがF7 F7、残る24 byteがtemplate payloadだった。従って、この実例は空/F7-onlyではなく、今回確認したwriter差の実例ではない。

参照: ValleyBell/MidiConverters midi_funcs.h commit af54e53696698c2f49f205fc9ed9068f1a82306d, WriteLongEvent around lines 142–155; rcp2mid.c 0x98 caller around lines 962–979.


### 追加訂正 — GetMultiCmdDataSize冒頭断片の会話提示（2026-12-22）

会話アーカイブ全体を関数名・特徴的なコード文字列で再検索した結果、前述の0x98 caller excerptとは別の貼付出力にもGetMultiCmdDataSizeの冒頭断片が含まれていた。会話「RCP対応コミット調査」（ID 6ac2fc8e-c784-83ee-8633-2e278cedd88e）でユーザーが貼った複数のsed出力のうち、sed -n '1460,1680p' /tmp/rcp2mid.c の結果が1671行から始まるhelper定義の冒頭に達している。

確認できる断片:
- static UINT16 GetMultiCmdDataSize(...) の関数宣言。
- UINT32 inPos / UINT16 cmdCount のローカル変数。
- MCMD_INI_INCLUDEに基づくcmdCount初期化。
- fileVer == 2 の分岐。
- startPosから、現在byteがF7である間、4 byteずつ進めるfor文の条件・increment部分。

ただし、貼付出力は1680行で終わるため、for文のloop body、RCP3分岐、returnは含まれない。ReadMultiCmdDataの関数本体とProcessRcpSysExの関数本体は、アーカイブ内の今回の全文検索では見つからなかった。従って「helper本体は一切提示されていない」は不正確であり、「GetMultiCmdDataSizeの冒頭断片は提示されたが、関数の実質的な処理本体は確認できない。ReadMultiCmdData / ProcessRcpSysExの本体は未確認」と修正する。

この断片は0x98 caller excerptより後の位置にあるが、抽出archiveに個別message timestampがないため、S-MUの0x98実装commit 52591cef（2026-10-24 21:28:04 UTC）との前後関係を確定できない。実装前接触の証拠としては扱わず、時刻不明の追加source exposureとして区別する。

Provenance上は、0x98 caller codeへの実装前接触は従来どおり確認済み。GetMultiCmdDataSizeの先頭断片への接触も確認できたが、実装前か否かは未確定である。ReadMultiCmdData / ProcessRcpSysExの本体提示は未確認。従って0x98の来歴懸念は具体的だが、helper本体の移植・長い逐語的一致・GPL派生物の法的確定には至らない。


## 2026-12-22 — DINA.RCPの0x98実レコード再確認・continuation長の上限差

### DINA.RCPをBase64で再取得して直接走査

private-dataの実ファイル RCP_DATA/DINA/DINA.RCP をGitHub Contents APIのbase64形式で再取得し、復号したbyte列をRCP2 header/track length/4-byte record単位で走査した。

- file size: 137,650 bytes
- blob SHA: 835eb433e953c8b30fc902c27d1dda740bf5aabc
- header track count field: 0。既存のRCP2 legacy handlingに従い18 tracksとして走査。
- track data start: 0x586（1414）
- Track 0: length 4,224 bytes、sequence data start 0x5B2（1458）、1,045 records、FE終端あり。
- 18 tracksすべての長さがファイル内に収まり、各sequenceでFEを確認。track列終端はfile size 137,650に一致。
- 全18 tracksで0x98は1件のみ。Track 0、record index 993、file byte offset 5430。
- owner record: 98 5E 00 00（p0=0x5E、p1=0、p2=0）。
- 直後のF7 continuationは13 records（index 994–1006、offset 5434–5482）。全recordのp0は00。
- 26-byte continuation payload:
  41 10 42 12 40 01 10 00 00 00 06 00 03 06 00 02 00 00 02 00 03 00 02 17 F7 F7
- next record: index 1007、offset 5486、95 60 00 00。従ってこのF7 chainは次の通常commandをまたがず終了する。

### 実サンプル上のValleyBell / S-MU動作照合

このpayloadの最初の24 byteには0x80..0x84の置換tokenはなく、内部F7もない。最後の2 byteだけがF7/F7である。

- ValleyBell: ReadMultiCmdDataは13 recordsすべてから26 byteを集める。ProcessRcpSysExは先頭24 byteをliteralとして出力し、25 byte目のF7でreturnするため、2つ目のF7は処理しない。戻り長は25 byte。
- S-MU: 末尾のF7を2 byteともtrimし、残り24 byteをliteralとして処理し、最後にF7を1 byte付加する。出力payloadは25 byte。
- よってコード上の論理SysEx byte列は両者で同じ:
  F0 41 10 42 12 40 01 10 00 00 00 06 00 03 06 00 02 00 00 02 00 03 00 02 17 F7
  （F0を含め26 byte）。これはソースと生RCPから導いた期待結果であり、DINA用の実MIDI出力ファイルを直接比較した結果ではない。

### sample-10のevent dump / reference MIDIの対象ファイルを訂正

同じsample-10 directoryの rcp2-event-dump.txt をDINAの出力検証に使ってはならないことを確認した。

- rcp2-event-dump-info.txt（blob f32de82bdccc1ba8acf68206daf5bd39d55f02db）はSelected sampleをBUTTFLY.RCPと明記。
- rcp2-event-dump.txtの先頭行もBUTTFLY.RCP（86,078 bytes）。
- rcp2-reference-midi-info.txt（blob b558d90f834f12afb935a4ac4a010ef70563d8ab）もSelected sampleをBUTTFLY.RCPと明記し、reference converter commit a73c748を指定。
- したがって、このevent dump/reference MIDIはDINA.RCPの0x98 eventを裏付ける証拠ではない。今回のDINA検証に使えるのはDINA raw binaryとsample-10 reportの記録であり、DINA専用の実変換MIDIは当該directoryには見つかっていない。
- 既存のsection 31はDINA raw scanを根拠に維持するが、event dumpをDINAの出力結果として解釈しない旨を明示する。

### ValleyBell 0x98 helperのUINT16長さ境界

固定ValleyBell commit a73c748960d57bd194fb64931ce07d2c1fa1bd01 のrcp2mid.cを再確認した。

- GetMultiCmdDataSizeのcmdCountはUINT16。RCP2では連続F7 recordごとに1増やし、RET_DATASIZE時に2倍してreturnする。
- 2 * continuation_count はUINT16へ代入されるため、continuationが32,768 records以上になるとbyte lengthが16-bitで折り返す。境界例は32,768 records → 65,536 bytes → UINT16値0。
- ReadMultiCmdDataもUINT16を返し、ProcessRcpSysExのsyxMaxLen / inPos / outPosもUINT16である。従ってこのhelper chainは単一0x98 streamを65,535 byte超で完全に表現できない。
- RCP2 track lengthは同じValleyBell sourceのRcpTrk2MidTrkで、encoded 16-bit valueの下位2 bitを16/17 bit目へ移して復元する。最大encoded lengthは0x3FFFC。track header 0x2Cを除くsequence record数は最大65,524であり、0x98 owner 1 recordとFE 1 recordを置いても、F7 continuationを最大65,522 records配置できる。従って32,768件の閾値はRCP2 track length fieldの理論上限内にある。
- 実際の境界挙動はtxtBufSizeがtrack内で再利用されることもあり、wrapped lengthだけで単純に全体像を決められない。少なくとも全continuationの正確なbyte lengthをUINT16で保持できない点は確定。部分読み込み、cursorの進み方、後続F7の扱いはバッファの既存容量にも依存する。
- S-MUは0x98 payloadをstd::vector<u8>で収集し、expanded record上限は1,000,000。現行timeline pathには同じUINT16 byte-length計算は見つからない。ただし、これは当該parser/timeline pathに同じ16-bit capが見つからないという意味であり、アプリケーション全体の最大MIDI SysEx長の保証ではない。
- RCPFormat.txtの98 command説明にはcontinuation recordのbyte数上限は明示されていない。32,768-record streamが実データで使われることも未確認であり、この差は理論上の入力境界として扱う。

### 0x98 chainのtrack boundaryに関する補足

- ValleyBellのイベントループ自体はtrkEndPosで制限されるが、0x98 callerはGetMultiCmdDataSize / ReadMultiCmdDataへtrack endではなくfile-wide rcpLenを渡す。
- 従って、malformed trackでFEが欠落し、0x98の直後にtrack boundaryを越えてF7 byteが見える配置では、helperがfile remainderまでcontinuationとして走査する可能性がある。
- S-MUはtrack_lengthからsequence_sizeを切り出してparse_sequenceへ渡し、FEまでの4-byte recordsだけをsequenceとして保持する。track外のbyteはこの0x98 collectorに見えない。FEがないsequenceはparse_sequenceで拒否する。
- これはFE欠落時のmalformed-input境界差であり、正常なFE終端を持つDINA.RCPで発生した差ではない。別のcompatibility edgeとして記録し、GPLコードコピーの証拠とは扱わない。

### 作業範囲

- DINA.RCP、sample-10 report/event-dump-info/reference-midi-info、ValleyBell固定source、S-MU現行sourceを再取得して静的照合。
- 今回は調査文書のみ。製品ソース、tests、build、sample生成、PRは変更していない。


## 2026-12-22 追加調査 — 公開RCPサンプル13曲の0x98 chain横断走査（L_WING88.RCP）

### 対象と走査方法

- private-data repo mainのRCP_DATA配下にある13件のRCP2サンプル（BUTTFLY、CHISA140、DAISEI92、DINA、D_TO_D、FC、JUPITER、L_WING88、MIND、RFANKAMX、SEKIJITU、SOLID_GS、WINGS_55）をBase64取得し、RCP2 headerのtrack count（offset 0x1E6、0なら18）、track開始0x586、track length拡張、0x2C-byte track header、4-byte record境界、FE terminatorを使って走査した。
- 13ファイルすべてで宣言track数分のtrack header/lengthを読み、全trackでFEを確認。12ファイルはtrack列終端がfile sizeと一致。L_WING88は36 tracksを読み終えたoffset 64642の後に34-byte trailerが残る。
- L_WING88.RCPはblob SHA c32e1ad8eeddd308d0da028d991586ce0d660f9b、size 64,676 bytes、header track count 36。34-byte trailerはASCII "RCFW Ver1.2-000 Serial:81-702634" と末尾2個のNUL。track列内の欠落・FE欠落とは別に記録し、現時点で不正ファイルとは判定しない。

### 0x98の実サンプル分布

- 13ファイル中、0x98が存在したのはDINA.RCPとL_WING88.RCPの2ファイル。残る11ファイルでは0x98を検出しなかった。
- DINAは既報の通りTrack 0に1件（record 993 / offset 5430）、13 F7 continuation records、26 payload bytes。末尾はF7 F7。
- L_WING88はTrack 0だけに122件。各ownerの直後に3〜133件のF7 continuation recordsが連続し、合計779 continuation records / 1,558 payload bytes。continuation countの分布は3件×1、4件×1、5件×117、7件×1、47件×1、133件×1。
- L_WING88の122 chainはすべて末尾F7を含む。117件は末尾F7が1個、5件は末尾F7が2個。payload途中のF7はなし。0x80..0x84の置換/checksum tokenもなし。0xFFが3 byteあり、いずれも未知のhigh-bit tokenとしてValleyBell/S-MU双方の処理では出力対象外となる。
- したがって、実サンプルは0x98の連続データ収集、F7終端/padding、未知high-bit byteのskipを検証するが、0x80..0x84のパラメータ置換・checksum処理を実データで検証するものではない。

### ValleyBell / S-MUの静的出力照合

- 固定ValleyBell commit a73c748960d57bd194fb64931ce07d2c1fa1bd01の0x98 callerはGetMultiCmdDataSize/ReadMultiCmdDataでF7 recordsのp1/p2を収集し、ProcessRcpSysExは最初のF7で終了する。後続のF7 paddingは読まない。
- S-MU現行src/rcp.cppはcontinuation p1/p2をvectorへ収集し、末尾F7列を除去してからF7を1つ追加する。両者とも未知high-bit byte（0xFF）をskipする。
- L_WING88の122 chainすべてについて、raw payloadを上記2処理へ静的に通した結果、出力byte列（F0を含む）は122/122で一致した。末尾F7が2個の5 chainでも、ValleyBellは最初のF7で止まり、S-MUは2個ともtrim後に1個追加するため、論理出力は一致する。
- これはraw sampleと固定sourceに基づく静的照合であり、L_WING88専用の実変換MIDIファイルを生成して比較したものではない。

### 来歴・ライセンス評価

- L_WING88の大量実例は、0x98のcontinuation処理が実サンプルで使われていることを示す。一方、実データ出力の一致は仕様/挙動の一致を示すもので、GPLコードの表現を複製した証拠ではない。
- S-MUのvector収集・末尾F7 trim/再付加とValleyBellの2-pass helper・UINT16 buffer長という構造差は従来比較の通り。0x98 caller codeへの実装前接触というprovenance事実も変わらない。
- 13サンプルで0x80..0x84 tokenを確認できなかったため、token展開やchecksum処理について実データでの同等性は未確認。GPL直接コピー/翻案は未立証、BSD-3-Clause clearanceは未解決。


## 2026-12-22 追加・訂正 — RCP2 User SysExヘッダーに0x80..0x84 tokenを含む実サンプルを確認

### 重要なスコープ訂正

直前の「13件のRCP2 sampleで0x80..0x84 token未検出」という記述は、**0x98コマンドに続くF7 continuation payloadだけ**を対象とした結果だった。RCP2固定ヘッダーの8個のUser SysEx slot（0x406 + slot×0x30、各slotのname 0x18 bytes + data 0x18 bytes）を同時に調べていなかったため、User SysEx slotに存在するtokenを見落としていた。0x98 payloadについての未検出結果は維持するが、13ファイル全体にtokenがないという意味ではない。FINDINGS 28.7およびCOMPARISONの0x98節の読み方もこの範囲に限定する。

### RCP2 User SysEx slotの実データ

13件のRCP2 sampleの全8 User SysEx slotをraw binaryから走査したところ、token-bearing templateは次の3ファイルで見つかった。いずれもslot index 1（コマンド0x91）で、24-byte data field末尾に14個のF7 paddingがある。

- RFANKAMX.RCP（blob SHA 040cfd52eac496301bc3111d5ac4dd3ea61ffaf4）、slot 1 name PITCH KEY SHIFT。data: 41 10 42 12 83 40 80 16 81 84 F7×14。tokenは0x80/0x81/0x83/0x84が各1個。
- SOLID_GS.RCP（blob SHA a3a124696f7998e7e503a98f39e31000a8d6d2ee）、slot 1。data: 41 10 42 12 83 40 00 04 81 84 F7×14。tokenは0x81/0x83/0x84が各1個。
- WINGS_55.RCP（blob SHA 7664cb87b6760c7978f66ed1dd266d91724d1586）、slot 1。dataはSOLID_GSと同じ。tokenは0x81/0x83/0x84が各1個。

13件のUser SysEx slot全体では0x80、0x81、0x83、0x84を実データで確認。0x82（current MIDI channel placeholder）は未検出。0x98 continuation payload側には引き続き0x80..0x84は未検出。

### 実際の0x91イベント呼び出し

- RFANKAMX: slot 1を呼ぶ0x91が8件。track 4/5/8/11/12、MIDI channel 1/2/5/8/11。p1は18/19/22/25/27、p2は52または64。0x80と0x81の両方が実データで使われる。
- SOLID_GS: 0x91が1件。track 1、channel 0、p1=0、p2=100。
- WINGS_55: 0x91が213件。track 1と4、channel 0と3、p1は全件0、p2は0..100の一部値。該当trackにE6 route変更はない。

### WINGS_55の既存MIDI出力との照合

WINGS_55のslot 1 templateは、末尾F7 paddingを除いた後、実際の0x91 eventごとに次の形へ展開される。

F0 41 10 42 12 40 00 04 p2 checksum F7

checksumは (0x100 - (0x44 + p2)) & 0x7F。例えばp2=0x0Fならchecksum=0x2D、p2=0x64ならchecksum=0x58。

private-data repoに保存された次の2つの変換済みMIDIをSMFとして解析し、RCP側の213個の0x91呼び出しから導いたSysEx byte列をtrack対応で照合したところ、**両方の出力で213/213件が一致**した。

- ValleyBell output: RCP_DATA/WINGS_55/valleybell/WINGS_55.mid、103,020 bytes、blob SHA daafd84ad2d3674876144d92e5afed44795debfc。同ディレクトリの変換ログはrcp2mid.exeを実行し、RCP file version 2 / Doneを記録。
- rcm2smf output: RCP_DATA/WINGS_55/rcm2smf/WINGS_55.mid、84,594 bytes、blob SHA c578f799b9167d43f1698db3c37cc6b458cf636f。変換ログはnode rcm2smf.jsの実行を記録し、1-level unclosed loopをskipしたと記録。

両ログにconverterの正確なGit commit/build IDはない。従って、これは保存済みconverter outputとの実データ照合であり、固定ValleyBell commit a73c748...から再ビルドしたbinaryのruntime比較ではない。またS-MU binaryのruntime比較でもない。S-MU側については現行sourceの処理を静的に追跡した。

### RCPFormatとS-MUの実装履歴

固定ValleyBell RCPFormat.txt（blob SHA be56c5f7953e8529ccd583d34c12ba47f6cd4ed8）のlines 119–131は、0x90..0x97 User SysExが0x98と同じ前処理を使い、p1/p2がtemplate parameterとなること、およびspecial byte 0x80..0x84の意味を明記する。lines 62–66はUser SysEx slotが0x18-byte name + 0x18-byte SysEx dataで、F7 paddingを使うと記載する。
- 0x80: 0x98/0x90..0x97のp1
- 0x81: p2
- 0x82: current MIDI channel（portを含まない）
- 0x83: Roland checksum初期化
- 0x84: Roland checksum出力

ただし、RCPFormat.txtはメーカー一次仕様書とは確認できていない。ValleyBell/MidiConverters repository metadataはGPL-2.0で、root LICENSE（blob SHA d159169d1050894d3ea3b98e1c965c4058208fe1）もGPLv2。RCPFormat.txt自体に別個のlicense statementは確認できなかった。従って、この文書はtoken意味論が公開文書に明記されていた証拠ではあるが、独立した非GPLの一次仕様書が見つかったという意味ではない。機能・形式情報とコード表現の問題は分けて評価する。

S-MU実装履歴:
- 67258717d1aeefd4068f8b65e7fa0fcac6d4bb6e（2026-10-24 21:06:41 UTC）: RCP2 0x90..0x97 User SysEx実装。初期版は0x80/0x81/0x82で置換した値、および0x84で出力したchecksum byteをchecksum accumulatorへ加算していなかった。
- d6e63fe1756756affaa072e4127308d2db32c7b6（21:06:54 UTC）: append_data lambdaを導入し、通常byte・p1/p2/channel置換値・0x84 checksum出力値をすべてchecksumへ加算するよう修正。commit messageはmatch SysEx checksum substitution semantics。
- 9d8b1cad6ec0d6786889d958e0da2cd26ac087f9（21:07:39 UTC）: F0 prefix追加。
- 0491baa8cf8bbb9d0bc27474ebf7de5b3d00bb26（2026-10-28）: 0x98経路の未知high-bit token処理をreferenceに合わせskipするよう変更。これは0x90..0x97の未知token処理とは別経路であり、現行User SysEx handlerは未知high-bit tokenをエラーにする。

現行S-MU User SysEx handlerは、parse_headerで末尾F7 paddingを除去したtemplateを走査し、0x80/81/82をappend_data経由でchecksumに含め、0x83でchecksum reset、0x84でchecksum byteを出力し、templateに終端F7が残らなければ最後に1個追加する。ValleyBellはGetTrimmedLength(..., F7, 1)でF7を1個残し、ProcessRcpSysExが最初のF7でreturnする。今回の3 templateは14個のF7 paddingを持つため、両者の論理出力は同じになる。

### 評価

- 新しい実データで0x80、0x81、0x83、0x84の意味論とchecksum処理を検証できた。0x82だけは実サンプルで未検証。
- WINGS_55の213件は2種類の保存済みconverter outputと一致。これは実データでの挙動一致を示すが、GPLコード表現の複製を示すものではない。
- 0x90..0x97 caller codeへの実装前接触、checksum修正commitの明示的なsemantics alignmentはprovenance上の事実として維持する。一方、helper本体の逐語コピー・長い表現の移植は今回も確認されていない。
- GPL直接コピー/翻案は未立証、BSD-3-Clause clearanceは未解決。RCPFormatがGPL-2.0 repository内にあることも含め、法的クリアランスを断定しない。

## 2026-12-22 追加調査 — RCP2 signatureを持つR36 sample 4件

R36_DATA配下の4件は拡張子.R36だが、全件RCM-PC98V2.0 signatureを持ち、RCP2と同じ0x586 track start、0x406 User SysEx slot領域、4-byte record、0x2C-byte track headerで解析できた。全4件でheader track count=36、36 tracksすべてFE terminatorあり、track列終端=file size。

| File | Size | Blob SHA | User SysEx token | 0x90..0x97 invocation |
|---|---:|---|---|---:|
| BLUEOP88.R36 | 42,526 | 1229a6966b306bd7ffd251abb572f19487695f5f | なし | 0 |
| EVAN88.R36 | 60,314 | 7c1a6343f7a5287b2bd866411979ce6907289e45 | なし | 0 |
| MIND55.R36 | 23,438 | 7f47e6d684f1a61445c2760c7565df0f1d8dc7aa | なし | 0 |
| RUSTY_GS.R36 | 25,150 | e6252a7fecdcd378c05d7c6ed1f522d5b2cb331c | slot 1に0x81が1個 | 0x92が1件（slot 2） |

RUSTY_GSのslot 1 dataは 7F 7F 04 01 7F 81 の後にF7 paddingが続く。ただし実sequenceにある唯一のUser SysEx commandはTrack 0 record 13の0x92で、slot index 2を呼び出す。token-bearing slot 1はこのsample内で呼び出されていない。0x82は4件すべてのheader slotで未検出。

この4件を補助RCP2-signature corpusとして加えても、0x82を実際に使うサンプルは見つかっていない。13件の.RCP corpusで見つかった0x80/0x81/0x83/0x84の使用例はそのまま維持し、R36の未使用0x81 slotを実際に処理されたtokenの例には数えない。
## 2026-12-24 — FC/FD・F7/SysEx・E7の比較調査

- 対象ブランチ `feature/rcp2-parser-skeleton` の `src/rcp.cpp` を再取得（blob SHA: `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`）。
- ValleyBellの `RCPFormat.txt`、`rcp2mid.c` と、rcm2smfの `rcm_converter.js` を機能別に照合した。
- FC/FD：RCPFormat.txtにFCのオフセット参照とFC連鎖が明記されている。ValleyBellとS-MU2000はFC参照展開を行う。rcm2smfのSameMeasは関連機能だが同一アルゴリズムではなく、単純置換不可。
- F7/SysEx：0x98/User SysExの継続データ、F7連結・終端はRCPFormat.txtに定義された形式要件。S-MU2000・ValleyBell・rcm2smfの間で、孤立F7、未知の高bit値、padding処理など実装方針の差が残る。
- E7：RCPFormat.txtではp2が0なら即時、非0ならテンポ補間。rcm2smfには補間処理がある一方、S-MU2000ではp2を格納するだけで後段から参照されず、秒変換は即時テンポ変更。機能不具合候補として別文書に分離した。
- ライセンス結論は変更しない。GPL-2.0違反は未立証、疑いは継続。仕様上の一致だけでコードコピーとは判定しない。
- ソースコード・LICENSEは変更していない。文書のみの記録更新にはCIスキップ指定を付ける。


## 2026-12-24 追加調査 — reference comment棚卸し・command意味論差

- `src/rcp.cpp` のreference converter関連コメントを再検索し、F5、E7、Note Off、FC/FD、GS状態、F7 continuation、0x98 unknown token、E5、E1/E2、同一tick順序、mute/dummy channelを一覧化した。詳細は `rcpdoc/license/COMPARISON.md` の同日追加節。
- E1/E2：RCPFormat.txtはE2をBank MSBと説明するがE1は未説明。ValleyBellはE1=XG CC32、E2=GS CC0。rcm2smfはE1=Bank LSB、E2=Bank MSB。S-MUはValleyBell方式。置換前に実データとプレイヤー挙動の追加確認が必要。
- E5：ValleyBellはwarningのみ、S-MUは非出力、rcm2smfはKeyScan文字列をconductor trackのText Cueへ出力。これはrcm2smf固有の追加メタデータ機能として区別する。
- GS state 6-byte zero initializationはValleyBellと一致するが、確認したRCPFormat資料に初期値規定は見つからず、仕様由来とは未確定。
- F0..FFのp0：RCPFormat.txtはこれらのdelay p0を無視すると記載。S-MUは0x98/0x99/DD/DE/DFの後にp0をcurrent_tickへ加算しているため、追加の不具合候補として独立レポートを作成する。
- E7：ValleyBellもp2非0をwarningし単一tempo eventを出すだけで補間しない。rcm2smfは複数tempo eventを生成。S-MUの補間不足はValleyBellとの共通の不足で、ValleyBell固有実装を移植した証拠ではない。
- 同一tick優先順位に関する「reference comparison suite」のテストfixtureは今回取得できず、再現性未確認として扱う。
- ライセンス評価は変更なし。直接コピー/翻案は未立証、BSD-3-Clause clearanceは未解決。ソース・ルートLICENSEは変更しない。

## 2026-12-24 訂正 — F0..FF p0 delay候補は分類誤り

- 前回のp0 delay不一致候補は、RCPFormat.txtの「F0..FF」を0x90..0xDFまで含むものと誤読していた。0x98/0x99/DD/DE/DFはF0未満であり、同例外規則の対象外。
- S-MU2000はこれらのp0をcurrent_tickへ加算する。ValleyBell rcp2mid.cも各case後の共通処理 MTS->curDly += cmdP0Delay により同じp0を加算する。
- よって0x98/0x99/DD/DE/DFについては仕様不一致の根拠がなく、前回の機能不具合候補は撤回する。独立レポートを誤検出・訂正記録へ更新した。
- F0..FF内のF7 continuationのp0扱いは、仕様の例外文とValleyBellの共通加算の関係に留保があるため、孤立F7および継続所有関係を含めて別途確認する。
- この訂正はライセンス評価を変更しない。コードとルートLICENSEは変更していない。
## 2026-12-24 追加確認 — F7 continuation p0

- RCPFormat.txtはF7を直前コマンドの継続とし、F0..FFのp0 delayを無視すると記載。F7 continuation自身のp0は時間進行に使わない解釈。
- ValleyBell GetMultiCmdDataSize/ReadMultiCmdDataは0x98/0x99/F6に続くF7のp1/p2だけをペイロードへ連結し、owner付きF7は外側loopでp0加算されない。
- 孤立F7はValleyBellのcaseでwarning後にcmdP0Delayをゼロにせず、共通p0加算へ進む。仕様に反する可能性があるが、malformed-input edge behaviorに限られる。
- S-MUはowner付きF7をグループ化し、孤立F7をloop展開時にdropする。rcm2smfはowner付きF7を連結し、孤立F7はthrow/ignoreする。どちらもF7 p0を時間へ反映しない。
- 正常な継続データの扱いにS-MUのp0不具合は確認できない。ValleyBellとの孤立F7挙動差は互換方針の差として記録し、S-MU bugとはしない。

## 2026-12-24 追加調査 — rcm2smfのメーカー固有SysExとValleyBellの参照

- rcm2smfの初期公開commit（2019-04-02）を独立取得し、初期blob `b0d14ced517ec267588d3e992d80d9d0e54afcb6` にC0..CFおよびDCのメーカー固有SysEx変換caseが既に存在することを確認。
- ValleyBell commit `6886ec17b9586d477d86737a77ad133add967dad`（2020-09-21）のdiffで、rcp2mid.cに同種のYamaha/Roland command handlerが追加されたことを確認。同commitのRCPFormat.txtにはrcm2smf等のソースを参考にした旨が記載される。
- ValleyBell commit `87187f615cb18a66bb7cba0cf95e247a621da197`（2020-09-24）でrcp2mid.c冒頭にrcm2smfへの謝意が追加された。
- rcm2smf初期版とValleyBell追加版はcommand ID・manufacturer ID・機種サブコマンド対応が一致する一方、MIDI channelの扱いやFB-01 Pのparameter packingに差がある。プロトコル仕様から導かれるbyte列の一致だけではコードコピーと断定しない。
- S-MU2000の対象src/rcp.cpp（blob SHA `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`）にはC0..CF/DCの同種caseが見つからず、この比較項目はS-MUへのGPL由来を示さない。
- 結論：ValleyBellがrcm2smfを参照した事実は確認済み。S-MUへの直接コピー・翻案は未立証。ライセンス評価は未解決のまま維持。ソースコード・ルートLICENSEは変更しない。


## 2026-12-24 追加調査 — GS state / User SysEx token / Yamaha D0..D3

- S-MU src/rcp.cpp（blob SHA `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`）のGS状態処理コメントに `reference rcp2mid.c` と `matching the reference converter` があることを確認。ValleyBellを参照した直接的なソース内記録。
- ValleyBellは6-byte gsParamsをゼロ初期化し、DD/DF/DEでRoland device/model/address/parameterを管理。S-MUは4 scalarで同等のGS DT1構築を行い、checksum式は7-bit modulo上で等価。
- User SysExはValleyBell ProcessRcpSysExとS-MUで0x80..0x84のtoken mapが一致。未知high-bit tokenの扱いはValleyBellがwarning+skip、S-MUがerror。S-MUは欠落F7を補う。
- rcm2smf初期版にも同じ8 slotとtoken semanticsが存在。仕様で定義されたtokenやchecksumの一致は、単独ではコードコピー証拠としない。
- 追加でRCPFormat.txtのD0..D3定義とS-MUのdecode_midi_channel_eventを比較。仕様はD0=Yamaha Base、D1=Device Data、D2=Yamaha Parameter、D3=XG Parameter。S-MUはD0=Pitch Bend、D2=Control Change、D3=Program Change、D1未dispatch。機能仕様不一致候補として独立レポート化（実RCP再現は未実施）。
- ライセンス評価：ValleyBell参照の明示コメントは確認済み。GPL対象コードの直接コピー・翻案の範囲は未確定。機能不一致をGPL由来の証拠とは扱わない。ソース・ルートLICENSEは変更しない。

## 2026-12-24 追加調査 — Yamaha D0..D3 dispatch経路と導入履歴

- 対象ブランチ `feature/rcp2-parser-skeleton` の `src/rcp.cpp`（blob SHA `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`）と `src/rcp.h` を再取得した。
- `expand_intermediate_timeline` の各track処理は `expand_note_key_signature_tempo_timeline` を通る。同関数のdispatch条件はD0/D2/D3を明示的に `decode_midi_channel_event` へ渡し、同decoderはD0=Pitch Bend、D2=Control Change、D3=Program Changeへ変換する。D1はdispatchされず、未対応command経路で拒否される。
- decoder/callerはRCP2の `rcp` namespaceにあり、RCP3は別の `rcp3` namespaceで構造解析のみを行う。調査した範囲ではRCP2/RCP3共通decoderではなく、別形式向けの共通処理が誤って流用されたという仮説を裏付けるcall path/commentは見つからなかった。
- `src/rcp.h` のdecoder説明はEA/EB/EC/ED/EEだけを列挙し、実装にあるD0/D2/D3 aliasを記載していない。実装とAPIコメントに不一致がある。
- GitHub path historyと初期追加commit `8ac4292698338f29a6629f4d4c9a8e1480eaf56f`（2026-10-27, “Add initial RCP2 parser and player integration”）のdiffを確認。D0/D2/D3 aliasおよびdispatchは `src/rcp.cpp` が最初に公開追加された時点ですでに存在した。従って2026-10-30の後続修正で入ったregressionではない。公開履歴より前のprivate developmentや設計意図は分からない。
- 評価：RCP2専用timeline経路における仕様意味論とのsource-level mismatchという評価を維持し、「他形式共通decoderの流用」仮説は現状のコードからは支持されない。ただし、別RCP2 dialect/playerでの代替意味や実ファイル上の影響は未確認。
- 実RCP2 fixtureの再生・変換テストは今回も未実施。機能影響の確定にはD0..D3を含む実データとreference output比較が必要。
- 機能調査でありGPL由来の証拠とは扱わない。ソースコード・ルートLICENSEは変更していない。

## 2026-12-24 追加調査 — D0/D2/D3は初期テストで意図的なlegacy aliasとして扱われていた

- 初期RCP2 parser commit `8ac4292698338f29a6629f4d4c9a8e1480eaf56f`（2026-10-27）の追加ファイル `src/verify.cpp` を確認。テストコメントは明確に `D0/D2/D3 are documented legacy aliases for Pitch Bend, Control Change, and Program Change. Keep the existing standard MIDI event path.` と記載する。
- 同テストはD0=Pitch Bend、D2=Control Change、D3=Program Changeの各decoder結果と、3イベントのtimeline順序/tickを個別にassertする。初期 `tests/verify.txt` にも `RCP2 D0/D2/D3 MIDI alias: decode OK / timeline OK` と記録される。
- よって、D0/D2/D3割り当ては単なるdispatch typoや偶発的な未対応ではなく、初期実装者がlegacy aliasとして意識し、維持する意図でテストした挙動と評価を修正する。
- ただし「documented」と書かれた元資料・legacy dialectは、今回確認したrepository文書や履歴からは特定できなかった。テストコメントは意図の証拠だが、外部仕様の独立した裏付けではない。
- 固定ValleyBell RCPFormat.txt（commit `6886ec17b9586d477d86737a77ad133add967dad`）はD0..D3をYamaha SysEx state/data commandとして定義し、ValleyBell/rcm2smfもこの解釈を採る。S-MUのlegacy aliasと同じbyte値が衝突している。D1はS-MUのalias対象ではなく未dispatch。
- 現時点の最も正確な分類は「legacy aliasとYamaha commandのdialect collision」。aliasが旧RCP dialect、特定producer extension、application compatibility conventionのどれに由来するか、またheader等で判別可能かは未解決。
- 前回の「単純な誤分類・偶発的なdispatchミスの可能性が高い」という仮説は撤回。機能上の相互運用性の曖昧さは維持するが、どちらを優先すべきかは実ファイル・元legacy資料・producer/player挙動の確認まで決めない。
- 実RCP fixtureは今回も未実行。ソースコード・ルートLICENSEは変更していない。機能意味論の曖昧さをGPL由来の証拠とは扱わない。


## 2026-12-24 — D0/D2/D3 legacy alias出典の追加調査

- 初期 `src/verify.cpp` の「documented legacy aliases」コメントと、D0→Pitch Bend / D2→Control Change / D3→Program Change のdecode/timeline assertionを再確認。いずれも初期parser commit `8ac4292698338f29a6629f4d4c9a8e1480eaf56f` に含まれる。
- GitHub code searchおよびWeb検索で、同じ3つのRCP aliasを独立に定義する公開仕様・別実装は特定できなかった。これは検索範囲内での未発見であり、資料不存在の証明ではない。
- MIDI AssociationのMIDI 1.0 summary（https://midi.org/summary-of-midi-1-0-messages）で、MIDI status family Dn=Channel Pressure、En=Pitch Bend、Bn=Control Change、Cn=Program Changeを確認。
- ただしS-MUのD0/D2/D3はRCPレコードのcommand IDであり、raw MIDI status byteではない。RCP decoderがこれらをMIDI event kindへ変換しているため、MIDI status表との数値の違いだけでaliasの正誤は判断できない。
- ValleyBellの固定RCPFormat revision（commit `6886ec17b9586d477d86737a77ad133add967dad`、https://github.com/ValleyBell/MidiConverters/commit/6886ec17b9586d477d86737a77ad133add967dad）はD0..D3をYamaha state/data commandとして定義する。
- 結論は「legacy aliasとYamaha commandのdialect collision／aliasの外部出典未特定」を維持。実ファイルや元資料を得るまでソース変更しない。
- 今回も実RCP fixtureは未実行。機能意味論の調査であり、GPL由来の証拠には加算しない。


## 2026-12-24 — D0..D3独立実装・ヘッダー判別・既存sample scanの整理

- Debian SourcesのTiMidity++ 2.10.4-2.2 `timidity/rcp.c` を確認。`rcp_cmd_name()` はD0=YamahaBase、D1=YamahaPara、D2=YamahaDevice、D3=XGPara。track switchでもD0でbase addressを保存、D1でYamaha parameter SysEx生成、D2でdevice/modelを保存、D3でXG parameter処理を行う。
- TiMidity++ 2.14.0-8も同じD0/D1/D2/D3命名・処理順であることは既存LOGに記録済み。TiMidity++とValleyBellはD0..D3をYamaha系コマンド群とみなす点で一致するが、D1/D2の役割が逆。細部の仕様が全実装で統一されているとは言えない。
- TiMidity++のreaderは `RCM-PC98V2.0(C)COME ON MUSIC` をRCPまたはR36として認識し、拡張子で種別を決め、header track countで18/36 trackを読む。両者は `gfmt=0` の同一RCP command処理を通る。従ってRCP/R36の違い自体はD0..D3 aliasを切り替える根拠にならない。
- `COME ON MUSIC RECOMPOSER RCP3.0` は別signature・別format branchとして処理される。S-MUのD0/D2/D3 aliasはRCP2 decoder path内でテストされており、RCP3用aliasである証拠はない。
- 既存LOGの2026-12-22項目には、private `RCP_DATA` の実RCP2 13曲を静的scanした結果が記録されている。13曲すべてD0/D1/D2/D3 recordは0件。別途.R36 4件も同じRCP-PC98 V2.0 signature/record layoutを持つことが記録されている。
- ここは表現を厳密化する：実RCPファイルを静的byte scanした記録はあるが、S-MU parser/playerをそれらのファイルでruntime実行したfixture testは未実施。13曲0件はサンプル集合の観測であり、aliasの不存在を証明しない。
- 「legacy alias」の出典文書・版・該当箇所は引き続き未特定。機能意味論の曖昧さをGPL由来の証拠とは扱わない。ソースとroot LICENSEは変更しない。
- 参照: https://sources.debian.org/src/timidity/2.10.4-2.2/timidity/rcp.c/ ; https://sources.debian.org/src/timidity/2.14.0-8/timidity/rcp.c/


## 2026-12-24 — TiMidity++最古の確認可能なGitHub mirror snapshot

- GitHub APIのpath historyで geofft/timidity の timidity/rcp.c を追跡。取得できた最古のpath commitは 49a79b4f06003ae385d8880e37701e5fee748782（2002-10-09, “Initial revision”）。同commitはroot commitであり、親commitを持たない。
- 同commitのraw timidity/rcp.c を取得し、ファイル冒頭のcopyright表記が Copyright (C) 1999-2002 Masanao Izumo であること、および初期snapshot時点でD0=YamahaBase、D1=YamahaPara、D2=YamahaDevice、D3=XGParaのcommand-name tableと、D0/D1/D2/D3のstate/SysEx処理がすでに含まれることを確認した。
- これにより、TiMidity++のGitHub mirrorで確認可能な最初のsnapshot（2002-10-09）には、少なくともYamaha系D0..D3解釈が存在した。ValleyBellの2020年公開より古い実装記録である。
- ただし、このcommitはGitHub mirror上のroot importであり、TiMidity++本家の開発開始・該当コードの導入commitではない。copyright年の範囲も各case行の導入年を特定しない。従って「遅くともこのsnapshotには存在」は言えるが、「1999年に導入された」「2002年に初めて実装された」とは言えない。
- 同じ初期snapshotでもTiMidity++はD1=Parameter、D2=Deviceとし、ValleyBell RCPFormat/rcp2midはD1=Device、D2=Address/Parameterとする。D1/D2差異は少なくともTiMidity++の初期公開mirror時点で既に存在する。
- 参照: https://github.com/geofft/timidity/commit/49a79b4f06003ae385d8880e37701e5fee748782 ; https://raw.githubusercontent.com/geofft/timidity/49a79b4f06003ae385d8880e37701e5fee748782/timidity/rcp.c
- 評価：TiMidity++の古い系統でもD0..D3はYamaha関連commandとして扱われていたことを補強する。一方、S-MUのlegacy alias出典や原仕様の優先順位は依然未解決。機能意味論の差異をGPL由来の証拠とは扱わず、ソースとroot LICENSEは変更しない。


## 2026-12-24 — MDPlayer初期RCP実装でのYamaha D0..D3処理

- GitHub `kuma4649/MDPlayer` のRCP driver path historyを調査。初期RCP対応commitは `7a0c6d39db966ff90f662098ddc17baa45bb555e`（2017-08-11, “(MIDI):RCP形式にだいたい対応。テンポチェンジコマンドがまだ未実装。特殊機器専用コマンドは対応予定なし。”）。このcommitで `MDPlayer/MDPlayer/Driver/RCP.cs` が新規追加されている。
- 同commitのRCP.csはSpecialEventFuncにD0=YAMAHABase、D1=YAMAHADev、D2=YAMAHAAddrPara、D3=YAMAHAXGAddrParaを登録し、同ファイル内にそれぞれの処理関数を含む。従って、この割り当てはMDPlayerの初期公開RCP実装にすでに存在した。
- 同じ初期実装での処理内容：D0はBase address state、D1はdevice/model state、D2は通常Yamaha parameter SysEx生成、D3はXG parameter SysEx生成。後年のRCP.csでもD0..D3のcaseコメントと状態処理が確認できる。
- このD1=Device / D2=Address-Parameterの順序は、調査済みValleyBell RCPFormat/rcp2midと一致し、TiMidity++ 2.10.4/2.14.0のD1=Parameter / D2=Deviceとは異なる。
- MDPlayerのrepository root LICENSE.txtはGPL version 2。READMEは複数の外部ソースを参考・移植したことを列挙するが、今回確認したREADMEの列挙にはRCP parserの具体的な出典名は見当たらない。よってMDPlayerの実装がValleyBell、TiMidity++、その他どの資料を参照したかは未確定。2017年の実装はValleyBell 2020年の公開commitより前であり、公開履歴上、ValleyBell公開版からの単純なコピーとは説明できない。
- 参照: https://github.com/kuma4649/MDPlayer/commit/7a0c6d39db966ff90f662098ddc17baa45bb555e ; https://raw.githubusercontent.com/kuma4649/MDPlayer/7a0c6d39db966ff90f662098ddc17baa45bb555e/MDPlayer/MDPlayer/Driver/RCP.cs ; https://github.com/kuma4649/MDPlayer/blob/master/LICENSE.txt ; https://github.com/kuma4649/MDPlayer/blob/master/README.md
- 評価：D0..D3 Yamaha-family interpretation, especially ValleyBellと同じD1/D2順序は、2017年の別RCP実装でも確認された。これはValleyBell 2020年版固有の後発解釈ではないことを補強するが、原仕様書の一次証拠ではなく、MDPlayerがどの資料に基づいたかも未確認。S-MUのlegacy alias出典は依然不明。
- ライセンス上の注意：MDPlayerのプロジェクトLICENSEがGPLv2であることは確認したが、機能・構造の類似だけではS-MUがMDPlayerまたは他のGPLコードを複製した証拠にならない。今回、S-MUとの表現上のコード比較やコピー判定は行っていない。ソースとroot LICENSEは変更しない。


## 2026-12-24 — TiMidity++本家CVS履歴の追跡候補

- TiMidity++公式サイトは開発用ソースの取得先としてSourceForge CVSを案内し、TiMidity++が1995年公開のTiMidity 0.2iを基礎に発展したと説明している。これはプロジェクトの系譜情報であり、Yamaha D0..D3処理が1995年から存在したことを意味しない。
- 2012-04-21のtimidity-devel投稿では、CVSリポジトリからGitへの変換について、masterの一部commitをsquashした一方、元のCVS commit群を `refs/original/refs/heads/cvs` に保持したと説明している。2012-05-29の投稿でもCVS-to-Git変換により履歴が保存された旨が説明されている。
- 同投稿で紹介された `https://store.ranvis.net/timidity-hist.git.tar.gz` は、CVS由来の元履歴を含むGit bundle/tarballとして有望な調査候補。ただし今回のweb取得ではURLにアクセスできず、tarball内の履歴やD0..D3の導入commitは未確認。
- 現在確認できるTiMidity++ GitHub mirror root commit（2002-10-09）より古い実装履歴を確定するには、このCVS履歴を取得・検証する必要がある。公式サイトの1995年系譜と個別ハンドラの導入時期は分けて扱う。
- 参照: https://timidity.sourceforge.net/ ; https://sourceforge.net/p/timidity/mailman/message/29276776/ ; https://sourceforge.net/p/timidity/mailman/message/29329854/ ; https://store.ranvis.net/timidity-hist.git.tar.gz

## 2026-12-24 — ライセンス調査のスコープを再設定

- 調査目的との関連性を再評価。直近のTiMidity++/MDPlayerのD0..D3意味論、legacy aliasの出典、RCP dialect判別の調査は、RCP仕様・相互運用性の調査としては有用だが、S-MUへのGPLコード流入を示す証拠ではない。GPL調査の主線から外し、追加の仕様探索は停止する。
- ただし、これらの調査で確認した「別実装にも同種コマンド処理がある」「MDPlayerのroot LICENSEがGPLv2」という事実は、S-MUがそのコードを参照・複製した証拠ではない。今後はS-MUとの表現上の一致や履歴上の参照関係が見つかった場合に限り、ライセンス調査へ再投入する。
- 今後の主線を次に限定する。
  1. S-MU src/rcp.cppの明示的なreference rcp2mid.c / reference converterコメントを起点に、該当するValleyBell GPLv2コードの範囲と固定commitを特定する。
  2. 特にUser SysEx token処理、GS state/DT1生成、RCP3 User SysEx末尾F7 trimなど、既に具体的な類似または参照コメントが見つかった箇所を、コード表現・制御構造・データ構造・例外処理・固有の境界条件に分けて比較する。
  3. 一般的なRCP仕様やMIDI/SysExプロトコルから必然的に決まる部分を除外し、仕様だけでは説明しにくい一致（同じ特殊なアルゴリズム、同じ不自然な分岐、同じ誤り、同じコメント・定数配置等）があるかを確認する。
  4. S-MU側の導入commitと変更履歴を調べ、参照コメントがいつ追加されたか、当該実装が初回公開時点から存在したかを固定する。
  5. MDPlayer/TiMidity++は、ValleyBellとのコード系譜やS-MUとの具体的なコード一致を示す資料が得られた場合のみ補助的に再調査する。プロジェクトのGPL表示や機能意味論の一致だけでは、S-MUのGPL由来証拠に数えない。
- 判定は「直接コピーを示す強い証拠」「コード由来を疑わせるが仕様由来もあり得る類似」「仕様・機能の一致のみ」「関係を示す証拠なし」に分け、ライセンス表示・参照コメント・公開時系列と混同しない。
- 公式GPL FAQは、GPLコードを含む改変版の配布条件を説明する一方、著作権上保護される表現と、アイデア・事実・システム等を区別する一般原則は米国著作権局のFAQにも記載されている。これらは調査観点の整理に使い、個別コードの派生物該当性を機械的に決める根拠とはしない。
- 参照: https://www.gnu.org/licenses/gpl-faq.html ; https://copyright.gov/help/faq/faq-general.html
- 今回は調査方針の記録のみ。ソースコード・ルートLICENSEは変更しない。
## 2026-12-24 — 公開可否を目的としたライセンス再評価

- 目的を再確認：判断対象は、現状のS-MUを現在のルートLICENSEのまま配布できるかであり、RCPコマンドの意味論を解明することではない。以後の判定はコードの由来・ライセンス条件・公開形態に限定する。
- 対象ブランチのルートLICENSEはBSD 3-Clause（blob SHA `5435665addfc4bb86dbffadefb974befd27d1eef`）。一方、比較対象ValleyBell/MidiConvertersの固定commit `6886ec17b9586d477d86737a77ad133add967dad` にあるLICENSE本文はGNU GPL Version 2, June 1991で、確認した本文にlater-version選択条項はない。保守的にGPL-2.0-onlyとして扱う。
- rcm2smfの初期公開commit `a6cda2e0fb8b808fd1d4656733c6b5aea481697` のLICENSEはMIT License、Copyright (c) 2019 shingo45endo。現行LICENSEは2019-2026表記。MITコードを実際に取り込む場合は、該当著作権表示と許諾文を配布物に保持する必要がある。
- S-MU `src/rcp.cpp`（blob SHA `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`）は、初期RCP2実装commit `8ac4292698338f29a6629f4d4c9a8e1480eaf56f` で1ファイル約1660行として追加されている。履歴上、後からValleyBellコードの一部だけを取り込んだ独立commitは確認できない。初期commitの一括追加は作者・表現の由来を証明しない。
- S-MUにはValleyBell/参照コンバーターの動作を明示的に参照するコメントが複数ある（F5、Tempo2Mid式、Note Off表現、FC/FD、GS state、User SysEx、E1/E2等）。これは参照・動作合わせの証拠だが、コメントの存在だけでGPL対象コードの複製・翻案が確定するわけではない。
- 今回、S-MU `src/rcp.cpp` とValleyBell `rcp2mid.c` の固定版を静的に比較し、空白を正規化した15文字超の完全一致コード行を走査したが一致行は0件。これは逐語的な行コピーが見つからなかったという限定的結果であり、識別子変更・翻訳・構造的翻案・非逐語的な表現の類似を否定しない。法的な派生物判定でもない。
- 具体例：GS stateはValleyBellの6-byte配列に対しS-MUは4個のscalar stateを使用し、DT1生成の構成も異なる。User SysEx tokenは同じRCP token意味（0x80/81/82/83/84/F7）を処理するが、S-MUはC++の分岐とvector/lambdaで構成し、ValleyBellのProcessRcpSysExとはコード構造が異なる。F5のbit mapping、tempo式、Note On velocity 0によるNote Offは仕様・数式・一般的MIDI表現から一致し得るため、それだけでコピー扱いしない。
- rcm2smf初期版（MIT）のUser SysEx token処理・Roland state処理も比較対象になる。rcm2smfは2019-04-02に公開履歴が始まり、ValleyBellは2020-09-24のcommit `87187f615cb18a66bb7cba0cf95e247a621da197` でrcm2smfを特殊コマンドの参考として謝意表記している。ただしValleyBellがrcm2smfを参考にした事実は、ValleyBellのGPLファイル内の表現が自動的にMITへ戻ることを意味しない。MITを根拠にするなら、S-MUに取り込む実際のコードはrcm2smfのMIT公開ソースから直接採用し、ValleyBell版の表現を介さないことが必要。
- 暫定公開判断：**現時点では「BSD-3-Clause単独のまま公開して問題ない」とは承認できないため、公開判断は保留**。ただし、今回の比較でGPLコードの逐語コピーを確認したわけではなく、「GPL違反が確定した」という意味でもない。明示的な参照・動作合わせがある箇所の表現上の由来を完全に切り分ける前に、無条件でBSD-only公開可とは言えない、という保守的判断。
- 次の作業はRCP仕様の追加調査ではなく、F5/tempo/Note Off/FC-FD/GS/User SysEx/E1-E2等の疑義箇所について、ValleyBell版とrcm2smf版とS-MU版の具体的表現を一箇所ずつ照合し、(a)仕様・プロトコル由来、(b)参照動作のみ、(c)GPLコード表現の移植疑い、(d)MITコードから採用可能、に分類すること。
- rcm2smfを実際に採用する場合は、ValleyBell由来の疑義コードを除去してからMIT版の該当処理を移植し、MITの著作権・許諾表示を別ファイル（例：`LICENSE-MIT`または`THIRD_PARTY_NOTICES`）として追加する。既存BSDルートLICENSEをMITに置き換える意味ではない。MIT文書だけを追加してGPLコードを残すことは解決にならない。
- 参照: https://github.com/ValleyBell/MidiConverters/commit/6886ec17b9586d477d86737a77ad133add967dad ; https://raw.githubusercontent.com/ValleyBell/MidiConverters/6886ec17b9586d477d86737a77ad133add967dad/LICENSE ; https://github.com/shingo45endo/rcm2smf/commit/a6cda2e0fb8b808fd1d4656733c6b5aea481697 ; https://raw.githubusercontent.com/shingo45endo/rcm2smf/a6cda2e0fb8b808fd1d4656733c6b5aea481697/LICENSE ; https://github.com/pikachu364/S-MU2000/commit/8ac4292698338f29a6629f4d4c9a8e1480eaf56f ; https://www.copyright.gov/help/faq/faq-protect.html ; https://gcc.gnu.org/onlinedocs/gcc/Copying.html
- ソースコード、ルートLICENSE、MITライセンス文書は今回変更していない。


## 2026-12-24 — 追加ソース比較の結果

追加でS-MU src/rcp.cpp、ValleyBell固定commitのrcp2mid.c、rcm2smf初期commitのrcm_converter.jsを取得し、F5、E7、FC/FD、GS DD/DE/DF、E1/E2を比較した。

- F5：3者でキー署名のbit配置・SMF変換・p0を時間進行に使わない意味が一致。単純なRCP→SMF変換規則で説明可能で、コード表現の一致は未確認。MIT置換優先度を下げる。
- E7：S-MUとValleyBellは同じ整数式 60000000 * 64 / (BPM * scale)。rcm2smfは同じ比率を浮動小数点で計算。数式の一致だけではGPLコード由来の証拠にならない。MIT置換優先度を下げる。
- FC/FD：S-MUはbyte offsetをrecord indexへ変換し、program counter/return point/target/cycle setで展開。ValleyBellはmeasure position tableと入力位置の巻き戻し、parent position、FDで復帰。rcm2smfはイベントindexとloop stackを使用。機能・結果の類似はあるが、制御構造は異なる。直接移植を示す一致は未確認。
- GS DD/DE/DF：S-MUは4 scalar state、ValleyBellは6-byte array、rcm2smfはrolDev/rolBaseの2配列。3者ともRoland DT1構造・checksumという共通規則に従う。S-MUのコメントからValleyBellの挙動を参考にしたことは明確だが、コード表現の複製は未立証。
- E1/E2：S-MUとrcm2smfはE1=CC32、E2=CC0とProgram Changeの出力順が一致。Bank Select/Program Changeという規則で説明可能。ValleyBellのE2は確認済み、E1の全対応処理は未確認。
- 現段階では、いずれの箇所もGPLコードの複製・翻案を確定できない。F5/E7は置換優先度を下げ、FC/FDとGS stateは調査継続とする。
- MITコードの採用、MITライセンス文書追加は未実施。ソースコード、ルートLICENSEも変更していない。


## 2026-12-24 — User SysEx置換トークン比較

比較対象：S-MU src/rcp.cppの0x98および0x90..0x97処理（約930..1060行）、ValleyBell rcp2mid.cのProcessRcpSysEx（約1380行）、rcm2smf rcm_converter.jsのmakeSysEx（convertRcmToSeq内のヘルパー）。

### 共通する処理規則
- 0x80：イベントp1（ValleyBell param1、rcm2smf gt）を挿入。
- 0x81：イベントp2（ValleyBell param2、rcm2smf vel）を挿入。
- 0x82：MIDI channelを挿入。
- 0x83：Roland checksum accumulatorを0へ戻す。
- 0x84：0x100 - checksumの下位7 bitを挿入。
- 0xF7：SysEx終端。
- 通常の7-bit data byteは出力し、checksumへ加算する。

### 実装表現と境界条件の違い
- ValleyBellはProcessRcpSysEx専用関数でswitchを使う。0xF7を出力して即return。未知のhigh-bit commandはwarningを出し、データとしては追加しない。checksum accumulatorはUINT8。
- rcm2smfはmakeSysEx共通関数でswitchを使う。0xF7でloopを抜け、最後にF7を追加。未知のhigh-bit値は7-bit validationで例外になる。
- S-MUは0x98と0x90..0x97の処理をC++側で実装し、if/elseとappend_data lambdaを使用する。0xF7で終了し、終端がなければF7を補う。未知のhigh-bit tokenはエラーにする。checksumはu8へ加算結果を格納し、0x84のchecksum byteもappend_data経由で加算対象にする。
- S-MUは0x98の継続レコードをループ展開後に連結し、末尾のF7 paddingをtrimする。ユーザーSysEx slotでは固定ヘッダーのtemplate bytesを処理する。ValleyBellはReadMultiCmdDataで継続レコードを集めてからProcessRcpSysExへ渡す。データ収集とtoken処理の関数境界が異なる。
- ValleyBellのProcessRcpSysExはparam1/param2/channelの置換とchecksum処理を行う点でS-MUと機能的に一致する。rcm2smfにも同じtoken意味がある。これはRCP SysExテンプレート規則の実装であり、token値とchecksum動作の一致自体はコードコピーの証拠ではない。

### 暫定評価
**処理アルゴリズムの一致は明確。コード表現の複製・翻案は未立証。** S-MUはValleyBellの関数構造をそのまま移植した形ではなく、データ収集・終端・エラー処理にも差がある。ただし同じtoken集合、同じchecksum更新順、同じ置換規則を実装しているため、仕様資料または独立した設計根拠を確認する価値がある。現段階でGPL由来と断定しない。コメントだけを変更せず、根拠資料と実装着手時の履歴・設計メモを追加確認する。

- S-MUソースの初期追加commitは8ac4292698338f29a6629f4d4c9a8e1480eaf56fで、User SysEx処理を含むRCP実装がまとまって追加されている。ファイル履歴だけでは個々の処理の出典を分離できない。
- rcm2smfのMIT実装も同じtoken意味を実装しているが、これをもってS-MUがrcm2smf由来と判断することはできない。


## RCPFormat.txt — SysEx token規則の確認（fixed ValleyBell commit）

固定commit 6886ec17b9586d477d86737a77ad133add967dadのRCPFormat.txtを取得し、117〜129行を確認した。
- 90..97 User SysExは98 commandと同じ前処理を受けると明記。
- 98 [RCP]はp1/p2をデータパラメータとして使い、後続F7 recordで継続すると説明。
- 特殊tokenとして80=p1、81=p2、82=current MIDI channel、83=Roland checksum初期化、84=Roland checksum挿入を列挙。
- 同文書の170行付近にはDD/DE/DFのRoland Base Address / Parameter / Deviceと、生成するDT1構造も記載。

この資料は、S-MUとValleyBell/rcm2smfで共通するSysEx token処理が、RCP形式の規則として明文化されていることを示す。したがってtoken値・置換意味・checksum動作の一致は、GPLコード表現のコピーではなく、フォーマット仕様に従った実装で説明できる可能性が高まった。ただし、S-MUが実装時に実際にどの資料を参照したかの履歴証拠とは別であり、RCPFormat.txt自体の文章をS-MUコードへコピーしたという意味でもない。

- 参照URL: https://raw.githubusercontent.com/ValleyBell/MidiConverters/6886ec17b9586d477d86737a77ad133add967dad/RCPFormat.txt


### E1/E2追加確認（RCPFormat.txt / ValleyBell実装）

- 固定RCPFormat.txtの172行にはE2のみ「Bank MSB p2 / Instrument p1」と記載されている。E1の説明はこのコマンド一覧に見当たらない。
- ValleyBell固定rcp2mid.cの確認できたswitchにはcase 0xE2があり、CC0=p2とProgram Change=p1を出力する。一方、case 0xE1は見つからなかった。
- rcm2smfはE1=BankPrgL（CC32 / LSB）、E2=BankPrg（CC0 / MSB）として両方を処理する。
- S-MUのE1/E2はrcm2smfと同じCC32/CC0の組み合わせ。E2はValleyBellおよびRCPFormat.txtの説明とも一致する。E1は少なくとも今回固定したValleyBellコード・RCPFormat.txtからは裏付けられないため、GPL由来と結びつける根拠はないが、RCP仕様上の位置づけは未解決。
- したがってE1はライセンス置換候補ではなく、まず機能仕様・対応ソフトウェアの互換性調査項目とする。


## 2026-12-24 — ValleyBell RCPFormat.txtの情報源（重要な出自上の留保）

固定commit 6886ec17b9586d477d86737a77ad133add967dadのRCPFormat.txt末尾（Thanks to節）に、ValleyBell自身が次の趣旨を明記している。
- MDPlayerおよびrcm2smfのURLを謝辞として列挙。
- 「I used the source code of those tools as a reference, especially for command lists.」と記載。
同commitのdiffではRCPFormat.txtにSysEx token説明（0x80..0x84）、Roland DD/DE/DF、E2、F5等のコマンド説明が追加されている。

### この発見の意味
- RCPFormat.txtは有用な公開フォーマット資料だが、完全に独立した一次仕様書と扱うべきではない。少なくともコマンド一覧の一部はrcm2smf/MDPlayerのソースコードを参照して整理された可能性が、著者自身の謝辞から確認できる。
- よって「RCPFormat.txtにも同じ記述がある」だけでは、ValleyBell実装とS-MUの一致が独立した仕様由来だと確定しない。資料の記述内容ごとに、rcm2smf/MDPlayerとの先行関係・一致・独自記載を確認する必要がある。
- 一方、S-MUの初期追加commit 8ac4292698338f29a6629f4d4c9a8e1480eaf56fのsrc/rcp.cppは約1660行が一度に追加され、冒頭コメントでRCPFormat.txtを参考にしたと記載する。これはS-MUが当該資料を参照した証拠だが、ValleyBellのGPL実装コードをコピーした証拠ではない。
- rcm2smfがMITであること、ValleyBellがrcm2smfを参照したこと、S-MUがValleyBellのRCPFormat.txtを参照したことは、それぞれ別の事実である。これらだけからS-MUがrcm2smfのコードを採用した、またはValleyBellのGPLコードを採用したとは結論できない。
- MDPlayerの当該時点のライセンスおよび個々のコマンド記述の出典は未確認。MDPlayer由来のコードをS-MUが採用したと推定しない。

### 再評価
RCPFormat.txtはSysEx tokenの意味を確認する資料として有用だが、独立した仕様根拠としての証拠価値は限定される。User SysEx、GS DD/DE/DF、FC/FDの評価は「形式上の共通規則が確認できた」から「ValleyBell資料に記載された共通規則が確認できた」へ表現を修正する。コード表現の比較結果（S-MUとValleyBellの実装構造の差）は維持する。

参照:
- ValleyBell RCPFormat.txt: https://github.com/ValleyBell/MidiConverters/blob/6886ec17b9586d477d86737a77ad133add967dad/RCPFormat.txt
- ValleyBell commit diff: https://github.com/ValleyBell/MidiConverters/commit/6886ec17b9586d477d86737a77ad133add967dad
- S-MU initial RCP2 parser commit: https://github.com/pikachu364/S-MU2000/commit/8ac4292698338f29a6629f4d4c9a8e1480eaf56f


## 2026-12-24 — MDPlayerのValleyBell参照時点ライセンスを確認

RCPFormat.txtの謝辞にあるMDPlayerについて、ValleyBell RCPFormat.txt追加commit（6886ec17、2020-09-21 19:23 UTC）より前のMDPlayer repository snapshotを確認した。
- MDPlayer commit: e2cb0742b7b62d3502f43dc85613243c64ad7535（2020-09-21 12:12 UTC）
- そのcommitのroot LICENSE.txtはMIT License（Copyright Kumata）。
- 同commitのrepository API metadataは現在のlicense判定と異なる可能性があるため、歴史的なcommit内の実ファイルLICENSE.txtを根拠とする。
- ValleyBellのRCPFormat.txtはMDPlayerとrcm2smfをsource code referenceとして明記している。rcm2smfの調査済み初期commitもMIT。

### ライセンス出自への含意
- ValleyBellのコマンド一覧・資料の一部は、少なくとも謝辞に記載された時点のライセンスではMITの2プロジェクトを参照して整理された可能性がある。
- したがって、RCPFormat.txtの記述がValleyBell資料にあるというだけで、その仕様的事実・コマンド対応表を直ちにGPL由来と扱うのは不適切。元のMITソースに同じ対応・記述が存在するかを項目単位で比較する。
- ただし、ValleyBellのrcp2mid.c実装そのものは固定commitでGPL Version 2のライセンス表示がある。ValleyBellのコードを直接複製・翻案した場合のライセンス問題は別に残る。MIT由来の先行資料があることは、ValleyBellのGPL実装コード全体をMITとして扱える根拠にはならない。
- MDPlayerが現在のdefault branchでGPL-3.0と認識されることと、2020-09-21時点のLICENSE.txtがMITであることは区別する。今回の参照経路評価ではValleyBellの資料作成時点に対応する歴史的LICENSEを使用する。

参照:
- MDPlayer historical commit: https://github.com/kuma4649/MDPlayer/commit/e2cb0742b7b62d3502f43dc85613243c64ad7535
- MDPlayer historical LICENSE.txt: https://raw.githubusercontent.com/kuma4649/MDPlayer/e2cb0742b7b62d3502f43dc85613243c64ad7535/LICENSE.txt
- ValleyBell RCPFormat.txt commit: https://github.com/ValleyBell/MidiConverters/commit/6886ec17b9586d477d86737a77ad133add967dad


## 2026-12-24 — MDPlayer historical MIT sourceとS-MU処理の直接比較

ValleyBell RCPFormat.txtが参照元として謝辞に挙げるMDPlayerについて、ValleyBell資料作成直前のhistorical commit e2cb0742b7b62d3502f43dc85613243c64ad7535（2020-09-21）を取得。root LICENSE.txtはMIT（Copyright Kumata）。同commitのRCP実装は MDPlayer/MDPlayer/Driver/RCP/RCP.cs。

### User SysEx / 0x98
- MDPlayer RCP.csのsefChExclusive（約1608行）は0x80=p1、0x81=p2、0x82=channel、0x83=checksum reset、0x84=checksum insertionをswitchで処理し、非null byteをmsgBufへ追加しながらchecksumへ加算、F7で停止する。
- sefUserExclusiveN（約1930行）も同じtoken switch、checksum reset/insert、byte追加、F7停止の流れを使う。
- S-MUは同じtoken意味とchecksum処理を実装するが、C++ if/else、append_data lambda、vector payload、未知high-bit token skip、終端F7補完を使う。MDPlayerはC# switch、nullable byte、固定msgBuf、容量超過時returnを使う。
- したがってこのアルゴリズムの主要な意味・処理順はValleyBellの2020-09-21資料追加以前に、MITライセンスのMDPlayerに存在していた。S-MUとValleyBellの一致をGPLコード由来と特定することはさらに難しくなった。ただしS-MUが実際にMDPlayerコードを参照・移植した証拠もなく、独立性を断定しない。

### GS DD/DE/DF
- MDPlayer sefRolandBase/Para/Dev（約1759行）はRoland device/base/parameterをそれぞれ2 byte stateとして保持し、Para時にF0 41 device model 12 address data checksum F7を組み立てる。
- checksumは4つのaddress/data byteの合計から (128 - (sum % 128)) & 0x7f を求める。
- ValleyBellも6-byte gsParamsを使い、DE時に同じ4 data byteを合算する。S-MUはdevice/model/addressの4 scalarを保持し、DEのp1/p2をその場でdataとして使う。出力byte列・checksum意味は同じだが、state保持方法と実装表現は異なる。
- このGS動作もValleyBellのGPLコードより前のMDPlayerに存在する。2018年snapshotのライセンスは未確認で、MITは2020-09-21 snapshotで確認できる。S-MUのGS処理をGPL特有の表現とみなす根拠は弱い。ただしコード出自は確定していない。

### FC/FD
- MDPlayerは0xFCをSame Measure、0xFDをMeasure Endとして扱い、FCイベントのSameMeasureIndexとtrk.SameMeasure / LoopOrSameTargetEventIndexで参照・復帰を管理する（約997行、1834行）。
- ValleyBellはmeasurePos[]、parentPos、repMeasureと入力位置巻き戻しを用いる。
- S-MUはtrack header込みbyte offsetをrecord indexへ変換し、pc/return_pc/target_index/visited_fcでフラットなrecord列へ展開する。
- 3者でSame Measure/Measure Endの意味は共通するが、参照解決・制御フロー表現は異なる。MDPlayerに同じ機能が先行して存在する（2018年snapshotのライセンスは未確認。MITは2020-09-21 snapshotで確認）ため、FC/FDの機能類似をValleyBell GPLコードの固有由来とはいえない。

### 出自評価の更新
ValleyBell自身のRCPFormat.txt謝辞にあるrcm2smfは調査済み初期commitでMIT。MDPlayerは2020-09-21 snapshotでMITを確認したが、2018年snapshotのライセンスは未確認。今回、User SysEx、GS、FC/FDの主要な意味・処理がValleyBell commitより前のMDPlayerに存在することを確認した。よってこれらの一致にはMIT先行実装という代替説明がある。現時点でS-MUがGPLのValleyBellコードをコピーした証拠はない。なおS-MUがMITコードをコピーした証拠もなく、MIT noticeを追加する根拠も現時点ではない。

参照:
- MDPlayer RCP.cs: https://github.com/kuma4649/MDPlayer/blob/e2cb0742b7b62d3502f43dc85613243c64ad7535/MDPlayer/MDPlayer/Driver/RCP/RCP.cs
- MDPlayer historical LICENSE: https://raw.githubusercontent.com/kuma4649/MDPlayer/e2cb0742b7b62d3502f43dc85613243c64ad7535/LICENSE.txt


## 2026-12-24 — MDPlayer RCP実装の履歴とライセンス時点を分離（訂正・補足）

追加でMDPlayerのRCP.csのpath historyと2018年時点のrepository treeを確認した。
- RCP.csは遅くとも2018-03-11のcommit 6a9604ac2bd0c7d684285f26dfe7921d45e1c938の時点で存在する。2018年時点でRCPドライバ実装が公開履歴に存在したことを確認できる。
- 同commitのtreeにはroot LICENSE.txtが存在しない。したがって、2018年時点のMDPlayer全体またはRCP.csのライセンスを、このsnapshotだけからMITと断定してはならない。ライセンス未確認として扱う。
- 一方、2020-09-21のcommit e2cb0742b7b62d3502f43dc85613243c64ad7535にはroot LICENSE.txtが存在し、実ファイル本文はMIT License（Copyright Kumata）。ValleyBellのRCPFormat.txt更新commit 6886ec17（同日19:23 UTC）より前のsnapshotである。
- MDPlayerのLICENSE.txt履歴には2024-02-04の「LicenseをGPLへ変更」とするcommit 3c1e178f530cff1a5ebb30048a0bdd390b164bee、および同日のGPLv3変更commitがある。現在のGPL表示を2020年や2018年に遡及させない。

### 評価上の修正
- 「MDPlayerのRCP機能はValleyBell資料より前から存在した」は支持される。
- 「2018年時点のMDPlayer RCP実装がMITだった」は未確認であり、主張しない。
- 「ValleyBellが参照した2020-09-21時点のMDPlayer snapshotはMITだった」は実ファイルで確認できる。
- したがって、MDPlayerはValleyBellの資料作成時点で参照可能なMITライセンスの先行実装だったことは確認できるが、RCP.csの2018年初出時点までMITだったとはいえない。
- これらはMDPlayerからS-MUへのコード移植を証明しない。S-MU初期commitはsrc/rcp.cppを一括追加しており、Git履歴だけでは作成過程・参照元を特定できない。

参照:
- MDPlayer 2018 RCP history commit: https://github.com/kuma4649/MDPlayer/commit/6a9604ac2bd0c7d684285f26dfe7921d45e1c938
- MDPlayer 2018 tree: https://api.github.com/repos/kuma4649/MDPlayer/git/trees/6a9604ac2bd0c7d684285f26dfe7921d45e1c938?recursive=1
- MDPlayer 2020 MIT snapshot: https://github.com/kuma4649/MDPlayer/commit/e2cb0742b7b62d3502f43dc85613243c64ad7535
- MDPlayer GPL change: https://github.com/kuma4649/MDPlayer/commit/3c1e178f530cff1a5ebb30048a0bdd390b164bee
- MDPlayer GPLv3 change: https://github.com/kuma4649/MDPlayer/commit/00a7815cb55c43e38eff8e5d570df6b4331ef1f1


### 2018年時点のRCP機能存在確認（追加）

2018-03-11 commit 6a9604ac2bd0c7d684285f26dfe7921d45e1c938のRCP.cs本文も検索・確認した。
- SpecialEventFuncに0x98=sefChExclusive、0xDD=sefRolandBase、0xDE=sefRolandPara、0xDF=sefRolandDev、0xFC=sefSameMeasure、0xFD=sefMeasureEndが登録されている。
- sefUserExclusiveNが存在し、0x83でchecksumを0に戻し、0x84で(128 - (chksum % 128))を生成する処理が確認できる。
- よってUser SysEx token、Roland GS parameter処理、Same Measure/Measure Endの機能は、少なくとも2018-03-11のMDPlayerソースにすでに実装されていた。
- ただし当該2018 snapshotにはroot LICENSE.txtがなく、これらのコードが当時MITで公開されていたとは確認できない。ライセンスの確実な根拠は2020-09-21 snapshotのMIT LICENSE.txtである。
- したがってこれは「ValleyBellの2020年資料・実装より前に同等機能を持つ別実装が存在した」証拠であり、「2018年当時からMITライセンスだった」証拠ではない。またS-MUがMDPlayerからコードを移植した証拠でもない。

参照:
- MDPlayer 2018 RCP.cs: https://github.com/kuma4649/MDPlayer/blob/6a9604ac2bd0c7d684285f26dfe7921d45e1c938/MDPlayer/MDPlayer/Driver/RCP/RCP.cs


## 2026-12-24 — 2018 MDPlayerとS-MU初期実装の表現比較

### 比較対象と履歴
- MDPlayer: commit 6a9604ac2bd0c7d684285f26dfe7921d45e1c938（2018-03-11）の `MDPlayer/MDPlayer/Driver/RCP/RCP.cs`。
- S-MU: 初期RCP2実装commit 8ac4292698338f29a6629f4d4c9a8e1480eaf56f（2026-10-27）の `src/rcp.cpp`。同commitのdiffでは同ファイルが新規追加され、1660行の実装全体が一度に導入されている。
- S-MU初期commitの説明コメントは、ヘッダーレイアウトについてValleyBell/MidiConvertersのRCPFormat.txtを参考にしたと明記する。一方、当該コメント・commit messageにはMDPlayerからの移植を示す記述は確認できない。

### User SysEx token
- MDPlayer 2018の `sefChExclusive` と `sefUserExclusiveN` はswitchで0x80=p1、0x81=p2、0x82=出力MIDI channel、0x83=checksum reset、0x84=Roland checksumを処理し、0xF7で終了する。0x83はchecksumを0にして当該token自体は出力しない。
- S-MU初期実装/current実装はif/elseと `append_data` lambdaで同じtoken意味を処理し、0x83ではchecksumをリセットして出力しない。0xF7終端、未知の高bit tokenの扱い、テンプレート長や入力構造の扱いには差がある。
- checksum式はソース表現が異なる。MDPlayerは概ね `(128 - (sum % 128)) & 0x7f`、S-MUは経路により `(0x100 - checksum) & 0x7f` または `(0x80 - (checksum & 0x7f)) & 0x7f`。これらは7-bit checksumとして数学的に同値だが、蓄積型・マスキング位置・制御フローは同一ではない。
- 評価: token対応とchecksumのアルゴリズムには強い機能的類似がある。2018年MDPlayerに先行例があるため、この類似だけをValleyBell GPL由来の根拠にすることはできない。一方、S-MUがMDPlayerから直接コピーした証拠にもならない。

### GS DD/DE/DF
- MDPlayer 2018はDDでRoland address/base 2 byteを保存、DFでdevice/model 2 byteを保存、DEでparameter 2 byteを受け取り、`F0 41 device model 12 address-high address-low parameter-high parameter-low checksum F7`を出力する。
- S-MUはDDでaddress high/low、DFでdevice/model、DEでparameterを保持・出力する。出力するRoland DT1のbyte配列とchecksum対象（address 2 byte + parameter 2 byte）は同じ構造。
- 実装表現は異なる。MDPlayerはtrack object内の複数byte fieldと固定 `msgBuf` への逐次代入、S-MUはscalar stateとvector initializerを使う。checksum計算式も表記が異なるが7-bit moduloで同値。
- 評価: 2018年の先行実装に同じGSイベント列構造が存在する。これはValleyBell GPLコードに固有の表現ではない。直接の移植元がMDPlayerだったかどうかは未立証。

### FC/FD
- MDPlayer 2018はSameMeasureIndex、SameMeasure、LoopOrSameTargetEventIndexを使い、イベント列上の参照・再生位置を切り替える。
- S-MUはtrack headerを含むbyte offsetを4-byte record indexへ変換し、`pc`、`return_pc`、`target_index`、`visited_fc`を使って反復を展開し、平坦なrecord列を生成する。
- 目的・機能は近いが、データ構造、参照解決、実行モデルは明確に異なる。確認した範囲で特徴的なコード表現の一致は認められない。
- 評価: FC/FDの機能一致は仕様・先行実装で説明可能で、ValleyBell GPLコードの複製を示す材料として弱い。

### 暫定評価
- 今回の比較で、MDPlayer 2018にはSysEx token処理、GS DT1生成、FC/FD処理の先行実装があることを、関数本体まで確認した。
- S-MUとMDPlayerにはアルゴリズム上の共通点があるが、比較した主要箇所ではデータ構造・制御フロー・コード表現に相違がある。類似は主にコマンド意味と出力プロトコル構造の層にある。
- したがって、現時点でValleyBell GPL由来のコード複製を示す具体的証拠は増えていない。ただし、MDPlayerからの直接移植・独立実装のいずれも確定していない。S-MU初期commitで実装全体が一括追加されているため、開発過程の来歴はGit履歴からは追えない。
- MDPlayer 2018 snapshotのライセンスは未確認。2020-09-21 snapshotのMITライセンス確認を2018年へ遡及させない。

参照:
- MDPlayer 2018 RCP.cs: https://github.com/kuma4649/MDPlayer/blob/6a9604ac2bd0c7d684285f26dfe7921d45e1c938/MDPlayer/MDPlayer/Driver/RCP/RCP.cs
- S-MU initial RCP implementation commit: https://github.com/pikachu364/S-MU2000/commit/8ac4292698338f29a6629f4d4c9a8e1480eaf56f
- S-MU current RCP implementation: https://github.com/pikachu364/S-MU2000/blob/feature/rcp2-parser-skeleton/src/rcp.cpp


## ValleyBellソースの参照関係と実装固有差分（2026-12-24追記）

### ValleyBell自身が説明する実装来歴
- ValleyBell/MidiConvertersのREADME（比較対象コミット `6886ec17b9586d477d86737a77ad133add967dad`）は、rcp2midについて「MDPlayerをreferenceとして部分的に利用し、部分的にRCP形式をreverse-engineeringした」と明記している。
- したがって、ValleyBell実装とMDPlayer実装に共通するRCP処理があっても、その共通性はValleyBell独自実装の特徴とは限らない。MDPlayerが先行する共通参照元だった可能性を考慮する必要がある。
- これはValleyBell自身による来歴説明であり、MDPlayer 2018 snapshotのライセンスを証明するものでも、S-MUがMDPlayerから直接移植したことを証明するものでもない。

### S-MUソース内のValleyBell参照を明示するコメント
- S-MU `src/rcp.cpp` のGS処理（現行ブランチの828行付近）は「Reference rcp2mid.c initializes all six GS parameter bytes to zero」と記載し、ValleyBell側の `gsParams[6]` のゼロ初期化を参照元として明示している。S-MU側は4個のscalar変数を0で初期化し、DD/DFで状態を更新、DEでDT1 SysExを生成する。
- S-MUの0x98 SysEx処理（974-977行付近）は、未知の高bitテンプレートbyteについて「reference RCP2 converter warns and skips」と明記している。ValleyBell `ProcessRcpSysEx` は未知tokenを警告し、そのtoken自体を出力しない。S-MU 0x98経路は未知高bit byteをcontinueで読み飛ばす。
- これらは、少なくともGS初期状態と0x98の未知token処理についてValleyBell実装を参照した事実を示す。単なるRCP仕様の一致より強い来歴証拠である。

### 参照した処理とコード表現の差
- ValleyBell `ProcessRcpSysEx`（固定commitの1379-1430行）はCのfor/switchで0x80=p1、0x81=p2、0x82=channel、0x83=checksum reset、0x84=checksum insertion、0xF7=endを処理する。
- S-MUの0x98経路（934-992行）はpayloadをcontinuation recordからvectorへ集め、末尾F7 paddingを除去し、lambdaで出力byteとchecksumを更新する。0x83/0x84/F7の意味は共通するが、制御構造・データ構造・checksum更新式は異なる。
- S-MUの0x90-0x97経路（995-1050行）はheader slotを直接走査する。0x80-0x84/F7の意味は同様だが、未知高bit tokenをエラーとして処理を中断する。ValleyBellは警告して読み飛ばす。この相違は、少なくとも全経路がValleyBellと同一挙動を機械的に移植したわけではないことを示す。
- GS処理も、ValleyBellは6-byte `gsParams` 配列をmemsetし、DE時に4 byteをloopでtempArrへコピーしてchecksumを計算する。S-MUは4個のscalar状態変数とvector initializerを使う。出力DT1の意味・byte配置は一致するが、確認した範囲でコード構造の逐語的一致は見つかっていない。
- 以上は「ValleyBell実装を参照した」証拠であって、「ValleyBellの著作権保護されるコード表現をコピーした」ことの確定証拠ではない。挙動・アルゴリズムの参照と、具体的なコード表現の複製は区別して評価する。

### ライセンス評価への影響
- これまでの「ValleyBell GPL由来のコード複製を示す具体的証拠は見つかっていない」という表現は、コード表現の複製が確認できていないという限定付きなら維持できる。一方、「ValleyBellソースを参照していない」「完全に独立実装である」とは言えない。S-MU自身のコメントが一部の明示的参照を示している。
- 現状は、(1) ValleyBell実装を一部の挙動の参照元として使用したことは確認済み、(2) 具体的な保護対象コード表現の複製は未確認、(3) 開発時の具体的な参照・翻案範囲と作者の作業記録は未確認、という整理が適切。
- BSD-3-Clauseでの配布可否を断定するには、参照した箇所が仕様・観察可能な挙動の実装にとどまるか、GPLソースの具体的表現に依拠した部分があるかをさらに確認する必要がある。MITコードへの置換やMIT告知の追加だけで、GPL由来の部分が残る問題を解消できるとは限らない。

参照:
- ValleyBell README（rcp2midの開発来歴）: https://github.com/ValleyBell/MidiConverters/blob/6886ec17b9586d477d86737a77ad133add967dad/README.md
- ValleyBell rcp2mid.c（SysEx処理・GS処理・FC/FD）: https://github.com/ValleyBell/MidiConverters/blob/6886ec17b9586d477d86737a77ad133add967dad/rcp2mid.c
- S-MU現行実装: https://github.com/pikachu364/S-MU2000/blob/feature/rcp2-parser-skeleton/src/rcp.cpp
