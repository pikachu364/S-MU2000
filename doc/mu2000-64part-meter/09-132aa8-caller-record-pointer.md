# `0x00132AA8` の上位dispatch・meter入力・record配列の同定（Round 21）

- 調査日: 2026-12-09
- 対象: `0x00132AA8` と、その入力record pointer／meter値の供給経路
- ROM branch: `data/split-rom-dump-0x4000`
- Docs branch: `docs/ai-readable-meter-docs`
- ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`
- 主対象listing: `ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt`
  - blob SHA-1: `436c6e5362f8f020417e1376afea522169ad33d3`
- 関連する既存詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §20.57～§20.58、§21.24.54、§21.24.56、§21.24.60

## 1. 現時点の結論

1. `0x00132AA8` は、R4をrecord base、R5をrecord内の範囲検査対象、R6をbyte値として扱うhandlerである。R6が非zeroで、record内の条件を満たした場合、R4=`byte[record+0xEC]`、R5=元のR6として`0x000C0B96`へtail-callする。
2. `0x000C0B96`の入力値は3 slotのpeak-hold wordへ保存され、`0x000C0C18`による3 slot最大値、`0x001294E8`によるmapping／scaleを経由して`0x0043E240+index`へ到達する。したがって、このhandlerのR6はFirmware meter work値の入力候補である。
3. record baseの最有力実体は、RAM `0x00428D64`を基点とする64件・stride `0x0134`のレコード配列、すなわち`0x00428D64 + index*0x134`である。理由は、当該配列の各レコードに`+0xEC` mapping byteと`+0xED` index byteを実際にpopulateする命令があり、meter handlerがまさに`record+0xEC`を読み、さらに`0x001294E8`も同じ配列をmapping後に参照するためである。
4. ただし、動的dispatchが`0x00132AA8`へ入る瞬間のR4を、`0x00428D64 + index*0x134`へ直接結びつける上位caller／登録tableは未特定。従ってrecord配列の同定は**強い推定**であり、入口R4の実行時同定は未完了。
5. R5=note number、R6=note velocityという解釈は、R6=0のとき別handlerへ進み、R6非zeroのときだけpeak-holdへ流れる点と整合する。現段階では**強い推定**にとどめ、製品上の定義として確定扱いしない。

## 2. handler入口と引数の追跡

ROM listing `0x130000-0x133FFF.txt` の命令列:

- `0x00132A20`: literal `0x004226BD` のbyteを0にし、`0x00132A26 BRA 0x00132AA8`へ進む。branch先は`0x00132AA8`。
- `0x00132AA8`: `MOV R4,R14`によりR4をrecord baseとして保持し、`MOV R6,R13`でR6を保持、`MOV R5,R12`でR5を保持する。
- `0x00132ABC-0x00132AE8`: `record+0x2E`がnonzeroであること、R5が`record+0x0F`以上かつ`record+0x10`以下であること、R6が`record+0x66`以上かつ`record+0x67`以下であることを検査する。
- R6がzeroの場合、`0x00132B4E-0x00132B5A`でR4=元record、R5=元R5、R6=元R6を復元し、`0x00132A34`へ分岐する。従ってzero値はmeter slot writerへは渡らず、別のevent処理へ送られる。
- gateを通った非zero値では、`0x00132B28-0x00132B32`が`0x000C4316`を呼ぶ。delay slotでR4=`byte[record+0xEC]`を設定し、R5=元R5、R6=元R6を渡す。
- 続く`0x00132B34-0x00132B3A`は`byte[record+0x132]`を検査する。nonzeroなら、`0x00132B3C-0x00132B48`でR4=`byte[record+0xEC]`、R5=元R6を設定し、`0x000C0B96`へtail-callする。

`0x00132A34`側は`record+0x2E`、`record+0x07`、`record+0x05`を検査し、条件に応じて`0x0043FB00`へ元R5を書き込んで`0x001330EC`へ進む。R6=0時にR5を維持して別経路に渡す構造は、R5がnote number、R6がvelocity-like byteであるという推定を支持する。ただし、`0x00132A34`の処理名・MIDIイベント名はこの命令列のみでは確定しない。

## 3. meter入力の到達先

既存§21.24.54／§21.24.60の命令列との接続:

- `0x000C0B96`は、R4をpart assignment候補、R5をbyte値候補として受ける。R5を2倍し、3つのslot候補（base `0x0042104E`、stride `0x10`）のうちactiveかつassignmentが一致するslotの`word[slot+0x0C]`へ保存する。
- `0x000C0C18`は同一part assignmentに一致するactive slotの`word[slot+0x0C]`から最大値を選ぶ。
- `0x001294E8`は入力partを`0x001F528C+part`でmappingし、有効indexについて`0x00428D64 + mapped_index*0x134`のrecord+ `0x12E`をscale inputとして読む。候補最大値をscaleして戻す。
- E240側callerが戻り値を`0x0043E240+index`へstoreする。E282はE240由来値と過去値を平均化する別領域。

従って、今回のhandlerについて静的に接続できる値経路は次のとおり。

`handler R6 → record+0xECをassignmentとしてC0B96へ渡す → slot word(+0x0C)へ2×R6 → C0C18で3 slot最大値 → 1294E8でscale → E240+index`

これはFirmware側meter work値の経路である。実機LCDに表示される物理単位、音声信号の振幅検波値との関係、およびsnapshot採取時にこの経路が実行されたかは、静的listingだけでは確定しない。

## 4. record pointerの同定根拠

### 4.1 `0x00428D64`のrecord mapping fieldを作る処理

同じROM listingの`0x00130D54-0x00130D88`:

- `0x00130D54`でR5=`0x00428D64`。
- R6=`0x001F524C`、R7=64、R4=0から開始。
- 各recordの`+0xED`へ現在のindex（0..63）をbyte store。
- 同じrecordの`+0xEC`へ`byte[0x001F524C+index]`をstore。
- 次のrecordへ`0x0134` byte進み、64件分を反復する。

このため`0x00428D64 + index*0x134`は、`+0xEC`がmapping byte、`+0xED`がrecord indexとなる64件レコード配列であることを命令列で確認できる。§21.24.56の7 RAM snapshot比較でも、offset`0xED`がrecord index、offset`0xEC`がmapping valueであることを確認済み。

### 4.2 meter handlerとのfield一致

`0x00132AA8`はR4をrecord baseとして扱い、meter slot writerへ渡す直前に`byte[record+0xEC]`を読み出す。このoffsetは、上記`0x00428D64`配列で明示的にmapping byteとしてpopulateされるoffsetと一致する。また、`+0x132`は`0x134)-byte recordの末尾側に位置し、handlerが最後にvalidity gateとして読むことも構造サイズと整合する。

さらに`0x001294E8`が同じ`0x00428D64 + index*0x134`のrecordをmeter値のscaleに使うため、meter path内でこのrecord配列が参照されること自体は確認済み。

**判定:** `0x00132AA8`のR4は、`0x00428D64`の64-entry／`0x134)-stride recordのいずれかを指す可能性が非常に高い。ただし、R4をこのbase+index式にセットするcaller／dispatch命令は未発見なので、address identityを完全確定とはしない。`0x00421F7C`の別構造（64×0x54-byte stride）と混同しない。

### 4.3 同じrecord arrayを使う64件走査

同じROM chunkの`0x00130DCA-0x00130E04`はR14=`0x00428D64`、count=64としてrecord arrayを反復し、各record pointerを`0x00130E08`へ渡す。record pointerは処理ごとに`0x0134`ずつ進み、2件単位で`0x00130E08`を呼ぶ。

`0x00130E08`はR4をrecord baseとしてR14へ保持し、record+0xED等を読む。record+0x2Eもread／write対象として扱い、複数のfieldをrecord相対offsetで更新する。従って`0x00428D64`配列はmapping fieldだけを置く一時tableではなく、Firmwareが64件を順に処理する共通record領域である。

この処理はAA8を呼ばず、note eventのdispatch callerではない。しかし、AA8が読むrecord相対fieldと、64件走査・populateされる共通record schemaが一致するという推定を補強する。

### 4.4 0x94-byte descriptorから0x134-byte part recordへのpointer接続

ROM listing `0x130000-0x133FFF.txt`（SHA-1 `436c6e5362f8f020417e1376afea522169ad33d3`）の`0x00132798-0x001327D0`と、`0x12C000-0x12FFFF.txt`（SHA-1 `12a0f92143a025d22c5ceae5f0bbbebe332a106e`）の`0x0012F5FC`を照合した。

**ROM命令による確認**

- `0x00132798`はRAM base `0x00424364`をR10へロードする。
- `0x0013279C-0x001327A6`はindex R13にstride `0x0094`を乗算し、`0x00424364 + index*0x94`を計算する。
- `0x001327B4-0x001327BC`も同じ式でR14へ各descriptor pointerを作る。
- `0x001327C2 JSR @R9`のdelay slot `0x001327C4 MOV R14,R4`により、`0x0012F5FC`へdescriptor baseが渡る。
- `0x0012F602 MOV.L @(32,R4),R5`はdescriptor `+0x20`のlongwordを読み、part-record pointerとしてR5へ設定する。
- `0x0012F60E-0x0012F616`は、そのpointer先の`+0xD6` byteを減算し、descriptor `+0x07`を0に戻す条件経路を持つ。

よって、`0x00424364 + i*0x94`のdescriptorの`+0x20`は、`0x00428D64 + part_index*0x134`系列を指すpointer fieldとして使われる。

**7つのRAM snapshotによる実測**

RAM base `0x00400000`として、各snapshotで`0x00424364 + i*0x94 + 0x20`（i=0..89）の90 longwordを確認した。7 snapshotsすべてで90個全てが有効な64-entry part record base、すなわち`0x00428D64 + index*0x134`に一致し、分布も完全に同じだった。

| part record index | descriptor数 |
|---:|---:|
| 0 | 28 |
| 1 | 1 |
| 2 | 2 |
| 3 | 6 |
| 4 | 19 |
| 5 | 16 |
| 8 | 3 |
| 9 | 2 |
| 10 | 6 |
| 14 | 4 |
| 15 | 3 |
| **合計** | **90** |

対象snapshotとblob SHA-1:

| snapshot | blob SHA-1 |
|---|---|
| `baseline-before-part-00.bin` | `6b0e50c2e57d3c2ec8f7e5a2587ed7b12b17d12a` |
| `baseline-before-part-01.bin` | `9b046050b38119252300756fe3abbd5de400861c` |
| `after-part-plus-16.bin` | `c73b91d17c9164749698651400c56e6627e077e3` |
| `after-part-plus-32.bin` | `aed3fbf81d6ad869580a7cd7ae9faf86c3c43587` |
| `after-part-plus-48.bin` | `abdf387ccecfdcc7ef0770199a6de3c352dded14` |
| `after-part-plus-64.bin` | `7e1b92704a1e14ca355841ada414acff77ea2dd4` |
| `after-part-plus-65.bin` | `6c003a36709c9570a95633a4099fdeb10aa9ea63` |

この実測は、`0x00428D64`が単に64×0x134の配列というだけでなく、別の90-entry／0x94-stride descriptor群からpointerで参照されるpart recordであることを確認する。代表例としてdescriptor[0]の`0x00424384`には`0x00429234`が入り、これは`0x00428D64 + 4*0x134`に一致する。

**AA8との接続に関する留保:** AA8が受け取るR4は0x134-byte part recordを指す可能性が非常に高く、このpointer fieldが有力な供給源候補となる。しかし、A20/AA8のentryへbranchする直前に`MOV.L @(32,descriptor),R4`相当を実行するcallerはまだ見つけていない。従って「0x94 descriptor +0x20 → AA8 R4」は強い候補経路であって、callsite接続済みとは記載しない。

## 5. 上位caller／dispatchの静的参照探索

private-data branch `data/split-rom-dump-0x4000`の固定アドレスROM listing 88 chunkを対象に、文字列参照とbig-endian 32-bit absolute pointerの連続word pairを検索した。

- 検索対象address: `0x00132AA8`、`0x00132A20`、`0x00132A26`、比較対象としてsibling stub `0x00132A2A`。
- `0x00132AA8`の外部参照として確認できたのは、同一chunk内の`0x00132A26 BRA 0x00132AA8`のみ。
- `0x00132A20`へ入る外部の明示的なJSR／JMP／PC-relative literal参照、および`0013 2A20`の連続word pairは検索範囲で検出できなかった。
- `0x00132A2A`については`0x12F8D0`、`0x1305EC`、`0x13061C`、`0x130630`、`0x130660`、`0x130760`、`0x130768`など、別chunk・同chunkからの参照が確認できる。この比較は、sibling CC handlerと異なりAA8/A20への通常のstatic xrefが見つかっていないことを示す。
- したがって、A20/AA8はRAM上のcallback登録、relative-offset table、index dispatch、別形式descriptorなどを介して呼び出される可能性がある。今回のlisting検索だけではその方式・登録元を特定できない。

この検索結果は、今回指定した通常のliteral／absolute word-pair形式に限定される。動的に組み立てるfunction pointerや実機RAM tableが存在しないという証明ではない。

### 5.1 sibling CC handlerから見える共通引数規約

同じROM chunk `0x12C000-0x12FFFF.txt`（blob SHA-1 `12a0f92143a025d22c5ceae5f0bbbebe332a106e`）の`0x0012F8C0-0x0012F8D2`は、sibling handler `0x00132A2A`を呼ぶ前に次の引数を構成する。

- 元R5（record pointer）をstackへ退避し、元R4のbyte値も保存する。
- R5へ`84`（CC番号）を設定する。
- R6へ元R4のbyte値を設定する。
- R4へ元R5（record pointer）を戻し、`0x00132A2A`へindirect JMPする。
- `0x00132A2A`は`0x00132B68`へbranchし、同handlerはR5のCC番号を使って64／66／84／120／123／124／125等のcaseを選ぶ。

従ってsibling CC handlerのcall conventionはR4=record pointer、R5=event number、R6=event valueである。別のcaller群（`0x001305D4`近傍）も、record pointerをR4、CC番号をR5、値をR6として`0x00132A2A`へ渡す。

この共通規約はAA8のR4=record base、R5/R6=note event fieldsという推定を補強する。ただし、これはAA8へのcallerではなくsibling handlerの例であり、AA8でのR5/R6の製品上の意味やR4の具体的なbase+index式を直接証明するものではない。

### 5.2 handler wrapper入口の32-bit pointer pair再走査（88 chunk）

対象をAA8/A20だけでなく、note/event側のwrapper候補`0x00132A14`、`0x00132A16`、`0x00132A20`、CC wrapper`0x00132A2A`、handler body`0x00132AA8`まで拡張し、ROM listingの88 chunk全体について連続するbig-endian word pairを検索した。

- 検索した32-bit値: `0x00132A14`、`0x00132A16`、`0x00132A20`、`0x00132A2A`、`0x00132AA8`。連続wordがアドレス昇順・隣接である標準的な格納を対象とした。
- `0x00132A14`、`0x00132A16`、`0x00132A20`、`0x00132AA8`のabsolute pointer pairは検出されなかった。
- `0x00132A2A`のみ3つの格納箇所を確認した。
  - `0x12F940` in `0x12C000-0x12FFFF.txt`。caller `0x12F8D0`が使用。
  - `0x1306F4` in `0x130000-0x133FFF.txt`。wrapper `0x1305EC`、`0x13061C`、`0x130630`、`0x130660`が使用。
  - `0x130834` in `0x130000-0x133FFF.txt`。initializer `0x130760`、`0x130768`が使用。
- これらは既知のCC wrapper `0x00132A2A`に対して検索方法がabsolute pointer格納箇所を検出できることを示す。一方、note wrapper `0x00132A14/16/20`とAA8 bodyに同形式のROM pointer登録は見つからなかった。

**解釈:** `0x00132A20`への到達は、ROM内に平文の32-bit absolute function pointerを置く通常の方式では説明できない。RAM上callback tableの構築、relative-offset table、既存pointerからの算術生成、別領域／別CPU側のdescriptor供給が候補として残る。今回の検索は標準的な連続word pairを対象としたため、これらの方式の不存在を示すものではない。

### 5.3 16-bit low-word候補（relative offset）検索

標準32-bit pairだけではなく、対象addressのlow word単独がrelative table等に格納される可能性を確認するため、ROM 88 chunk全体を対象にopcode word `2A14`、`2A16`、`2A20`、`2A2A`、`2AA8`を再検索した。

- `2A14`および`2A16`の一致なし。
- `2A20`の一致は複数あったが、例: `0x043368`、`0x0BAE00`、`0x0BE562`、`0x0C8466`、`0x143512`、`0x15956C`。いずれもlisting上は`MOV.B R2,@R10`という実命令で、offset table dataではない。
- `2AA8`の一致も複数あったが、例: `0x0AD01C`、`0x0B1D0C`、`0x0C249C`、`0x0F3C2C`、`0x1101B2`、`0x15A684`。いずれも`TST R10,R10`という実命令で、offset table dataではない。
- `2A2A`にも命令語一致があるが、§5.2の3箇所（`0x12F940`／`0x1306F4`／`0x130834`）は、前後のROM wordから`0x00132A2A`の32-bit absolute pointerとして説明できる。

従って今回のlow-word scanでも、A14/A16/A20/AA8へのrelative-offset table entryと判定できるROM data itemは見つからなかった。ただし、別baseからの差分値、bit field化されたID、実行時生成値、RAMまたは別CPU側tableまでは否定できない。

## 6. 確認済み／強い推定／未解決

### 確認済み

- A20 stubは`0x004226BD`を0にしてAA8へbranchする。
- AA8はR4をrecord base、R5/R6を別入力byteとして保持する。
- R5/R6のrecord相対範囲検査、および`record+0x132`のgateがある。
- 元R6はmeter writerへ渡され、`record+0xEC`はpart assignment候補として渡される。
- writerから3 slot peak-hold、最大値、scale、E240への静的経路がつながる。
- `0x00428D64`は64件・stride`0x134`のrecord配列で、`+0xEC` mapping、`+0xED` indexをpopulateするコードがある。
- ROM listing 88 chunkの通常のstatic xref／standard big-endian word-pair検索では、AA8/A20の外部参照を確認できなかった。

### 強い推定

- AA8のR4は`0x00428D64 + index*0x134`のrecord要素である。
- R5はnote number、R6はnote velocityに相当するbyteである。
- R6=0時のA34分岐はnote-off相当、R6非zero時のAA8 slot更新はnote-on velocity/activity peak-hold相当である。

### 未解決

- A20を選択する最上位caller、descriptor／callback tableの登録元と選択条件。
- そのcallerがR4へ渡す実値とindex。実行時に`0x00428D64 + index*0x134`となることの直接証明。
- R5/R6の生成元・実行時イベント種別。note number／velocityの製品上の定義。
- `record+0x0F/+0x10`、`+0x66/+0x67`、`+0x2E`、`+0x132`の製品上のfield名称・単位。
- E240 work byteから実機LCD目盛りまでの物理的な意味、audio waveform peakとの関係。

## 7. 次の調査

1. A20/AA8を登録・選択するcallback／descriptor tableを探す。ROM内で絶対address参照がないため、table initializer、RAM pointer store、相対offset変換、共通dispatcherのindex計算を対象にする。
2. callerが実際にR4/R5/R6へセットする値を特定し、R4が`0x00428D64 + index*0x134`に一致するか検証する。
3. 実行時traceが利用可能なら、A20入口時のPC/R4/R5/R6と、同時点のrecord+EC/ED/2E/0F/10/66/67/132を取得する。R6=0／nonzeroの両ケースを比較する。
4. note-on/offとvelocity-zeroの扱いを確認し、R5/R6の意味を確定する。
5. 非zero時のC0B96 slot word、C0C18最大値、E240、E282を時間系列で採取し、meter updateと表示値を接続する。

**記録範囲:** docs branchの文書のみを更新対象とする。ROM listing・RAM snapshotのprivate-data branch、およびソースコードは変更しない。
