# RCP実装 修正箇所案（提案・未適用）

この文書は、`feature/rcp2-parser-skeleton` の `src/rcp.cpp` とライセンス調査記録を対象に、今後の修正候補と具体的な文案を整理したものです。

**この文書を追加した時点では、ソースコードおよびルートLICENSEは変更していません。** コメントの書き換えだけでコードの出自やライセンス上の問題が解消するわけではありません。実際の処理を変更する前に、仕様・テスト・参照実装との比較を行ってください。

## 1. 先に結論

1. 現在のルート `LICENSE`（BSD 3-Clause）は、調査が終わるまで変更しない。
2. rcm2smfのMITライセンス文を、コードを採用していない段階でルートLICENSEへ混ぜない。
3. `src/rcp.cpp` のValleyBell参照コメントは、削除して出典を隠すのではなく、仕様由来・一般的なMIDI仕様・実装挙動の参照を区別して整理する。
4. ValleyBellの実装挙動を根拠にしている処理は、rcm2smfおよびRCP仕様資料と機能単位で照合する。必要なら、仕様とテストケースから独立に再設計・再実装する。
5. rcm2smfのコードを実際にコピーまたは翻案して採用する場合は、採用範囲を特定し、その範囲にMITの著作権表示と許諾表示を保持する。

## 2. `src/rcp.cpp` の修正候補

行番号は調査時点のファイルに基づくため、修正時には最新の行番号を再確認すること。

| 現在の行 | 対象 | 提案 |
|---:|---|---|
| 17 | RCPFormat.txtを参考にした旨 | **維持・明確化**。仕様資料を参照した事実として残す。ValleyBellのプログラムコードを参照したという意味ではないことを明確にする。 |
| 80 | Header v2のオフセット表 | **維持**。仕様資料に基づくフィールド配置の説明として記載する。 |
| 97 | F7をpaddingとして扱う説明 | **要照合**。RCPFormat.txtの記述と実ファイルのテストで確認し、仕様上の根拠が取れた場合は仕様説明にする。 |
| 237, 242, 380 | F5キー署名イベントの意味・p0の扱い | **優先調査**。ValleyBellの「reference converter」依存を明示している。rcm2smfと仕様資料で値のビット配置・時間進行を確認し、根拠を仕様またはテストに置き換えられるか判断する。 |
| 348 | Tempo2Midと同じ整数式 | **優先調査**。式の数学的な導出と入力単位を確認する。式が仕様から一意に導けるなら、コメントは導出を説明するものに変更する。式の一致だけでコピーとは判断しない。 |
| 512 | Note Offをvelocity 0のNote Onで出力 | **一般仕様として整理可能**。MIDI上の表現として妥当か確認し、参照コンバーターへの言及をMIDIメッセージ仕様の説明に変更する。 |
| 619 | FC参照範囲内のFDの扱い | **優先調査**。ループ／参照範囲の意味を仕様・rcm2smf・テストで照合する。 |
| 827 | GSパラメータ6 byteの初期値 | **優先調査**。初期値ゼロがRCP/GS仕様、ファイル形式、または特定実装の互換動作のどれに由来するか確認する。 |
| 850, 855, 918 | 継続レコード、GS状態、F7レコード連結 | **優先調査**。参照コンバーター固有の処理なのか、フォーマット上の規則なのかを切り分ける。 |
| 1062 | E5 Key Scan | **優先調査**。コマンドの意味と変換動作の仕様根拠を確認する。 |
| 1075 | E1によるXG instrument選択 | **優先調査**。RCPコマンド仕様とXGのMIDI表現を照合し、独立した変換規則として説明できるか確認する。 |
| 1578 | ダミーチャンネルの除外 | **要照合**。RCPのトラック属性の意味と、除外条件が仕様上必須か、特定コンバーター互換かを確認する。 |

### 2.1 コメントの文案

以下は、該当する仕様・テストで内容を確認できた場合に限って採用する案です。未確認の段階で参照元名だけを削除しないでください。

**17行目（フォーマット資料）**

現在：
```cpp
// レイアウトは ValleyBell/MidiConverters の RCPFormat.txt を参考にした。
```

変更案：
```cpp
// RCP2の固定ヘッダー配置は、公開されているRCPFormat.txtの
// Header v2 [RCP] フィールド定義に基づいて解析する。
// ここで参照しているのはファイル形式の定義であり、変換処理の実装コードではない。
```

**348行目（テンポ計算）**

現在：
```cpp
// Match ValleyBell/MidiConverters' Tempo2Mid integer formula without rounding:
// 60,000,000 * 64 / (BPM * scale). Use u64 for the numerator.
```

変更案（式の仕様上の導出を確認した後）：
```cpp
// RCP2のBPMとテンポ倍率から、四分音符あたりのマイクロ秒を整数演算で求める。
// 分子の中間計算でオーバーフローしないよう64 bit整数を使用する。
```

**512行目（ノート終了）**

現在：
```cpp
// Match the reference converter: note termination is Note On with velocity zero.
```

変更案（出力仕様を確認した後）：
```cpp
// MIDIのノート終了イベントを、velocity 0 の Note On メッセージとして出力する。
```

**F5・FC・GS・SysEx等のコメント**

これらは、処理の意味と例外条件が仕様・テストで確認できるまでは、単純なコメント置換を行わないことを推奨する。確認後は、たとえば次のように「何を処理するか」と「根拠」を分ける。

```cpp
// RCP2の [確認済みのコマンド／フィールド名] を解析する。
// [仕様資料の節・テストケース] で確認した規則に従い、[具体的な動作] を行う。
```

## 3. MITライセンス表記の追加案

### 3.1 rcm2smfを参考資料として読むだけの場合

rcm2smfのコードを複製・翻案していないなら、MITライセンス文をS-MU2000のライセンスとして追加する必要があるとは限らない。参考資料としてのURLと調査内容を記録し、S-MU2000全体のBSD 3-Clause表示は維持する。

### 3.2 rcm2smfのコードを実際に採用する場合

採用するファイル・関数・コード範囲を特定したうえで、たとえば `third_party/rcm2smf/LICENSE` または `THIRD_PARTY_NOTICES.md` に、上流のMIT LICENSE全文と著作権表示を保持する。上流の著作権表示は原文を確認して転記し、推測で著作権者名や年を作らない。

NOTICEの説明文案：

```text
## rcm2smf

The files or portions identified below are derived from or include code
from rcm2smf (https://github.com/shingo45endo/rcm2smf).

License: MIT License.
The applicable upstream copyright notice and complete MIT permission
notice are preserved in the accompanying LICENSE file.

Included files / portions:
- [実際に採用したファイル名・関数・範囲を記入]

Modifications:
- [S-MU2000側で行った変更を記入]
```

このNOTICE案は、実際にコードを採用した場合だけ使用する。コードを参考に独自実装しただけなら「derived from or include code」とは記載しない。

## 4. ライセンス文書・調査記録の修正候補

| ファイル | 修正案 |
|---|---|
| `LICENSE` | 調査完了前にBSD 3-Clauseを削除・GPLへ変更しない。実際の採用コードと配布条件が確定してから判断する。 |
| `rcpdoc/license/README.md` | 調査目的・確認済み事実・暫定評価を維持し、今回の修正候補文書へのリンクを追加する。 |
| `rcpdoc/license/SOURCES.md`（新設候補） | 参照した仕様・実装・ライセンス・確認したcommit/blob SHAを記録する。 |
| `rcpdoc/license/COMPARISON.md`（新設候補） | ヘッダー、イベント、テンポ、ループ、SysEx、GS/XG処理ごとに比較結果を記録する。 |
| `THIRD_PARTY_NOTICES.md`（採用時のみ） | 実際に取り込んだ第三者コードのライセンス表示を記載する。 |

## 5. 推奨する作業順

1. `src/rcp.cpp` のValleyBell参照コメントがある処理を、機能単位で一覧化する。
2. 各処理についてRCPFormat.txt、rcm2smf、既存テストの挙動を比較し、根拠を記録する。
3. 仕様由来・一般的なMIDI仕様に基づくと確認できたコメントから、上記文案へ整理する。
4. 参照コンバーター固有の挙動に依存している箇所は、必要に応じて仕様とテストケースから独立に再設計する。単にコメントや変数名を変えるだけにしない。
5. 変更後に既存テストと追加した境界値・互換性テストを実行する。
6. rcm2smfのコードを実際に採用した場合に限り、採用範囲とMIT表示を追加する。
7. 最後に、BSD 3-Clauseを維持できるか、個別ライセンス併記が必要かを、確定した出典・コード範囲に基づいて再評価する。

## 6. この提案段階での扱い

- **確認済み：** `src/rcp.cpp` にValleyBellの仕様資料・参照コンバーターの挙動を明示するコメントが複数存在する。
- **未確認：** それらの処理がValleyBellの具体的なコード表現を複製・翻案したものかどうか。
- **未実施：** ソースコードの置換、MITコードの取り込み、ルートLICENSEの変更。
- **判断保留：** BSD 3-Clauseを維持できるか、GPL由来のコードが含まれるかという最終的な法的評価。

この文書は修正作業の提案であり、ライセンス適合性についての法的意見ではない。


## 7. 方針変更 — ValleyBell参照箇所をrcm2smfベースへ置き換える

### 目的

従来の「ValleyBellの実装を参考にしつつ独自実装と説明できるか調べる」方針から、**ValleyBellの変換実装の挙動を根拠にしている処理を優先的に見直し、rcm2smfのMITライセンスの実装を基準に置き換える**方針へ変更する。

ただし、参照コメントだけをrcm2smfへ書き換えることはしない。対象処理の実装を実際に置き換えるか、仕様から独立に再設計し、動作テストで同等性を確認する。

### 重要な前提

- rcm2smfの `LICENSE` はMITで、確認した著作権表示は `Copyright (c) 2019-2026 shingo45endo`。
- ValleyBellの `rcp2mid.c` 冒頭は、rcm2smfを「more exotic commands」の参考として謝辞に挙げている。
- この謝辞はrcm2smfがMITであることの確認にはなるが、rcm2smf内の全コードの独立した出自を証明するものではない。置換に使う関数・コード範囲について、rcm2smf自身の履歴・ライセンス・出典を確認する。
- rcm2smfコードを実際に移植する場合、MITの著作権表示と許諾文全文を配布物に保持する。S-MU2000のBSD 3-ClauseとMITの併存を明示する。
- 仕様上の定数・イベント番号が同じであることはコードコピーを意味しない。一方、処理構造や特殊ケースの具体的な表現を移植する場合はMIT表示対象として扱う。

### 置換の優先順位と対応候補

rcm2smfの `rcm_converter.js` で確認できた機能名・実装箇所を基準に、S-MU2000側の対応処理を照合する。

| 優先度 | S-MU2000側の対象 | rcm2smf側の対応候補 | 作業 |
|---|---|---|---|
| 高 | F5 Music Key（237、242、380行付近） | `EVENT_RCP.MusicKey`、`convertRcmToSeq` のMusicKey処理 | キー情報のビット解釈、p0を時間進行に使うか、SMF Key Signatureへの変換を比較して置換する。 |
| 高 | FC Same Measure／FD Measure End（619行付近、およびループ展開処理） | `extractEvents` のSameMeas、LoopStart、LoopEnd、MeasEnd処理（約689行以降） | FC参照範囲、FDの扱い、同一小節参照の展開規則を比較し、rcm2smfの規則を移植・テストする。 |
| 高 | E5 Key Scan（1062行付近） | `EVENT_RCP.KeyScan` と `convertRcmToSeq` のKeyScan処理（約1628行以降） | Key Scanの文字列・キュー化などの出力仕様を比較して置換する。 |
| 高 | E1/E2 Bank/Program系（1075行付近を含む） | `EVENT_RCP.BankPrgL`、`BankPrg`、`convertRcmToSeq` | XG/バンク選択のCC出力順・値・状態を照合する。E1がBank LSBである点を含め、現在のS-MU2000側の解釈を再確認する。 |
| 高 | GS/XG/ Roland/Yamaha SysExと継続レコード（827、850、855、918行付近） | `EVENT_RCP.UsrExc*`、`TrExcl`、`RolBase`、`RolPara`、`RolDev`、`XGPara`、`YamBase`、`YamPara`、`YamDev` とSysEx変換処理 | 継続レコードの所有関係、初期状態、アドレス・パラメータの結合、SysEx生成を比較する。必要なコード範囲のみMIT由来として明示する。 |
| 中 | テンポE7（348行付近） | `EVENT_RCP.TEMPO`（0xe7）とテンポ変換処理 | BPM・scale・gradualの扱い、整数丸め、イベント時刻を比較する。単純な式だけでなく入力範囲・境界値をテストする。 |
| 中 | Note On/Off（512行付近） | `defaultSettings.noteOff`、`noteOffVel`、`makeNoteOff`（約1143行） | rcm2smfの既定値はNote On velocity 0。設定でNote Off velocityを出す場合もあるため、既定動作とオプションを区別して移植する。 |
| 中 | トラック終端・トラック解析 | `parseRcp`（約250行以降） | トラック長、FE/FF終端、長さ情報不整合、RCFW trailer、Recomposer互換の18-bit長解釈を比較する。 |
| 中 | 固定ヘッダー・トラックヘッダー | `parseRcp`（約250行以降） | 44 byte track header、各フィールド、track count、ST+解釈などを照合する。仕様上の一致と実装移植を区別する。 |

行番号は調査時点のrcm2smfソースに対する目安であり、移植時には最新版の関数・行番号を再確認する。

### 置換の実施方法

各機能について、次の順で進める。

1. S-MU2000側の対象関数・呼び出し元・データ構造・既存テストを特定する。
2. rcm2smf側の対応関数と、その関数が依存するヘルパーを確認する。
3. rcm2smfのコードを直接移植するか、処理規則を確認したうえでC++として再実装するかを決める。直接移植・翻案したコードはMIT表示対象として記録する。
4. 既存API・S-MU2000側の型・エラー処理に合わせて移植する。ValleyBellの処理を残したままコメントだけ変更することはしない。
5. 正常系・境界値・不正データ・複数トラック・ループネスト・SysEx継続などのテストを追加する。
6. 置換後に該当するValleyBell由来の挙動を参照するコード・コメントが残っていないか再検索する。残る場合は理由を明記する。
7. 取り込んだMITコードの範囲を一覧化し、MIT LICENSE全文と著作権表示を `rcpdoc/license/third_party/rcm2smf/LICENSE` または `THIRD_PARTY_NOTICES.md` に保存する。

### MITライセンス表示案

rcm2smfからコードを移植・翻案した場合に限り、上流のLICENSE全文を改変せず保存する。

```text
Third-party component: rcm2smf
Source: https://github.com/shingo45endo/rcm2smf
License: MIT License
Copyright (c) 2019-2026 shingo45endo

The MIT license text is reproduced in this directory.
The following S-MU2000 files or portions contain code copied or adapted
from rcm2smf:
- [実際に移植したファイル・関数・範囲を記入]
```

この説明文は、実際の移植範囲を確定してから完成させる。rcm2smfを読むだけで独自に実装した部分を、コピー・翻案したと誤記しない。

### 最初に着手する機能

最初の置換対象は、ValleyBell参照コメントが明確な **F5 Music Key** と **テンポE7** とする。これらは機能範囲が比較的限定され、既存処理とrcm2smfの対応を照合しやすい。その後、FC/FDループ、E5、SysEx/GS/XGの順で進める。

ただし、実際のコード編集は、対象関数の全体・呼び出し関係・テストを確認してから行う。現段階では提案文書のみを更新し、`src/rcp.cpp` はまだ変更しない。

### 方針変更の記録

従来の「ValleyBellの実装を参考にした独自実装として説明可能かを調査する」方針を改め、ValleyBellの実装挙動を根拠にした疑義のある処理を、MITライセンスのrcm2smfを基準に実際に置き換える方針とする。既存コードの出自が置換によって遡及的に変わるわけではないため、置換前後の差分と採用したMITコードの範囲を記録する。


## 8. 2026-12-24 追加比較後の提案修正

第7節の「最初にF5とE7を置換する」という記載は、今回のコード比較結果を踏まえて撤回する。F5とE7はValleyBellの実装と意味・数式が一致するものの、RCP→SMF変換の単純な規則・算術式として説明可能で、コード表現の複製を示す証拠は確認できなかった。現時点でMITコードへ置換する必要性は低い。

現時点の優先順位を次のように変更する。

1. **FC/FD**：ValleyBell参照コメントがあり、ループ参照とFD復帰の挙動を引き続き比較する。ただしS-MUはPC/return/target/cycle set方式、ValleyBellはmeasure tableと入力位置巻き戻し方式、rcm2smfはevent indexとloop stack方式で、コード構造は異なる。GPL由来と断定しない。
2. **GS DD/DE/DF**：ValleyBell参照コメントを維持し、状態保持・checksum・DT1生成の出典を追加調査する。S-MUは4 scalar、ValleyBellは6-byte array、rcm2smfはrolDev/rolBaseの2配列で、実装表現は異なる。
3. **User SysEx / 0x98**：ValleyBellのProcessRcpSysExとS-MUのtoken処理を、処理順・境界条件・checksum更新・未知token時の扱いまで比較する。
4. **E1/E2**：rcm2smfとの意味・出力順の一致はBank Select/Program Changeの規則で説明可能。ValleyBell側のE1対応箇所を追加確認する。
5. **F5 / E7 / Note Off**：置換優先度を下げる。仕様・数学・MIDI標準から独立に説明可能な処理として整理する候補。出典コメントの削除は根拠確認後に行う。

### 重要な扱い

- 現段階でGPL由来コードの複製・翻案が確定した箇所はない。
- ValleyBellを参考にしたコメントは参照事実の証拠だが、それだけでGPLコードの複製を意味しない。
- rcm2smfと同じ処理結果であることも、rcm2smfコードの取り込みを意味しない。
- まずUser SysExとGS stateの具体的なコード表現を比較し、必要性が確認された箇所だけを置換候補とする。
- 変更は調査記録だけ。ソースコード、root LICENSE、MITライセンス文書は変更しない。


## 9. User SysEx比較の追記

User SysExの置換token処理について、ValleyBell ProcessRcpSysEx、rcm2smf makeSysEx、S-MUの0x98/0x90..0x97処理を比較した。0x80=p1、0x81=p2、0x82=channel、0x83=checksum reset、0x84=checksum insertion、0xF7=endという意味とchecksum加算順は共通している。

一方、ValleyBellは専用関数とswitch、rcm2smfは共通helperとswitch、S-MUはC++のif/elseとappend_data lambdaを使用する。F7終端、未知tokenの扱い、継続レコード収集、末尾F7補完にも差がある。

この一致はプロトコルの共通規則を強く反映しているが、S-MUがどの資料・実装を設計根拠にしたかは現時点で確定できない。したがってGPL由来と断定せず、追加の出典確認対象として記録する。MITコードの採用・ライセンス追加はまだ行わない。


## RCPFormat.txt — SysEx token規則の確認（fixed ValleyBell commit）

固定commit 6886ec17b9586d477d86737a77ad133add967dadのRCPFormat.txtを取得し、117〜129行を確認した。
- 90..97 User SysExは98 commandと同じ前処理を受けると明記。
- 98 [RCP]はp1/p2をデータパラメータとして使い、後続F7 recordで継続すると説明。
- 特殊tokenとして80=p1、81=p2、82=current MIDI channel、83=Roland checksum初期化、84=Roland checksum挿入を列挙。
- 同文書の170行付近にはDD/DE/DFのRoland Base Address / Parameter / Deviceと、生成するDT1構造も記載。

この資料は、S-MUとValleyBell/rcm2smfで共通するSysEx token処理が、RCP形式の規則として明文化されていることを示す。したがってtoken値・置換意味・checksum動作の一致は、GPLコード表現のコピーではなく、フォーマット仕様に従った実装で説明できる可能性が高まった。ただし、S-MUが実装時に実際にどの資料を参照したかの履歴証拠とは別であり、RCPFormat.txt自体の文章をS-MUコードへコピーしたという意味でもない。


### E1/E2の扱いを修正

ValleyBell固定ソースではE2の処理は確認できたが、E1処理は確認できなかった。RCPFormat.txtのコマンド一覧もE2（Bank MSB / Instrument）のみを記載し、E1を説明していない。rcm2smfとS-MUのE1=CC32、E2=CC0という対応は一致するが、E1の出自・仕様上の位置づけは未解決である。E1/E2はライセンス置換優先ではなく、互換性・仕様確認の対象として扱う。


### RCPFormat.txtの出典上の留保（2026-12-24）

ValleyBellの固定commit RCPFormat.txt末尾には、MDPlayerおよびrcm2smfのソースコードを参照し、特にコマンド一覧の作成に利用したとの著者自身の謝辞がある。したがってRCPFormat.txtを完全に独立した一次仕様書として扱わない。SysEx token、Roland DD/DE/DF、E2、F5等の記述は、rcm2smf/MDPlayerとの先行関係を確認するまでは「ValleyBell資料に記載」と表現し、「独立した仕様で裏付けられた」と断定しない。

S-MU初期commitはRCPFormat.txtを参考にしたと明記するが、これだけでGPLコードの複製を意味しない。rcm2smfがMITであること、ValleyBellがrcm2smfを参照したこと、S-MUがValleyBell資料を参照したことは別の事実であり、いずれもコードの採用を自動的に証明しない。MDPlayerの当該時点のライセンスは未確認。

この留保を踏まえ、User SysEx/GS/FCの機能上の類似を仕様由来と断定せず、コード表現の比較と出典経路の調査を継続する。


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
