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



## 2026-12-19 — private-data解析ブランチの確認とG36 loop model調査

- ユーザー指定の実解析ブランチを `pikachu364/S-MU2000-private-data:analysis/recomposer95-disasm` として確認。従来のdefault branch/code-search中心の確認は不十分であり、過去の0件結果はサンプル不存在の根拠にならないと訂正。
- 同ブランチの `RC30GS.static-hits.txt`、`RC30GS.unpacked.meta.txt`、unpacked disassemblyの存在、`rc30gs_g36_loop_model.py`、対応unit testsを確認。
- modelのblob SHAは `7e668123a0b9fd94b28cb570231da55a840fa3a2`、test SHAは `0dd94642b07356b870a31fb8283b44c7e6fcb834`。
- modelコメント上、F9 handlerは `20B4:8076`（load offset `0x28BB6`）、F8 handlerは `20B4:804E`（load offset `0x28B8E`）。loop slotは14 byte、counterは16-bit、frame上限は5。
- modelはF9でframeを作成し、F8でtop frame counterをincrementしてF8 P0と比較。一致でframe close、不一致でloop startへのstate restoreを要求する。
- testにはP0=0の16-bit wrap、nested loops、depth 5/6境界、frameなしF8が含まれる。
- ただしmodel自身が8086 emulator/実行traceではないと明記。P0=0のwrap動作、6段目F9の実バイナリ挙動、保存stateの各wordの意味は未確定。
- disassembly全体の該当命令列と呼出元/復帰先の独立照合は継続課題。次はF8/F9 handler本体・参照元・state restore先を命令列から追跡し、RC30PLとの相違も確認する。
