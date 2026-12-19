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


### Test
