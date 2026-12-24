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


## 2026-12-19 — ライセンス本文・互換性の一次資料確認

### 対象ファイルと固定情報
- S-MU2000 LICENSE（branch feature/rcp2-parser-skeleton）blob SHA: 5435665addfc4bb86dbffadefb974befd27d1eef
  - BSD 3-Clause License。著作権表示はtarboh、MAME contributors部分の著作権表示も含む。
- S-MU2000 src/rcp.cpp blob SHA: eefbb927f86cbfecabaeb4edd7e6aa30fae90dce
  - 先頭に // license:BSD-3-Clause。冒頭コメントはRCPレイアウトの参考元としてValleyBell/MidiConvertersのRCPFormat.txtを明記。
  - ほかに「reference converterに合わせる」等の動作上のコメントがある。これらは参照関係の透明性を示すが、コードコピーそのものを証明しない。
- ValleyBell/MidiConverters LICENSE blob SHA: d159169d1050894d3ea3b98e1c965c4058208fe1
  - GNU GENERAL PUBLIC LICENSE Version 2, June 1991。
  - 確認したLICENSE本文に「either version 2, or (at your option) any later version」の適用文言はない。調査上はGPL-2.0-onlyとして保守的に扱う。各ファイルに別ライセンス表示がないかは個別に確認する。
- ValleyBell rcp2mid.c blob SHA: 09f84edd986cbb9765230d63e54af1906a79ade7
  - 冒頭に作者名とrcm2smfへの謝意がある。個別のGPLヘッダーはこの取得範囲では確認せず、リポジトリのLICENSEを基準に記録。
- ValleyBell RCPFormat.txt blob SHA: be56c5f7953e8529ccd583d34c12ba47f6cd4ed8
  - RCPのレイアウト・コマンド仕様を記述する資料。S-MU2000のコメントはこの資料をレイアウト参照元としている。仕様上の事実と文章表現の複製を区別する。
- rcm2smf LICENSE blob SHA: 22ed459495580fc2feef322865c4807e19d9ae53
  - MIT License、Copyright (c) 2019-2026 shingo45endo。
- rcm2smf package.json blob SHA: e519da2ceee6629d5391e704b847047d3e1ff9cf
  - license: MIT。

### 公式ライセンス資料
- FSF, Various Licenses and Comments about Them — Modified BSD（3-clause BSD）をGPL互換と説明: https://www.gnu.org/licenses/license-list.html#ModifiedBSD
- FSF, GPL FAQ — GPLコードを別作品へ組み込む場合と互換性の説明: https://www.gnu.org/licenses/gpl-faq.html
- GPLv2本文（ValleyBellリポジトリのLICENSEにも同じ本文）: https://www.gnu.org/licenses/old-licenses/gpl-2.0.html

### 互換性の読み方（重要）
- BSD 3-ClauseはFSFがGPL互換とするModified BSDに該当する。BSD 3-ClauseのコードをGPLv2の作品へ取り込む方向では、BSD側の条件を守りつつGPL作品として配布できる。
- 逆方向は同じ意味ではない。GPLv2コードをS-MU2000の一体的な派生作品へ取り込む場合、GPLv2 §2(b)の「作品全体」への条件が問題となる。BSD 3-Clauseのみを全体ライセンスとして維持できるとは扱わない。
- 独立・分離可能な部分や単なる集合物の扱いは事実関係・法的評価に依存するため、ファイル配置やリンク形態だけで結論を出さない。
- この互換性説明はライセンス本文とFSFの一般説明に基づく整理であり、S-MU2000がGPL派生作品に該当するかという個別判断ではない。


## 2026-12-19 — feature/rcp2-g36-integration third_party構成の確認

### 調査対象
- Repository: pikachu364/S-MU2000
- Branch: feature/rcp2-g36-integration
- third_party directory: https://github.com/pikachu364/S-MU2000/tree/feature/rcp2-g36-integration/third_party
- ルートNOTICE: https://github.com/pikachu364/S-MU2000/blob/feature/rcp2-g36-integration/NOTICE.txt
- CMakeLists: https://github.com/pikachu364/S-MU2000/blob/feature/rcp2-g36-integration/CMakeLists.txt

### third_party内の確認結果
| 依存物 | リポジトリ内の表示・ライセンス | 利用範囲（README/NOTICE等の記載） |
|---|---|---|
| clap | MIT。third_party/clap/LICENSE.txt | CLAPプラグイン用ヘッダー。READMEはv1.2.10、commit 195b42a0、未変更と記載 |
| earcut.hpp | ISC。third_party/earcut.hpp/LICENSE.txt | SVG塗りつぶし用のheader-only polygon triangulation。NOTICEはcommit 177bd66b53、ヘッダー未変更と記載 |
| imgui | MIT。third_party/imgui/LICENSE.txt | GUIのPC editor window用。NOTICEはv1.92.9b、commit f1cc2ae1、coreとWin32/D3D11 backendを未変更で使用と記載 |
| PortAudio | PortAudio独自のMIT型許諾文。third_party/portaudio/LICENSE.txt | Windows standalone DirectSound/ASIO adapter用の一部ソース。S-MU2000.mdはcommit d71746635dae088c5d7c808d5f29f0b939458739とローカル変更を記録 |
| VST3 pluginterfaces | MIT。third_party/vst3/LICENSE.txt | インターフェース定義のみ。READMEはSteinbergのvst3_pluginterfaces由来と記載。public.sdkは使用しない |

### PortAudioとASIO SDKの区別
- PortAudio自体のLICENSE.txtは、著作権表示と許諾条件を含むMIT型の許諾文である。
- Steinberg ASIO SDKはthird_partyへ同梱されていない。third_party/portaudio/S-MU2000.mdおよびNOTICE.txtによると、ASIOを有効にしたビルド時に別途ダウンロードされる。
- 同資料は、ASIO SDKがGPLv3または別途合意するプロプライエタリライセンスの選択肢を持ち、別途合意なしにASIO対応standalone binaryを配布する場合はGPLv3 buildとなる旨を記録する。通常ビルドおよび公式CI/releaseはASIOを無効にする設計と記載。
- したがって、third_party/portaudioのPortAudioライセンスと、条件付きで取得するSteinberg ASIO SDKのライセンスを混同しない。

### RCP参照調査との違い
- third_partyは外部ライブラリのコード／ヘッダーを実際に取り込んで使う依存物管理。由来、版、ライセンス、著作権表示を保持し、NOTICEと個別LICENSEで利用者に知らせる。
- RCPFormat.txtはフォーマット仕様資料であり、仕様上の事実を参照して独自実装することと、GPLのrcp2mid.cのコードをコピー・翻案することは別問題。
- 既存コンバーターを動作比較・参照に使った事実は、コードを取り込んだことと同義ではない。一方、実際にコードをコピー・翻案していれば、コメントの有無にかかわらず、そのコードの出典・許諾条件が問題となる。
- 「参考にした」コメントを削除しても、コードの由来やライセンス上の義務は変わらない。出典記録は消さず、実態に即して正確に維持する。

### 確認したblob SHA（third_party）
- clap/LICENSE.txt: 370e60c51af6a80bf1282bf6e61b31b52100c9db
- earcut.hpp/LICENSE.txt: 8bafb577305e2ade52a4f75a7c589f9db8a4e5eb
- imgui/LICENSE.txt: d5ba3155f0f438ba765551a5e2419bf3eaa8be64
- portaudio/LICENSE.txt: e0ac4e8a0c0188cece03c15e956b800f34e1c449
- portaudio/S-MU2000.md: fa1bdf194d47dd88c22a1f55ea6838c8bbcf57b2
- portaudio/ASIO-GPL-3.0.txt: a6b9a5450f29fbee61e57c1832fdd9564247970b
- vst3/LICENSE.txt: abfd1b721d2c9f3b8065ddff01b565a6be21cc73
- NOTICE.txt: 31ed971af3801a8ca15eddf469732f6e36cb74ef

### S-MU2000 RCP実装の公開Git履歴（初出）

- 対象: `pikachu364/S-MU2000` の `src/rcp.cpp` path history。
- 公開履歴上の初回導入commit: https://github.com/pikachu364/S-MU2000/commit/8ac4292698338f29a6629f4d4c9a8e1480eaf56f （2026-10-27、"Add initial RCP2 parser and player integration"）。
- このcommit diffでは `src/rcp.cpp` が新規ファイルとして追加され、追加範囲は1,660行。GitHub commit metadata上のauthor/committerはpikachu364。
- 親commit: https://github.com/pikachu364/S-MU2000/commit/d474b279dd750dbf5ca4377dadbfa4400ea15205 。親commitの `src/rcp.cpp` はContents APIで404（存在しない）。
- 初回diffには、RCPFormat.txtをレイアウト参照元とするコメントのほか、F5、E7、Note Off、FC/FD、E5等でreference converterの動作を参照するコメントが存在する。
- これはS-MU2000リポジトリの公開履歴上の初出と参照記録であり、外部での開発経緯・実際に参照したコード範囲・著作権法上の独立性を証明するものではない。


### S-MU2000 regression fixture source

- File: `src/verify.cpp`
- Repository: https://github.com/pikachu364/S-MU2000
- Branch: `feature/rcp2-parser-skeleton`
- Blob SHA: `58792f729835e5eb0ab16da4d082fed2a8117ffb`
- RCP2 Track Count 0 synthetic fixture: approximately lines 225–274.
- RCP3/G36 User SysEx playback fixture: approximately lines 2645–2715.
- The file contains synthetic regression inputs. These fixtures are not real Recomposer files and do not establish historical file-format behavior.



### RCP3 User SysEx末尾F7 trim — 初回公開コードと比較資料

- ValleyBell/MidiConverters `rcp2mid.c`: https://github.com/ValleyBell/MidiConverters/commit/a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e; 2019-05-28; initial blob SHA `6b37fc623c97598c3d1102e5dece2c6382c01f42`; contains `GetTrimmedLength(..., 0xF7, 0x01)` and generic helper.
- ValleyBell/MidiConverters `RCPFormat.txt`: same initial commit; initial blob SHA `44bfe658e491f5d4f445d312f598b4afd7e76578`; describes RCP3.0 User SysEx at offset `0xB18`, with 0x18-byte payload padded by F7.
- S-MU2000 `src/rcp3.cpp`: first added in https://github.com/pikachu364/S-MU2000/commit/9f90290347b96f7b5c02b96127b2fd6b12ffc436; 2026-11-06; blob SHA `728d7beffd423aca83833864e65017f6320e2513`; implements backward F7 trimming and retains one F7 when trimming occurred.
- rcm2smf `rcm_converter.js`: retrieved public master during this investigation. Header parsing stores User SysEx bytes as slices; later `convertSysEx` stops at F7 and appends one F7. This differs from header-time trim-length calculation. Historical blob SHA previously recorded in this document was not a valid commit ref for raw retrieval; this comparison is scoped to the retrieved master snapshot.


### RCPFormat.txtの資料性に関する注記

- ValleyBell/MidiConverters `RCPFormat.txt` は同リポジトリの初回公開commitで `rcp2mid.c` と同時に追加された第三者の形式解析資料。
- 今回確認した範囲では、COME ON MUSIC公式の仕様書であることを示す根拠はない。
- よって形式理解の参考資料として引用するが、ValleyBell実装から独立した公式一次資料とは扱わない。


### TiMidity++ User SysEx処理の比較資料

- Debian Sources: https://sources.debian.org/src/timidity/2.10.4-2.2/timidity/rcp.c
- Package snapshot: `timidity 2.10.4-2.2`
- Relevant areas: User SysEx slot read (around lines 1715–1727), 0x90..0x97 processing (around lines 2028–2045), `preprocess_sysex` (around lines 2785–2824).
- Used only for static behavior comparison. The source license, historical origin of this logic, and any relationship to S-MU2000 were not investigated in this pass.


### TiMidity++のライセンス・履歴補足

- Project information: https://timidity.sourceforge.net/ （TiMidity++をGNU GPL配布と説明）
- Debian Sources `timidity/rcp.c`: https://sources.debian.org/src/timidity/2.10.4-2.2/timidity/rcp.c （ファイルヘッダーにGPLv2-or-later）
- GitHub mirror `geofft/timidity` `timidity/rcp.c`: https://github.com/geofft/timidity/blob/cvs/timidity/rcp.c
  - retrieved blob SHA: `bbc1a0a3179e0f4521c92717b077ae2d7e1439ed`
  - branch: `cvs`
- Commit `25ae1e7ec13435d2f90c455c64e14ba4913c6fe0` (2003-12-24): https://github.com/geofft/timidity/commit/25ae1e7ec13435d2f90c455c64e14ba4913c6fe0
- Commit `7c3d920916266a87cae0c8ae5b41ee7f40823440` (2003-10-11): https://github.com/geofft/timidity/commit/7c3d920916266a87cae0c8ae5b41ee7f40823440
- Historical search did not identify the first commit introducing the current User SysEx slot termination behavior. These sources were used only for behavior and license identification, not as code imported into S-MU2000.


## 初期調査資料・ライセンス一般資料（section 46）

### 初期調査リポジトリ

- `pikachu364/S-MU2000-RCP2-research` README: https://github.com/pikachu364/S-MU2000-RCP2-research/blob/main/README.md
- `PROGRESS.md`: https://github.com/pikachu364/S-MU2000-RCP2-research/blob/main/PROGRESS.md
- `doc/RCP2_FORMAT_NOTES.md`: https://github.com/pikachu364/S-MU2000-RCP2-research/blob/main/doc/RCP2_FORMAT_NOTES.md
- 報告書 #01〜#10: https://github.com/pikachu364/S-MU2000-RCP2-research/tree/main/reports
- 中間引き継ぎ報告書: https://github.com/pikachu364/S-MU2000-RCP2-research/blob/main/reports/%23%20S-MU2000%20RCP2%E5%86%8D%E7%94%9F%E5%AF%BE%E5%BF%9C%20%E8%AA%BF%E6%9F%BB%E9%80%94%E4%B8%AD%E7%B5%8C%E9%81%8E%E3%83%BB%E5%BC%95%E3%81%8D%E7%B6%99%E3%81%8E%E5%A0%B1%E5%91%8A%E6%9B%B8.txt

### ライセンス一般資料

- GNU GPL FAQ — revised BSDと旧BSD広告条項の説明: https://www.gnu.org/licenses/old-licenses/gpl-2.0-faq.html#OrigBSD
- GNU GPL v2本文（Open Source Initiative掲載）: https://opensource.org/license/gpl-2.0

**参照上の注意:** これらはライセンス条文・一般的な互換性説明の資料であり、S-MU2000の特定コードがGPL派生作品に当たるかを判断するものではない。個別のコード由来・配布形態の評価は別途必要。


## ValleyBell LICENSE履歴・RCP3初回実装比較（section 47）

- ValleyBell/MidiConverters 初回RCP実装commit（2019-05-28）: https://github.com/ValleyBell/MidiConverters/commit/a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e
- 同commitの `rcp2mid.c`: https://github.com/ValleyBell/MidiConverters/blob/a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e/rcp2mid.c
- ValleyBell/MidiConverters GPL LICENSE追加commit（2019-11-09）: https://github.com/ValleyBell/MidiConverters/commit/6426a6b6f997fa832561b94e0cdece5674c7007c
- 同commitのLICENSE: https://github.com/ValleyBell/MidiConverters/blob/6426a6b6f997fa832561b94e0cdece5674c7007c/LICENSE
- S-MU2000 RCP3 parser初回追加commit（2026-11-06）: https://github.com/pikachu364/S-MU2000/commit/9f90290347b96f7b5c02b96127b2fd6b12ffc436
- S-MU2000初回 `src/rcp3.cpp`: https://github.com/pikachu364/S-MU2000/blob/9f90290347b96f7b5c02b96127b2fd6b12ffc436/src/rcp3.cpp
- GitHub Docs — ライセンスがない場合の著作権・再利用許諾の説明: https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/licensing-a-repository

**注意:** ValleyBellの2019-05-28初回commitでroot LICENSEが見つからず、2019-11-09にGPLv2 LICENSEが追加されたという公開履歴を記録する。初回commit時の別途許諾や後日のLICENSEが過去のコードにどう適用される意図だったかは、公開commitだけでは確定しない。

- ValleyBell/MidiPlayer `RCPLoader.cpp`（track countコメントと実装の差を確認）: https://github.com/ValleyBell/MidiPlayer/blob/f878ba19cbf0a7bf332822c53f023a1c657873ea/RCPLoader.cpp


## MDPlayer RCP3 header / track count

- MDPlayer current RCP parser: https://github.com/kuma4649/MDPlayer/blob/4ba7a195a784dd6e96a404f32bfc8809e7ddfdad/MDPlayer/MDPlayerx64/Driver/RCP/RCP.cs
- MDPlayer prior path at parent of x64 migration: https://github.com/kuma4649/MDPlayer/blob/599ed83c99183e088b0e3aef6d4039970bb45019/MDPlayer/MDPlayer/Driver/RCP/RCP.cs
- MDPlayer x64 migration commit (file rename metadata): https://github.com/kuma4649/MDPlayer/commit/7f30ea607019df87ddd17203f788d2b6e48673ac
- MDPlayer GPLv3 LICENSE: https://github.com/kuma4649/MDPlayer/blob/stable/LICENSE.txt
- MDPlayer README (RCP support and GPLv3 statement): https://github.com/kuma4649/MDPlayer/blob/stable/README.md
- S-MU2000 RCP3 parser initial implementation: https://github.com/pikachu364/S-MU2000/blob/9f90290347b96f7b5c02b96127b2fd6b12ffc436/src/rcp3.cpp
- ValleyBell RCPFormat update mentioning MDPlayer and rcm2smf as command-list references: https://github.com/ValleyBell/MidiConverters/commit/6886ec17b9586d477d86737a77ad133add967dad

Interpretation boundary: MDPlayer is a strong candidate for the unnamed "reference converter" because its RCP3 header parser uses offset 0x208 and maps 0/invalid track counts to 18. This does not prove that the comment refers to MDPlayer or that S-MU2000 copied MDPlayer code.


## 既存開発メモ・reference converterの呼称（section 49）

S-MU2000-private-data:
- 2026-10-29 RCP2開発引き継ぎ: https://github.com/pikachu364/S-MU2000-private-data/blob/main/%E5%BC%95%E3%81%8D%E7%B6%99%E3%81%8E%E6%96%87%E6%9B%B8/S-MU2000_RCP2_%E9%96%8B%E7%99%BA%E5%BC%95%E3%81%8D%E7%B6%99%E3%81%8E_2026-10-29.md
- 2026-10-30 RCP2開発引き継ぎ: https://github.com/pikachu364/S-MU2000-private-data/blob/main/%E5%BC%95%E3%81%8D%E7%B6%99%E3%81%8E%E6%96%87%E6%9B%B8/S-MU2000_RCP2_%E9%96%8B%E7%99%BA%E5%BC%95%E3%81%8D%E7%B6%99%E3%81%8E_2026-10-30.md
- 2026-10-31 RCP2開発引き継ぎ: https://github.com/pikachu364/S-MU2000-private-data/blob/main/%E5%BC%95%E3%81%8D%E7%B6%99%E3%81%8E%E6%96%87%E6%9B%B8/S-MU2000_RCP2_%E9%96%8B%E7%99%BA%E5%BC%95%E3%81%8D%E7%B6%99%E3%81%8E_2026-10-31.md
- README: https://github.com/pikachu364/S-MU2000-private-data/blob/main/README.md
- RCPCV/history.txt: https://github.com/pikachu364/S-MU2000-private-data/blob/main/RCPCV/history.txt

S-MU2000-RCP2-research:
- README: https://github.com/pikachu364/S-MU2000-RCP2-research/blob/main/README.md
- PROGRESS: https://github.com/pikachu364/S-MU2000-RCP2-research/blob/main/PROGRESS.md
- Report #11: https://github.com/pikachu364/S-MU2000-RCP2-research/blob/main/reports/%E8%AA%BF%E6%9F%BB%E5%A0%B1%E5%91%8A%E6%9B%B8%20%2311.md
- Existing implementations report: https://github.com/pikachu364/S-MU2000-RCP2-research/blob/main/reports/RCP2%E4%BB%95%E6%A7%98%E3%83%BB%E6%97%A2%E5%AD%98%E5%AE%9F%E8%A3%85%20%E8%AA%BF%E6%9F%BB%E5%A0%B1%E5%91%8A%E6%9B%B8.md
- Interim handoff report: https://github.com/pikachu364/S-MU2000-RCP2-research/blob/main/reports/%23%20S-MU2000%20RCP2%E5%86%8D%E7%94%9F%E5%AF%BE%E5%BF%9C%20%E8%AA%BF%E6%9F%BB%E9%80%94%E4%B8%AD%E7%B5%8C%E9%81%8E%E3%83%BB%E5%BC%95%E3%81%8D%E7%B6%99%E3%81%8E%E5%A0%B1%E5%91%8A%E6%9B%B8.txt

ValleyBell:
- Initial rcp2mid.c at 2019-05-28: https://github.com/ValleyBell/MidiConverters/blob/a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e/rcp2mid.c
- This source reads RCP3 track count with ReadLE16 at offset 0x0208, mentions MDPlayer/RCP.cs in a comment, and contains a comment/implementation discrepancy around G36 invalid values and zero count.


## RCPCV G36 SysEx修正履歴（section 50）

- S-MU2000-private-data `RCPCV/history.txt`, blob `d7063f567f71e3c101fb05db6c7ed86e68dddbce`: https://github.com/pikachu364/S-MU2000-private-data/blob/analysis/recomposer95-disasm/RCPCV/history.txt
- S-MU2000-private-data `RCPCV/rcpcv.txt`, blob `42341be0d5bde54d2a371c92410615e43a3c21c9`: https://github.com/pikachu364/S-MU2000-private-data/blob/analysis/recomposer95-disasm/RCPCV/rcpcv.txt
- S-MU2000-private-data `RCPCV/rcpcvdll.txt`, blob `d56914ababc4a26877fb781e30f05005e0ea7d8b`: https://github.com/pikachu364/S-MU2000-private-data/blob/analysis/recomposer95-disasm/RCPCV/rcpcvdll.txt
- S-MU2000-private-data `RCPCV/rcpcv.h`, blob `525ad6521129b6e645dcdf63bc728e2215826138`: https://github.com/pikachu364/S-MU2000-private-data/blob/analysis/recomposer95-disasm/RCPCV/rcpcv.h
- Private-data commit adding history.txt: `5915fb764ec7a7bf650c22fa3b8e0666e2f3f1e9`, 2026-11-01T12:39:43Z.
- Private-data commit adding RCPCV MIDI output `G36_DATA/85SO018A/RCPCVC/85SO018A.mid`: `e3dcfce74dceffa2b7035517628dbcb725f7fa95`, 2026-11-01T12:54:41Z.
- Private-data commit adding input `G36_DATA/85SO018A/85SO018A.G36`: `b5f5acb20fae69cd5b2242fb111914ac32a3d700`, 2026-10-30T11:36:12Z.
- S-MU2000 RCP3 parser initial commit: https://github.com/pikachu364/S-MU2000/commit/9f90290347b96f7b5c02b96127b2fd6b12ffc436 (2026-11-06).

Interpretation boundary: RCPCV history establishes a G36 SysEx extra-F7 bug fix, and repository history establishes that its materials/output were available before the S-MU2000 RCP3 parser commit. Neither proves that S-MU2000 directly used RCPCV as a reference or copied its implementation. The converter DLL is binary; no implementation source was found or analyzed.


## RCP3 parser / User SysEx trim / RCPCV chronology (section 51)

S-MU2000:
- Initial RCP3 parser, track-count fallback only: https://github.com/pikachu364/S-MU2000/commit/1f42eecc1d65ed5b222f5da5530f034182e981d5 — 2026-10-31 07:12:31 UTC.
- Track length boundary correction: https://github.com/pikachu364/S-MU2000/commit/cc50c1e26ec74ffa8b82c46724dff20e6745f5e2 — 2026-10-31 07:13:09 UTC.
- Add User SysEx slot parsing and F7 trim: https://github.com/pikachu364/S-MU2000/commit/e160c5e43aa73b4ecd261ac8e18ce67729aa0d5f — 2026-11-01 04:41:53 UTC.
- Empty/all-F7 payload boundary correction: https://github.com/pikachu364/S-MU2000/commit/60e0652d2ed568f22975983b559a253fd59c0755 — 2026-11-01 04:42:30 UTC.
- Later parser addition, not the initial introduction: https://github.com/pikachu364/S-MU2000/commit/9f90290347b96f7b5c02b96127b2fd6b12ffc436 — 2026-11-06 05:09:21 UTC.

Private data:
- G36 input added: https://github.com/pikachu364/S-MU2000-private-data/commit/b5f5acb20fae69cd5b2242fb111914ac32a3d700 — 2026-10-30 11:36:12 UTC.
- RCPCV docs/history/binaries/header added: https://github.com/pikachu364/S-MU2000-private-data/commit/5915fb764ec7a7bf650c22fa3b8e0666e2f3f1e9 — 2026-11-01 12:39:43 UTC.
- RCPCV MIDI output added: https://github.com/pikachu364/S-MU2000-private-data/commit/e3dcfce74dceffa2b7035517628dbcb725f7fa95 — 2026-11-01 12:54:41 UTC.

ValleyBell:
- `rcp2mid.c` in MidiConverters: https://github.com/ValleyBell/MidiConverters/blob/master/rcp2mid.c
- Function `GetTrimmedLength` removes trailing trimChar bytes, then restores one byte if leaveLast is set and trimming occurred; RCP User SysEx header calls it with length 0x18, trim char F7, leaveLast 1.
- This behavior is algorithmically close to S-MU2000's 2026-11-01 F7 trim addition. Similarity is not proof of copying or derivative-work status.

### RCP2 parser mismatch report and FC/FD fix history

- Private report: [RCP2 parser mismatch investigation](https://github.com/pikachu364/S-MU2000-private-data/blob/analysis/recomposer95-disasm/%E5%A0%B1%E5%91%8A%E6%9B%B8/RCP2%20%E3%83%8F%E3%82%9A%E3%83%BC%E3%82%B5%E3%83%BC%E4%B8%8D%E4%B8%80%E8%87%B4%E8%AA%BF%E6%9F%BB%E5%A0%B1%E5%91%8A%E6%9B%B8.md) — file blob SHA `d940a27433a94eac56faf44c84b3af2e2568f14b`. Note: the actual repository filename uses a combining dakuten in `パ`; link path is encoded accordingly.
- Report commit: [ed52fdb](https://github.com/pikachu364/S-MU2000-private-data/commit/ed52fdbb6fce3de2ad9728efb8222badf23b150a), 2026-10-26 08:00:19 UTC.
- FC/FD fix: [b7e3e5a](https://github.com/pikachu364/S-MU2000/commit/b7e3e5aacda81102c4c2ac8f10b433027a4a6c3d), 2026-10-26 08:33:13 UTC. Adds an `in_repeat && raw.code == 0xfd` branch, emits FD, clears repeat state, and resumes at `return_pc`. The diff comment explicitly describes this as reference-converter behavior.
- Current source: [src/rcp.cpp](https://github.com/pikachu364/S-MU2000/blob/feature/rcp2-parser-skeleton/src/rcp.cpp), current fetched blob SHA `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`, contains the FD branch.
- Scope: report compares MIDI event sequences/counts, not rendered PCM sample values. Post-fix comparison output was not found in this pass.

### MIDI event comparison files and later normalization commits

- [sample-01 event comparison](https://github.com/pikachu364/S-MU2000-private-data/blob/main/Sample%20report%20files/rcp2-sample-report/sample-14/reference-comparisons/sample-01/event-compare.txt) — blob `7fd3c56f51808aff791370ae249e3d99d5f8c115`; 27,974 events, exact match.
- [sample-02 event comparison](https://github.com/pikachu364/S-MU2000-private-data/blob/main/Sample%20report%20files/rcp2-sample-report/sample-14/reference-comparisons/sample-02/event-compare.txt) — blob `ef97316c31f59036fbe5cea0c8ccbe2d77e642fa`; four mismatches are two same-tick pairs in track 6: Note Off status vs Note On velocity 0 and CC11 ordering.
- [sample-03 event comparison](https://github.com/pikachu364/S-MU2000-private-data/blob/main/Sample%20report%20files/rcp2-sample-report/sample-14/reference-comparisons/sample-03/event-compare.txt) — blob `db40d87015fadcd5b4aa7e57e93a5531bd438c11`; 74,366 vs 23,745 events, mismatch_count 67,870. This file's per-track values supersede the inconsistent table in the narrative report.
- [744a181](https://github.com/pikachu364/S-MU2000/commit/744a181bcff222c2ca813dd9dcda0b0b0422fff8) changes note termination encoding to Note On velocity 0, explicitly to match the reference converter.
- [3bfb37c](https://github.com/pikachu364/S-MU2000/commit/3bfb37c655c416763bb195959116644da09aa53d) and [c513cd4](https://github.com/pikachu364/S-MU2000/commit/c513cd491633192d2f406f96cd76c22efbeeac6c) adjust same-tick event ordering; c513cd4 narrows sorting to the relevant collision case.
- These commits postdate the sample-02 comparison snapshot. Post-fix event comparison has not been confirmed.

### Exact ValleyBell reference build used for sample-03

- sample-03 [info.txt](https://github.com/pikachu364/S-MU2000-private-data/blob/main/Sample%20report%20files/rcp2-sample-report/sample-14/reference-comparisons/sample-03/info.txt) identifies reference commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01`.
- [ValleyBell/MidiConverters commit a73c748](https://github.com/ValleyBell/MidiConverters/commit/a73c748960d57bd194fb64931ce07d2c1fa1bd01), dated 2026-01-23 15:23:22 UTC; `rcp2mid.c` blob `09f84edd986cbb9765230d63e54af1906a79ade7`.
- In this exact reference version, User SysEx F7 trim appears at line 698 and RCP2 FC/FD parentPos handling at lines 1296–1378. The conversion log says RCP file version 2 and Done.
- sample-01/02 reference build IDs have not yet been checked.

### Same reference build for all three samples and same-tick ordering history

- sample-01 [info.txt](https://github.com/pikachu364/S-MU2000-private-data/blob/main/Sample%20report%20files/rcp2-sample-report/sample-14/reference-comparisons/sample-01/info.txt) and sample-02 [info.txt](https://github.com/pikachu364/S-MU2000-private-data/blob/main/Sample%20report%20files/rcp2-sample-report/sample-14/reference-comparisons/sample-02/info.txt) both identify the same reference commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01` as sample-03.
- [caae7f0](https://github.com/pikachu364/S-MU2000/commit/caae7f0835fbb355f8b13665c2887509f9d5f880) adds Note Off-before-controller priority for same-tick events (2026-10-29 10:32 UTC).
- [4783607](https://github.com/pikachu364/S-MU2000/commit/478360780f8a6cb411cfb465cbb070ceefcfa226) removes fixed Note Off priority and preserves stable source timeline order (2026-10-29 11:32 UTC), explaining that fixed priority can differ from reference-converter timing behavior.
- Current `src/rcp.cpp` retains stable same-tick source order after sorting by tick and emits Note On velocity 0 for note termination. No post-change sample comparison has been run.



## Note Gate provenance — 2026-12-21

### S-MU2000 current feature-branch history
- First src/rcp.cpp introduction in the current parser history: 2286dca (2026-10-14 12:11:25 UTC).
- First Note Gate implementation: 0a4d132 (2026-10-22 11:46:46 UTC); parent 9b4769d lacks expand_note_gates().
- Later current-branch descendant: 3ed9ef3. The current parser branch descends from this history.
- Separate divergent implementation commit, not the current branch's initial parser: 8ac4292, parent d474b27.

### ValleyBell source shown in ChatGPT conversation
- ValleyBell rcp2mid.c at af54e536, ordinary note handler around lines 915–950.
- ValleyBell midi_utils.h at af54e536.
- Private ChatGPT transcript archive: analysis/recomposer95-disasm/ChatGPTの履歴/conversations-000-RCP-only.txt, conversation RCP対応コミット調査, ID 6ac2fc8e-c784-83ee-8633-2e278cedd88e; includes the requested/pasted sed -n '900,940p' /tmp/rcp2mid.c output.
- Separate implementation conversation: s-mu2000 rcp対応, ID 6ad04633-ee08-83ee-8528-971955bbea08; assistant describes reference-compatible Note Gate behavior and links commit 0a4d132. The transcript archive is keyword-extracted and does not contain the complete raw tool trace or generated patch.

The source paste and implementation report are provenance evidence, not by themselves a legal determination of derivative-work status.


## GPT-assisted loop implementation provenance — 2026-12-21

- F8/F9 finite-loop implementation: S-MU2000 commit 5ed603c (2026-10-24 00:15:04 UTC).
- FC reference expansion: S-MU2000 commit 3ed9ef3 (2026-10-24 02:51:30 UTC).
- Private transcript: conversations-000-RCP-only.txt, conversation s-mu2000 rcp対応2, ID 6ad9fca1-76bc-83ec-a79f-9c567bda9b9a. Assistant reports both implementations and cites reference/design research.
- Earlier pasted ValleyBell rcp2mid.c range 1390–1455 does not include the FC handler at lines 1280–1390 or the F8/F9 handler body. Direct source exposure for those exact handlers is not confirmed.
- Comparison: S-MU2000 uses a stack/vector expansion pass for F8/F9 and record-index/visited-vector control for FC; ValleyBell uses fixed loop arrays/input cursor and byte-position/parentPos logic. No long verbatim block or identical helper body found in reviewed ranges.

These records establish GPT-assisted reference-derived behavior, not a legal determination of copying or derivative-work status.


## Independent-implementation policy — 2026-12-21

- [S-MU2000-RCP2-research README](https://github.com/pikachu364/S-MU2000-RCP2-research/blob/main/README.md)
- [S-MU2000-RCP2-research PROGRESS](https://github.com/pikachu364/S-MU2000-RCP2-research/blob/main/PROGRESS.md)
- [RCP2 format notes](https://github.com/pikachu364/S-MU2000-RCP2-research/blob/main/doc/RCP2_FORMAT_NOTES.md)
- First commit for all three files: [63f40ef](https://github.com/pikachu364/S-MU2000-RCP2-research/commit/63f40ef3e5bdbfe4b17a8c33899f4a9108dbf38e), 2026-10-14 05:11:10 UTC, before Note Gate commit 0a4d132.
- User's Discussion #150 states that ValleyBell is to be used for behavioral reference only and code must not be copied. In the ChatGPT transcript conversation 6ad04633-ee08-83ee-8528-971955bbea08, the assistant says it reviewed the discussion and research repository.

This is mitigating evidence of an explicit pre-existing independent-implementation policy, not proof that the resulting code is legally independent.


- ValleyBell repository license at the same pinned commit: [LICENSE — GNU GPL v2](https://github.com/ValleyBell/MidiConverters/blob/af54e53696698c2f49f205fc9ed9068f1a82306d/LICENSE). The file begins with “GNU GENERAL PUBLIC LICENSE, Version 2, June 1991”.


## RCP2 0x98 caller exposure and continuation handling — 2026-12-22

### ValleyBell fixed source
- [rcp2mid.c at a73c748](https://github.com/ValleyBell/MidiConverters/blob/a73c748960d57bd194fb64931ce07d2c1fa1bd01/rcp2mid.c#L962-L979) — 0x98 caller: size calculation, buffer allocation, F7 continuation read, dummy-route check, ProcessRcpSysEx call, WriteLongEvent.
- [GetMultiCmdDataSize / ReadMultiCmdData](https://github.com/ValleyBell/MidiConverters/blob/a73c748960d57bd194fb64931ce07d2c1fa1bd01/rcp2mid.c#L1671-L1742) — helper definitions; these definitions were not included in the archived pasted excerpt.
- [ProcessRcpSysEx](https://github.com/ValleyBell/MidiConverters/blob/a73c748960d57bd194fb64931ce07d2c1fa1bd01/rcp2mid.c#L1832-L1882) — token and checksum helper; its body was not included in the archived pasted excerpt.
- [midi_funcs.h at af54e536](https://github.com/ValleyBell/MidiConverters/blob/af54e53696698c2f49f205fc9ed9068f1a82306d/midi_funcs.h#L142-L155) — WriteLongEvent output behavior for dataLen 0/1.

### Archived pre-implementation source exposure
- Private repository: pikachu364/S-MU2000-private-data, branch analysis/recomposer95-disasm.
- File: analysis/recomposer95-disasm/ChatGPTの履歴/conversations-000-RCP-only.txt.
- Blob: c48316b42cfe758500d9ec20a0ea1005a2df1442.
- The pasted output for sed -n '840,1010p' /tmp/rcp2mid.c includes both 90..97 and 0x98 caller code. It does not include helper bodies.
- Individual message timestamps are not retained in the extracted transcript. The conversation segment precedes S-MU's 0x98 implementation commit 52591cef7debbd183a3505c790ec058896fae363 by repository-history ordering.

### S-MU implementation history
- [52591cef](https://github.com/pikachu364/S-MU2000/commit/52591cef7debbd183a3505c790ec058896fae363) — initial RCP2 0x98 continuation handling (2026-10-24 21:28:04 UTC).
- [b9a3e37](https://github.com/pikachu364/S-MU2000/commit/b9a3e37e2a100f912eaeaa7c7eafa80a6de2af2b) — keep 0x98/F6 owners and F7 continuations together across loop expansion (2026-10-24 22:28:44 UTC).
- [16323526](https://github.com/pikachu364/S-MU2000/commit/1632352660a246bb4cb633b4daf970e8d0f1d7b4) — drop orphan F7 records before loop flattening (2026-10-24 22:41:06 UTC).

The archived caller excerpt is evidence of source exposure, not proof that helper implementations were shown or copied.


### Partial GetMultiCmdDataSize source exposure in transcript

- Same private transcript archive and conversation: conversations-000-RCP-only.txt, RCP対応コミット調査, ID 6ac2fc8e-c784-83ee-8633-2e278cedd88e.
- Pasted command: sed -n '1460,1680p' /tmp/rcp2mid.c.
- The output reaches rcp2mid.c lines 1671–1680: GetMultiCmdDataSize declaration, local variables, cmdCount initialization, RCP2 branch, and the beginning of the loop header that checks for F7 at 4-byte record strides.
- The loop body and rest of the helper are not present in that pasted output. ReadMultiCmdData and ProcessRcpSysEx bodies were not found in the archive search.
- Individual message timestamps are unavailable, so the timing of this partial helper exposure relative to S-MU 0x98 implementation commit 52591cef is unknown. Do not classify it as pre-implementation exposure.


## DINA.RCP 0x98 continuation sample and artifact attribution — 2026-12-22

### Raw RCP input and report
- [DINA.RCP](https://github.com/pikachu364/S-MU2000-private-data/blob/main/RCP_DATA/DINA/DINA.RCP) — blob SHA 835eb433e953c8b30fc902c27d1dda740bf5aabc; 137,650 bytes.
- [sample-10 report](https://github.com/pikachu364/S-MU2000-private-data/blob/main/Sample%20report%20files/rcp2-sample-report/sample-10/rcp2-sample-report.txt) — blob SHA 2252ea9cf2ee7e74e2bb6d7a7d166493172005f3; records DINA track 0's 0x98/F7 chain at record index 993 with 14 records including owner.
- Direct Base64 scan: 18 tracks, all FE-terminated, track columns end at file size. Single 0x98: Track 0 record 993 / file offset 5430; 13 F7 continuations; continuation bytes 26; next record index 1007 is 0x95.
- Exact raw chain:
  - owner: 98 5E 00 00
  - continuation payload: 41 10 42 12 40 01 10 00 00 00 06 00 03 06 00 02 00 00 02 00 03 00 02 17 F7 F7
  - all continuation p0 values are 00.

### Artifact attribution: event dump/reference MIDI are BUTTFLY
- [rcp2-event-dump-info.txt](https://github.com/pikachu364/S-MU2000-private-data/blob/main/Sample%20report%20files/rcp2-sample-report/sample-10/rcp2-event-dump-info.txt), blob SHA f32de82bdccc1ba8acf68206daf5bd39d55f02db: Selected sample is BUTTFLY.RCP.
- [rcp2-event-dump.txt](https://github.com/pikachu364/S-MU2000-private-data/blob/main/Sample%20report%20files/rcp2-sample-report/sample-10/rcp2-event-dump.txt), blob SHA 2e2838782bee083e06419819736ea10ffd0b7ec0: first line identifies BUTTFLY.RCP (86,078 bytes).
- [rcp2-reference-midi-info.txt](https://github.com/pikachu364/S-MU2000-private-data/blob/main/Sample%20report%20files/rcp2-sample-report/sample-10/rcp2-reference-midi-info.txt), blob SHA b558d90f834f12afb935a4ac4a010ef70563d8ab: Selected sample is BUTTFLY.RCP; reference converter commit a73c748960d57bd194fb64931ce07d2c1fa1bd01.
- Therefore these event/MIDI artifacts cannot be used as DINA output evidence. No DINA-specific reference MIDI was found in this sample-10 directory.

### Fixed source locations
- [ValleyBell rcp2mid.c 0x98 caller](https://github.com/ValleyBell/MidiConverters/blob/a73c748960d57bd194fb64931ce07d2c1fa1bd01/rcp2mid.c#L962-L979).
- [ValleyBell GetMultiCmdDataSize / ReadMultiCmdData](https://github.com/ValleyBell/MidiConverters/blob/a73c748960d57bd194fb64931ce07d2c1fa1bd01/rcp2mid.c#L1671-L1742).
- [ValleyBell ProcessRcpSysEx](https://github.com/ValleyBell/MidiConverters/blob/a73c748960d57bd194fb64931ce07d2c1fa1bd01/rcp2mid.c#L1832-L1882).
- [ValleyBell RcpTrk2MidTrk track length decode](https://github.com/ValleyBell/MidiConverters/blob/a73c748960d57bd194fb64931ce07d2c1fa1bd01/rcp2mid.c#L747-L827), including 16/17-bit length reconstruction and track-local main-loop boundary.
- [ValleyBell RCPFormat.txt](https://github.com/ValleyBell/MidiConverters/blob/a73c748960d57bd194fb64931ce07d2c1fa1bd01/RCPFormat.txt) — fixed format reference; User SysEx slot padding at lines 62–66, 0x90..0x98 token/continuation descriptions at lines 117–131.
- S-MU source blob for this comparison: src/rcp.cpp eefbb927f86cbfecabaeb4edd7e6aa30fae90dce; parse_sequence, F8/F9 owner grouping, 0x98 collection, and track-local parse_tracks.


### 2026-12-22 — RCP2 raw sample corpus（0x98横断走査）

対象はprivate-data repo pikachu364/S-MU2000-private-dataのmain branch、各ディレクトリ内のRCP file。Git blob SHAは取得時点の識別子。

| Sample | Path | Size | Blob SHA | 0x98 |
|---|---|---:|---|---:|
| BUTTFLY | RCP_DATA/BUTTFLY/BUTTFLY.RCP | 86,078 | 602dac27bfa8a4c79767e2edc3abcbcd417cee11 | 0 |
| CHISA140 | RCP_DATA/CHISA140/CHISA140.RCP | 77,118 | 1bb21682454928f481430658e2f1df475f2085bb | 0 |
| DAISEI92 | RCP_DATA/DAISEI92/DAISEI92.RCP | 41,586 | da509b7c981e1db413ddd0dd9afdfe9deed827f3 | 0 |
| DINA | RCP_DATA/DINA/DINA.RCP | 137,650 | 835eb433e953c8b30fc902c27d1dda740bf5aabc | 1 |
| D_TO_D | RCP_DATA/D_TO_D/D_TO_D.RCP | 135,314 | cbcd7aa4f5e7d74b8d8f91ecf0fc2adb3072e8b8 | 0 |
| FC | RCP_DATA/FC/FC.RCP | 73,658 | 4a51c18131d238cac6453dc8618be0984ae3e628 | 0 |
| JUPITER | RCP_DATA/JUPITER/JUPITER.RCP | 110,038 | 639003027b196b7639f011056b720907dd9f3929 | 0 |
| L_WING88 | RCP_DATA/L_WING88/L_WING88.RCP | 64,676 | c32e1ad8eeddd308d0da028d991586ce0d660f9b | 122 |
| MIND | RCP_DATA/MIND/MIND.RCP | 23,830 | 1fe210cef3982cdb87ecd0a8564d629ed38a6441 | 0 |
| RFANKAMX | RCP_DATA/RFANKAMX/RFANKAMX.RCP | 122,766 | 040cfd52eac496301bc3111d5ac4dd3ea61ffaf4 | 0 |
| SEKIJITU | RCP_DATA/SEKIJITU/SEKIJITU.RCP | 121,730 | c8f18814f5b5cbec516a8832fd1b828d8c76ec83 | 0 |
| SOLID_GS | RCP_DATA/SOLID_GS/SOLID_GS.RCP | 60,466 | a3a124696f7998e7e503a98f39e31000a8d6d2ee | 0 |
| WINGS_55 | RCP_DATA/WINGS_55/WINGS_55.RCP | 57,794 | 7664cb87b6760c7978f66ed1dd266d91724d1586 | 0 |

全13 fileで宣言track数のtrackを走査し、各trackにFEを確認。L_WING88は36 tracksの終端offset 64642後に34-byte trailer（"RCFW Ver1.2-000 Serial:81-702634" + NUL×2）がある。RCP2 command定義は同じ固定版ValleyBell RCPFormat.txtのlines 117–131を参照: https://github.com/ValleyBell/MidiConverters/blob/a73c748960d57bd194fb64931ce07d2c1fa1bd01/RCPFormat.txt

L_WING88の122 chainは合計779 F7 continuation records / 1,558 bytes。全chainに末尾F7があり、117件は1個、5件は2個。0x80..0x84 tokenなし、0xFFが3 byte。各chainのValleyBell/S-MU処理結果は静的比較で122/122一致（実MIDI出力のruntime比較ではない）。


### 2026-12-22 — RCP2 User SysEx token-bearing header samples and output artifacts

**RCP2 raw sample sources (private-data repo main):**
- RCP_DATA/RFANKAMX/RFANKAMX.RCP — 122,766 bytes, blob 040cfd52eac496301bc3111d5ac4dd3ea61ffaf4; User SysEx slot 1 has 0x80/0x81/0x83/0x84; 0x91 invocations: 8.
- RCP_DATA/SOLID_GS/SOLID_GS.RCP — 60,466 bytes, blob a3a124696f7998e7e503a98f39e31000a8d6d2ee; slot 1 has 0x81/0x83/0x84; 0x91 invocations: 1.
- RCP_DATA/WINGS_55/WINGS_55.RCP — 57,794 bytes, blob 7664cb87b6760c7978f66ed1dd266d91724d1586; slot 1 has 0x81/0x83/0x84; 0x91 invocations: 213.

RCP2 User SysEx slot layout is at 0x406 + slotIndex*0x30; each slot has 0x18-byte name and 0x18-byte SysEx data. The three token-bearing templates have 14 trailing F7 padding bytes. The 13-file corpus has 0x80/0x81/0x83/0x84 tokens in header User SysEx templates; 0x82 was not found. The previous no-token result applies only to 0x98 continuation payloads.

**WINGS_55 output artifacts:**
- RCP_DATA/WINGS_55/valleybell/WINGS_55.mid — 103,020 bytes, blob daafd84ad2d3674876144d92e5afed44795debfc.
- RCP_DATA/WINGS_55/valleybell/コンバート状況.txt — blob 9bd8a00ad4694351b937c69b410ddeb4ff053878; command invokes rcp2mid.exe, log says RCP file version 2 / Done.
- RCP_DATA/WINGS_55/rcm2smf/WINGS_55.mid — 84,594 bytes, blob c578f799b9167d43f1698db3c37cc6b458cf636f.
- RCP_DATA/WINGS_55/rcm2smf/コンバート状況.txt — blob 5fe19e6e51e3ad4cbe2999718b992e50bd3c97be; command invokes node rcm2smf.js, log reports one-level unclosed loop skipped.
- SMF parsing found all 213 SysEx messages derived from the 213 RCP 0x91 events in both MIDI outputs. Converter logs do not record exact binary/source commit, so this is not a reproducible pinned-build comparison.

**ValleyBell format/source references:**
- RCPFormat.txt at commit a73c748960d57bd194fb64931ce07d2c1fa1bd01, blob SHA be56c5f7953e8529ccd583d34c12ba47f6cd4ed8; User SysEx slot layout lines 62–66, 0x90..0x98 token rules lines 119–131.
- Root LICENSE at same commit, blob SHA d159169d1050894d3ea3b98e1c965c4058208fe1; repository metadata reports GPL-2.0. No separate RCPFormat.txt file-specific license statement was found.
- ValleyBell rcp2mid.c at same commit, blob SHA 09f84edd986cbb9765230d63e54af1906a79ade7; ProcessRcpSysEx replaces 0x80/81/82, resets checksum on 0x83, outputs checksum on 0x84, adds emitted data bytes to checksum, and terminates on F7.

**S-MU history:**
- 67258717d1aeefd4068f8b65e7fa0fcac6d4bb6e — first RCP2 0x90..0x97 implementation (2026-10-24 21:06:41 UTC).
- d6e63fe1756756affaa072e4127308d2db32c7b6 — checksum update fix via append_data (21:06:54 UTC).
- 9d8b1cad6ec0d6786889d958e0da2cd26ac087f9 — add F0 prefix (21:07:39 UTC).
- Current product source blob remains eefbb927f86cbfecabaeb4edd7e6aa30fae90dce.

### 2026-12-22 — supplementary RCP2-signature R36 samples

These files have .R36 extensions but carry the RCM-PC98V2.0 signature and were parsed using the RCP2 header/track layout. Source branch: private-data repo analysis/recomposer95-disasm. All four have 36 declared tracks, FE in every track, and track end equal to file size.

| Sample | Path | Size | Blob SHA | User SysEx token / use |
|---|---|---:|---|---|
| BLUEOP88.R36 | R36_DATA/BLUEOP88/BLUEOP88.R36 | 42,526 | 1229a6966b306bd7ffd251abb572f19487695f5f | none; no 0x90..0x97 |
| EVAN88.R36 | R36_DATA/EVAN88/EVAN88.R36 | 60,314 | 7c1a6343f7a5287b2bd866411979ce6907289e45 | none; no 0x90..0x97 |
| MIND55.R36 | R36_DATA/MIND55/MIND55.R36 | 23,438 | 7f47e6d684f1a61445c2760c7565df0f1d8dc7aa | none; no 0x90..0x97 |
| RUSTY_GS.R36 | R36_DATA/RUSTY_GS/RUSTY_GS.R36 | 25,150 | e6252a7fecdcd378c05d7c6ed1f522d5b2cb331c | slot 1 has 0x81, but only event is 0x92 selecting slot 2 |

RUSTY_GS slot 1 data: 7F 7F 04 01 7F 81 followed by F7 padding. The sole User SysEx invocation is Track 0, record 13, command 0x92, p1=0, p2=0; it selects slot index 2, not the token-bearing slot 1. No 0x82 was found in any of the four header slot sets.

## 2026-12-24 — rcm2smfのメーカー固有SysExコマンドとValleyBell参照履歴

### 公開履歴で確認した事実
- rcm2smf `rcm_converter.js` の最初の公開commitは `a6cda2e0fb8b808fd1d4656733c6b5aea481697`（2019-04-02）、初期blob SHAは `b0d14ced517ec267588d3e992d80d9d0e54afcb6`。
- この初期版に、DX7/TX/FB-01/TX81Z/DX7-2/TX802のC0..CF系コマンドおよびMKS-7のDCコマンドをSysExへ変換する処理が既に存在する。
- ValleyBell `MidiConverters` のcommit `6886ec17b9586d477d86737a77ad133add967dad`（2020-09-21）は、`rcp2mid.c` にこれらのメーカー固有コマンドの変換処理を追加した。同commitの `RCPFormat.txt` 末尾にはMDPlayerとrcm2smfのソースコードを参考にし、特にコマンド一覧を参考にした旨が追加されている。
- ValleyBellのcommit `87187f615cb18a66bb7cba0cf95e247a621da197`（2020-09-24）で、`rcp2mid.c` 冒頭にrcm2smfを「more exotic commands」の参考として謝意を示すコメントが追加された。
- したがって、ValleyBellがこの領域でrcm2smfを参考にしたことは、作者コメントと公開履歴で裏付けられる。ただし、参照は「コマンド一覧」等を含むと明記されており、個々のコード片をコピーしたことまで意味しない。

### 実装差分の確認
- rcm2smf初期版はC0..CFおよびDCを直接case分岐し、Yamaha/Roland SysExのbyte列を生成する。
- ValleyBell 2020-09-21版も同じコマンド群を扱い、同じメーカーID・機種サブコマンド対応を含む。一方、ValleyBellはMIDI channelを動的に埋め込み、rcm2smf初期版の固定channel値とは異なる。FB-01 Pなどにはパラメータbyteの扱いにも差がある。
- この一致は、rcm2smfがValleyBell実装の参照元の一つであるという履歴説明と整合する。SysExのプロトコルbyte列自体は機器仕様に拘束されるため、byte列の一致のみをコードコピーの証拠とはしない。

### S-MU2000との関係
- 対象 `src/rcp.cpp` はblob SHA `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`。今回確認したファイルにはC0..CF/DCのメーカー固有SysEx変換caseや、上記のbyte列生成処理は見つからなかった。
- よって、このコマンド群はValleyBellとrcm2smfの参照関係を示すが、現時点のS-MU2000 `src/rcp.cpp` に同じコードが移植された根拠にはならない。
- S-MUのGPL由来疑義は未解決のまま。直接コピー・翻案は未立証。ソースコードおよびルートLICENSEは変更していない。


## 2026-12-24 — GS state / User SysEx template reference comparison

### ValleyBell rcp2mid.c
- Commit `6886ec17b9586d477d86737a77ad133add967dad` の `RcpTrk2MidTrk` は `gsParams[6]` と `xgParams[6]` をトラックローカルに宣言し、両配列を `memset(..., 0, 6)` で初期化する。
- GSのDDはgsParams[2..3]（address high/mid）、DFは[0..1]（device/model）、DEは[4..5]へパラメータを格納し、Roland DT1 SysExとchecksumを生成する。
- `ProcessRcpSysEx` はUser SysEx token 0x80/81/82をp1/p2/MIDI channelへ置換し、0x83でchecksumをreset、0x84でRoland checksumを挿入、F7で終了する。

### rcm2smf初期公開版
- `a6cda2e0fb8b808fd1d4656733c6b5aea481697` のUser SysEx処理も、同じ8 slotとtoken群を扱う。
- Roland DD/DE/DF相当処理は `rolBase` / `rolDev` を保持し、未設定時には設定値・ゼロ値を使って初期化する。ValleyBellの6-byte zeroed state arrayとは初期化方針・コード構造が異なる。

### S-MU2000
- 現在の `src/rcp.cpp` blob SHA `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce` は、GS状態を4個のscalar（device/model/address high/low）で初期化し、DD/DFで更新、DEでSysEx生成する。checksum式はValleyBell式と7-bit moduloで等価。
- User SysEx処理は0x80..0x84の意味、checksum reset/insert、F7終端がValleyBell `ProcessRcpSysEx` と一致する。相違点として、S-MUは未知のhigh-bit tokenをerrorで拒否し、ValleyBellはwarning後にそのtokenを出力せず続行する。S-MUはテンプレート末尾にF7がなければ付加する。
- S-MUの該当コードには `reference rcp2mid.c` および `matching the reference converter` と明示したコメントがある。これはValleyBellを参照した事実の直接的な根拠。ただし、token仕様・checksum規則はRCP/Roland SysExの仕様に拘束されるため、動作一致とコード表現の複製・翻案は区別する。

### Yamaha D0..D3 — 仕様とS-MU実装の不一致
- ValleyBell版RCPFormat.txt（blob SHA `6c3e7c356f20bf9ed1fdb893d72e2b055bac3d6e`）はD0=Yamaha Base Address、D1=Device Data、D2=Address/Parameter、D3=XG Address/Parameterと定義する。
- ValleyBell rcp2mid.cはxgParamsを保持してD0..D3からYamaha SysExを生成する。rcm2smf初期版にも同コマンド群のSysEx処理がある。
- S-MUの `decode_midi_channel_event` はD0をPitch Bend、D2をControl Change、D3をProgram Changeとして扱い、D1は同じdispatch listに含まれない。従ってRCP2のD0..D3仕様とは意味が食い違う。実RCPファイルによる再現は未実施のため、機能不具合候補として別レポートに記録する。

### ライセンス評価
- GS state / User SysEx処理はValleyBellを参照した明示コメントと、token/state処理の対応が確認できる。由来調査上は重要な参照関係の証拠だが、現時点でコードの直接コピー・翻案の範囲までは確定できない。
- D0..D3の不一致は機能面の仕様適合問題であり、GPL由来の証拠とは扱わない。


### TiMidity++ independent RCP reader

- Debian Sources TiMidity++ 2.10.4-2.2 `timidity/rcp.c`: https://sources.debian.org/src/timidity/2.10.4-2.2/timidity/rcp.c/
  - `rcp_cmd_name()` labels D0=YamahaBase, D1=YamahaPara, D2=YamahaDevice, D3=XGPara.
  - RCP command switch stores Yamaha base/device state and emits Yamaha parameter SysEx.
  - The header reader treats `RCM-PC98V2.0(C)COME ON MUSIC` as RCP/R36 and uses the same command path for both; RCP3 has a separate signature/branch.
- Debian Sources TiMidity++ 2.14.0-8: https://sources.debian.org/src/timidity/2.14.0-8/timidity/rcp.c/
  - Same broad D0..D3 Yamaha classification and same D1/D2 role ordering as 2.10.4.
- Qualification: TiMidity++ reverses the D1/D2 role mapping compared with the inspected ValleyBell RCPFormat/rcp2mid implementation. Both are Yamaha-family interpretations, but the detailed subcommand semantics are not fully consistent.


### TiMidity++ earliest available GitHub mirror snapshot

- Repository: https://github.com/geofft/timidity
- Path-history root commit: 49a79b4f06003ae385d8880e37701e5fee748782 (2002-10-09, “Initial revision”).
- Raw file at that exact commit: https://raw.githubusercontent.com/geofft/timidity/49a79b4f06003ae385d8880e37701e5fee748782/timidity/rcp.c
- The initial snapshot already contains D0=YamahaBase, D1=YamahaPara, D2=YamahaDevice, D3=XGPara and the corresponding Yamaha state/SysEx handling. Header copyright range: 1999-2002 Masanao Izumo.
- Provenance limitation: this is the earliest commit available in this GitHub mirror, not proof of the original upstream introduction date. The copyright range does not date individual command handlers.


### MDPlayer — early RCP implementation

- Repository: https://github.com/kuma4649/MDPlayer
- Initial RCP driver commit: `7a0c6d39db966ff90f662098ddc17baa45bb555e` (2017-08-11; `MDPlayer/MDPlayer/Driver/RCP.cs` added).
- Exact initial RCP source: https://raw.githubusercontent.com/kuma4649/MDPlayer/7a0c6d39db966ff90f662098ddc17baa45bb555e/MDPlayer/MDPlayer/Driver/RCP.cs
- D0..D3 mapping in that initial file: D0=Yamaha Base, D1=Yamaha Device, D2=Yamaha Address/Parameter, D3=Yamaha XG Address/Parameter. This matches the inspected ValleyBell mapping and differs from TiMidity++'s D1/D2 order.
- Project license: root `LICENSE.txt` is GNU GPL version 2. The README lists various external codebases used as references/ports but does not identify a specific RCP parser source in the inspected list. Exact RCP implementation lineage remains unknown.
- Caution: repository license and semantic similarity alone do not prove S-MU copied code from MDPlayer or any other GPL project.


### TiMidity++ original CVS history — pending lead

- Official TiMidity++ site documents SourceForge CVS as the development source and states the project is based on TiMidity 0.2i (released 1995): https://timidity.sourceforge.net/
- A 2012 maintainer/developer mailing-list post says the CVS-to-Git conversion retained original CVS commits under `refs/original/refs/heads/cvs`, while squashing some commits on master: https://sourceforge.net/p/timidity/mailman/message/29276776/
- A follow-up post discusses the CVS-to-Git history conversion: https://sourceforge.net/p/timidity/mailman/message/29329854/
- Candidate archive mentioned by the maintainer: https://store.ranvis.net/timidity-hist.git.tar.gz . Not yet retrieved or inspected; no D0..D3 introduction commit/date can currently be claimed from it.



## 2026-12-24 — 公開判断用のライセンス固定情報

- S-MU branch `feature/rcp2-parser-skeleton` root LICENSE: BSD 3-Clause。blob SHA `5435665addfc4bb86dbffadefb974befd27d1eef`。
- S-MU `src/rcp.cpp`: blob SHA `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`。初期RCP2 parser commit `8ac4292698338f29a6629f4d4c9a8e1480eaf56f` で追加。
- ValleyBell fixed comparison source: `https://raw.githubusercontent.com/ValleyBell/MidiConverters/6886ec17b9586d477d86737a77ad133add967dad/rcp2mid.c`。対応LICENSE: `https://raw.githubusercontent.com/ValleyBell/MidiConverters/6886ec17b9586d477d86737a77ad133add967dad/LICENSE`（GPL Version 2, June 1991）。
- rcm2smf fixed initial source: `https://raw.githubusercontent.com/shingo45endo/rcm2smf/a6cda2e0fb8b808fd1d4656733c6b5aea481697/rcm_converter.js`。対応LICENSE: `https://raw.githubusercontent.com/shingo45endo/rcm2smf/a6cda2e0fb8b808fd1d4656733c6b5aea481697/LICENSE`（MIT, Copyright 2019 shingo45endo）。
- rcm2smfの現行LICENSEは `https://raw.githubusercontent.com/shingo45endo/rcm2smf/master/LICENSE`（Copyright 2019-2026 shingo45endo）。取り込む際は、実際に採用するcommitと対応する著作権表示を使う。
- 2026-12-24の限定的な静的比較では、S-MU C++とValleyBell Cの空白正規化後15文字超の完全一致コード行は0件。非逐語的な翻案を否定するものではない。


### 2026-12-24追加確認 — RCPFormat.txt

- ValleyBell fixed commit: 6886ec17b9586d477d86737a77ad133add967dad
- URL: https://raw.githubusercontent.com/ValleyBell/MidiConverters/6886ec17b9586d477d86737a77ad133add967dad/RCPFormat.txt
- Lines 62-65: User SysEx header slots consist of 0x18-byte name and 0x18-byte SysEx data without leading F0, padded with F7.
- Lines 117-129: 0x90..0x97 templates are preprocessed like command 0x98; 0x80..0x84 token meanings are specified (p1, p2, channel, checksum reset, checksum insertion).
- Lines 170 onward: DD/DE/DF Roland parameter command semantics and DT1 message structure.
- These are format documentation facts, not proof that S-MU copied GPL implementation code. Record as protocol/specification reference; do not infer code provenance from semantic agreement alone.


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
