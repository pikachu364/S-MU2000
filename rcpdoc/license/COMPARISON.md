# RCP実装の比較記録

最終確認日: 2026-12-22

## 比較対象

- S-MU2000: `src/rcp.cpp`, `src/rcp.h`, `src/rcp3.cpp`, `src/rcp3.h`
- ValleyBell: `rcp2mid.c`, `RCPFormat.txt`
- rcm2smf: `rcm_converter.js`

## 現時点で確認できた明示的な参照コメント

S-MU2000 `src/rcp.cpp`（blob SHA `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`）:

| 行 | コメント・処理 | 初期評価 |
|---:|---|---|
| 17 | RCP2レイアウトはValleyBellの`RCPFormat.txt`を参考 | 仕様資料への参照を明示 |
| 80 | Header v2のオフセット表に基づく | 仕様資料への参照を明示 |
| 97 | F7 paddingの扱い | 仕様資料に記載された形式規則への参照 |
| 237–248 | F5 key signature mapping、p0をkey dataとして扱う | 参照コンバーターの処理・解釈を明示的に参照 |
| 348–357 | `Tempo2Mid`と同じ整数式 | 具体的な計算式・結果を一致させる意図を明示 |
| 512 | Note Off相当をNote On velocity 0で出力 | 参照コンバーターとの出力動作一致を明示 |
| 619以降 | FC参照範囲内のFDをreturn pointとして扱う | 参照コンバーターの制御動作を参照 |
| 827 | GS parameter bytesの初期値 | `rcp2mid.c`の初期化動作を参照 |
| 850以降 | 所有コマンドのないF7 continuationをskip | 参照コンバーターの例外処理を参照 |
| 855以降 | GS parameter state commands | 参照コンバーターとの動作一致を明示 |
| 918以降 | F7継続レコードをコマンドテキストとして収集 | 参照コンバーターの処理を参照 |
| 1062以降 | E5 Key Scanの扱い | 参照コンバーターの処理を参照 |
| 1075 | E1/E2 instrument mapping | `rcp2mid.c`を明示的に参照 |
| 1578以降 | dummy channelの扱い | 参照コンバーターの動作を参照 |

S-MU2000 `src/rcp.h`にも、F6 comment-data collector、末尾空白trim、F5 decoder、E7 decoder、tempo式、track/document transposition、dummy/unrouted trackについて、ValleyBellまたは参照コンバーターに基づく旨のコメントがある。

## 対応するValleyBell側の確認箇所

- `rcp2mid.c` 1198–1202行: F5 key signatureを出力し、`cmdP0Delay = 0`としてp0をdelayから除外。
- `rcp2mid.c` 1203行以降: F6 commentの複数レコード収集とtrim。
- `rcp2mid.c` 1781行付近: `60000000U * 64U / div` の整数式。
- `RCPFormat.txt` 189行以降: F5/F6/F7、FC/FD等のRCPコマンド定義。

この時点で、S-MU2000のコメントが示す参照意図とValleyBell側の対応処理が存在することは確認できた。これはコードの逐語コピーや著作権法上の派生物該当性を確定するものではない。

## rcm2smf側の初期確認

`rcm_converter.js` 410–555行では、RCP2ヘッダー、時間分解能、テンポ、拍子、キー、User SysEx、トラックヘッダー、4-byteイベントを解析している。

S-MU2000とrcm2smfには、RCP仕様上共通となる固定オフセット・レコード長・フィールドがある。これらは仕様に従えば一致し得るため、値やオフセットの一致だけでコード流用とは判断しない。

この範囲ではValleyBellへの明示的な出典コメントを確認していない。ただし、それだけでrcm2smfが独立実装であるとは結論しない。今後、イベント意味論、ループ展開、SysEx、テンポ、Note Off、例外処理を比較する。

## 次に比較する優先項目

1. F5/F6/F7のイベント解釈と継続レコード処理
2. E7テンポ式とテンポ補間
3. FC/FDの小節リピート展開と戻り位置
4. F8/F9のループ入れ子・回数処理
5. Note On/Off、duration、running noteの扱い
6. SysExテンプレート、GS/XG/Roland/Yamahaコマンド
7. チャンネル・ポート・mute/dummy trackの処理
8. 不正データ・未知コマンド・overflow時の処理

## 判定上の注意

- 仕様上必然の一致、一般的なアルゴリズム、具体的なコード表現の一致を分ける。
- 構造・処理順・例外処理が似ている場合は、仕様上の必要性や独自の設計判断も併せて確認する。
- コードの行数や文字列類似度だけで法的結論を出さない。


## 追加比較（2026-12-19）

### F5: Key Signature

- S-MU2000: `src/rcp.cpp` 225–250行付近。p0のbit 0–2を調号数、bit 3をflat/sharp、bit 4をmajor/minorとして構造体に格納し、p0を時間加算しない。
- ValleyBell: `rcp2mid.c` 1198–1202行でp0を`RcpKeySig2Mid`に渡し、MIDI Key Signature meta eventを出力した後、`cmdP0Delay = 0`にする。
- `RCPFormat.txt` 189行付近にも同じbit定義が記載される。
- 暫定分類: **仕様に明記されたビット定義＋参照実装のタイミング挙動**。bit式の一致だけではコード移植を示さない。時間処理まで含めて比較を継続。

### E7: Tempo

- S-MU2000: `src/rcp.cpp` 340行台。分母を64-bitで計算し、`60000000 * 64 / (BPM * scale)`を整数除算する。
- ValleyBell: `rcp2mid.c` 1781行付近。分母を`bpm * scale`とし、`60000000U * 64U / div`を返す。
- 暫定分類: **計算式は一致**。ただし短い算術式であり、求めるテンポ値・丸め方から導かれる可能性が高い。関数全体の構造や周辺コードの類似とは分けて評価する。

### F6/F7: Comment continuation

- S-MU2000: `extract_comment_data`はvectorのF6から開始し、直後のF7レコードのp1/p2を追加する。別関数で末尾ASCII spaceを除去する。
- ValleyBell: F6処理で`GetMultiCmdDataSize`と`ReadMultiCmdData`を使い、連続データをバッファに集めてtrimする。
- rcm2smf: `rcm_converter.js`のイベント抽出でComment/SecondEvt等のイベントを配列に連結し、末尾F7を除去する。
- 暫定分類: **同じRCPコマンド仕様に基づく共通動作**。データ構造・API・処理構成は異なる。F6開始時のレコード境界や停止条件を引き続き比較する。

### FC/FD: Same-measure reference

- S-MU2000: `expand_fc_repeats`は4-byteレコード列をvector indexで処理し、44-byte track headerからのbyte offsetをindexへ変換する。visited set、展開上限、範囲・整列チェックを持つ。参照範囲内のFDでreturnする挙動を明示的にValleyBellに合わせている。
- ValleyBell: `rcp2mid.c`のFC処理は生ファイルbyte offset、`measurePos`、`parentPos`、`repeatPos`、`do/while`で参照チェーンを追う。FDで親位置に戻る。
- rcm2smf: `rcm_converter.js`のSameMeas処理はイベントindex、`lastIndex`、変換済みイベント配列で参照先を追う。
- 暫定分類: **ValleyBellとS-MU2000は高い動作上の対応関係がある一方、確認した実装構造は異なる**。仕様だけでは確定しない特殊ケース（FCチェーン、FD return、offset解釈）がどの資料・観察から決まったかを記録する必要がある。

### F8/F9: Counted loops

- S-MU2000: F9/F8の対応を先にstackで判定し、有限ループをvector stackで展開する。0または0x7f以上の回数は現段階で拒否する。F7 owner groupingもループ展開前に行う。
- ValleyBell: `loopPos`/`loopCnt`等の配列と`loopIdx`でネストを処理し、0または0x7f以上をinfinite loopとして扱う。
- rcm2smf: JavaScriptの`stacks`でネストを扱い、無限ループを設定値に置き換え、loop-bomb対策を持つ。
- 暫定分類: **同じイベント仕様を処理するが、データ構造・境界方針・無限ループ方針は異なる**。

### Note gate / Note Off

- S-MU2000: `expand_note_gates`は絶対tickのvectorとrunning-note vectorを使い、同pitch・同routeのduration更新を扱い、安定ソートする。
- ValleyBell: `rcp2mid.c`のノート処理は`RunNotes`配列、`CheckRunningNotes`、delay handlerで残りdurationを管理する。共通helper `midi_utils.h`は`velOff == 0x80`の場合にNote On velocity 0を出力する。
- 暫定分類: **ノート長の管理目的は共通だが、実装の状態管理・処理順は異なる**。同pitch再発音、duration=0、同tickのイベント順序を個別に比較する。

## ここまでの総合所見

現時点で確認した主要箇所では、仕様上共通する固定レイアウト・イベント定義の一致に加え、S-MU2000側コメントが示すようにValleyBellの実装動作を明示的に参照した箇所がある。一方、確認したF6、FC、F8/F9、Note gateの実装は、データ構造・制御フロー・エラー処理に独自の差異がある。

したがって、今の証拠は「全体をそのまま移植した」という説明とは合わないが、「ValleyBellの実装から一切影響を受けていない」という説明にも合わない。**機能単位で、参照した仕様・動作と具体的なコード表現をさらに切り分ける必要がある。**


### rcm2smf全体の明示的出典表記チェック

2026-12-19に、次の6ファイルを確認した。

- `rcm_converter.js`
- `rcm2smf.js`
- `rcm_ctrl_converter.js`
- `ctrl2smf.js`
- `ctrl2syx.js`
- `nec932_decoder.js`

これらのファイル内で`ValleyBell`、`MidiConverters`、`rcp2mid`、GPL-2を明示する文字列は見つからなかった。現時点では、rcm2smfがValleyBellのコードを移植したことを示す明示的な出典表示は確認できていない。

ただし、文字列が存在しないことは独立開発の証明ではない。Git履歴、作者の説明、処理構造・具体的表現の比較が残る。


### Note Off表現の補足確認

ValleyBellの`midi_utils.h`（commit `af54e53696698c2f49f205fc9ed9068f1a82306d`）では、running-note helperの`velOff = 0x80`がNote On velocity 0として出力されることをコメントと実装で確認した。S-MU2000の`encode_midi_message`もNote Off相当をNote On velocity 0として出力する。

ただし、Note On velocity 0はMIDIで広く使われるNote Off表現であり、この出力形式の一致だけではコード移植を示さない。running-noteの期限管理アルゴリズム自体は、ValleyBellが残りdurationとdelayを更新する配列方式、S-MU2000が絶対tickとvector indexを使う方式で異なる。


### rcm2smfの初期commit確認

Git履歴上、`rcm_converter.js`の最初のcommit（2019-04-02）時点で、すでにRCP parser、FC Same Measure、F8/F9 loop処理が存在する。初期版の該当ファイルにもValleyBell/MidiConverters/rcp2midへの明示的な参照表記は確認できなかった。

これはrcm2smfが2019年から継続して開発されていることを示す履歴上の事実であり、ソースの独立性を確定するものではない。初期版とValleyBellの当時のソースのコード表現・制御フローを別途比較する価値がある。


## 2026-12-19 追加調査 — ValleyBellからrcm2smfへの明示的な参照

現行のValleyBell rcp2mid.c 冒頭には、rcm2smf（shingo45endo/rcm2smf）に対し、「より特殊なコマンド」の優れた参考資料として謝意を表明するコメントがある。
参照先: https://github.com/ValleyBell/MidiConverters/blob/master/rcp2mid.c

| 対象 | 最初に確認できたcommit | 日付 | 初期ファイルblob SHA |
|---|---|---|---|
| rcm2smf rcm_converter.js | a6cda2e0fb8b808fd1d4656733c6b5aea481697d | 2019-04-02 | b0d14ced517ec267588d3e992d80d9d0e54afcb6 |
| ValleyBell rcp2mid.c | a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e | 2019-05-28 | 6b37fc623c97598c3d1102e5dece2c6382c01f42 |

ValleyBellの最初の公開版の先頭にはrcm2smfへの謝意コメントがない。一方、現行版にはコメントが存在する。コメントが追加された正確なcommitは未特定である。

### 意味すること・意味しないこと

- **確認できたこと:** ValleyBell作者自身が、rcm2smfを少なくとも一部の特殊コマンドの参考として挙げている。
- **時系列:** 公開履歴上、rcm2smfの最初のcommitはValleyBellの公開RCP converter初期commitより約8週間早い。
- **未確認:** ValleyBellがrcm2smfのコードをコピー・翻訳したか、どのコマンドをどの程度参考にしたか、参照コメントがいつ追加されたか。
- rcm2smfを「ValleyBellとは独立した別実装」と単純に扱うことはできない。少なくとも特殊コマンドについては、ValleyBell側からrcm2smfへの明示的な参照関係がある。
- ただし、ValleyBellがrcm2smfを参考にした事実だけで、rcm2smfのコードがValleyBell由来である、またはMIT表示が無効であるとはいえない。コードの由来・権利関係は別途確認が必要。

### S-MU2000の調査への影響

従来の「rcm2smfをValleyBellと比較する独立した代替実装として扱う」という整理を修正する。今後は、(1) rcm2smf自身の初期実装・履歴、(2) ValleyBellがrcm2smfを参考にしたと明記している特殊コマンド領域、(3) S-MU2000がValleyBellの具体的処理を参照した領域、を分けて比較する。

この参照関係は、rcm2smfのMITライセンスをそのままS-MU2000に適用できるという意味ではない。また、ValleyBellのGPL-2コードを参照したS-MU2000の既存箇所の評価が不要になるわけでもない。特にFC/FD、ループ、SysEx等について、各プロジェクトの初期版と該当処理を固定して比較する必要がある。


### 謝意コメントが追加されたcommitの特定

commit diffを確認した結果、ValleyBell側の参照表記は次の2段階で追加されていた。

1. **2020-09-21** — [commit 6886ec17](https://github.com/ValleyBell/MidiConverters/commit/6886ec17b9586d477d86737a77ad133add967dad)
   - RCPFormat.txtに、MDPlayerとrcm2smfのソースコードを参考にした旨、特にコマンド一覧を参考にした旨を追記。
   - この変更はRCPFormat.txtのコマンド定義やSysEx記述の拡充を含む。
2. **2020-09-24** — [commit 87187f61](https://github.com/ValleyBell/MidiConverters/commit/87187f615cb18a66bb7cba0cf95e247a621da197)
   - rcp2mid.c冒頭に、rcm2smfを「more exotic commands」の参考として謝意を示す2行を追加。

このため、現行rcp2mid.c冒頭の謝意コメントが追加された時期は2020-09-24と特定できた。また、3日前のRCPFormat.txt更新でも、rcm2smfの「source code」を参考にしたことが明記されている。これは、単に公開形式や仕様を参照したという説明より具体的な出典説明である。

ただし、参照・参考にしたという記載は、ソースコードの逐語コピーや著作権法上の派生物該当性を自動的に意味しない。対象となる具体的な関数・コマンドとコード表現の照合は別途必要。


## 2026-12-19 追加調査 — SysExテンプレートとメーカー固有コマンド

### 比較対象と固定箇所

- S-MU2000: `src/rcp.cpp`（blob SHA `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`）、特に850–920行、918–1055行。
- ValleyBell: `rcp2mid.c`（blob SHA `09f84edd986cbb9765230d63e54af1906a79ade7`）、特に941–1104行、1832–1880行。
- ValleyBell仕様資料: `RCPFormat.txt`（blob SHA `be56c5f7953e8529ccd583d34c12ba47f6cd4ed8`）、特に90..98、C0..DFのコマンド定義。
- rcm2smf: `rcm_converter.js`（調査時点のblob SHA `66ff9d5f378c52d641ac39d467afcf50762e3d12`）、特に805–825行、1460–1580行、SysEx helperは固定commit `e7970973908ae2e49a64754a61fb1c395279f586` の1859行以降。
- rcm2smf補助: `rcm_ctrl_converter.js` はMTD/CM6/GSD/GSD2のファイルを解析してSysEx列へ変換する。

### 1. 90..97 User SysExと98 Channel Exclusive

共通する仕様上の要素:
- User SysEx 8枠をヘッダーに保持する。
- 90..97は各枠を送信し、98はイベント列中のテンプレートを送信する。
- 80/81はイベントのp1/p2、82は現在のMIDI channel、83はRoland checksum初期化、84はchecksum挿入、F7は終端を表す。
- 98に続くF7レコードを連結する。90..97と98は同じテンプレート置換規則を使う。
- User SysEx枠のデータは18h bytesで、F7 paddingを使う。

これらはRCPFormat.txtに明記された仕様要素であり、同じコード表現があるというだけではGPLコード由来の証拠にならない。

実装構造:
- ValleyBell: `ProcessRcpSysEx` helperに置換処理を集約。90..97と98の両方から呼び出す。98の継続レコード収集は`GetMultiCmdDataSize`と`ReadMultiCmdData`を利用。
- rcm2smf: `convertSysEx(bytes, ch, gt, vel)` helperに置換処理を集約。User SysExとTrack Exclusiveから呼び出す。イベント抽出段階でF7 continuationを連結し、末尾F7をtrimする。
- S-MU2000: 98と90..97で処理を別々に実装。98はイベント列中のF7を収集し、90..97はヘッダーのテンプレートを読む。vectorとlambdaによる構造で、ValleyBellのC helperやrcm2smfのJS helperとは異なる。

### 2. Checksum置換の比較

3実装とも、83でchecksumを初期化し、データ値を加算し、84で7-bitのRoland checksum値を挿入するという意味論は共通している。
- ValleyBell: 8-bit変数へ加算し、84で`(0x100 - checksum) & 0x7f`。
- rcm2smf: 加算ごとに7-bitへ正規化し、84で`(0x80 - checkSum) & 0x7f`。
- S-MU2000: 98では7-bit正規化後に`(0x80 - checksum) & 0x7f`、90..97では8-bit加算後に`(0x100 - checksum) & 0x7f`。

この違いはchecksumの下位7 bitのみを出力する限り算術的に同じ結果になる。したがって、式の表記差だけで実装の独立性やコピーを判断しない。S-MU2000内部で98と90..97の実装が異なる点は、今後の機能テスト・保守性の観点で別途検証する。

### 3. 未知の高bitテンプレート値と終端

- ValleyBell: 80..84/F7以外の高bit値は警告を出してスキップする。F7を見つけると出力して終了。
- rcm2smf: 7-bit範囲外の値を検証し、無効ならnullを返す。F7でループを抜け、最後にF7を付加。
- S-MU2000の98: 未知の高bit値はコメント上も「参照RCP2 converterに合わせる」としてスキップ。F7は出力して終了。
- S-MU2000の90..97: 未知の置換コードはエラーにする。F7で終了。

このため、S-MU2000の98はValleyBellの未知値処理に近く、90..97はより厳格。90..97と98で異なるエラー方針になっている。仕様が未定義値の挙動まで規定しているかは別途調査する。

### 4. Yamaha / Rolandの短縮コマンド

RCPFormat.txtはC0..CFのYamaha機種別コマンド、D0..D3のYamaha/XG状態・parameter、DC..DFのRoland MKS-7/GS状態・parameterを具体的に定義する。
- ValleyBellはC0..CFの多くをYamaha SysExへ展開し、D0..D3をYamaha状態として保持・出力、DC..DFをRoland状態として保持・出力する。
- rcm2smfはRoland/Yamaha/XGの短縮コマンドを状態変数に保持し、後続parameterコマンドでSysExを生成する。コードはイベントswitch内の状態機械として実装。
- S-MU2000の今回確認範囲ではDD/DE/DFのGS parameter生成を実装し、状態値の7-bit範囲を検査する。C0..CF、D0..D3、DCなどは今回確認した該当箇所では同等の処理を確認できていない。RCP対応の実装範囲・未実装範囲として別途棚卸しが必要。

### 5. ライセンス上の暫定評価

- User SysExテンプレート、80..84置換、F7 continuation、メーカー固有コマンドの意味論は、RCPFormat.txtで公開仕様として説明されている。
- 3実装のhelper構成・言語・データ構造は異なる。
- 似ている挙動の多くは明示された仕様に沿うため、挙動一致だけではコードコピーの根拠にならない。
- ValleyBellがrcm2smfのソースコードとコマンド一覧を参考にしたと明記しているため、rcm2smfを完全に独立した第三者実装として扱うことはできない。
- 今回の範囲では、S-MU2000がValleyBellの具体的な関数本体を逐語的・構造的に移植したと断定できる一致は確認していない。一方、S-MU2000のコメント自体がreference converterを参照したと記載している箇所があるため、由来の説明・レビューは継続する。

## 2026-12-19 追加調査 — メーカー固有コマンド・RCP3対応範囲

### RCP2: S-MU2000側で確認できた処理
対象: `src/rcp.cpp` の `expand_note_key_signature_tempo_timeline`（概ね826–1140行）および `decode_midi_channel_event`（概ね420–480行）。

- DD: Roland GS parameterのアドレス上位・中位バイトを状態変数へ保存。
- DF: Roland device/model値を状態変数へ保存。
- DE: 保存済みのアドレス/device/modelとDEの値からRoland GS SysExを生成。
- D0: Pitch Bendとして処理。
- D2: Control Changeとして処理。
- D3: Program Changeとして処理。
- C0..CF、D1、DC: 今回確認したRCP2イベント展開switch/専用処理では対応を確認できなかった。

重要: RCPFormat.txt上の定義ではD0/D1/D2/D3はYamahaの状態・parameter系コマンドであり、S-MU2000のD0/D2/D3を汎用MIDIメッセージとして扱う実装とは意味が異なる。したがって「D0/D2/D3が何らかの形で処理される」ことを「Yamahaメーカー固有コマンドに対応」と数えてはいけない。

### RCP3: 現在のコード構造
- `src/rcp3.cpp` はRCP3ヘッダー、トラックヘッダー、6-byte sequence recordを読み取る構造パーサー。
- `src/rcp3.h` はRCP3専用の`sequence_event`（code, p2, u16 p0, u16 p1）を定義。
- RCP2側の`rcp::sequence_event`（4-byte record）およびRCP2用timeline expanderとは型・namespaceが分かれている。
- RCP3側に対応するコマンド意味論の展開処理は、今回確認した`rcp3.cpp/.h`には存在しない。
- RCP3のUser SysEx header slot読み取りは実装されているが、イベント90..97/98やC0..DFの意味論展開まで実装されたことを意味しない。

### ValleyBellとの比較上の注意
RCPFormat.txtはRCP2とRCP3の両方を定義し、RCP3ではイベントが6 bytes、FCのoffset式もRCP2と異なる。ValleyBell rcp2mid.cもRCP2/RCP3を分岐して読み取り、RCP3用イベント処理を別経路で持つ。よってRCP2の処理差だけでRCP3の実装状況を推定してはならない。

### 暫定評価
- 実装範囲の観点では、RCP2のメーカー固有コマンド対応は限定的で、Yamaha C0..CF/D0..D3とRoland DCの意味論は未確認。
- RCP3は現時点で構造解析段階と評価するのが正確。RCP3のコマンド対応済みとは扱わない。
- 今回の範囲で、S-MU2000にValleyBellのC0..DF処理関数本体がコピーされたと判断できる証拠は得ていない。DD/DE/DFは同じ仕様を実現するが、S-MU2000側の状態変数・生成処理は短い独自ブロックである。ただしコメントにreference converterを合わせた旨があるため、参照した事実は明示する。

### 次に確認する項目
1. RCPFormat.txtのC0..CF/D0..D3/DC..DF定義とValleyBellの実際のRCP2/RCP3 switchを、コマンド単位で対応づける。
2. RCP3イベントの6-byte値の展開規則を調査し、RCP2の4-byte処理との差を表にする。
3. RCP3のSysEx continuation（F7）と90..98テンプレート、DD/DE/DFを調べる。
4. S-MU2000のRCP3 parserが呼び出される上位経路・テストを確認し、構造解析結果が実際の再生/変換経路に接続されているか確認する。


## 2026-12-19 追加比較 — RCP3 6-byteイベントとValleyBellの処理

### RCP3イベントのフィールド配置
RCPFormat.txtとValleyBell rcp2mid.cのRCP3読み込み処理から、6-byteレコードは次の配置で扱われる。
- byte 0: command code
- byte 1: p2（8-bit）
- bytes 2–3: p0/delayまたはコマンド固有値（little-endian 16-bit）
- bytes 4–5: p1またはnote duration（little-endian 16-bit）

ValleyBellは同一のイベント処理ループ内で、RCP2なら4-byte、RCP3なら6-byteを読み分ける。その後の大部分のコマンドswitchは共通であり、RCP3だけ別の意味論switchを持つ構造ではない。コマンド固有の差は個別case内のfileVer分岐（特にFC）で吸収している。

S-MU2000の`rcp3::sequence_event`はcode/u8 p2/u16 p0/u16 p1を持ち、6-byte配置の構造表現はValleyBellの読み取りと整合する。ただし`rcp3.cpp`には、読み取ったイベントをRCPコマンド意味論へ展開する共通switchやtimeline生成処理はない。

### RCP3 FC（小節リピート）
- RCPFormat.txt: p0が小節ID、p1がコマンド番号。最初のコマンド番号は0x30。RCP形式のトラック先頭相対offsetへ変換する式は `0x2e + (p1 - 0x30) * 6`。
- ValleyBell: RCP3時はbytes 2–3をmeasureID、bytes 4–5をcommand IDとして読み、上記式でoffsetを計算。RCP2のbyte offset参照とは異なる。
- S-MU2000 RCP3: 現在はFCを含む全コマンドの意味論展開を実装していないため、この参照先検証・FC連鎖・復帰処理も未実装。

### RCP3コマンドの共通意味論
ValleyBellの共通switchは、RCP3の6-byte値を読み込んだ後、RCP2と共通のコマンド処理に渡す。例として、C0..CF、D0..DF、90..98、F6..F9、FC..FEが同じ処理ループに含まれる。F6/98等の複数レコード継続データはRCP3時に全パラメータbyteを使う専用読取分岐を持つ（RCPFormat.txtもRCP2とG36で継続データの使用byte数が異なると明記）。

### RCP3 parserの現在の検査範囲
- `parse_sequence`は6-byte単位で読み、FEを見つけると成功する。
- FEの後にtrack payload内の未消費byteがあっても、`parse_tracks`は`bytes_consumed`とpayload長を比較せず、その余剰を拒否しない。余剰byteは現状無視される。
- FEがなく、6-byte境界内で終わる場合は「FEなし」、末尾が6-byte境界に一致しない場合は「6-byte record途中」として失敗する。
- `parse_track_header`はencoded_lengthが0x2e以上かつ利用可能size以内であることを検証する。
- `parse_tracks`はtrack_count分のtrackを読み、各trackのencoded_lengthで次のtrack位置へ進む。全tracks解析後にファイル末尾と一致するかの検証は行わない（後続データ/余剰データの仕様確認が必要）。
- track_count=0は18へ補正し、36超は拒否する。一方RCPFormat.txtはG36のtrack countを12hまたは24hと記述しているため、18/36以外を許容する現在の上限36との関係は追加確認が必要。

### 暫定結論
RCP3の6-byteレコードを構造として保持するところまでは実装済み。ValleyBellのようなコマンド意味論、FC参照・ループ展開、SysEx/F6 continuationの展開は未実装。RCP3対応を「パーサー完成」と表現するのは不正確で、現状は構造読取段階である。

## 2026-12-19 — RCP3 SysEx / F7継続データ比較

| 観点 | RCP2 | RCP3 / G36 |
|---|---|---|
| イベントレコード | 4 byte | 6 byte |
| F7継続レコードのデータ部 | p1/p2相当の2 byte | command byte後の全5 byte |
| ValleyBellの走査間隔 | 4 byte | 6 byte |
| ValleyBellの収集幅 | 2 byte/record | 5 byte/record |

- RCPFormat.txtは98 [RCP]と98 [G36]を区別する。RCP2はF7ごとに2 byte、G36はF7ごとに5 byteを使用する。
- G36のF6コメントも全5 parameter byteを使用する。したがって、SysExだけでなくコメント継続処理もRCP2 helperの単純流用では不十分。
- ValleyBellのGetMultiCmdDataSize/ReadMultiCmdDataはfileVer==2/3で走査間隔と収集幅を明示的に分ける。RCP3初期データは直前5 byte、F7継続データは各レコードのcommand byte後ろ5 byteを収集する。
- S-MU2000のRCP3 sequence_eventは5-byte parameter領域を保持できる一方、現在のrcp3.cpp/.hにはF7連結・SysEx template expansion・F6 G36コメント抽出がない。
- したがって現状は「生データを保持できる」段階であり、「RCP3 SysEx/F6意味論に対応済み」ではない。

### 実装上の注意
- RCP2用の2-byte continuation collectorをRCP3にそのまま使うと、各F7レコードの3 byteが失われる。
- RCP3ではp1がu16であるため、単一byteだけを参照する通常イベント処理と、F7 continuationでp2+p0(2)+p1(2)の計5 byteを扱う処理を区別する必要がある。
- F6 G36は同じ5-byte収集規則を使う。F6 RCPの2-byte文字抽出をそのまま適用してはならない。
- 仕様とValleyBellの実装は一致するが、S-MU2000に同等処理を追加する際は既存RCP2コードを盲目的にコピーせず、RCP3のデータモデルに合わせて独立に設計・テストする。


## 2026-12-19 — ライセンス観点でのコード類似性の再整理

### 確認できた参照関係
- S-MU2000 src/rcp.cpp冒頭は、RCPレイアウトについてValleyBell/MidiConvertersのRCPFormat.txtを参考にしたと明記する。
- 同ファイルにはTempo2Midの整数式、Note On velocity zeroによるノート終端、FC/FD参照処理などについて「reference converterに合わせる」旨のコメントがある。
- これらはValleyBell実装を動作比較・参照対象にしたことを示すが、コメントの存在だけでコード表現の複製やGPL派生物性は証明できない。

### 既調査の比較結果（要約）
| 比較対象 | 共通点 | 現時点で確認した相違・評価 |
|---|---|---|
| Tempo2Mid | 整数式 60000000 * 64 / denominator が一致 | テンポ変換の算術式として自然に導かれる。式だけではコードコピーの証拠にならない |
| F5 Key Signature | bit fieldの解釈が一致 | 公開フォーマット定義に基づく。単純なbit mask一致だけでは表現の複製を示さない |
| F6/F7 comment | 継続データを連結する機能が共通 | S-MUはvector、ValleyBellはbuffer helper等、管理構造が異なる |
| FC/FD reference | 小節・イベント参照の結果が近い | S-MUはindex/vector・visited set等、ValleyBellはbyte offsetと別の走査構造 |
| F8/F9 loop | ループ機能を実現 | S-MUは事前検証stack等、ValleyBellは異なるarray方式。仕様・挙動の一致とコード表現の一致を区別 |
| SysEx | テンプレート置換、F7連結、checksum生成 | helper分割・データ構造・異常値処理に差がある。checksum式の表記差は7-bit出力として算術的に等価 |
| Note Off | MIDI Note On velocity zeroを使う | MIDI表現として一般的な方式。単独では由来を示さない |

### rcm2smfとの関係
- rcm2smfのrcm_converter.js初回公開commitは2019-04-02、ValleyBellのrcp2mid.c初回公開commitは2019-05-28。公開履歴上はrcm2smfが先行する。
- ValleyBellは2020-09-21のRCPFormat.txt更新でrcm2smfを参考にした旨を記載し、2020-09-24のrcp2mid.c更新で「more exotic commands」の参考として謝意を追加した。
- この履歴はValleyBellがrcm2smfを参照したことを示す。rcm2smfがValleyBellのGPLコードから派生したことを示す証拠ではない。一方、公開履歴の先行だけでrcm2smfの完全な独立性を法的に証明することもできない。
- rcm2smfのMIT表示は同リポジトリのコードを利用する際の有力なライセンス根拠だが、MIT表示だけで第三者由来コードの不存在まで保証されるわけではない。

### 暫定評価
比較した範囲では、仕様に記載された動作、MIDI/RCPの一般的な表現、短い算術式・定数の一致が中心であり、ValleyBellのGPL実装から具体的なコード片を逐語的・構造的に複製したと立証できる箇所はまだ特定していない。未調査範囲が残るため「コピーなし」と断定しない。


## 2026-12-19 — third_party依存物とRCP referenceの性質の違い

| 観点 | third_party依存物 | RCP仕様・reference converterの参照 |
|---|---|---|
| 実態 | 外部ソース／ヘッダーをリポジトリ内へ取り込み、依存物としてビルド・利用 | 仕様や既存プログラムを参照して、別のRCP処理コードを作成・比較 |
| 出典 | README、NOTICE、個別LICENSE、版・commitで明示 | コメント、調査記録、コード履歴、具体的な差分比較で追跡 |
| ライセンス | 取り込んだ各依存物のライセンス条件・著作権表示を保持して遵守 | 仕様参照だけなら参照先実装のコードライセンスが直ちに適用されるわけではない。コードのコピー・翻案があれば別途検討 |
| コメント削除 | 個別LICENSEやNOTICEの義務を消せない | 参照・コピーの事実やライセンス義務を消せない。出典の透明性だけを損なう |

third_partyは「他者のコードを利用していることを明示し、そのライセンスに従って同梱する」管理例。RCP調査では同じ方式でValleyBellのGPLコードを同梱したと決めつけず、仕様書を参照した範囲と実装コードを参照・複製した範囲を証拠に基づいて切り分ける。

third_partyにGPLv3のASIO-GPL-3.0.txtがある点にも注意。これはライセンス文書を保存していること自体が、PortAudio本体をGPLにするわけではない。S-MU2000.md/NOTICEはASIO SDKがビルド時に別途取得される条件付き依存であると説明している。PortAudio自体のライセンスとASIO SDKのライセンスを別々に扱う。


## 2026-12-19 追加比較 — RCP3 User SysExヘッダーの末尾F7 trim

### ValleyBell/MidiConverters

初回公開commit `a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e`（2019-05-28）で追加された `rcp2mid.c` に、次の処理がすでに存在する。

- 共通のUser SysEx slot読込で、各slotのデータ長を `GetTrimmedLength(0x18, data, 0xF7, 0x01)` により求める。
- `GetTrimmedLength` は末尾からtrim対象byteを連続して除き、trimが1 byte以上発生した場合は長さを1 byte戻す。
- RCP2/RCP3のヘッダー別解析分岐の後にある共通User SysEx slot読込でこの処理を行う。RCP3側のUser SysEx領域も同じ共通処理を通る。
- 初回commitの `RCPFormat.txt` はRCP3.0 headerのUser SysEx領域をB18から配置し、18h-byteのSysEx dataはF7でpaddingすると記載する。

### S-MU2000

`src/rcp3.cpp` の `parse_header` は各0x18-byte payloadについて、lengthを0x18で初期化し、末尾がF7である間lengthを減らし、trimが発生した場合は1 byte分戻し、その長さでvectorへ格納する。結果はValleyBellの `GetTrimmedLength(..., 0xF7, 1)` と境界条件を含めて同じである。

このRCP3 parserはS-MU2000 commit `9f90290347b96f7b5c02b96127b2fd6b12ffc436`（2026-11-06）で新規ファイルとして追加された。commit diffで該当処理が初回追加時から存在することを確認した。

### rcm2smfとの違い

今回取得した `rcm_converter.js` では、RCP2/G36 header parserはUser SysEx領域をbyte sliceとして保持し、ValleyBellと同じheader時点の末尾F7 trimは確認できない。後段の `convertSysEx` はF7を見つけると処理を終了し、最後にF7を1 byte追加する。したがって出力上の終端処理は関連するが、header payloadの格納長を決めるアルゴリズムはS-MU/ValleyBellと異なる。

### 評価

- これは単なる「F7 padding」という仕様共通点ではなく、末尾F7列を後ろから除き、1 byteだけ戻すという具体的アルゴリズムの一致である。今回の調査対象では、ValleyBellとの類似の中でも優先して由来を確認すべき点。
- ただし、末尾F7 paddingを除去しつつSysEx終端を1 byte保持する処理は、仕様を実用的に扱うために独立に導きうる短い処理でもある。アルゴリズム一致のみからコードコピー、翻訳、GPL派生物該当性を確定しない。
- S-MU2000側にある「retain one terminating F7」というコメントは処理意図を説明するが、参照元を明示していない。
- ValleyBellの実装が2019年に先行し、S-MU2000の実装が2026年に追加されたことは公開Git履歴上の事実。ただし、時系列だけでは実際の参照・流用を証明しない。
- rcm2smfはMITであり、ValleyBellが参考にしたと明記している。今回確認したrcm2smfのheader処理は同じtrimアルゴリズムではないため、この点についてValleyBellとrcm2smfを同一の実装根拠として扱わない。

### 次の確認

1. S-MU2000のRCP3 parser作成時に、この具体的なtrim手順をどの資料・コード・開発メモから採用したかを示す一次資料があるか確認する。
2. RCPFormat.txtのF7 padding記述だけから「末尾F7列をtrimして1 byte残す」挙動が必然的に導けるか、仕様・実ファイル挙動を別に確認する。
3. 実G36サンプルで、slot末尾のF7 paddingがどのように現れるかを調べる。ただし実データは処理の必要性を示す資料であって、コードの出自を直接証明するものではない。
4. 法的評価は、当該アルゴリズムの短さ・機能性・表現の選択肢・開発経緯を含めて専門家確認が必要となりうる。


### 追加留保 — RCPFormat.txtは独立した公式仕様書ではない

ValleyBell/MidiConvertersの初回公開commit `a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e` では、`rcp2mid.c` と `RCPFormat.txt` が同じcommitで追加されている。今回確認した範囲でRCPFormat.txtがCOME ON MUSIC公式資料である根拠は得ていない。したがって、F7 paddingの記述は形式解析の参考資料として扱い、ValleyBell実装とは独立した公式仕様の裏付けとしては数えない。


## 2026-12-19 追加比較 — TiMidity++のUser SysEx終端処理

TiMidity++のDebian Sources版 `timidity/rcp.c`（`timidity 2.10.4-2.2`）では、User SysEx slotの24 bytesをそのまま読み込み、0x90..0x97イベント時に一時バッファへコピーしてF7を追加する。後段の `preprocess_sysex` は最初のF7で走査を終了し、出力へF7を1 byte追加する。

これはValleyBell/S-MU2000の「header読込時に末尾F7列をtrimし、1 byteを保持する」方式とは異なる段階の処理である。しかし、固定長slotのpaddingを最終SysExから除き、終端F7を1 byteにするという機能目的は別の実装方法でも達成できる。よって、S-MU2000とValleyBellのtrim-lengthアルゴリズム一致は重要な類似として維持する一方、その一致のみでコード由来や派生物を確定しない。

参照: https://sources.debian.org/src/timidity/2.10.4-2.2/timidity/rcp.c （User SysEx読込、0x90..0x97処理、`preprocess_sysex`）。TiMidity++側のライセンス本文・開発履歴・S-MU2000との参照関係は今回未調査。


## 2026-12-19 追加比較 — TiMidity++のライセンスと履歴補足

TiMidity++公式サイトはGPL配布と説明し、Debian Sources版およびGitHub公開ミラーの `timidity/rcp.c` はGPLv2-or-laterと表示している。したがって、TiMidity++は処理方式の比較資料であり、BSD版S-MU2000へ取り込む候補コードとして扱わない。

GitHub公開ミラーの履歴では、2003-10-11のRCP tempo gradation対応commit、および2003-12-24のsystem exclusive関連変更を確認した。ただし後者のdiffから、現在確認できるUser SysEx slot読込・最初のF7で終了する処理の初出時期までは確定できなかった。履歴検索だけでは当該処理の導入commitを特定できていない。

TiMidity++はheader段階の末尾F7 trimとは異なる後段処理を行う。これは同じ機能目的に別方式があることを示す補助例であり、ValleyBell/S-MU2000の具体的trimアルゴリズム一致の出典や独立性を証明しない。S-MU2000との参照関係も未確認。


## 2026-12-21 — Note Gate: code and provenance comparison

### ValleyBell reference
Source: ValleyBell/MidiConverters rcp2mid.c at af54e536, ordinary note handler around lines 915–950; helper: midi_utils.h at the same commit.

- Calls CheckRunningNotes() before handling a note.
- Computes the transposed pitch.
- Searches the running-note array for the same pitch.
- On a match, updates the existing remaining duration to current delay plus the new duration and sets the new duration to zero to suppress another Note On.
- A zero-duration note does not create a new sounding note.
- New notes are written immediately and registered in the running-note manager.

### S-MU2000 implementation
Source: S-MU2000 commit 0a4d132, src/rcp.cpp expand_note_gates().

- Uses running_note { pitch, note_off_index, end_tick } in a vector.
- Expires notes by comparing absolute end ticks against the next note tick.
- Finds an active note by pitch.
- On a match, moves the already-created Note Off event to the new end tick and suppresses the new Note On.
- Otherwise creates a note event and a corresponding Note Off event, then stable-sorts the timeline.

### Similarity and differences
| Aspect | ValleyBell | S-MU2000 |
|---|---|---|
| Active-note identity | Pitch in a running-note array; track channel held in surrounding converter state | Pitch in a per-track timeline expansion |
| Time model | Remaining-duration countdown advanced by CheckRunningNotes() | Absolute tick and end_tick |
| Note Off management | Helper emits expired Note Off during stream processing | Updates a generated Note Off event by vector index |
| Output stage | Immediate MIDI event writes | Intermediate timeline, then later encoding/merge |
| Same-pitch re-trigger | Extend existing note and suppress new Note On | Same behavior |
| Duration zero | Suppress new note | Suppress new note; if same pitch is active, its end tick is moved to current tick |

The core behavior is closely aligned and was intentionally described in the commit documentation as matching ValleyBell. The code architecture and data representation differ. No long verbatim source block or identical helper implementation was found in the compared ranges.

### Provenance evidence
The private ChatGPT transcript records that the ValleyBell note-handler range was pasted into a ChatGPT conversation. A later separate ChatGPT conversation says it implemented the reference-compatible Note Gate behavior and links commit 0a4d132. The archive does not preserve the complete generated patch or raw tool trace, and does not prove that the original GPL snippet was present in the active context of the later implementation conversation.

### Assessment
This is a high-priority provenance concern, stronger than a simple format-specification match. It establishes reference-derived behavior and a GPT-assisted implementation report after the GPL source had been shown in the broader project conversation history. It does not alone establish copying of protected code expression or a legal derivative-work conclusion. BSD-only distribution is not cleared on this evidence.


## 2026-12-21 — GPT-assisted provenance for F8/F9 and FC

The transcript conversation “s-mu2000 rcp対応2” (ID 6ad9fca1-76bc-83ec-a79f-9c567bda9b9a) records the assistant reporting that it implemented F8/F9 finite loops in commit 5ed603c and FC reference expansion in commit 3ed9ef3, citing reference/design research. The FC explanation explicitly names JMPlayer's RCP format notes and ValleyBell's converter.

The source excerpt pasted earlier from ValleyBell rcp2mid.c lines 1390–1455 does not include the FC handler at lines 1280–1390 or the F8/F9 handler body. Direct exposure of those exact handler bodies in the transcript is therefore not established.

The code remains structurally different:
- F8/F9: fixed arrays and input-cursor rewinds in ValleyBell versus a stack of counted_loop_frame records and a separate sequence-vector expansion pass in S-MU2000.
- FC: byte cursor and parentPos/measurePos in ValleyBell versus record indices, return_pc, target_index, and visited_fc in S-MU2000.

This is GPT-assisted reference-derived behavior, with moderate provenance concern. It is not evidence by itself of copied GPL-protected expression or legal derivative-work status. Note Gate remains the stronger concern because its corresponding ValleyBell note-handler code was directly pasted into a ChatGPT conversation.

## 2026-12-21 追加比較 — Note Gateの型名と状態管理

固定commit af54e53696698c2f49f205fc9ed9068f1a82306d のValleyBell midi_utils.hは typedef struct running_note を定義する。S-MU2000のNote Gate導入commit 0a4d132も関数内ローカル型を struct running_note と命名している。この型タグ名の一致は具体的なコード上の類似点として記録する。

ただし、フィールド構成は異なる。ValleyBellは midChn/note/velOff/remLen、S-MU2000は pitch/note_off_index/end_tick。ValleyBellは CheckRunningNotes と AddRunningNote でremaining-durationを逐次処理し、S-MU2000はabsolute tickとNote Off event indexをvectorで管理して最後にstable sortする。helper名・シグネチャ・長い逐語的一致は確認していない。

共通するのはactive pitchの検索、既存Note Off時刻の更新、新規Note Onの抑止という状態遷移である。running_noteは一般的な機能説明名であり、単独では保護表現の複製を示す強い根拠ではないが、単なる挙動一致より具体的な類似として来歴記録に残す。現時点でGPLコードの複製・派生物とは断定しない。

未確認点: 実装前のS-MU全履歴・他ファイルに同じ型名が存在したか、生成時に別会話のhelper名が参照可能だったかは確定していない。また、ValleyBellのrunning-note要素が保持するchannelに対し、初回S-MU構造体はchannel/portを保持しない。この点は互換性の別課題として調査する。


## 2026-12-22 追加比較 — RCP2 0x98 callerとF7 continuation収集

### ValleyBell/MidiConverters（固定commit a73c748960d57bd194fb64931ce07d2c1fa1bd01）

rcp2mid.cの0x98 caller（約962–979行）は、次の順で処理する。

1. GetMultiCmdDataSizeで後続F7 recordのデータ長を計算。
2. 必要なtxtBufferを16-byte境界に丸めてrealloc。
3. ReadMultiCmdDataでF7 recordごとのp1/p2を収集し、入力cursorを進める。
4. midiDev == 0xFFなら出力をskip。
5. ProcessRcpSysExで置換処理を行い、WriteLongEventでF0 SysExを出力。

helper本体はそれぞれ約1671行、1695行、1832行から始まる。実装前会話に貼られた840–1010行の抜粋はcallerを含むが、これらhelper本体は含まない。

### S-MU2000

- 0x98導入commit: 52591cef7debbd183a3505c790ec058896fae363（2026-10-24 21:28:04 UTC）。
- timeline処理はloop展開後のexpanded_sequenceを走査し、隣接F7 recordのp1/p2をvectorへ直接追加する。
- そのvectorを同じ処理ブロック内でinline展開する。ValleyBellのsize算出pass/read pass/dynamic buffer/common helper callに相当する構成はない。
- b9a3e37e2a100f912eaeaa7c7eafa80a6de2af2bで0x98/F6とF7 continuationをloop展開時にowner単位で保持し、1632352660a246bb4cb633b4daf970e8d0f1d7b4で孤立F7をloop展開前に除去する処理が追加された。

### 境界動作

| ケース | ValleyBell | S-MU2000 |
|---|---|---|
| 連続F7の収集 | F7 recordのp1/p2を2-byte単位でbufferへ収集 | parsed sequenceのF7 recordからp1/p2をvectorへ追加 |
| route無効 | continuation収集後にmidiDevを確認 | continuation収集後にcurrent_route_enabledを確認 |
| 初期p1/p2が7-bit外 | callerに事前拒否なし。helperはhigh-bit置換値を出力せず続行 | continuation収集前にエラー |
| 末尾F7 padding | helperが最初のF7で終了 | 末尾F7をすべてtrim後、F7を1個付加 |
| 空continuation | length 0でWriteLongEvent呼出し | SysEx eventを生成しない |
| F7のみ | length 1でWriteLongEvent呼出し | trim後空となりeventを生成しない |
| F7欠落 | 0x98 caller自身はF7を補完しない | 最後にF7を補完 |

空/終端のみのWriteLongEvent呼出しがMIDI byte列としてどう扱われるかは未確認であり、出力結果の差はまだ確定していない。また、正常な0x98 templateでF7欠落が許容されるか、実サンプルで発生するかも未確認である。

### Provenance評価

会話アーカイブには0x98 callerの処理順とhelper名・引数・出力呼出しが実装前に提示されていた。これは0x98の来歴上、具体的なGPL caller codeへの事前接触を示す。一方、GetMultiCmdDataSizeの冒頭断片（関数宣言・初期化・F7 recordを4 byte strideで走査するfor文header）は別の会話貼付出力に含まれるが、loop bodyを含む完全な関数本体は確認できない。ReadMultiCmdData / ProcessRcpSysExの関数本体も提示された記録は見つかっていない。この冒頭断片がS-MUの0x98実装commitより前か後かはtimestamp欠落により未確定。S-MUのvector/loop-expansion設計はValleyBellの二段階buffer/helper設計と異なる。現時点でhelper本体のコピー、長い逐語的一致、著作権上保護される表現の複製・翻案は確認していない。GPL派生物の法的確定にも、clean-room独立の証明にもならず、BSD-3-Clause clearanceは未解決。


### 0x98 empty continuationのwriter出力を追加確認

固定ValleyBell commit af54e53696698c2f49f205fc9ed9068f1a82306d のmidi_funcs.h WriteLongEvent（142–155行）は、event status、variable-length dataLen、dataLen byte分のdataをtrack bufferへ書く。従って0x98 callerからlength 0が渡される場合はF0 + length 0、F7だけでlength 1の場合はF0 + length 1 + F7 byteとなる。S-MUはtrim後payloadが空ならeventを生成しないため、空/F7-only continuationの差はwriter出力段階でも確認できた。

ただし、DINA.RCPで確認済みの0x98実例は13件のF7 continuation（26 byte）を持ち、末尾F7 F7を除く24 byteがpayloadである。空/F7-only境界の実例ではない。length 0時のNULL data pointerに対する0-byte memcpyのC規格上の適否は評価していない。


### GetMultiCmdDataSizeの部分的な会話提示に関する留保

会話アーカイブには別の貼付出力として、GetMultiCmdDataSizeの関数冒頭（宣言、ローカル変数、初期化、RCP2分岐、F7 recordを4 byte刻みで走査するfor文header）が含まれる。loop bodyや関数末尾は含まれない。ReadMultiCmdDataおよびProcessRcpSysExの本体は今回の全文検索では見つかっていない。この断片は0x98 caller codeの貼付より後に現れるが、個別timestampがないためS-MU 0x98実装commitとの前後関係は未確定であり、実装前のhelper接触とは断定しない。


## 2026-12-22 追加比較 — DINA.RCP実例と0x98 continuation境界

### DINA.RCPの直接走査

private-dataのDINA.RCP（137,650 bytes、blob SHA 835eb433e953c8b30fc902c27d1dda740bf5aabc）をBase64取得し、RCP2 track境界を復号して18 tracksすべてを走査した。全trackのsequenceはFE終端を持ち、file endまでtrack長が整合した。

Track 0のrecord index 993 / file offset 5430に0x98 owner record 98 5E 00 00が1件あり、後続に13件のF7 recordsが連続する。全continuationのp0は0。payloadは26 byteで、末尾2 byteがF7 F7。次のrecord index 1007 / offset 5486は95 60 00 00である。

payload先頭24 byteには0x80..0x84 tokenも内部F7もない。ValleyBellのReadMultiCmdDataは26 byteを収集し、ProcessRcpSysExは24 literal bytesの後の最初のF7でreturnする。2つ目のF7は無視され、戻り長は25 byte。S-MUは末尾F7を2 bytetrimし、24 literal bytesの後にF7を1 byte追加する。従って静的な処理追跡から導かれる論理SysEx列は両者で同じ:
F0 41 10 42 12 40 01 10 00 00 00 06 00 03 06 00 02 00 00 02 00 03 00 02 17 F7

これは実RCP入力と固定ソースから導いた期待列であり、DINA専用MIDIファイルによる実行時比較ではない。

### sample-10 artifactの対象sample

同directoryのevent dump/reference MIDIがDINA用でないことを確認した。rcp2-event-dump-info.txtおよびrcp2-reference-midi-info.txtはSelected sampleをBUTTFLY.RCPと指定し、event dumpの先頭行もBUTTFLY.RCPである。従って、当該MIDI artifactはDINAの0x98 event outputの証拠として使えない。sample-10 reportはDINAのraw command chainを記録しているが、DINA専用のreference MIDIは同directoryに存在しない。

### 実装上限・境界差

| 項目 | ValleyBell固定版 | S-MU現行版 |
|---|---|---|
| continuation byte collection | GetMultiCmdDataSize / ReadMultiCmdDataの2-pass、動的buffer | expanded sequenceからstd::vectorへ直接収集 |
| length type | cmdCount、戻り値、ProcessRcpSysExのlength/indexはUINT16 | vector sizeベース。現行parser/timeline pathに同じUINT16 byte lengthは見つからない |
| 32,768 F7 records | 65,536 byte countがUINT16で0にwrapする | 同じ16-bit wrap処理はない |
| track boundary | callerはrcpLenをhelperへ渡す。FE欠落時にfile remainderを読める余地 | track_length - header sizeをsequence parserに渡し、FE欠落を拒否 |
| actual DINA sample | 13 continuations / 26 bytes | 13 continuations / 26 bytes |

RCP2 track length decodeはValleyBell RcpTrk2MidTrkの下位2bit拡張後最大0x3FFFC。0x2C-byte track headerと0x98 owner/FE recordを引いても理論上最大65,522 continuation recordsを置けるため、32,768件のUINT16折返し境界はtrack length fieldの範囲内である。RCPFormat.txtの98 command説明に明示的なcontinuation length limitは見つからない。ただし、そのような大規模chainを含む実ファイルは未確認であり、理論境界として扱う。

またValleyBellの0x98 callerはfile-wide rcpLenをhelperへ渡す。FEのないmalformed trackの末尾で0x98が現れ、次track headerの最初のbyteがF7なら、helperがtrack boundaryを越えてF7 continuationとして読む可能性がある。S-MUはtrack-local sequence boundaryを使い、FE欠落を拒否する。正常なFEを持つDINAではこの差は発生していない。

### Provenance評価

DINA実例ではF7 terminator/padding処理の出力目的は一致するが、ValleyBellの2-pass buffer/helperとS-MUのloop-expanded vector処理は構造的に異なる。16-bit長さ制約とfile/track boundaryの違いもhelper実装固有の差である。これらはコード由来を否定する法的証明ではないが、確認した範囲でhelper本体をそのまま移植したという説明とは一致しない。実装前の0x98 caller code提示というprovenance証拠は維持し、GPLコードの直接コピー/翻案は未立証、BSD-3-Clause clearanceは未解決とする。


## 0x98 — L_WING88.RCPを含む実サンプル横断比較（2026-12-22）

13件のRCP2 raw sampleのうち、0x98を含むのはDINA（1件）とL_WING88（122件）の2件。L_WING88の全122 chainはTrack 0にあり、合計779 F7 continuation records / 1,558 payload bytes。chain長は3/4/5/7/47/133 recordsで、各1/1/117/1/1/1件。末尾F7は全chainに存在し、117件が1個、5件が2個。内部F7と0x80..0x84 tokenはなく、0xFFが3 byteある。

| 実データ条件 | ValleyBell固定版 | S-MU現行版 | 静的比較 |
|---|---|---|---|
| F7 continuationのp1/p2 | GetMultiCmdDataSize / ReadMultiCmdDataで2-pass収集 | loop展開後のsequenceからvector収集 | 122 chainすべて同じ入力byte列 |
| 末尾F7が1個 | ProcessRcpSysExがF7を出力して終了 | 末尾F7をtrim後、1個追加 | 一致 |
| 末尾F7が2個 | 最初のF7で終了し2個目は読まない | 2個ともtrimし1個再付加 | 一致 |
| 未知high-bit 0xFF | ProcessRcpSysExのdefaultでskip | 0x80..0x84以外のhigh-bitをskip | 3 byteとも一致 |
| 0x80..0x84 token in 0x98 continuation payload | 該当byteなし | 該当byteなし | 0x98 payloadでは未検証 |

L_WING88の122 chainは、raw payloadを各実装の処理規則に静的に通したbyte列が122/122で一致した。これは変換済みMIDIの実行比較ではない。DINAの1 chainも同様に論理出力が一致する（F7 F7の末尾padding）。従って実サンプルで確認した123 chainでは出力目的が一致するが、置換token/checksumの実データ検証は未確認。

L_WING88はheader track count 36、全36 trackでFEを確認。track列終端はoffset 64642で、file size 64676との差34 bytesは "RCFW Ver1.2-000 Serial:81-702634" とNUL×2のtrailer。track data外のこの末尾領域をsequenceとして走査していない。

**Provenance:** 同じ入力から同じSysEx byte列が得られることは仕様/挙動の一致を示すが、GPLの保護対象となるコード表現の複製を示さない。既存のcaller source exposureは来歴上の懸念として維持する。直接コピー/翻案は未立証、BSD-3-Clause clearanceは未解決。


## RCP2 User SysEx 0x90..0x97 — header template tokenの実サンプル照合（2026-12-22）

**Scope correction:** 直前の0x98節にある「0x80..0x84 tokenなし」は、0x98 continuation payloadに限る。RCP2 header User SysEx slotを別に走査すると、3 sampleでtoken-bearing templateが見つかった。

| Sample / slot | template（F7 paddingを省略） | 実際の呼び出し |
|---|---|---:|
| RFANKAMX / slot 1 | 41 10 42 12 83 40 80 16 81 84 F7 | 0x91 × 8 |
| SOLID_GS / slot 1 | 41 10 42 12 83 40 00 04 81 84 F7 | 0x91 × 1 |
| WINGS_55 / slot 1 | SOLID_GSと同じ | 0x91 × 213 |

各templateのdata fieldは24 bytesで、末尾14 bytesがF7 padding。13 sample全体では0x80/0x81/0x83/0x84を確認し、0x82は未検出。

### 実データで使われたtoken

- RFANKAMXの0x80はp1、0x81はp2を挿入。p1 values: 18/19/22/25/27、p2 values: 52/64。0x83でchecksumを初期化し、0x84でchecksum byteを挿入。
- SOLID_GSはp2=100の1 invocation。
- WINGS_55はp1=0、p2は0..100の一部値で213 invocations。track 1/4、MIDI channel 0/3。対象trackにE6 route変更なし。

### WINGS_55の保存済みMIDIとの照合

templateは F0 41 10 42 12 40 00 04 p2 checksum F7 に展開される。checksumは (0x100 - (0x44 + p2)) & 0x7F。p2=0x0Fなら0x2D、p2=0x64なら0x58。

RCP側の213件の0x91 eventから導いたSysEx byte列は、保存済みValleyBell MIDI（103,020 bytes、blob daafd84ad2d3674876144d92e5afed44795debfc）とrcm2smf MIDI（84,594 bytes、blob c578f799b9167d43f1698db3c37cc6b458cf636f）の双方で213/213件一致した。これは保存済みconverter outputとの実データ照合。変換ログには正確なbinary commitがなく、固定sourceから再ビルドしたruntime比較でもS-MU binary比較でもない。

### Source expression / provenance

固定ValleyBell RCPFormat.txt lines 119–131は、0x90..0x97が0x98と同じ前処理を使うこと、p1/p2、0x80..0x84の意味を明記する。User SysEx slot layoutとF7 paddingはlines 62–66。形式ノートはメーカー一次仕様書とは確認できない。repository metadataとroot LICENSEはGPL-2.0で、ファイル個別license statementは確認できない。意味論が文書化されていたことは機能情報の由来を説明するが、GPLコードの表現を複製したことやBSD-3-Clause clearanceを証明しない。

S-MU初回実装 67258717 は置換値/0x84 checksum値をchecksum accumulatorに加算しない初期形だった。d6e63feでappend_dataを導入して全出力byteをchecksumに加算、9d8b1cadでF0 prefixを追加。現行コードは置換値・checksum出力値を含めてchecksumを更新する。これはsemantics修正のcommit履歴であり、helper本文の逐語移植を示すdiffではない。

## 補助 corpus — RCP2 signatureのR36 sample 4件（2026-12-22）

R36_DATA配下の4ファイルは拡張子こそ.R36だが、RCM-PC98V2.0 signatureを持ち、RCP2と同じtrack layoutで解析できる。全4件で36 tracks、全track FE、track列終端=file sizeを確認した。

| Sample | 0x80..0x84 in User SysEx header | 0x90..0x97 calls | 評価 |
|---|---|---:|---|
| BLUEOP88.R36 | なし | 0 | tokenなし |
| EVAN88.R36 | なし | 0 | tokenなし |
| MIND55.R36 | なし | 0 | tokenなし |
| RUSTY_GS.R36 | slot 1に0x81が1個 | 0x92 × 1（slot 2） | token-bearing slot 1は未使用 |

RUSTY_GSの唯一のUser SysEx eventはTrack 0 record 13の0x92でslot index 2を選択する。0x81を含むslot index 1は呼び出されない。したがって、これは実際にtokenを展開した証拠ではない。4ファイル全体で0x82は未検出。13件の.RCP sampleで見つかった0x80/0x81/0x83/0x84の実使用例とは分けて扱う。

## 2026-12-24 — FC/FD・F7継続・SysEx・E7比較（一次資料照合）

### 比較対象

- S-MU2000: `src/rcp.cpp`（blob SHA `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`）
- ValleyBell: `rcp2mid.c`（master）
- ValleyBell: `RCPFormat.txt`（master）
- rcm2smf: `rcm_converter.js`（master）

### FC / FD

- RCPFormat.txtはRCPのFCを「前の小節を再生する」コマンドと定義し、p2p1をトラックヘッダー先頭基準のファイルオフセットとする。またFC参照先が別のFCになり得る連鎖例を明記している。FDは小節終端で、F0..FF系コマンドではp0 delayを無視する説明がある。
- ValleyBellの `rcp2mid.c` の `case 0xFC` はFC参照先のFC連鎖を追い、参照中にFCを処理した場合は親位置へ戻る。 `case 0xFD` は小節終端を記録し、親位置があれば復帰する。
- S-MU2000の `expand_fc_references` 相当処理は、FCのバイトオフセットを44-byteヘッダー基準でレコードindexへ変換し、FC連鎖、FDでの復帰、循環参照、範囲外・未整列参照を扱う。レコード数上限も設ける。
- rcm2smfの `parseRcp` 内では `EVENT.SameMeas` を参照先へ移動して展開する一方、`LoopStart/LoopEnd` は別のカウントループとして扱う。RCP2 FCと同じ意味の処理に単純置換できるとは確認できない。
- 評価：FC/FDの意味は公開RCP形式定義に記載されている。数値・オフセット計算の一致は仕様由来として扱う。S-MU2000の具体的な展開アルゴリズムがValleyBellコードの翻案に当たるかは、現時点では結論しない。rcm2smfのSameMeas実装を採用する場合も、RCP2のFC/FD意味論を保持する独自の適合層が必要。

### F7継続レコード / SysEx

- RCPFormat.txtは `0x98` のChannel Exclusiveデータが後続F7レコードで継続され、p1/p2がデータバイトとなること、`0x90..0x97` のUser SysExが同じ前処理規則を使うことを定義している。
- ValleyBellは `0x98` とUser SysExの処理で後続F7データを読み、User SysExテンプレート末尾のF7 paddingをトリムし、必要に応じて最終F7を付加する。F7単独レコードは「直前コマンドの継続」として扱う。
- rcm2smfは `TrExcl` / `ExtCmd` / `Comment` の後続F7を連結し、末尾F7をトリムする。User SysExテンプレートはヘッダーから読み込み、共通の `convertSysEx` で置換コードを展開する。
- S-MU2000はループ展開時に `0x98` / `0x99` / `0xF6` と直後のF7を一体として保持し、展開後にペイロードを収集する。孤立F7をスキップし、SysExの開始・終端を検証する。
- 評価：継続レコードの連結やF7終端は形式仕様に基づく共通要件であり、それ自体はコピーの証拠ではない。ループ展開前後の所有関係の保持、未知の高bit値、テンプレート置換コードのエラー方針は実装固有の比較対象として残す。
- 未解決：S-MU2000の `0x98` とUser SysExで、未知の高bit値をスキップする場合とエラーにする場合の差が実ファイル互換性に与える影響。F7 paddingのトリム位置・終端処理について境界値テストが必要。

### E7 Tempo Modifier（機能バグ候補）

- RCPFormat.txtはE7をTempo Modifierと定義し、p1を倍率（0x40が100%）、p2を補間時間（1..255 ticks、0は即時変更）としている。
- rcm2smfはE7のp2が0の場合は即時変更、非0の場合はgradStepsに従ってテンポ値を段階的に生成し、複数のMIDI Tempo Meta Eventを出力する。
- S-MU2000の `decode_tempo_event` はp2を `tempo_event.gradual` に格納するが、確認した `src/rcp.cpp` 全体ではこの値の参照がなく、`convert_timeline_to_seconds` は各E7イベントの `microseconds_per_quarter` をそのtick以降のテンポとして即時適用している。
- 評価：現時点でE7の段階的テンポ補間がS-MU2000に実装されていないことを確認。これはライセンス上の判断とは別の機能不具合候補として、`rcpdoc/reports/2026-12-24-rcp2-e7-gradual-tempo.md` に分離記録した。テスト・修正は未実施。

### ライセンス評価への影響

- ValleyBellをコメントで参照していること、またはRCP仕様と処理結果が一致することだけではGPLコードの複製・翻案を立証しない。
- 一方、特殊ケースの実装がValleyBellのコード表現・制御構造に由来するかは、関数全体・履歴・テストを含む追加調査が必要。
- rcm2smfのMIT実装は比較の有力な参照先だが、SameMeasとFC/FDの意味差などがあるため、単純な置換対象とはしない。


### 再現用 upstream blob SHA（2026-12-24取得）

- ValleyBell `RCPFormat.txt`: `be56c5f7953e8529ccd583d34c12ba47f6cd4ed8`
- ValleyBell `rcp2mid.c`: `09f84edd986cbb9765230d63e54af1906a79ade7`
- rcm2smf `rcm_converter.js`: `66ff9d5f378c52d641ac39d467afcf50762e3d12`
- S-MU2000 `src/rcp.cpp`: `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`

上記は取得時点のblob SHAであり、各upstreamのmasterブランチの将来の内容を固定するものではない。


## 2026-12-24 追加比較 — reference converter言及の全件棚卸しと意味論差

### 棚卸し対象

`src/rcp.cpp` のreference converter / reference handler / reference implementation / reference comparison suiteへの明示的な言及、および直近のValleyBell由来コメントを再検索した。確認した箇所は次のとおり。

| 行（調査時点） | 対象 | 仕様由来として説明できる部分 | 実装固有・未確定の部分 |
|---:|---|---|---|
| 17, 80 | RCPFormat.txtのヘッダー配置 | 固定ヘッダーのフィールド配置 | RCPFormat.txt自体がValleyBell repository内の資料である点。独立した一次仕様書の確認は未了 |
| 237, 242, 380 | F5 Music Key | RCPFormat.txtにp0のbit 0..4の意味が明記 | p0をdelayとして消費しない具体的な時間処理は実装比較が必要 |
| 348 | E7 tempo式 | BPMとscaleからテンポ値を計算する数式 | 整数式・丸め・入力範囲が仕様から一意に導けるか |
| 512 | Note Offをvelocity 0のNote Onで出力 | MIDIとして有効なNote Off表現の一つ | どの表現を選ぶかはconverter方針。rcm2smfは設定により通常のNote Offも選択可能 |
| 572, 619, 621, 662 | FC/FD | FC offset、FC chain、FD measure endはRCPFormat.txtに記載 | 参照展開の制御構造、循環防止、異常データ処理は実装固有 |
| 827 | GS parameter state初期値 | RCPFormat.txtはDD/DE/DFコマンドの意味を説明 | 6-byte状態をゼロ初期化する規則は確認した形式資料に明記なし。ValleyBell互換方針 |
| 850 | 孤立F7 continuation | F7は直前コマンドの継続と定義 | ownerのないF7をskipする方針は形式資料から一意には導けない |
| 855 | GS parameter state | DD/DE/DFの各フィールド意味は形式資料に記載 | 状態保持・初期化・SysEx出力の実装方法 |
| 918 | 0x99 external commandのF7連結 | F7 continuationの一般規則 | 0x99をMIDI出力せず、文字列として集める具体的扱い |
| 974 | 0x98未知high-bit template byte | 0x80..0x84の置換コードは形式資料に記載 | 未知コードをskipするかエラーにするか |
| 1062 | E5 Key Scan | E5がKey Scanであることは形式資料に記載 | 何のCueを生成するか、MIDI出力しないかはconverter機能 |
| 1075 | E1/E2 Bank/Program | RCPFormat.txtはE2をBank MSB / Instrumentと記載 | E1の意味、XG/GSへの割当は資料上不明瞭。converter間で差がある |
| 1422, 1425 | 同一tickのNote Off/controller順序 | MIDI tickとsource orderの一般的扱い | ValleyBell比較suiteのテストケースはこの調査では取得・再現できていない |
| 1444, 1578 | mute / dummy channel | Track headerのmute値、E6のchannel routingは形式資料に記載 | high-bit channelをdummyとして抑止する互換方針、track mute bitの具体的処理 |

この一覧はコメント位置の棚卸しであり、各コメントがコード由来を示す証拠だという意味ではない。

### E1 / E2 — converter間で出力意味論が異なる

- RCPFormat.txtはE2を「Bank MSB p2 / Instrument p1」と記載する。E1の説明は確認した該当コマンド表に見当たらない。
- ValleyBell `rcp2mid.c` はE1をXG instrumentとしてCC32=p2 + Program Change=p1、E2をGS instrumentとしてCC0=p2 + Program Change=p1へ変換する。
- rcm2smf `rcm_converter.js` はRCP E1を `BankPrgL` とし、Bank Select LSB=p2、MSB=0、Program=p1へ変換する。E2は `BankPrg` とし、Bank Select MSB=p2、LSB=0、Program=p1へ変換する。
- S-MU2000現行実装はValleyBellと同じくE1をCC32、E2をCC0へ出力する。
- 評価：E2はMSB bank selectという意味で近いが、E1はValleyBellの「XG instrument」解釈とrcm2smfの「Bank LSB」解釈が異なる。RCPFormat.txtだけではE1の意図を確定できない。rcm2smfへ置換する前に実RCP corpus、プレイヤー挙動、仕様資料を追加確認する必要がある。現時点でどちらが正しいか断定しない。

### E5 Key Scan — Cue生成の有無

- RCPFormat.txtはE5をKey Scanと記載するが、p1値ごとの操作表は同資料の確認範囲にない。
- ValleyBell `rcp2mid.c` は警告を出し、MIDIイベントを生成しない。
- S-MU2000はp0 delayを進め、MIDIイベントを生成しない。
- rcm2smfはp1値をSuspend playing / Increase play bias / track表示 / mute等の文字列へ変換し、conductor trackにText Cueを出力する。
- 評価：rcm2smfのCueはValleyBellの「MIDIイベントなし」と矛盾しない追加メタデータ機能である。S-MU2000にCueがないことをRCP仕様違反とは断定できない。p1 mappingの正当性と表示要件は別途確認する。

### GS初期値、孤立F7、未知SysEx token

- `rcp2mid.c` はGS状態6 byteをゼロ初期化する。RCPFormat.txtはDD/DE/DFの役割を説明するが、初期値を規定しているとは確認できなかった。S-MUのゼロ初期化はValleyBell互換挙動に一致するが、仕様由来とはまだ分類しない。
- F7が直前コマンドの継続であることは仕様資料にある。孤立F7をskipするのはValleyBellの互換方針で、S-MUもskipする。rcm2smfの抽出フェーズはComment/TrExcl/ExtCmd等の所有コマンドに継続を連結する。孤立F7の不正入力時の扱いは別途テストが必要。
- 0x98の未知high-bit byteについてValleyBellは警告してskip、S-MUもskipする。一方S-MUの0x90..0x97 User SysEx template処理は未知high-bit tokenでエラーにする。RCPFormat.txtが定義する0x80..0x84以外のbyteの扱いは明確でなく、コマンド間の方針差を残す。

### F0..FFコマンドのp0 delay — 前回の不具合候補を撤回（分類誤り）

- RCPFormat.txt末尾の「F0..FF」は、コマンド値が0xF0〜0xFFの範囲を指す。前回の記録では0x98/0x99/0xDD/0xDE/0xDFをこの範囲に含めてしまったが、これらはすべて0xF0未満であり、適用範囲の読み違いだった。
- S-MU2000の expand_note_key_signature_tempo_timeline は0x98/0x99/DD/DE/DFのp0をcurrent_tickへ加算する。これはF0..FFの例外規則の対象外であり、直ちに仕様不一致とはいえない。
- ValleyBell rcp2mid.cでも、これらのcaseではcmdP0Delayを明示的にゼロへ戻さず、switch後の共通処理 MTS->curDly += cmdP0Delay によりp0を加算する。0x98はSysEx、DD/DE/DFはGS parameter処理後にこの共通処理へ到達する。0x99は専用caseがコメントアウトされているが、共通のp0加算は通る。
- 一方、F0..FFに属するF5はp0をKey Signature値として使ってからdelayをゼロにする。F6 comment、F8 loop end、F9 loop start、FC repeat measure、FD measure end、FE track endも各caseでp0をゼロにする。F7 continuationは単独caseではdelayをゼロにせず共通処理へ到達するが、仕様上の「F0..FF delay ignored」との関係、および孤立F7の異常データ時の扱いは別途確認対象とする。
- 評価：0x98/0x99/DD/DE/DFのp0加算はValleyBellとも一致し、今回の不具合候補としては成立しない。旧レポートは誤検出として訂正し、ソース変更は行わない。F7のp0境界は独立した未解決事項として残す。

#### F7 continuation p0の境界確認

- RCPFormat.txtはF7を「previous commandのcontinuation」と定義し、F0..FFのp0 delayは無視すると記載する。したがってF7自身のp0は時間進行に使わない解釈が自然。
- ValleyBellのGetMultiCmdDataSize/ReadMultiCmdDataは0x98/0x99/F6に続くF7レコードを走査し、F7のp1/p2（RCP2では2 byte）だけをペイロードへ取り込む。所有コマンドに消費されたF7は外側のイベントloopに戻らず、p0は加算されない。
- ただし孤立F7が外側loopに残ると、case 0xF7はwarningのみでcmdP0Delayをゼロにせず、共通処理 MTS->curDly += cmdP0Delay に到達する。これは仕様のp0無視と食い違うValleyBell側のmalformed-input edge behaviorと考えられる。
- S-MU2000はループ展開時にowner付きF7を0x98/0x99/F6と一体に保持し、timeline段階でp1/p2だけを使う。ownerのないF7は展開段階で破棄するため、孤立F7のp0は時間進行に影響しない。
- rcm2smfはRCP2 4-byte eventのF7を抽出時に[command, p1, p2]へ変換し、owner付きF7は連結する。孤立F7はwrong eventとしてthrowまたはignoreし、p0を時間へ反映しない。
- 評価：正常なowner付きF7では3実装とも継続データのp0を使わない。孤立F7についてはValleyBellのみp0が加算され得るが、これは不正/孤立継続の警告経路に限られる。S-MUがValleyBellと異なるのは仕様準拠寄りの異常データ処理であり、S-MUの不具合とは判定しない。

### E7補足 — ValleyBellも補間を実装していない

- RCPFormat.txtはE7 p2=1..255をp2 ticksにわたる補間と定義する。
- ValleyBell `rcp2mid.c` はp2非0時にGradual Tempo Changeのwarningを出すが、Tempo2Midで算出した単一のtempo meta eventを出力する。
- rcm2smfはgradStepsに従い複数のtempo meta eventを生成する。
- S-MU2000も現状はgradual値を保持するだけで後段から参照せず、即時変更となる。
- よってE7補間未実装はS-MUとValleyBellに共通する不足であり、S-MUがValleyBell固有の補間コードを移植したことを示すものではない。形式上の不具合候補としては従前どおり別レポートで管理する。

### 同一tick優先順位コメントの留保

S-MU2000の `expand_gate_notes` はtick順のstable_sortを行い、同一tick内は元のtimeline順を維持する。コメントはValleyBellの比較suiteが同じケースを検証すると述べるが、そのsuite自体・fixture・実行結果は今回取得していない。従って「比較suiteで検証済み」という根拠は現段階で再現できず、ライセンス評価・機能正当性の確定証拠として使わない。テストの所在とケースを次回調査する。

### ライセンス評価

今回の新しい比較で、E1/E2やE5など、同じRCP commandに対するconverter固有の判断が複数確認できた。仕様上の定数・フィールド意味と、converterが選んだMIDI出力やCue表現を区別する必要がある。コード表現の直接コピー・翻案は今回も立証していない。GPL-2.0疑義は継続、BSD-3-Clause clearanceは未解決とする。


## 2026-12-24 — C0..CF / DC メーカー固有SysExの由来比較

### 履歴上の参照関係
- rcm2smf初期公開版（2019-04-02、commit `a6cda2e0fb8b808fd1d4656733c6b5aea481697`）には、DX7/TX/FB-01/TX81Z/DX7-2/TX802のC0..CF系およびMKS-7のDCコマンドからSysExを生成するcase群が既に存在する。
- ValleyBellの2020-09-21 commit `6886ec17b9586d477d86737a77ad133add967dad` で同種のコマンド処理が `rcp2mid.c` に追加された。同commitのRCPFormat.txtはrcm2smf等のソースを参考にしたと明記し、2020-09-24 commit `87187f615cb18a66bb7cba0cf95e247a621da197` でrcp2mid.cにもrcm2smfへの謝意が追加された。
- このため、ValleyBellがこのコマンド群の実装・仕様整理にrcm2smfを参照したという関係は、作者自身の記述により確認できる。

### コード比較の評価
- 両実装には同じコマンドIDと、Yamaha ID 0x43 / Roland ID 0x41 / 各機種サブコマンドの対応がある。
- ただし、rcm2smf初期版は固定MIDI channelを含むbyte列を出力する一方、ValleyBellは現在のchannelを動的に組み立てる。FB-01 Pなどにはparameter packingの差もある。
- したがって、共通のコマンド一覧・機器プロトコルを参照したことと、コード表現の複製・翻案を区別する。作者の「reference」コメントは参照関係の証拠だが、コードコピーの証明ではない。

### S-MU2000
- 対象 `src/rcp.cpp`（blob SHA `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`）には、今回確認した範囲でC0..CF/DCのメーカー固有SysEx生成caseは存在しない。
- よって本比較項目からS-MUへのGPLコード移植を推認しない。ライセンス疑義全体は未解決であり、直接コピー・翻案は引き続き未立証とする。


## 2026-12-24 — GS state / User SysEx template / Yamaha D0..D3

### GS state (DD/DE/DF)
- ValleyBell rcp2mid.cはトラックごとに6-byte `gsParams` をゼロ初期化し、DDでaddress high/mid、DFでdevice/model、DEでaddress low/parameterをセットしてRoland DT1 SysExを生成する。
- S-MU2000は4 scalar state（device/model/address high/low）をゼロ初期化し、DD/DF/DEで同等の状態遷移とSysExを生成する。checksumはValleyBellの `(0x100 - sum) & 0x7f` とS-MUの `(0x80 - (sum & 0x7f)) & 0x7f` で、7-bit modulo上は等価。
- S-MUのソースコメントには `reference rcp2mid.c` と `matching the reference converter` が明記されている。ValleyBell実装を参照したことの直接的な根拠として扱う。ただし、データ構造は配列からscalarへ簡略化されており、仕様上必然のSysEx byte列やchecksum一致だけではコード複製を証明しない。

### User SysEx token substitution
- ValleyBell `ProcessRcpSysEx` とS-MUのUser SysEx処理は、0x80=p1、0x81=p2、0x82=current MIDI channel、0x83=checksum reset、0x84=checksum insert、0xF7=endという同じtoken mapを実装する。
- S-MUは未知high-bit tokenをerrorとして拒否する一方、ValleyBellはwarning後にtokenをskipして処理を継続する。S-MUはF7がなければ終端を追加する。
- rcm2smf初期版も同じ8 User SysEx slotとtoken処理を持つ。tokenの意味はRCP format / Roland checksum仕様に拘束されるため、動作一致をそのままコードコピーとは評価しない。
- 重要な点として、S-MU自身がValleyBell rcp2mid.cをreferenceとするコメントを残している。これは参照元の明示であり、単なる類似より強い証拠。ただしGPL対象表現の複製・翻案の範囲は別途コード履歴・差分で評価する必要がある。

### Yamaha D0..D3 mismatch (functional issue)
- RCPFormat.txtはD0..D3をYamaha SysEx state/parameter commandsとして定義する。ValleyBellとrcm2smfはdevice/base stateを保持してSysExを出力する。
- S-MUの `decode_midi_channel_event` はD0/D2/D3をPitch Bend/Control Change/Program Changeとして扱い、D1はそのdispatch listにない。
- これはRCP2 command semanticsとの明確な不一致候補。実RCP corpusでの発生確認は未実施。詳細は `rcpdoc/reports/2026-12-24-rcp2-yamaha-d0-d3-sysex.md` に分離記録し、ライセンス疑義とは混同しない。

### License assessment
- GS/User SysExについてValleyBell参照の明示コメントが確認されたため、S-MUが少なくともこの処理領域でValleyBellを参照した事実は確認済み。
- ただし、現時点でGPL-2.0コードの直接コピー・翻案が法的に成立するか、その範囲や著作権上の扱いは断定しない。GPL疑義は継続、BSD-3-Clause clearanceも未解決。

### D0..D3 — Yamaha command / legacy alias collision (2026-12-24 follow-up)

The initial S-MU RCP2 parser commit's `src/verify.cpp` explicitly describes D0/D2/D3 as "documented legacy aliases" for Pitch Bend, Control Change, and Program Change, and tests all three decoder mappings plus timeline expansion. The initial `tests/verify.txt` records the alias test as passing. This means the S-MU mapping was deliberate and regression-tested from the first public parser commit, not merely an accidental missing Yamaha handler.

The source of the claimed legacy documentation has not yet been located. By contrast, ValleyBell's RCPFormat.txt defines the same D0..D3 values as Yamaha SysEx state/data commands, and ValleyBell/rcm2smf implement that interpretation. The byte values therefore represent an unresolved dialect/extension collision. No reliable discriminator in the S-MU parser path has been identified. Do not call this a confirmed RCP2 bug or change the mapping until the legacy dialect/source and representative files are identified. No real fixture was run in this investigation.


### D0/D2/D3 legacy alias — external-source search qualification

The initial S-MU test comment calls D0/D2/D3 “documented legacy aliases,” and the initial commit tests both decoding and timeline expansion. A follow-up search did not locate the underlying legacy document or an independent implementation using the same three mappings. This is only a bounded negative search result, not proof that the documentation does not exist.

Do not confuse the RCP record command IDs with raw MIDI status bytes. MIDI 1.0 uses Dn for Channel Pressure, En for Pitch Bend, Bn for Control Change, and Cn for Program Change (MIDI Association: https://midi.org/summary-of-midi-1-0-messages). S-MU passes D0/D2/D3 as RCP command IDs into its decoder; the decoder maps them to MIDI event kinds. The MIDI status-byte table is therefore not an independent specification for these RCP aliases.

The inspected ValleyBell RCPFormat revision instead defines D0..D3 as Yamaha state/data commands (fixed revision: https://github.com/ValleyBell/MidiConverters/commit/6886ec17b9586d477d86737a77ad133add967dad). Classification remains an unresolved dialect/extension collision. Preserve the existing alias behavior pending identification of the legacy source and representative files; do not infer a confirmed bug or a GPL provenance issue from this semantic discrepancy.


### Independent TiMidity++ RCP reader and header discriminator

TiMidity++ 2.10.4-2.2 and 2.14.0-8 also interpret D0..D3 as Yamaha-related RCP commands, independently of ValleyBell. However, TiMidity++ uses D1 for Yamaha parameter and D2 for device/model, while the inspected ValleyBell RCPFormat/rcp2mid implementation uses D1 for device/model and D2 for address/parameter. The broad Yamaha classification is corroborated; exact D1/D2 semantics vary between implementations. Neither reader maps D0/D2/D3 to the S-MU legacy MIDI aliases.

TiMidity++ identifies the RCP-PC98 V2.0 signature as RCP or R36, then distinguishes the extension and reads 18/36 tracks while sharing the same RCP command-processing path. Its RCP3 signature is a separate format branch. No evidence from this reader indicates that RCP-vs-R36 or track count selects the S-MU alias interpretation.

The existing LOG records a static scan of 13 real RCP samples with no D0..D3 command records, plus four R36 files sharing the RCP-PC98 V2.0 signature/layout. This is limited corpus evidence, not proof of absence and not a runtime parser/player test. The alias source remains unresolved; do not change the mapping without a primary legacy source or a known-good authentic sample.

Sources: https://sources.debian.org/src/timidity/2.10.4-2.2/timidity/rcp.c/ ; https://sources.debian.org/src/timidity/2.14.0-8/timidity/rcp.c/


### TiMidity++ earliest available mirror snapshot (2026-12-24)

The earliest timidity/rcp.c path commit available in the inspected geofft/timidity GitHub mirror is the root commit 49a79b4f06003ae385d8880e37701e5fee748782, dated 2002-10-09. Its initial file already contains the YamahaBase / YamahaPara / YamahaDevice / XGPara command names and D0..D3 Yamaha state/SysEx handling. The file header carries a 1999-2002 copyright range.

This establishes that the Yamaha-family interpretation was present in that mirror's earliest available snapshot, well before ValleyBell's 2020 implementation. It does not date the original introduction of those lines: the commit is a root import, not necessarily the upstream project's first commit, and the copyright range is not line-level provenance. In that same snapshot TiMidity++ already assigns D1=Yamaha parameter and D2=Yamaha device, unlike ValleyBell's D1=device / D2=address-parameter mapping. The D1/D2 disagreement is therefore not a recent TiMidity++ change.

Source: https://github.com/geofft/timidity/commit/49a79b4f06003ae385d8880e37701e5fee748782


### MDPlayer initial RCP implementation (2017-08-11)

The initial RCP driver commit in `kuma4649/MDPlayer` is `7a0c6d39db966ff90f662098ddc17baa45bb555e` (2017-08-11). It adds `MDPlayer/MDPlayer/Driver/RCP.cs`; that initial file already registers D0=YAMAHABase, D1=YAMAHADev, D2=YAMAHAAddrPara, and D3=YAMAHAXGAddrPara, with corresponding special-event handlers. The D1=Device / D2=Address-Parameter ordering matches the inspected ValleyBell RCPFormat/rcp2mid mapping, and differs from TiMidity++ 2.10.4/2.14.0.

This is an implementation predating ValleyBell's 2020 public commit, so the mapping is not unique to ValleyBell's later public implementation. However, MDPlayer's README does not identify a specific RCP parser reference in the inspected source list; its exact source lineage remains unknown. The repository root LICENSE is GPLv2, but that fact plus command-semantic similarity does not prove code copying by S-MU or establish that these handlers are derived from MDPlayer.

Sources: https://github.com/kuma4649/MDPlayer/commit/7a0c6d39db966ff90f662098ddc17baa45bb555e ; https://raw.githubusercontent.com/kuma4649/MDPlayer/7a0c6d39db966ff90f662098ddc17baa45bb555e/MDPlayer/MDPlayer/Driver/RCP.cs ; https://github.com/kuma4649/MDPlayer/blob/master/LICENSE.txt ; https://github.com/kuma4649/MDPlayer/blob/master/README.md

## 公開ライセンス判断に関する追加比較（2026-12-24）

### ライセンスの現状
- S-MUルートLICENSE: BSD 3-Clause。
- ValleyBell/MidiConverters固定版LICENSE: GNU GPL Version 2, June 1991（GPL-2.0-onlyとして保守的に扱う）。
- rcm2smf初期公開版LICENSE: MIT License、Copyright (c) 2019 shingo45endo。

### コード表現の簡易比較結果
- S-MU `src/rcp.cpp` とValleyBell `rcp2mid.c` を静的比較。空白正規化後、15文字を超える完全一致コード行は0件だった。
- この検査は逐語的な同一行の検出に限る。識別子変更、CからC++への翻訳、制御構造の変更、アルゴリズムの表現上の類似、短い共通断片を評価しない。したがって「コピーなし」の証明には使えない。
- GS state: ValleyBellは6-byte配列`gsParams[6]`、S-MUは4個のscalar stateを使う。状態遷移・DT1生成の目的は一致するが、データ構造と出力構築は異なる。
- User SysEx: 両者は0x80/81/82/83/84/F7のtoken semanticsを扱う。S-MUはC++分岐・vector/lambda、ValleyBellは`ProcessRcpSysEx`のC実装であり、確認した範囲で同一コード表現は見つからない。rcm2smf初期MIT版にも同種token処理が存在する。
- F5 bit mapping、Tempo2Mid整数式、Note On velocity 0によるNote Offは、形式定義・数学的計算・一般的MIDI表現で説明できるため、単独ではGPLコード流用の根拠にしない。
- FC/FD、GS状態、E1/E2、dummy channel等はValleyBellの動作を参照したコメントがあるため、仕様だけでは決まらない動作一致の由来をさらに切り分ける必要がある。

### 公開判断
**現段階ではBSD-3-Clause単独のまま公開可とは承認せず、保留とする。** ただし、GPLコードの逐語コピーを確認したわけではなく、GPL違反が確定したという意味でもない。動作参照の事実と、著作権保護されるコード表現の複製・翻案の有無を分けて最終確認する。

rcm2smfのMITコードを実際に移植する場合は、ValleyBell版の疑義コードを残したままMIT表記を足すのではなく、疑義部分を除去したうえでrcm2smfのMITソースから直接採用し、MIT著作権・許諾表示を保持する。既存のBSDルートLICENSEはプロジェクト全体のライセンス表示として維持し、第三者MIT部分を別途明示する。


## 2026-12-24 — 追加コード比較（F5 / E7 / FC / GS / E1-E2）

比較対象を固定して再取得した。

- S-MU src/rcp.cpp blob: eefbb927f86cbfecabaeb4edd7e6aa30fae90dce
- ValleyBell rcp2mid.c: commit 6886ec17b9586d477d86737a77ad133add967dad（GPL Version 2）
- rcm2smf rcm_converter.js: commit a6cda2e0fb8b808fd1d4656733c6b5aea481697（MIT）

### F5 Music Key — 置換優先度を下げる

- S-MU decode_key_signature_event（約226行）はp0のbit 0..2を符号付き調号数、bit 3をflat/sharp、bit 4をminorとして解釈し、p0を時間進行に使わない。
- ValleyBell RcpKeySig2Midも同じbit配置をSMF Key Signatureへ変換し、F5 handlerでp0をキー情報として扱う。
- rcm2smf case 0xf5も同じキー署名イベントを生成し、stepを0にする。
- 三者の結果・仕様上の意味は一致するが、RCPのコマンド値とSMF Key Signatureの対応規則で説明可能な単純な変換であり、S-MUのコード構造に特有の一致は確認できない。
- 判定：仕様・形式由来の可能性が高い。GPL由来の表現を示す証拠は未確認。F5をMITコードへ置換する必要性は現時点で低い。根拠資料の確認前に出典コメントを消さない。

### E7 Tempo — 置換優先度を下げる

- S-MU rcp2_tempo_us_per_quarter（約330行）は 60,000,000 * 64 / (BPM * scale) を整数除算し、端数を切り捨てる。
- ValleyBell Tempo2Midは同じ整数式 60000000U * 64U / (bpm * scale) を使用する。
- rcm2smf E7 handlerは同じ比率を浮動小数点式で計算し、SMF出力時に整数化する。
- 式の一致は明確だが、単位変換・整数丸めの算術式であり、式そのものだけで保護され得るコード表現の複製とはいえない。
- 判定：数学的・仕様的な計算規則の一致。GPL由来のコード表現を示す証拠は未確認。E7をMITコードへ置換する必要性は低い。

### FC / FD — 直接移植を示す構造的一致は未確認

- S-MU expand_fc_repeats（約580行）はtrack先頭からのbyte offsetを44-byte header分補正してrecord indexへ変換し、pc / return_pc / target_index / visited_fcで参照列を展開する。循環検出・範囲検査・100万record上限を持つ。
- ValleyBell RCP2 FC処理はmeasure IDとrepeat offsetを照合し、measurePos[] / parentPos / repMeasureで入力位置を巻き戻し、FDで親位置へ戻す。
- rcm2smf extractEventsはFC offsetからevent indexを計算し、F8/F9は別のstack方式で展開する。
- S-MUはtarget-tail FC連鎖を特別扱いし、参照範囲内のFDをreturn pointとして扱う。ValleyBellにもFC/FDで戻る動作はあるが、制御構造・状態変数・検証方法は異なる。
- 判定：挙動の参考・形式上の共通処理は明らかだが、コード表現の移植を示す構造的一致は未確認。追加調査は継続するが、ただちにMIT実装へ置換する根拠はない。

### GS DD/DE/DF — 処理結果は近いが、実装構造は異なる

- ValleyBellは6-byteのgsParams[6]を使用し、DFでdevice/model、DDでbase address、DEでparameter dataを更新し、DE時にaddress 2 byte + data 2 byteを合算してRoland checksumを作る。
- S-MUは4個のscalar（device/model/address high/address low）で状態を保持し、DEのp1/p2を直接SysExへ追加する。checksumは (0x80 - ((addressHigh + addressLow + p1 + p2) & 0x7f)) & 0x7f。
- 生成するDT1のbyte列はRoland ID、device/model、command 0x12、address、data、checksum、F7という同じプロトコル構造。ValleyBellの6-byte状態とS-MUの4 scalarは必要情報を分割して保持している。
- rcm2smfはRoland stateをrolDev / rolBaseの2配列で保持し、DE相当イベント時にplaceholder付きbyte列を作って共通SysEx置換処理へ渡す。初期値も未設定時にdefault settings/0x00を適用する方式で、ValleyBellの静的ゼロ初期化とは異なる。
- S-MUの「6 GS parameter bytesをzero初期化するreference」コメントはValleyBellの挙動を参考にした事実を示す。しかし、データ構造・checksum実装・SysEx組み立て表現は異なる。
- 判定：ValleyBellの挙動を参考にしたことは確認できる。コード表現の複製・翻案は未立証。出典コメントは保持し、仕様根拠とコード出自を分けて記録する。

### E1/E2 Bank/Program — rcm2smfと同じ変換規則

- S-MU E1はCC32（Bank Select LSB）=p2、Program Change=p1。E2はCC0（Bank Select MSB）=p2、Program Change=p1。
- rcm2smf case 0xe1/0xe2はE1をCC32、E2をCC0にしてProgram Changeを続けて出力する。同じ意味・出力順である。
- ValleyBellの確認できた箇所ではE2をCC0+p1のProgram Changeとして処理する。今回の抜粋ではE1のXG処理の完全な対応箇所を確定できていない。
- 判定：S-MUとrcm2smfの一致はBank Select/Program Changeの規則として説明可能。rcm2smf由来の表現を示す構造的一致は未確認。ValleyBell側のE1全体を追加確認する。

### 総合評価の更新

- F5とE7は明示的な参照コメントがあるが、今回の比較でコード表現の一致を示す証拠は見つからず、置換優先度を下げる。
- FC/FDとGS stateは明示的な参照があり、今後も確認対象に残す。ただし実装構造の差があり、GPL由来と断定しない。
- rcm2smfとの一致はMITコードを取り込んだ証拠ではない。現段階でMIT LICENSE追加は不要。
- いずれの比較も固定した公開ソースの静的比較であり、非逐語的な翻案の有無を完全に証明するものではない。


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



## RCPFormat.txt — SysEx token規則の確認（fixed ValleyBell commit）

固定commit 6886ec17b9586d477d86737a77ad133add967dadのRCPFormat.txtを取得し、117〜129行を確認した。
- 90..97 User SysExは98 commandと同じ前処理を受けると明記。
- 98 [RCP]はp1/p2をデータパラメータとして使い、後続F7 recordで継続すると説明。
- 特殊tokenとして80=p1、81=p2、82=current MIDI channel、83=Roland checksum初期化、84=Roland checksum挿入を列挙。
- 同文書の170行付近にはDD/DE/DFのRoland Base Address / Parameter / Deviceと、生成するDT1構造も記載。

この資料は、S-MUとValleyBell/rcm2smfで共通するSysEx token処理が、RCP形式の規則として明文化されていることを示す。したがってtoken値・置換意味・checksum動作の一致は、GPLコード表現のコピーではなく、フォーマット仕様に従った実装で説明できる可能性が高まった。ただし、S-MUが実装時に実際にどの資料を参照したかの履歴証拠とは別であり、RCPFormat.txt自体の文章をS-MUコードへコピーしたという意味でもない。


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
