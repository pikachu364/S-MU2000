# 参照元・ライセンス情報

最終確認日: 2026-12-19

## 1. S-MU2000 対象ブランチ

- リポジトリ: https://github.com/pikachu364/S-MU2000
- ブランチ: `feature/rcp2-parser-skeleton`
- ルートLICENSE: https://github.com/pikachu364/S-MU2000/blob/feature/rcp2-parser-skeleton/LICENSE
- ライセンス表示: BSD 3-Clause License
- LICENSE blob SHA: `5435665addfc4bb86dbffadefb974befd27d1eef`

比較対象として確認したファイル:

| ファイル | Blob SHA |
|---|---|
| `src/rcp.cpp` | `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce` |
| `src/rcp.h` | `796cc773bb117cc6c009d1fafb4a51b83bfc70e5` |
| `src/rcp3.cpp` | `728d7beffd423aca83833864e65017f6320e2513` |
| `src/rcp3.h` | `e2fa05bbd5bb98c550d5f09fb7d2a1ebd73f23a1` |

## 2. ValleyBell / MidiConverters

- Repository: https://github.com/ValleyBell/MidiConverters
- RCP converter: https://github.com/ValleyBell/MidiConverters/blob/master/rcp2mid.c
- Format notes: https://github.com/ValleyBell/MidiConverters/blob/master/RCPFormat.txt
- License: https://github.com/ValleyBell/MidiConverters/blob/master/LICENSE
- 確認したLICENSEは GNU General Public License Version 2, June 1991。確認した本文に「or later」の選択文言は見当たらないため、この調査ではGPL-2.0-onlyとして保守的に扱う。
- 比較時に取得した `rcp2mid.c` blob SHA: `09f84edd986cbb9765230d63e54af1906a79ade7`
- 比較時に取得した `RCPFormat.txt` blob SHA: `be56c5f7953e8529ccd583d34c12ba47f6cd4ed8`

確認した箇所の例:
- `rcp2mid.c` 381行付近: RCP2/RCP3形式識別
- 404行以降: RCPヘッダー処理
- 747行以降: トラック変換
- 1198行以降: F5/F6/F7処理
- 1781行付近: `Tempo2Mid` の整数計算式
- `RCPFormat.txt`: RCP2ヘッダー、トラックヘッダー、4-byteイベント、コマンド定義

## 3. rcm2smf

- Repository: https://github.com/shingo45endo/rcm2smf
- Parser/converter: https://github.com/shingo45endo/rcm2smf/blob/master/rcm_converter.js
- CLI: https://github.com/shingo45endo/rcm2smf/blob/master/rcm2smf.js
- LICENSE: https://github.com/shingo45endo/rcm2smf/blob/master/LICENSE
- package metadata: https://github.com/shingo45endo/rcm2smf/blob/master/package.json
- GitHub repository metadata reports MIT License; `package.json` also declares `MIT`.
- LICENSE file states MIT License, copyright `2019-2026 shingo45endo`.
- 確認した `rcm_converter.js` blob SHA: `66ff9d5f378c52d641ac39d467afcf50762e3d12`

確認した範囲:
- `rcm_converter.js` 410行以降にRCP parserがある。
- 410–555行ではRCP2ヘッダー、User SysEx、トラックヘッダー、4-byteイベントの解析を行う。
- この範囲のコメントにはValleyBell/MidiConvertersまたは`rcp2mid.c`への明示的な出典記載を確認できなかった。
- ただし、コメントに記載がないことは、コードの独立性や出典を証明するものではない。履歴・他のファイル・作者の説明を含む追加確認が必要。

## 4. 参考資料と実装コードの区別

`RCPFormat.txt` はフォーマット情報を記述する資料であり、`rcp2mid.c` は具体的な変換プログラムのソースコードである。両者は同じ「参考元」と一括りにせず、どちらに依拠したかを機能ごとに記録する。

rcm2smfはMITライセンスで公開されているが、利用する場合は著作権表示・許諾表示を保持する必要がある。また、MITというライセンス表示だけでは、各コードの由来や第三者権利の有無までは確定しない。


### 追加確認（rcm2smf）

確認した各JavaScriptファイルのblob SHA:

| ファイル | Blob SHA |
|---|---|
| `rcm_converter.js` | `66ff9d5f378c52d641ac39d467afcf50762e3d12` |
| `rcm2smf.js` | `9a63526983d870159fe03d448c7cc2597bab58c6` |
| `rcm_ctrl_converter.js` | `2f63c7db568fb490a6c3b76f112afafb42935c8f` |
| `ctrl2smf.js` | `0710a9641cd7c8dd0d5fe959843a0baf67b22dbd` |
| `ctrl2syx.js` | `8107be13b4f7b3dff52a3c81668a2a4a8e92e8ee` |
| `nec932_decoder.js` | `cfad885c598cf769652f3050423acad6e3061aeb` |

上記6ファイルを文字列検索し、`ValleyBell`、`MidiConverters`、`rcp2mid`、GPL-2の明示的な記載は見つからなかった。これはソース内の明示的表記の確認に限られ、コードの由来を証明するものではない。

- rcm2smf LICENSE blob SHA: `22ed459495580fc2feef322865c4807e19d9ae53`


### ValleyBell running-note helper

- File: https://github.com/ValleyBell/MidiConverters/blob/af54e53696698c2f49f205fc9ed9068f1a82306d/midi_utils.h
- Blob SHA: `a469dc3019951af57f32909ab9de55224102aec5`
- The helper documents and implements running-note expiration through `AddRunningNote` / `CheckRunningNotes`. It states that `velOff = 0x80` emits Note On with velocity zero.


### rcm2smfの初期履歴

- `rcm_converter.js`のパス履歴にある最初のcommit: `a6cda2e0fb8b808fd1d4656733c6b5aea481697d`（2019-04-02）。
- この初期commit時点ですでにRCP parser、Same Measure（FC）処理、F8/F9 loop処理が含まれている。
- 初期commitの`rcm_converter.js` blob SHA: `b0d14ced517ec267588d3e992d80d9d0e54afcb6`
- 初期commitのソース内でも`ValleyBell`、`MidiConverters`、`rcp2mid`の明示的記載は確認できなかった。
- これはrcm2smfに長い独自の開発履歴があることを示す材料だが、ValleyBellコードとの独立性を法的に証明するものではない。


### ValleyBellとrcm2smfの参照関係（重要な追加確認）

- 現行 rcp2mid.c（blob SHA 09f84edd986cbb9765230d63e54af1906a79ade7）冒頭に、作者が https://github.com/shingo45endo/rcm2smf/ に対して「more exotic commands」の参考として謝意を示すコメントがある。
- 現行ソース: https://github.com/ValleyBell/MidiConverters/blob/master/rcp2mid.c
- ValleyBell側の rcp2mid.c パス履歴で確認できた最初のcommit: a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e（2019-05-28）。初期ファイルのblob SHAは 6b37fc623c97598c3d1102e5dece2c6382c01f42。この初期版の冒頭には、現行版にあるrcm2smfへの謝意コメントはまだ存在しない。
- rcm2smfの rcm_converter.js 最初のcommitは a6cda2e0fb8b808fd1d4656733c6b5aea481697d（2019-04-02）、初期blob SHAは b0d14ced517ec267588d3e992d80d9d0e54afcb6。
- 公開Git履歴上はrcm2smfの初期commitがValleyBellの公開RCP converter初期commitより先行している。これは公開履歴の時系列であり、非公開開発・実際の参照時期までは示さない。
- 現行コメントがいつ追加されたかは未特定。ValleyBellの初期commitにコメントがないことと、後の現行版に謝意があることを区別する。


### ValleyBell側の謝意コメント追加commitを特定

GitHubのcommit diffを確認し、rcm2smfへの謝意が追加されたcommitを特定した。

- 2020-09-21: https://github.com/ValleyBell/MidiConverters/commit/6886ec17b9586d477d86737a77ad133add967dad
  - RCPFormat.txtの更新に、MDPlayerとrcm2smfのソースコードを参考にした旨、特にコマンド一覧について参考にした旨を記載。
  - 同commitではSysExコマンド定義の拡充等も行われている。
- 2020-09-24: https://github.com/ValleyBell/MidiConverters/commit/87187f615cb18a66bb7cba0cf95e247a621da197
  - rcp2mid.cの冒頭に、rcm2smfを「more exotic commands」の参考として謝意を示す2行を追加。

したがって、前項の「現行コメントがいつ追加されたかは未特定」という記述は、このcommit履歴確認により解決した。現行rcp2mid.cの謝意コメントは2020-09-24のcommitで追加されたことを確認した。



## 2026-12-19 — メーカー固有コマンドとRCP3構造解析の実装範囲

### S-MU2000固定対象
- Branch: `feature/rcp2-parser-skeleton`
- `src/rcp.cpp` blob SHA: `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`
- `src/rcp3.cpp` blob SHA: `728d7beffd423aca83833864e65017f6320e2513`
- `src/rcp.h` blob SHA: `796cc773bb117cc6c009d1fafb4a51b83bfc70e5`
- `src/rcp3.h` blob SHA: `e2fa05bbd5bb98c550d5f09fb7d2a1ebd73f23a1`

### 外部比較対象
- ValleyBell `RCPFormat.txt` blob SHA: `be56c5f7953e8529ccd583d34c12ba47f6cd4ed8`
  - Header v2/v3: lines 4–51
  - User SysEx: lines 54–66
  - Yamaha/Roland command definitions: lines 125–174
  - RCP3 FC offset formula: lines 194–210
  - rcm2smf reference note: lines 307–309
- ValleyBell `rcp2mid.c` blob SHA: `09f84edd986cbb9765230d63e54af1906a79ade7`
  - RCP2/RCP3 format branching and header parsing: approximately lines 404–486
  - Main command handling: approximately lines 900–1440
  - Shared event loop (RCP2/RCP3 record read + command switch): approximately lines 880–1450
  - PreparseRcpTrack (including RCP3 FC offset branch): approximately lines 1450–1670
  - Multi-record continuation reader: lines 1671–1780
  - SysEx template processor: lines 1832–1880

上記は今回比較した時点のblob SHAで固定。行番号は取得時点の目安であり、後日のファイル変更で移動する可能性がある。


## 2026-12-19 — RCP3イベント値の意味とパーサー境界検査

### 追加で固定したソース範囲
- S-MU2000 `src/rcp3.cpp` SHA `728d7beffd423aca83833864e65017f6320e2513`：全体（約1–100行）。
- S-MU2000 `src/rcp3.h` SHA `e2fa05bbd5bb98c550d5f09fb7d2a1ebd73f23a1`：全体（約1–60行）。
- ValleyBell `RCPFormat.txt` SHA `be56c5f7953e8529ccd583d34c12ba47f6cd4ed8`：Header v3 lines 23–50、Commands lines 70–174、RCP3 FC説明 lines 184–207。
- ValleyBell `rcp2mid.c` SHA `09f84edd986cbb9765230d63e54af1906a79ade7`：共通イベント読み込み・コマンドswitch 約880–1450行。RCP3のFC処理は同switch内のfileVer==3分岐。PreparseRcpTrackは約1450–1670行。
 
### 取得時点の行番号は目安。blob SHAを優先して参照する。

## 2026-12-19 — RCP3 SysEx / F7 continuationの仕様・実装確認

### 仕様書 RCPFormat.txt（ValleyBell/MidiConverters）
- 参照版: `master`、blob SHA `be56c5f7953e8529ccd583d34c12ba47f6cd4ed8`。
- User SysEx 90..97は、98と同じテンプレート前処理を行う。
- 98 [RCP]はp1/p2の2データ値を使い、F7レコードもp1/p2を使う。
- 98 [G98/G36]は初期イベントのp1/p2についてlow byteのみを使い、F7継続レコードでは全パラメータを使う。
- F6 [G36]コメントも全5パラメータbyteを文字として使い、F7継続レコードの全パラメータbyteを使う。
- RCP3の6-byteイベントは、command byteを除く5-byteのパラメータ領域（p2 1 byte、p0 2 byte、p1 2 byte）を持つ。

### ValleyBell rcp2mid.c
- 参照版: `master`、blob SHA `09f84edd986cbb9765230d63e54af1906a79ade7`。
- `GetMultiCmdDataSize`はRCP2のF7を4-byte間隔で数え、データサイズを2 byte/recordとして計算する。
- 同関数はRCP3のF7を6-byte間隔で数え、データサイズを5 byte/recordとして計算する。
- `ReadMultiCmdData`はRCP2では初期イベントのp1/p2と継続イベントの+2/+3を2 byteずつ収集する。
- RCP3では初期イベント直前の5 byteを収集し、各F7レコードのcommand byte後ろ5 byteを収集する。
- 98の処理はGetMultiCmdDataSize→ReadMultiCmdData→ProcessRcpSysExの順。F6コメントも同じmulti-command readerを使用する。
- RCP3のF7継続データ幅5 byteは、仕様書だけでなく実装上も明確に分岐している。

### S-MU2000
- 対象ブランチ: `feature/rcp2-parser-skeleton`。
- `src/rcp3.cpp` blob SHA `728d7beffd423aca83833864e65017f6320e2513`、`src/rcp3.h` blob SHA `e2fa05bbd5bb98c550d5f09fb7d2a1ebd73f23a1`。
- `sequence_event`はcode/u8 p2/u16 p0/u16 p1を保持するため、F7の5-byteパラメータ領域を構造上は保持できる。
- ただし、今回確認したRCP3 parserにはF7継続データの連結、98 SysExテンプレート展開、F6コメント抽出のRCP3版はない。
- RCP3ヘッダーのUser SysEx slot読込は確認できるが、イベント90..98の処理実装を意味しない。

### 未確認
- S-MU2000の実サンプルにRCP3/G36のSysEx・F6/F7連鎖が含まれるか。
- 5-byte継続データの境界・終端・不正レコードの期待動作。
- RCP3のSysEx出力が現在の再生/変換パイプラインへ接続される経路。



## 2026-12-19 — Recomposer 98 Ver.3.0 G36 F8/F9ループ実装の一次資料確認

### 解析対象
- Private repository: `pikachu364/S-MU2000-private-data`
- Branch: `analysis/recomposer95-disasm`
- `tools/rc30gs_g36_loop_model.py` blob SHA `7e668123a0b9fd94b28cb570231da55a840fa3a2`
- `tools/rc30gs_g36_loop_model_tests.py` blob SHA `0dd94642b07356b870a31fb8283b44c7e6fcb834`
- `analysis-output/RC30GS.static-hits.txt` blob SHA `585ad070bb9b3a4c444968bc3dd828305018626d`
- `disasm-output/RC30GS.unpacked.meta.txt` blob SHA `3991f2ea49d409f9e4d01f4065b513890be6f2df`
- `disasm-output/RC30GS.unpacked.ndisasm.txt`（directory listingで存在を確認。該当命令列の全範囲照合は継続中）

### モデル記載の命令位置・データ構造
- F9 handler: `20B4:8076`、load offset `0x28BB6`
- F8 handler: `20B4:804E`、load offset `0x28B8E`
- loop slot size: 14 bytes。counter word +0、saved BP +2、parser state 5 words +4..+13。
- modelはF9で最大5段のloop frameを作成し、F8でtop frameの16-bit counterをincrementしてF8 P0と比較する。

### 注意
これらのアドレス・slot layoutは既存の解析メモ/モデルに明記された値。今回の追跡ではdisassembly全体の命令境界・呼出元・復帰先を独立に再構成しきれていないため、一次命令列との完全照合は未完了。modelは8086 emulatorではなくbehavioral modelであり、model test合格を実行ファイルの実動作証明とは扱わない。
