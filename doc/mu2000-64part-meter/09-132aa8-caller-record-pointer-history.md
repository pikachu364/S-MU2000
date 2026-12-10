# 09-132aa8-caller-record-pointer.md — 詳細調査履歴

> このファイルは旧文書の本文・根拠・調査経緯を保存する履歴資料です。本文中の「現時点の結論」「未解決事項」「次の調査」は記録当時の状態であり、現在の結論を示すものではありません。現行のテーマ別整理は [09-132aa8-caller-record-pointer.md](./09-132aa8-caller-record-pointer.md)、調査全体の現行結論は [CURRENT-FINDINGS.md](./CURRENT-FINDINGS.md)、現在の作業は [ACTIVE-TASK.md](./ACTIVE-TASK.md) を参照してください。

---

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
3. AA8の特定分岐では、入口R4が`0x00132C04`→`0x0012ECE0`→`0x0012F5A0`へ保持されたままlist header引数として渡り、0x94-stride node poolのnode `+0x20`へheader/owner pointerとしてstoreされる。RAM snapshot 7枚のnode pool全128 owner fieldは、すべて`0x00428D64 + index*0x134`のrecord baseに一致する。したがってAA8のR4がこの64-entry part-record arrayの要素であることは、構造上強く裏付けられた。
4. 一方、A20 wrapperを選ぶ最上位caller／登録tableと、AA8入口R4へ具体的なpart indexを設定するdispatcherは未特定。recordの型／配列familyは特定できたが、entry時のindex生成は未解決。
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

### 4.4 `0x00424364` の正体：128-slot linked-list node pool

先に「0x94-byte descriptor群」と記したが、これは構造名の誤りである。既存のnode管理解析と命令列を照合すると、`0x00424364`はcapacity 128、stride `0x94`のlinked-list node poolであり、各nodeの`+0x20`はlist header pointer（owner pointer）、`+0x24`はnext pointerとして使われる。node helperの引数契約は既存[05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.11～§3.12とも一致する。90-entry descriptor arrayとは呼ばない。

ROM listing `0x130000-0x133FFF.txt`（SHA-1 `436c6e5362f8f020417e1376afea522169ad33d3`）:

- `0x00132798`はpool base `0x00424364`をR10へロードする。
- `0x0013279C-0x001327A6`はnode indexにstride `0x94`を乗算し、pool node addressを作る。`0x001327B4-0x001327BC`も同じstrideでnode addressを計算する。
- `0x001327C2`は`0x0012F5FC`を呼び、delay slotでnode pointerをR4へ渡す。

ROM listing `0x12C000-0x12FFFF.txt`（SHA-1 `12a0f92143a025d22c5ceae5f0bbbebe332a106e`）のnode helper:

- `0x0012F5A0`はR4=list header pointer、R5=node pointerを受け、`MOV.L R4,@(32,R5)`でheader/owner pointerをnode`+0x20`へstoreする。
- 同helperはowner recordの`+0xF0/+0xF4`を使ってlist head/tailを管理し、必要時に旧tail nodeの`+0x24`へ新node pointerをstoreする。新nodeの`+0x24`は0で初期化される。
- `0x0012F5FC`はnode`+0x20`からlist header pointerを読み、header record側の`+0xD6` byteを更新する条件処理を行う。

**7つのRAM snapshotの128 slot全件照合**

RAM base `0x00400000`で、各snapshotの`0x00424364 + i*0x94 + 0x20`（i=0..127）をlongwordとして抽出した。7 snapshotsすべてで128 slot全てのowner pointerが、64-entry part-record arrayの有効要素、すなわち`0x00428D64 + part_index*0x134`に一致した。90 slotだけの部分確認ではなく、node pool全128 slotを再集計した結果である。

| part record index | node owner pointer数 |
|---:|---:|
| 0 | 40 |
| 1 | 4 |
| 2 | 4 |
| 3 | 8 |
| 4 | 22 |
| 5 | 20 |
| 8 | 5 |
| 9 | 4 |
| 10 | 9 |
| 14 | 8 |
| 15 | 4 |
| **合計** | **128** |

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

代表例としてnode[0] base `0x00424364`のowner field `0x00424384`には`0x00429234`が格納され、これは`0x00428D64 + 4*0x134`に一致する。これによりnode poolのowner fieldがpart-record arrayを指すことは、ROM命令とRAM snapshotの両方で確認できる。

#### 4.4.1 64 part recordと128 node poolの初期化

同じROM chunkの`0x00132950-0x001329B6`は、2つの構造を連続して初期化する。

- `0x0013295A`: count=64。`0x0013295C`でper-record helper `0x001319EC`を設定し、`0x00132964`でbase `0x00428D64`をR14へロードする。
- `0x00132966`および`0x0013296E`はR4=現在record pointerで`0x001319EC`を呼ぶ。各反復でstride `0x0134`進み、indexは2ずつ増える。64件のpart recordが対象。
- 次に`0x0013297E`でnode index=0、`0x00132980`でcount=`0x0080`（128）、`0x00132982`でnode pool base `0x00424364`をロードする。
- `0x00132984-0x001329A0`は各node baseへindex byteをstoreし、`0x00132986`／`0x00132992`から`0x001329BA`のnode initializerを呼ぶ。各反復でstride `0x0094`進み、128 slotを初期化する。
- 終了後、`0x001329A2-0x001329A8`でfree-index ring helper `0x0012EBC4`を呼び、`0x0042DBC4` wordを0へ設定する。

これは`0x00428D64`の64-entry part-record arrayと、`0x00424364`の128-slot node poolが別々に初期化されることを示す。node poolがpart-record arrayをowner pointerとして参照することは、前項の`0x0012F5A0`と7 snapshotの+0x20 field比較で確認済み。

### 4.5 AA8からnode poolへのowner pointer登録経路

AA8の特定分岐から、元のR4がnode owner pointerとして使われる経路を命令単位で接続した。

1. `0x00132AA8`ではR4がR14へ保存される。range gate通過後、record`+0x07`が0で、かつrecord`+0x05`が1でないcaseでは、`0x00132B22-0x00132B26`が`0x00132C04`をJSRする。delay slot `0x00132B26 MOV R14,R4`でAA8入口の元R4がそのまま渡る。
2. `0x00132C04`は冒頭の`0x00132C06 MOV R4,R14`でそのR4を保持する。処理後の`0x00132CA8-0x00132CB4`は`0x0012ECE0`をJSRし、delay slot `0x00132CB4 MOV R14,R4`で同じpointerをR4として渡す。
3. `0x0012ECE0`は入口R4をR10へ保存するlist header引数として扱う。R5は確保node pointerの出力先、R6は要求node数。nodeをpoolから確保し、`0x0012ED44 JSR @R8`で`0x0012F5A0`を呼ぶ。そのdelay slot `0x0012ED46 MOV R10,R4`により、AA8由来の元R4がlist headerとして渡される。R5はpoolから確保したnode pointer。
4. `0x0012F5A0`はそのR4をlist header pointerとしてnode`+0x20`へstoreする。したがってこのAA8 branchでは、AA8入口R4がそのままlinked-list nodeのowner pointerとして登録される。

**判定:** AA8のR4は単なる汎用record-like pointerではなく、part-record/list header pointerとして0x94-stride node poolへ渡される。node poolの全128 owner pointerが7 RAM snapshotsですべて`0x00428D64 + index*0x134`に一致するため、AA8入口R4が同64-entry part-record arrayの要素を指すことは、強い構造推定から**静的な引数伝搬とRAM実測で強く裏付けられた状態**へ進んだ。

留保: この接続はAA8内部の特定分岐（record+7==0、record+5!=1）で確認したもの。A20 wrapperを選ぶ最上位caller、入口時の具体的part indexを設定する上位dispatcherまではまだ解決していない。また、node poolの`+0x24` next linkはhelper上の連結fieldだが、保存snapshotから動的なlist topologyを再構成できたわけではない。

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

- A20を選択する最上位caller／callback tableの登録元と選択条件。
- AA8入口R4を具体的なpart indexにするdispatcherと、そのindex生成元。今回のowner-pointer pathはrecord familyを確認するが、entry時のindex生成そのものは示さない。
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


## 7. 追加調査 Round 22 — A20 wrapperと既知dispatcher候補の切り分け（2026-12-09）

### 7.1 A20 wrapperの命令列を再確認

private-data branch `data/split-rom-dump-0x4000` の
`ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt`（blob SHA-1
`436c6e5362f8f020417e1376afea522169ad33d3`）から、次を再取得した。

```asm
132A20  D21C  MOV.L   @(112,PC),R2   ; [132A94] = 004226BD
132A22  E300  MOV     #0,R3
132A24  2230  MOV.B   R3,@R2
132A26  A03F  BRA     132AA8
132A28  0009  NOP
```

- A20 wrapperは `0x004226BD` へ0をstoreし、`0x00132AA8`へbranchする。
- R4/R5/R6を変更する命令はない。したがってA20入口時のR4/R5/R6は、A20へ到達するcaller／dispatcherが設定し、wrapperを通過してAA8へそのまま伝搬する。
- A20自身はselector判定もindex計算も行わない。A20を選択する上位caller／dispatcherが引き続き未解決の中心課題である。

### 7.2 既知のsibling CC handler A2A callerを比較基準として再確認

同じROM listingの既知callsiteを再取得した。

- `0x0012F8D0`は `R4=record pointer`、`R5=84`、`R6=record由来byte`を組み立て、`0x00132A2A`へindirect JMPする。
- `0x001305EC`、`0x0013061C`、`0x00130630`、`0x00130660`も、CC番号66／123／120／64をR5へ、record pointerをR4へ、record由来byteをR6へ設定してA2AへJMPする。
- `0x00130760`／`0x00130768`は初期化経路から、R4=record base、R5=64／66、R6=0でA2AをJSRする。

これらはA2Aへの実callerが引数を明示的に構成する比較例である。A20の直接callerではないため、A20も同一の呼び出し規約・登録経路だとはまだ断定しない。ただし、A20 wrapperが引数を変更しないことから、A20側でも上位側の引数構成を調べる必要がある。

### 7.3 既存の `0x00121A6C` descriptor dispatcher候補をA20経路から切り分け

08-dispatch-stub-registration-followup.md Round 5～11で確認した `0x00121A6C` は、R4=work baseを受け、
`long[base+0xBC]` descriptor cursorの `+0x04` callbackを `JSR @R3`するgeneric dispatcherである。
`0x00121E48`はdescriptor `+0x04` callbackを `+0x08` indexでbase側slotへ登録する。
descriptor strideは `0x10`。

このdispatcher候補について、private-dataの別extract
`ram-dumps/0x001E1800-0x3600.txt`（blob SHA-1
`ebe0202fa81714d403d73608f3c3790fc2bd8d61`、address interval
`[0x001E1800,0x001E4E00)`）を追加照合した。

- RAM snapshotでwork base `0x00422028` の `+0xBC` は `0x001E1E84`。7 snapshotすべてで一致し、RAM offset `0x220E4`にbig-endian longword `0x001E1E84`が存在する。
- `0x001E1E84` descriptor候補の `+0x04` longwordは `0x0012090E`。この値はA20/AA8ではない。
- snapshotで特定済みのB8 object `0x001E47F8`（type 33／object index 24）は、`+0x04=0x00122A7C`、`+0x08=0x00121E94`。
- B8 object `0x001E485C`（type 32／object index 29）は、`+0x04=0x0012261A`、`+0x08=0x00121E94`。
- 同extract全体で、`0x00132A20`、`0x00132A2A`、`0x00132AA8`に対応するbig-endian 32-bit pointer pairは検出されなかった。
- 7 RAM snapshotsを対象に、A20／A2A／AA8／A26の32-bit big-endian、word-swapped、little-endian表現を走査したが、いずれも一致位置なし。これは保存された7時点にpointer値がないという結果であり、イベント実行中の一時値や未capture領域を否定しない。
- 64件part-record array `0x00428D64 + index*0x134` の `+0xBC` longwordは、7 snapshotsの全64 recordsで0。従って上記work-base dispatcher候補（base `0x00422028`）を64件part-recordのA20登録経路と同一視する根拠はない。

**判定:** `0x00121A6C` descriptor dispatcherと、type32／33のB8 object（index 29／24）は、別のwork-base処理系として命令列・snapshot上で確認できる。しかし、取得できたdescriptor/object実値はA20／AA8を指しておらず、今回のA20上位dispatcherの証拠にはならない。08のdispatcher解析をA20の解決済み経路として流用しない。



### 7.4 現在の状態

**確認済み**
- A20は `0x004226BD=0` を実行してAA8へbranchするwrapperであり、R4/R5/R6を変更しない。
- A2Aの既知callerはR4=record pointer、R5=CC番号、R6=byte値を構成してからA2Aへ渡す。
- 08の `0x00121A6C` descriptor dispatcherは別のwork-base処理系に存在する。確認したB8 object callback値／descriptor callback値はA20ではない。
- 7 RAM snapshotsにはA20/A2A/AA8のabsolute pointer表現は見つからなかった。

**未解決**
- A20を選択する最上位dispatcher／callback登録元。
- selector値・index計算・table/descriptorの所在と初期化処理。
- A20入口でのR4/R5/R6実値と、R4を `0x00428D64 + index*0x134` に設定する命令。
- R5/R6がnote number／velocityであることの実行時証明。

### 7.5 次の調査

1. A20とA2Aの両方が属するevent dispatch層を仮定せず、A2Aの既知callerから上流へ戻り、R4/R5/R6を作る共通record／event構造を特定する。
2. `0x004226BD`の製品上の意味と残りのwriter/readerを追う。現時点ではA14/A20/A2A clear、`0x0012EE40` set、`0x0012ED52`／`0x0012EE64` readまで確認済み。
3. 64件part-recordの初期化・event登録処理で、record fieldへのpointer store、table base生成、selector/index計算を追う。通常の32-bit absolute pointer／low-word検索を繰り返すだけにしない。
4. 実行時traceが利用できる場合、A20入口PCとR4/R5/R6を同時取得し、R4のrecord base/indexとrecord相対fieldを照合する。
5. 08で確認した `0x00121A6C` は別dispatcherの比較資料として保持し、A20との接続が新たに命令列で示されるまでは混同しない。

### 7.6 `0x004226BD` の他reader／writerを追加確認

`0x004226BD`がA20専用selectorではなく、複数処理で共有されるstate byteである可能性を確認するため、次のROM chunkを走査した。

- `ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt` — SHA-1 `436c6e5362f8f020417e1376afea522169ad33d3`
- `ram-dumps/chunks-0x4000/0x12C000-0x12FFFF.txt` — SHA-1 `12a0f92143a025d22c5ceae5f0bbbebe332a106e`
- `ram-dumps/chunks-0x4000/0x128000-0x12BFFF.txt` — SHA-1 `209f785aa6fe64c91ae5ccff1924d43594358e2f`
- `ram-dumps/chunks-0x4000/0x120000-0x123FFF.txt` — SHA-1 `f9c51cd63af4948af7ddd6336447f55b6af6b9e0`（`0x004226BD`参照なし。`0x004226BC`参照のみ）
- `ram-dumps/chunks-0x4000/0x124000-0x127FFF.txt` — SHA-1 `2f73da78ffbce8b5f27c35e7b145422f8960be9c`（同じくBD参照なし、BC参照のみ）

命令列で確認した参照:

| ROM位置 | 動作 |
|---|---|
| `0x00132A18`（A14 stub） | `0x004226BD`へ0をstore |
| `0x00132A20`（A20 stub） | `0x004226BD`へ0をstore |
| `0x00132A2C`（A2A stub） | `0x004226BD`へ0をstore |
| `0x0012ED52-0x0012ED56` | `0x004226BD`をreadし、nonzero時にnode/list由来の処理へ進む |
| `0x0012EDE0-0x0012EE46` | 条件分岐の一方で`0x004226BD`へ1をstore（`0x0012EE40-0x0012EE44`） |
| `0x0012EE64-0x0012EE6C` | `0x004226BD`をreadし、nonzero時に後続処理へ進む |

このため、A20 wrapperのstoreはA20選択selectorそのものとみなせない。A14/A2Aも同じ値をclearし、別routineがset/readしている。flagの製品上の意味、全writer/reader、A20 dispatch条件との関係は未確定。

**記録範囲:** docs branchの文書だけを更新する。ROM/RAM dumpおよびsource codeは変更しない。


## 8. 追加調査 Round 23 — 別系統のrelative-offset dispatcherとrecord initializerの切り分け（2026-12-09）

### 8.1 `0x0012FFEA` のcomputed branch dispatcherを確認

対象listing:

- `ram-dumps/chunks-0x4000/0x12C000-0x12FFFF.txt`
- blob SHA-1: `12a0f92143a025d22c5ceae5f0bbbebe332a106e`

`0x0012FFD6-0x0012FFF8` の命令列は、record相対fieldから値を読み、次のcomputed dispatchへ進む。

- `0x0012FFD6`でR4にrecord+`0xC1`のbyte、`0x0012FFDC`でR6にrecord+`0xC0`のbyteを読む。
- R6由来byteをR5へ移し、`0x0012FFE2`で20を減算する。
- `0x0012FFEA`のrange branch後、table pathではindexを2倍し、`MOVA`でROM table baseを取得する。
- `0x0012FFF4 MOV.W @(R0,R1),R0`で16-bit entryを読み、`0x0012FFF6 BRAF R0`で相対branchする。
- listing上のtable baseは`0x00130004`。直後の`0x00130004-0x00130046`には16-bit値が並び、`0x00130048`以降は複数のtrampoline／処理stubが続く。

この経路は、ROM内にrelative-offset形式のcomputed dispatcherが実在することを示す。ただし、確認したbranch先stub群は`0x00130048-0x0013015E`付近から`0x0012F9CE`等の`0x12Fxxx`処理へ接続する別系統であり、`0x00132A20`または`0x00132AA8`を選ぶ経路ではない。従って、relative-offset dispatcher一般の存在をA20の登録証拠として流用しない。

### 8.2 A2A既知callerとの比較を再確認

同じlistingの`0x0012F8BC-0x0012F8D4`では、record由来byteをstackへ退避した後、R5=`84`、R6=退避byte、R4=元のrecord pointerを設定し、literal `0x00132A2A`を経由してindirect JMPする。

このcallsiteはA2Aの引数構成とROM literal参照を直接確認できる比較例である。一方、今回確認した`0x0012FFEA` dispatcherおよびそのtable-selected stub群には、A20/AA8へ接続する命令列は見つからなかった。

### 8.3 64件record initializerの範囲を切り分け

対象listing:

- `ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt`
- blob SHA-1: `436c6e5362f8f020417e1376afea522169ad33d3`

`0x00132950-0x0013297C`は64件の`0x00428D64` recordをstride `0x134`で走査し、per-record helper `0x001319EC`を呼ぶ。helper `0x001319EC`はrecord相対byte fieldを初期化し、`0x00132198`等を呼ぶが、確認した命令列にはA20/AA8のfunction pointerをrecordへ登録するstoreはない。

これはこのper-record initializerがA20登録元であることを示さない、という限定的な結果である。他の初期化routine、別table、runtime-generated pointerの不存在までは示さない。

### 8.4 ROM coverageと検索上の留保

- `data/split-rom-dump-0x4000`の連続chunk listingは88 filesで、範囲は`[0x000000, 0x160000)`。
- repositoryには`0x001CD676-0x26C0.txt`等の個別extractも存在する。今回追加照合した`0x001CD676-0x26C0.txt`、`0x001D0B5C-0x180.txt`、`0x001E4400-0x240.txt`、`0x001F4100-0x200.txt`、`0x001F41C0-0xA00.txt`、`0x001F4B00-0x200.txt`、`0x001F4BB8-0x400.txt`には、A20/A2A/AA8のaddress文字列は見つからなかった。
- これらの個別extractはROM全域の連続listingではない。program ROM全体`0x000000-0x3FFFFF`を走査した結果として扱わない。
- 7 RAM snapshotsにA20/A2A/AA8の通常のabsolute pointer表現が見つからないという既存結果も維持する。snapshot採取時点に限定され、実行時一時値や未capture領域は否定しない。

### 8.5 Round 23の判定

**確認済み**
- `0x0012FFEA`近傍には、16-bit table entryと`BRAF`を使うrelative-offset dispatchが存在する。
- 今回確認したdispatcherのtable-selected stub群は`0x12Fxxx`側の別処理へ接続し、A20/AA8への接続は確認できない。
- `0x00132950`→`0x001319EC`の64-record initializerはrecord field初期化を行うが、確認範囲にA20/AA8 callback pointer登録storeはない。
- A2Aは既知callerからR4/R5/R6を明示構成してindirect JMPされる。

**未解決**
- A20を選択するdispatcher、selector/indexの生成元、callback登録元。
- AA8入口R4へ`0x00428D64 + index*0x134`を設定する上位命令。
- R5/R6の実行時生成元とnote eventとしての製品上の意味。

**次の調査**
1. A20/A14/A2Aの近接wrapper群を対象に、ROM内の別relative-offset table、computed branch、RAM callback registrationを探す。ただし今回の`0x0012FFEA`経路とは分離する。
2. 64件record initializer以外のstartup/event registration routineで、table base・selector・index計算とpointer storeを追う。
3. 7 RAM snapshotsについてはabsolute pointerだけでなく、関連table候補のsmall offset／selector fieldも照合する。
4. 現行連続listingの上限`0x15FFFF`より上のROM領域が取得可能なら、同じ形式のxref／relative-table調査を追加する。
5. 実行時traceが利用可能な場合、A20入口PCとR4/R5/R6を同時取得する。

**記録範囲:** docs branchの文書だけを更新する。ROM listing・RAM snapshot・source codeは変更しない。


## 9. 追加調査 Round 24 — ROM後半のrelative branch dispatcher候補を分類（2026-12-09）

### 9.1 調査範囲と方法

対象はprivate-data branch `data/split-rom-dump-0x4000` の連続listingのうち、前回の上限より後ろの11 chunk:

- `0x134000-0x137FFF`
- `0x138000-0x13BFFF`
- `0x13C000-0x13FFFF`
- `0x140000-0x143FFF`
- `0x144000-0x147FFF`
- `0x148000-0x14BFFF`
- `0x14C000-0x14FFFF`
- `0x150000-0x153FFF`
- `0x154000-0x157FFF`
- `0x158000-0x15BFFF`
- `0x15C000-0x15FFFF`

各listingの`BRAF`／`BSRF`行と前後命令を確認。これはROM全体ではなく、既存連続listingの後半部分だけを追加した調査である。

### 9.2 `0x001364F0` — 24-entry relative-offset dispatch

listing `0x134000-0x137FFF`:

- `0x001364B4`付近でR14=R4を保存し、R5/R6由来値をstackへ退避。helper `0x00134DC4`を呼び、R0を取得する。
- R0をbyte selectorとして`0x001364E4-0x001364E6`で24未満か検査。
- `0x001364E8 SHLL R0`でword-table indexへ変換。
- `0x001364EC MOVA`でtable base `0x001364FC`を取得。
- `0x001364EE MOV.W @(R0,R1),R0`、`0x001364F0 BRAF R0`でrelative branch。
- tableは`0x001364FC-0x0013652A`の24 word。branch先は`0x0013652C`以降の同一routine内のlocal handler群（default path `0x001365D4`を含む）。

この箇所はcomputed dispatchとして確実だが、table-selected targetは同一の`0x136xxx`領域内にある。A20/AA8へ到達する経路はこの命令列から確認できず、A20 dispatcherとは分類しない。selectorの製品上の意味も未確定。

### 9.3 `0x00144018` — 66-entry relative-offset dispatch

listing `0x144000-0x147FFF`:

- routine entry付近の`0x00144004`でR4 byteをR0へzero-extend。
- `0x00144006-0x0014400A`でselectorが66未満か検査。
- `0x00144010-0x00144018`でselectorを2倍し、table base `0x00144024`から16-bit offsetを読み、`BRAF`する。
- tableは`0x00144024-0x001440A6`の66 word。
- 確認したtable targetは`0x0014417C`以降の`0x144xxx`内local handler。handler群は`0x002B16xx`～`0x002B34xx`等のデータ領域を扱い、`0x00144Bxx`～`0x001454xx`等のhelperを呼ぶ。
- table dispatch後の命令列はlocal handler内で処理を完結する形であり、このtableから`0x00132A20`／`0x00132AA8`へ直接branchするtargetは確認できない。

これはselector byteを使う規模の大きいdispatcherだが、66種類のlocal処理分岐として確認できるにとどまる。MIDI eventやpart handlerであるという製品上の意味付けは、上位callerとデータ構造を確認するまで保留する。A20選択dispatcherの証拠として扱わない。

### 9.4 `0x00145F86` — longword tableを使うrelative branch

listing `0x144000-0x147FFF`:

- `0x00145F7E MOVA`でtable近傍`0x0014610C`を取得。
- R5を2 bit shiftし、table baseから逆方向へ4-byte entryを選択。
- `0x00145F84 MOV.L @R0,R0`でlongwordを取得し、`0x00145F86 BRAF R0`でrelative branch。
- 周辺命令はbit shift／normalization／roundingに関係する演算列であり、event selectorやpart-record callbackを扱う証拠は見つからない。

従って、これはrelative branch形式の比較対象として記録するが、A20 dispatcher候補からは現段階で除外する。関数の厳密な製品上の役割は未確定。

### 9.5 `0x0015188E` — object fieldを使う12-entry dispatch

listing `0x150000-0x153FFF`:

- `0x0015187E MOV.L @(20,R13),R0`でobject+0x0Eのlongwordを読む。
- `0x00151880-0x00151884`で値が12未満か検査。
- `0x00151886-0x0015188E`でindexを2倍し、table base `0x00151894`から16-bit entryを読み、`BRAF`する。
- table entryは`0x00151894-0x001518AA`の12 word。大部分は同じoffset `0x003E`、最後のentryは`0x001A`で、branch targetは同一の`0x151xxx` routine内へ戻る。
- このroutineの後続処理は`0x0015515C`、`0x00153EB6`、`0x00152698`等のhelperを呼ぶ。A20/AA8や64件part-record arrayへの接続は今回の範囲で確認できない。

object+0x0Eをselectorにするdispatchであることは命令上確認できるが、objectの種類・fieldの意味は未確定。A20登録tableと同一視しない。

### 9.6 その他のBRAF/BSRF検出と誤検出への留保

- `0x0013F092`、`0x00141446`、`0x0014175A`、`0x0014177A`、`0x00141E06`、`0x00141E1E`、`0x0014267E`等にもopcode上の`BSRF/BRAF`表記がある。
- ただし、周囲が`.word`列や不自然な命令列となる箇所があり、コードとしての境界・実行可能性を確認せずにdispatcherと数えない。
- `0x00134C9C`、`0x00136B5C`等の`BSRF R1`は、直後にFPU opcode相当のwordが続くなど、listingのdecode alignment／data混在の疑いがある。個別に実行経路を確認するまでdispatcher候補から除外する。
- 今回の範囲では、A20/AA8のaddressをbranch targetとするrelative tableは特定できなかった。これは後半11 chunkの調査結果であり、ROM全域の不存在証明ではない。

### 9.7 Round 24の判定

**確認済み**
- `0x001364F0`に24-entry、`0x00144018`に66-entryの16-bit relative-offset dispatchがある。
- `0x00145F86`にはlongword tableを用いたrelative branchがある。
- `0x0015188E`にはobject+0x0E由来selectorを用いる12-entry dispatchがある。
- 上記で確認したbranch targetはそれぞれのlocal routine内にあり、A20/AA8へ到達する接続は確認できない。

**未解決**
- A20を選ぶevent dispatcher／callback table／登録処理。
- selectorと64件part-record indexの関係。
- A20入口のR4/R5/R6を構成する命令と、runtimeでの実値。

**次の調査**
1. 既知A2A caller群（`0x0012F8D0`、`0x001305EC`、`0x0013061C`、`0x00130630`、`0x00130660`、`0x00130760/0x00130768`）のcaller側へ戻り、共通のrecord/event traversalとselector構築を追う。
2. `0x00132A14`／`0x00132A20`／`0x00132A2A`近傍のwrapper群を参照するtable pointer store、RAM descriptor生成、relative-offset計算を探す。単純な絶対アドレス／low-word検索だけには戻らない。
3. 64-record initializer `0x00132950`以外のstartup routineとevent registration routineを対象に、`0x00428D64` record familyを使うloopおよびrecord fieldへのstoreを追う。
4. `0x160000`以降の連続ROM listingが取得できる場合、同じBRAF/BSRF／table／pointer-store調査を拡張する。
5. 実機traceが利用可能ならA20入口PC、R4/R5/R6、selector、record indexを同時captureする。

**記録範囲:** docs branchの文書だけを更新する。ROM listing・RAM snapshot・source codeは変更しない。


## 10. 追加調査 Round 25 — 64-part traversalからcallback table dispatchへ接続（2026-12-09）

### 10.1 `0x00130ADC` のindirect callback dispatcherを確認

対象listing:

- `ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt`
- blob SHA-1: `436c6e5362f8f020417e1376afea522169ad33d3`

`0x00130ADC` entryのargument保存は次の通り。

- R12 = entry R4
- R9 = entry R5
- R10 = entry R6
- R13 = entry R7

`0x00130B08-0x00130B52`のloopでは、R12 low byteをpart-list indexとして`0x0043EAC0 + index*9`を計算し、9-byte part listを走査する。各byteをpart indexとして読み、`0x7F`をsentinelとして扱う。

有効part indexを得ると、次のcallback呼び出しを構成する。

- `0x00130B34`: ROM listing上のword literal `0x0134`をstrideとして取得。
- `0x00130B38`: part-record base `0x00428D64`を取得。
- `0x00130B3A-0x00130B44`: part index × `0x134`を計算し、R4 = `0x00428D64 + part_index*0x134`を構成。
- `0x00130B24-0x00130B2A`: R9をzero-extendして4倍し、table base `0x001F5584`を加算。
- `0x00130B40`: `MOV.L @R1,R1`で`long[0x001F5584 + R9*4]`を読む。
- `0x00130B46 JSR @R1`: 読み出した値をcallbackとして呼び出す。
- delay slot `0x00130B48`: R5 = R10。R6はR13から`0x00130B36`で設定される。

従って、Round 25で確認した実際の構造は**part record先頭のfunction pointerではなく、別table `0x001F5584`からselector-indexed callbackを取得し、part-record pointerをR4として渡すdispatcher**である。前段の暫定解釈をここで訂正する。

### 10.2 既知caller `0x0012CCBC` からの引数伝搬

対象listing:

- `ram-dumps/chunks-0x4000/0x12C000-0x12FFFF.txt`
- blob SHA-1: `12a0f92143a025d22c5ceae5f0bbbebe332a106e`

`0x0012CCBC-0x0012CCE6`で`0x00130ADC`を呼ぶcallsiteを確認した。

- `0x0012CCBC`でliteral `0x00130ADC`をR3へ取得。
- `0x0012CCBE MOV #7,R5`により、このcallsiteのcallback selectorは7。
- R6はobject+15 byte、R7はobject+16 byteから構成。
- R4はobject+18 byteを4 bit shiftし、object+14 byteのlow nibbleを加算して構成。
- `0x0012CCE4 JSR @R3`で`0x00130ADC`を呼び出す（delay slotでR4にlow nibbleを加算）。

このcaller経由では`0x00130ADC`内のR9は7となり、callback pointer slotは

`0x001F5584 + 7*4 = 0x001F55A0`

である。従って、callback table entry 7が`0x00132A20`なら、このcallsiteはA20の上位callerとなり、AA8へpart record baseを渡す候補経路になる。ただし、entry 7の実値は未取得であり、現時点でA20接続と断定しない。

### 10.3 `0x001F5584`／`0x001F55A0`のデータ未取得とalias疑義

- `0x00130B24`のliteralはcallback table base候補`0x001F5584`を指す。
- callback selector 7のslotは`0x001F55A0`。
- 現在の連続listingは`[0x000000,0x160000)`であり、このアドレス範囲を含まない。
- 個別extract `0x001F4100-0x200.txt`、`0x001F41C0-0xA00.txt`、`0x001F4B00-0x200.txt`、`0x001F4BB8-0x400.txt`も`0x001F55A0`を含まない。
- 連続listing全88 chunk（`[0x000000,0x160000)`）を直接literal文字列`001F5584`／`001F55A0`で照合した結果、出現は`0x00130B24`（callback base literal）と`0x00134C38`（同addressをdata-table baseとして参照）の2箇所のみ。これは直接literal検索の結果であり、computed address、別encoding、listing外領域の参照／storeは除外できない。
- dump READMEはaddress-labelled extractの意味領域（code/table/data）を一律には確定していないため、`0x001F5584`がROM常設tableかRAM上のruntime tableかは現状断定しない。
- 別routine `0x00134BE6`は`0x001F55A0`を16-byte strideのrecord table baseとして直接利用する（`0x00134C38-0x00134C40`）。callback slot 7の位置と同じaddressを別用途のbaseとして参照しているため、address map／memory overlay／data boundaryを含めて確認が必要。これを理由にcallback table説を否定も肯定もしない。

### 10.4 Round 25の判定

**確認済み**
- `0x00130ADC`はR9 selectorで`0x001F5584 + R9*4`からlongword callback pointerを取得し、indirect JSRする。
- 同dispatcherは`0x0043EAC0 + index*9`のpart listを走査し、各part indexから`0x00428D64 + part_index*0x134`をR4へ構成する。
- `0x0012CCBC`は`0x00130ADC`の既知callerであり、R5=7を設定する。したがってこのcallsiteのcallback slotは`0x001F55A0`。
- callback呼び出し引数R4=part-record pointer、R5=entry R6、R6=entry R7の伝搬が命令上確認できる。

**未解決**
- `long[0x001F55A0]`の実値。A20 `0x00132A20`かどうか。
- `0x001F5584` tableのmemory region種別、初期化／登録元、全entryの意味。
- selector 7の製品上のevent種別、およびR6/R7がnote number／velocityであることの意味付け。
- `0x00134BE6`による同一address base参照との関係。

**次の調査**
1. `[0x001F5584, 0x001F5600)`を含むdump/extractを取得し、まず`0x001F55A0`のbig-endian longwordを確認する。特に`0x001F55A0-0x001F55A3`が必須。
2. table entry 7がA20であれば、`0x0012CCBC`→`0x00130ADC`→table[7]→A20→AA8を確定し、R4/R5/R6の値契約を追記する。異なる値ならentryの実targetを追跡する。
3. table base `0x001F5584`を参照する全reader/writer、startup initializer、RAM copy／relocationを追う。tableがROM内定数かRAM構築物かはmemory mapとdumpで判定する。
4. `0x00134BE6`の16-byte record tableとのaddress overlapを解決する。memory mapまたは該当dumpなしにalias／overlayを断定しない。
5. `0x00130ADC`の他callerとR5 selector生成を追い、selector 7以外にA20を選ぶindexがあるか調べる。

**記録範囲:** docs branchの文書だけを更新する。private-dataのROM/RAM dumpは変更・転載しない。



## 11. 追加調査 Round 26 — callback slotと別table baseのaddress重複を命令列で再確認（2026-12-09）

### 11.1 `0x00134BE6` の処理を周辺命令まで展開

対象listing:

- `ram-dumps/chunks-0x4000/0x134000-0x137FFF.txt`
- repository: `pikachu364/S-MU2000-private-data`
- branch: `data/split-rom-dump-0x4000`

`0x00134BE6-0x00134C7A` は、入力R4の先頭2 byteからindexを構成し、条件に応じて複数の16-byte-stride領域からrecord pointerを返すroutineである。

- `0x00134BEA`／`0x00134BEC`でR4+0／R4+1のbyteを読む。
- `0x00134BF0-0x00134BF6`で先頭byteを7 bit左shiftし、`0x00134BFA-0x00134BFC`で2 byte目を加算する。従ってindex候補は`(byte[R4] << 7) + byte[R4+1]`。
- `0x00134BFE-0x00134C02`で16-bit化し、`0x1FFF`と比較する。
- 一方のpathでは`0x00134C2A-0x00134C40`が`0x00200AF0`のword tableから値を取得し、4 bit右shiftした後、`0x001F55A0`をbaseとしてindex×16を加算する。
- このpathで返すaddressは`0x001F55A0 + (mapped_index * 0x10)`。
- 他pathでは`0x0103FA28`または`0x0106AC00`をbaseに同様の16-byte-stride addressを作る。後段`0x00134C60-0x00134C78`はrecord+3 byteのbitを検査し、必要なら次の16-byte recordへ進む。

従って`0x001F55A0`は、`0x00134BE6`から見ればmapped indexで選ぶ16-byte record tableのbaseとして使われる。単にliteralが出現するだけでなく、index×16を加算してrecord addressを作ることまで命令列で確認できた。

### 11.2 Round 25のcallback slotとの重複

Round 25で確認したcallback dispatcher `0x00130ADC`は、table base `0x001F5584`にselector×4を加えたlongwordをcallback pointerとして読む。

selector 7の場合:

`0x001F5584 + 7*4 = 0x001F55A0`

これは`0x00134BE6`が16-byte record table baseとして使うaddressと完全に一致する。

**確認できたこと**
- `0x00130ADC`側: `0x001F55A0`はselector 7のcallback pointer slot address。
- `0x00134BE6`側: `0x001F55A0`はmapped index×16を加算するrecord table base。
- 両routineは同じ数値addressを、異なるaccess patternで使用している。

**まだ確定できないこと**
- 2つのroutineが同じ物理memoryを同時に参照しているか、address space／bank／overlay／時間的な再利用があるか。
- `0x001F5584-0x001F55FF`がROM常設table、RAM table、memory-mapped領域のいずれか。
- selector 7 callback slotの実longword値。
- `0x00134BE6`のmapped record tableの実内容と、その領域のmemory map上の属性。

したがって、同一addressの重複は命令列上の事実として記録するが、即座に「table alias」「overlay」「誤解析」と結論しない。callback table説の確証にも反証にも使わず、memory mapと対象addressの実dump取得が必要な矛盾点として扱う。

### 11.3 次に必要な検証

1. `0x001F5584-0x001F5600`を含むraw dumpまたはmemory mapを取得し、`0x001F55A0-0x001F55A3`の実値と隣接byteを読む。
2. `0x00134BE6`の呼出元を追い、どの入力record／mapped indexで`0x001F55A0`領域を選択するかを特定する。
3. `0x00130ADC`の他callerとselector生成を追い、callback tableの全selector範囲・entry数を確定する。
4. memory map、ROM/RAM bank切替、初期化copyの有無を照合し、同一addressの異なる用途を説明できるか検証する。

### 11.4 Round 26の判定

- **確認済み:** `0x00134BE6`は`0x001F55A0 + mapped_index*0x10`を16-byte record addressとして生成するpathを持つ。
- **確認済み:** `0x00130ADC`のselector 7 callback slotも数値上`0x001F55A0`である。
- **未解決:** 同一addressのmemory region／bank／overlay／時間的な再利用関係、およびcallback slot 7の実値。
- **留保:** dump未収録範囲に対する命令列の解釈であり、実データを取得した結果ではない。

**記録範囲:** docs branchの文書のみを更新する。private-dataのROM/RAM dumpおよびsource codeは変更しない。


## 12. 追加調査 Round 27 — `0x00134BE6`の複数callerと返却pointerの用途（2026-12-09）

### 12.1 dump上で確認したcaller

参照listingはprivate-data repositoryの`ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt`（branch `data/split-rom-dump-0x4000`）。`0x00134BE6`を指すPC-relative literalと、その直後の`JSR @R3`を確認できたcallerは次の4箇所。

| callsite | R4（JSR delay slot） | R5 | 戻り値R0の格納先 |
|---|---|---|---|
| `0x00132444-0x00132448` | `R11` | `byte[R14+6]` | 続く命令を追加確認する必要あり |
| `0x00132CF4-0x00132CFA` | `R10` | `byte[R13+6]` | `R13+0x24` |
| `0x001332F8-0x001332FC` | `R9` | `byte[R13+6]` | `R13+0x24` |
| `0x00133AA4-0x00133AA8` | `R11` | `byte[R14+6]` | `R14+0x24` |

3箇所では、戻り値R0を元objectの`+0x24`へlongwordとして格納している。`0x00132444` callerも同じ構造の可能性はあるが、現時点でこの記録では格納先を確定しない。

### 12.2 callerから読み取れること

- `0x00134BE6`は単独のcallback専用routineではなく、少なくとも4つの上位処理から共有されている。
- R4には各処理が選択したrecord/base pointer（R11/R10/R9）が渡され、R5には関連objectの`+6` byteが渡される。
- 返却値をobject `+0x24`へ保存するcallerが複数あるため、`0x00134BE6`の戻り値は後続処理が参照するrecord pointer／address候補として使われる。ただし、そのobject+0x24の全利用箇所を追うまでは製品上の意味を命名しない。
- この共有caller構造は、`0x001F55A0`が16-byte-stride record table baseとして使われるというRound26の解釈と整合するが、selector7 callback slotとのaddress重複問題は解消しない。

### 12.3 次の追跡点

1. `0x00132444`直後の命令列を確認し、戻り値R0の格納先を確定する。
2. 上記caller群でobject `+0x24`へ格納したpointerの後続readerを追い、record pointerの意味・寿命を絞る。
3. `0x00134BE6`の他callerを対象範囲外も含めて再検索する。今回の4箇所は現在の連続listing内で確認した範囲であり、全ROMの完全なxrefとは断定しない。
4. `0x001F5584-0x001F5600`の実dump／memory mapを取得し、callback slotとrecord baseのaddress重複を解決する。

### 12.4 判定

- **確認済み:** listing内で`0x00134BE6`への4つのcallsiteを確認。
- **確認済み:** 3 callerはR0をobject `+0x24`へ保存する。
- **未確定:** 4つ目の格納先、`+0x24` pointerの完全な意味、ROM全体でのcaller総数。
- **未解決のまま:** `0x001F55A0`のcallback slot／record table base重複。


## 13. 追加調査 Round 28 — 4つ目のcallerでも戻り値格納先を確定（2026-12-09）

Round27で保留した`0x00132444` callerの直後を再確認した。

- `0x00132444`: `0x00134BE6`のaddress literalをR3へロード。
- `0x00132446`: `JSR @R3`。
- delay slot `0x00132448`: `MOV R11,R4`（R4 input）。
- `0x0013244A`: `MOV R14,R7`。
- `0x0013244C`: `MOV.L R0,@(36,R14)`。従って戻り値R0は`R14+0x24`へ保存される。

これによりRound27で列挙した4 callsiteすべてで、`0x00134BE6`の返却値をcaller側objectの`+0x24`へlongword storeすることが確定した。R5は4箇所すべて関連objectの`+6` byteであり、R4はcallerごとに選択されたR11/R10/R9 pointerである。

**更新した判定:** `0x00134BE6`の戻り値は、少なくとも確認済み4 callerではobject `+0x24`に保持され、後続処理へ引き継がれるpointer/address値である。具体的なrecord種別・用途は未確定。


## 14. 追加調査 Round 29 — caller object `+0x24` の利用候補を追跡

### 14.1 listing内のoffset xref

private-dataの`ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt`を対象に、`@(36,Rn)`／`@(24,Rn)`形式のlongwordアクセスを抽出した。SH命令の`@(36,Rn)`はdecimal 36 = `0x24`に相当する。

確認した主なアクセスは次の通り。

- store: `0x001320AE`、`0x001320E4`、`0x0013244C`、`0x00132A14`、`0x00132CFC`、`0x00133300`、`0x00133AAC`。
- load: `0x00130932`、`0x00130970`、`0x00130EBE`、`0x0013101A`、`0x00132176`、`0x00132238`、`0x001322A2`、`0x001325F4`、`0x001326EC`、`0x00132782`、`0x00133C0A`、`0x00133D46`。

この範囲には、Round27/28の4 callerによる戻り値格納以外にもoffset `+0x24`へのstore/loadが複数存在する。従って、このoffsetは少なくともlisting内の複数object構造で使われている。ただし、同じoffset番号だからといって同一struct型とは限らない。

### 14.2 linked-list状のnext pointerとして使う別routine

`0x00133BB8-0x00133C10`では、入力objectの`+0xF0`から先頭node pointerを読み、nodeの状態／属性を検査する。条件に合わないnodeでは`0x00133C0A`の`MOV.L @(36,R14),R14`でnode `+0x24`のlongwordを次node pointerとして読み、nullまで反復する。

別の`0x00133D02-0x00133D4A` loopでも、条件に合わないnodeに対して`0x00133D46`で同じ`+0x24` longwordを読み、次nodeへ進む。

また`0x00132068-0x001320E8`では、初期化中のrecordに対して`0x001320AE`／`0x001320E4`で`R13`を`+0x24`へstoreしている。この時点のR13は0として初期化されており、少なくともこのrecord群では`+0x24`をnull初期化している。

これらは`+0x24`がlinked-list next pointerとして使われるobject群の存在を示す。ただし、Round28の`0x00134BE6`戻り値を格納する4 callerのobjectが、ここで走査されるnodeと同一型かどうかは、register provenanceとcaller chainを追加で結び付ける必要がある。現段階で「4 callerの`+0x24`はnext pointer」とまでは断定しない。

### 14.3 `0x00130ADC` callerの追加検索

- 既知caller `0x0012CCBC-0x0012CCE4` はRound25で確認済み。
- 今回の`0x130000-0x133FFF` listing内では、`0x00130ADC`を指す直接literalとcallsiteの新規発見はなかった。
- private-data repositoryのGitHub code searchでも`130ADC`の一致fileは返らなかった。disassembly chunkがcode-search indexに載っていない可能性があり、これは全ROM xref不存在の証拠ではない。

### 14.4 Round 29の判定

- **確認済み:** `+0x24` longwordは対象listing内で複数箇所からstore/loadされる。
- **確認済み:** 少なくとも`0x00133BB8`系と`0x00133D02`系では、node `+0x24`をnext pointerとして読み、linked-list状に走査する。
- **確認済み:** `0x00132068`系のrecord初期化では`+0x24`を0で初期化する。
- **未確定:** `0x00134BE6`の4 callerで返却値を格納するobject `+0x24`が、上記nodeのnext pointer fieldと同じ構造・意味か。
- **未確定:** `0x00130ADC`の既知caller以外の全ROM caller、selector生成元、callback tableの実entry。

**次の調査:** `0x00132444`／`0x00132CF4`／`0x001332F8`／`0x00133AA4` callerで、object base registerがどこで生成され、返却pointerがどのroutineへ渡るかを追跡する。加えて`0x00132068`および`0x00133BB8`のcallerを確認し、object構造の同一性を検証する。

**記録範囲:** docs branchの文書のみを更新。private-data dumpは変更・転載しない。


## 15. 追加調査 Round 30 — `+0x24`を0初期化するrecord initializerのcaller

### 15.1 `0x00132068`のcaller

同じ`0x130000-0x133FFF` listing内で、`0x00132068`へのPC-relative literal参照とindirect callを7箇所確認した。

- `0x0013142A-0x0013142C`
- `0x0013146C-0x0013146E`
- `0x00131602-0x00131604`
- `0x00131676-0x00131678`
- `0x001316C0-0x001316C2`
- `0x00131740-0x00131742`
- `0x001317CC-0x001317CE`

各callerは初期化／setup sequenceの一部として`0x00132068`を呼び、その後に`0x00130BD0`等の別routineへ進む。callerごとに周辺のglobal flagや後続routineは異なるため、同一の起動モードとまでは断定しない。

### 15.2 `0x00132068`内部で確認できる初期化

- `0x00132068`でR13を0に設定。
- `0x00132070`でrecord base `0x00424364`をR14へ取得。
- `0x00132082`でhelper `0x0012F520`をrecord baseに対して呼び出す。
- `0x0013209A-0x001320AC`でrecord内の複数byte fieldを初期化。
- `0x001320AE`でR13（0）を`@(36,R14)`、すなわちrecord `+0x24`へlongword store。
- `0x001320B0`で次recordへ進み、loop内の`0x001320E4`でも同じ`+0x24` zero storeを実施。
- loopはrecord stride `0x94`、counter step 2、limit 0x80に基づいて反復する。

これは、少なくとも`0x00424364`をbaseとするrecord群では`+0x24`をnull初期化することを示す。Round29で確認したlinked-list nodeの`+0x24` next pointer利用と整合するが、`0x00134BE6` caller側objectとの型同一性は依然未証明。

### 15.3 Round 30の判定

- **確認済み:** `0x00132068`はlisting内で7箇所から呼ばれる。
- **確認済み:** `0x00424364`をbaseとするrecord群の`+0x24`を0で初期化する。
- **整合する仮説:** `+0x24`はrecord群によってnext/link pointer fieldとして使われる可能性がある。
- **未確定:** `0x00134BE6`の4 callerが返却値を保存するobjectと、`0x00132068`が初期化する`0x00424364` record群が同じstructかどうか。

**次の調査:** `0x00134BE6` caller側のobject base生成と、`0x00132068`／`0x00133BB8`のrecord baseを接続するcaller・pointer provenanceを追う。あわせて`0x001F5584-0x001F5600`の実dump／memory mapが得られればcallback slot問題を優先解決する。

**記録範囲:** docs branchのみ更新。private-data dumpは変更・転載しない。


## 16. 追加調査 Round 31 — `0x00134BE6` callersのobject引数を確定

### 16.1 4 callerの関数entryと引数追跡

4 callsiteを含む関数のprologueまで遡り、`0x00134BE6`の戻り値を`+0x24`へ保存するobject pointerが、全4箇所で関数entryの第2引数R5由来であることを確認した。

| callsite | 関数entryでの引数保持 | `0x00134BE6`呼び出し時の保存先 | 戻り値保存 |
|---|---|---|---|
| `0x00132444` | `0x001322CC`でR5→R14 | R14 | `0x0013244C`: R14+0x24 |
| `0x00132CF4` | `0x00132C04`でR5→R13 | R13 | `0x00132CFC`: R13+0x24 |
| `0x001332F8` | `0x001330EC`でR5→R13 | R13 | `0x00133300`: R13+0x24 |
| `0x00133AA4` | `0x001339E4`でR5→R14 | R14 | `0x00133AAC`: R14+0x24 |

よって4箇所すべてで、`0x00134BE6`は関数第2引数として渡されたobject pointerをR4に受け、戻り値R0は同じobject pointerの`+0x24`へ格納される。呼び出し時のR4は選択された別record pointer（R11/R10/R9等）であり、R5はそのrecordのbyte `+6`。

### 16.2 linked-list readerとの構造上の整合

`0x001322CC` entryはR5をR14へ保持する。近傍の`0x00132238`ではR14+0x24を次node pointerとして読み、nullでなければ同じnode検査を繰り返す。

同じ周辺コードには、`0x001322A2`で別nodeの`+0x24`を読み次へ進むloopもある。Round29で確認した`0x00133BB8`／`0x00133D02`のnode traversalともアクセス形態は一致する。

したがって、4 callerが第2引数objectの`+0x24`に`0x00134BE6`の戻り値を格納することは確定し、そのfieldがlinked-list系のnext pointerとして使われるobject familyに属する可能性は高まった。ただし、4 callerの全objectが同じnode typeであることや、戻り値が常にnext pointerとして扱われることまでは未確定。field意味の断定は避ける。

### 16.3 Round 31の判定

- **確認済み:** 4 callerすべてで、保存先objectは関数entryの第2引数R5由来。
- **確認済み:** `0x00134BE6`呼び出し時のR4は選択record pointer、R5はrecord由来byte。
- **確認済み:** `0x00132238`等ではobject/node `+0x24`をnext pointerとして読み、連結走査する。
- **有力な見立て:** 4 callerの保存先object `+0x24`も、同じlinked-node系のlink fieldである可能性が高い。
- **未確定:** callerごとの第2引数objectの型同一性、`0x00134BE6`の返却値の意味、A20/AA8 callback chainとの接続。

**次の調査:** `0x00134BE6`に渡すR4 pointer（selected record）の生成元と、R5 objectの生成・管理元をcaller chainで追う。さらに`0x001322CC`を呼ぶ上位callerを調べ、node listのroot ownerを特定する。

**記録範囲:** docs branchのみ更新。private-data dumpは変更・転載しない。


## 17. 追加調査 Round 32 — `0x001322CC`の直接callerを確認

### 17.1 新しいcallsite

`0x130000-0x133FFF` listing内で、`0x001322CC`へのPC-relative literal参照とindirect callを1箇所確認した。

- `0x00132B06`: literal `0x001322CC`をR2へload
- `0x00132B08`: `JSR @R2`
- delay slot `0x00132B0A`: `MOV R14,R4`

このcallsiteは関数`0x00132AA8`のbody内にある。

### 17.2 引数の由来

`0x00132AA8`のentry付近では次の退避を行う。

- `0x00132AAA`: entry R4 → R14
- `0x00132AAE`: entry R6 → R13
- `0x00132AB0`: entry R5 → R12

`0x00132B08`直前までR5は別値で上書きされていない。従って`0x001322CC`呼び出し時は、

- R4 = `0x00132AA8` entry時のR4（R14）
- R5 = `0x00132AA8` entry時のR5（元の値を保持）

となる。これは`0x001322CC`が受け取る第2引数objectの生成元を、さらに上位callerへ遡るための足掛かりとなる。

### 17.3 `0x001322CC`内部との関係

`0x001322CC`はentryでR5をR14へ保持し、R4をR13へ保持する。

- `0x00132444`で`0x00134BE6`を呼ぶ際、R4には選択record pointer（R11）、R5には選択recordのbyte `+6`を渡す。
- `0x0013244C`で戻り値R0を、entry R5由来のR14+0x24へ保存する。
- 同関数内の他の処理でもR14をowner/object pointerとして使用する。

したがって今回見つけた`0x00132B08`は、Round31で追跡した`0x001322CC`の第2引数objectへ直接つながるcallerである。ただし、entry R5の実体がどのlist root／ownerに属するかは、`0x00132AA8`の上位callerを調べる必要がある。

### 17.4 Round 32の判定

- **確認済み:** `0x001322CC`への直接callsite `0x00132B08`を確認。
- **確認済み:** call時R4は`0x00132AA8` entry R4由来、R5はentry R5を保持。
- **確認済み:** `0x001322CC`内でentry R5由来pointerの`+0x24`へ`0x00134BE6`戻り値を保存。
- **未確定:** `0x00132AA8`の上位caller、entry R5 objectの初期化元／list root、R4 selected recordの生成元。

**次の調査:** `0x00132AA8`へのcaller xrefを同一chunk内で探し、entry R4/R5の生成元を追う。加えて`0x001322CC`内でentry R5の`+0x24`を読むloopが、どのlist rootから開始されるかを確定する。

**記録範囲:** docs branchのみ更新。private-data dumpのraw listingは転載しない。


## 18. 追加調査 Round 33 — `0x00132AA8`の上位参照検索

### 18.1 検索範囲

private dumpのchunk listingを使い、次の範囲で文字列化されたtarget address `00132AA8`／`132AA8`を検索した。

- `0x000000-0x017FFF`
- `0x100000-0x15FFFF`

上記範囲では、`0x00132AA8`を指す外部literal／xref候補は見つからなかった。

### 18.2 解釈上の注意

- `0x00132A20`付近の`BRA 0x00132AA8`は同一コード領域内のbranchであり、今回探している上位callerとは区別する。
- `0x00132AA8`は少なくとも`0x00132A20`側から到達可能な内部entryとして見えるが、外部callerが存在しないとはまだ言えない。
- 検索対象は上記2範囲に限定され、`0x018000-0x0FFFFF`は未走査。また、文字列化されたliteral以外のcomputed dispatch／table経由の参照もこの検索だけでは除外できない。

### 18.3 Round 33の判定

- **確認済み:** `0x000000-0x017FFF`および`0x100000-0x15FFFF`のchunk listingに、`0x00132AA8`を直接指す明示的xref候補は見つからない。
- **未確定:** 中間address範囲のxref、computed dispatch経由の入口、`0x00132A20`以外のentry route。

**次の調査:** 未走査範囲`0x018000-0x0FFFFF`を同じ方法で検索する。直接xrefがなければ、`0x00132A20`の上位callerおよび関数ポインタ／dispatch tableからentryへの到達経路を調べる。

**記録範囲:** docs branchのみ更新。private-data dumpのraw listingは転載しない。


## 19. 追加調査 Round 34 — AA8上位xrefの残存範囲検索とRAM snapshot照合（2026-12-09）

### 19.1 未走査ROM範囲の文字列／word検索

Round33で未走査としていた 0x018000-0x0FFFFF を、private-data branch data/split-rom-dump-0x4000 の連続listing ram-dumps/0x00000000-0x160000.txt（blob SHA 9286e2818a866fe1d2b27b58c2a677453c295d6a）から検索した。

検索対象:
- address文字列 00132AA8／132AA8
- wrapper候補 00132A20／132A20
- adjacent big-endian 16-bit word pair 0013 2AA8、0013 2A20、およびword orderを逆にした組
- low-word候補 2AA8／2A20

結果:
- address文字列の一致: 0件
- adjacent word pair: 0件
- low-word一致は33件。ただし全件がlisting上の実命令 MOV.B R2,@R10 または TST R10,R10 であり、pointer／table dataと判断できるものはなかった。

Round33の検索範囲（0x000000-0x017FFF、0x100000-0x15FFFF）と今回の範囲を合わせると、現在の連続listing収録範囲 [0x000000,0x160000) 全体で、AA8への通常のaddress文字列／standard absolute pointer pair／low-word table entryは見つからなかった。

### 19.2 既存11 RAM imageのpointer byte-pattern照合

private-data branchの次の11 imageを対象に、次の4 pointer値をbig-endian、little-endian、16-bit word-swapped等の4 byte orderで検索した。

pointer候補:
- 0x00132AA8
- 0x00132A20
- 0x001F5584
- 0x001F55A0

image:
- baseline-before-part-00.bin
- baseline-before-part-01.bin
- after-part-plus-16.bin
- after-part-plus-32.bin
- after-part-plus-48.bin
- after-part-plus-64.bin
- after-part-plus-65.bin
- boot-check.bin
- play1-check.bin
- play2-check.bin
- play3-check.bin

結果: 11 imageすべてで対象pointer byte-patternは0件。

これは保存済みimage内に対象pointerが見つからなかったという結果であり、実行時の一時pointer、未採取状態、別memory region／bankの不存在を証明しない。

### 19.3 private-data branch inventoryの再確認

private-data repositoryの次のbranch treeを確認した。
- main
- docs/ram-dump-index
- pikachu364-patch-1
- safety-check-workaround
- analysis/recomposer95-disasm

確認したtree path名には 0x001F55xx を覆うextract、または未収録ROM後半のraw ROM binaryは見つからなかった。main／docs indexには既存boot/play RAM imageがあるが、今回のpointer候補を含むdata fileは確認できない。これはrepository inventoryの結果であり、ローカル環境や未登録archiveに別データが存在しないという意味ではない。

### 19.4 Round 34の判定

- **確認済み:** 連続listingの0x018000-0x0FFFFFにAA8／A20のaddress文字列、標準absolute pointer pair、または対象low-word table entryは見つからない。
- **確認済み:** Round33と合わせ、現在の[0x000000,0x160000) listing全域で、明示的なAA8 xrefは未検出。
- **確認済み:** 既存11 RAM imageに0x00132AA8／0x00132A20／0x001F5584／0x001F55A0の対象byte-patternは見つからない。
- **未解決:** computed dispatch、runtime callback registration、selector table entry 7の実値、0x001F55A0のmemory region／bank／overlay関係。
- **結論:** 現在利用可能なstatic listingと保存RAM imageの範囲では、AA8の上位callerを直接確定できない。これ以上同じ形式のxref検索を繰り返す優先度は低く、対象addressの追加dumpまたは実行時traceへ移るべき段階。

**次の調査:**
1. 0x001F5564-0x001F5620のraw dumpとmemory map／bank情報を取得する。最低限0x001F55A0-0x001F55A3のbig-endian longwordが必要。
2. 実行時traceが可能なら、0x00130ADC entryでR9=7となるcallsiteを捕捉し、long[0x001F55A0]の値、indirect target、target入口のR4/R5/R6を記録する。
3. 0x001F55A0がA20（0x00132A20）なら、0x0012CCBC → 0x00130ADC → table[7] → A20 → AA8を確定する。異なる値なら実targetを追跡する。
4. 0x0043FB28+0x24に保存された0x00134BE6返却pointerのreaderを追い、16-byte record table側の用途を確認する。

**記録範囲:** docs branchのみ更新。source code、private-data ROM/RAM dump、実機状態は変更していない。


## 2026-12-09 Round 35 — callback selectorの実生成式をcaller命令列で確定（Round 25の補正）

### 35.1 対象listingと再確認範囲

- caller listing: private-data `ram-dumps/chunks-0x4000/0x12C000-0x12FFFF.txt`
  - blob SHA-1: `12a0f92143a025d22c5ceae5f0bbbebe332a106e`
  - 確認範囲: `0x0012CCB0-0x0012CCFA`
- dispatcher listing: private-data `ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt`
  - blob SHA-1: `436c6e5362f8f020417e1376afea522169ad33d3`
  - 確認範囲: `0x00130AEE-0x00130B84`

### 35.2 `0x0012CCBC` callerのR5は固定7ではない

Round 25では `0x0012CCBE MOV #7,R5` を根拠にselector=7としていたが、同じcallsite内でR5が上書きされることを見落としていた。次の命令列を連続して確認した。

```asm
12CCBC  MOV.L   [literal],R3       ; 0x00130ADC
12CCBE  MOV     #7,R5
12CCCA  MOV.B   @R13,R0            ; R13 = object + 0x0E
12CCCC  MOV.B   R0,@R15            ; 元byteを一時保存
12CCCE  EXTU.B  R0,R0
12CCD0  SHLR2   R0
12CCD2  SHLR2   R0                ; R0 = byte[object+0x0E] >> 4
12CCD4  AND     R0,R5              ; R5 = 7 & high_nibble
12CCD8  MOV.B   @(18,R14),R4       ; byte[object+0x12]
12CCDA  EXTU.B  R4,R4
12CCDC  MOV.B   @R15,R0            ; byte[object+0x0E]を復元
12CCDE  SHLL2   R4
12CCE0  SHLL2   R4                ; R4 = byte[object+0x12] << 4
12CCE2  AND     #15,R0             ; low_nibble = byte[object+0x0E] & 0x0F
12CCE4  JSR     @R3                ; 0x00130ADC
12CCE6  ADD     R0,R4              ; delay slot
```

従ってdispatcher entry時のselector（R5）は固定7ではなく、

`selector = (byte[object+0x0E] >> 4) & 7`

となる。上位nibbleの値0～15はselector 0～7へ折り畳まれる。selector 7となるのは上位nibbleが `0x7` または `0xF` の場合。slot 7を常時選択するというRound 25の説明は撤回する。

同じcallerでdispatcher entry R4は、

`part_list_index = (byte[object+0x12] << 4) + (byte[object+0x0E] & 0x0F)`

として構成される。R6=`byte[object+0x0F]`、R7=`byte[object+0x10]`。R4はdelay slot `0x0012CCE6`でlow nibbleを加算して完成する。

### 35.3 dispatcher側への伝搬とcallback table範囲

`0x00130ADC`はentry R5をR9へ保存する。従って今回のcallerではR9=上記selector式となる。`0x00130B24-0x00130B28`はR9をunsigned byte化し4倍してtable base `0x001F5584`へ加算し、`0x00130B40`でそのslotのlongwordを読み、`0x00130B46`でindirect JSRする。

- callback slot address: `0x001F5584 + selector*4`
- selector domain: 0～7（callerのAND #7による）
- table interval候補: `[0x001F5584, 0x001F55A4)`（8 × 4 bytes）
- slot 7 address: `0x001F55A0`。これは上位nibbleが `0x7` または `0xF` のときだけ選択される。

dispatcherはR12 low byteをpart-list indexとして `0x0043EAC0 + index*9` の9-byte listを走査し、list内のpart indexからR4=`0x00428D64 + part_index*0x134`を作る。callback呼び出しではR5=dispatcher entry R6、R6=dispatcher entry R7となる。今回のcallerに限ればR5=`byte[object+0x0F]`、R6=`byte[object+0x10]`がcallbackへ渡る。

### 35.4 A20仮説への影響とaddress重複の留保

- `0x001F55A0`がA20 `0x00132A20`を保持する可能性は残るが、selector 7の条件付き候補であり、常時到達経路ではない。
- callback slot 7の実longwordは未取得。したがって `0x0012CCBC → 0x00130ADC → table[7] → A20 → AA8` は未確定。
- `0x00134BE6`が `0x001F55A0`を16-byte record table baseとして使う命令列上の事実とのaddress重複も未解決。memory map／bank／overlay／時間的再利用を示すdumpがないため、alias等を断定しない。
- 現在の連続ROM listing `[0x000000,0x160000)`は `0x001F5584`の実データを含まない。保存済みRAM snapshotsにも対象pointer byte-patternは見つかっていないが、実行時tableの不存在を意味しない。

### 35.5 判定と次の調査

**確認済み**
- callerの初期値R5=7は `0x0012CCD4`で上書きされ、selectorは `(byte[object+0x0E] >> 4) & 7`。
- dispatcherが参照するcallback slotはselector 0～7の8-entry範囲。
- 同じcallerのpart-list indexは `(byte[object+0x12] << 4) + (byte[object+0x0E] & 0x0F)`。
- callbackへ渡るR5/R6は、caller側のobject+0x0F／+0x16由来byte。

**未解決**
- object+0x0Eの上位nibbleを生成／更新するwriterと、その実行時値分布。
- `0x001F5584-0x001F55A3`の実データ、8 callback target、memory region／bank／overlay。
- 8 slotのうちどれがA20/A14/A2A等を指すか、各selectorの製品上のevent意味。
- callback tableの初期化元・RAM pointer store・relocation／copy経路。
- A20入口R4/R5/R6の実行時値とpart indexの対応。

**次の作業**
1. `0x001F5584-0x001F5600`のraw dumpとmemory map／bank情報を取得し、8 slotすべてのlongwordを読む。
2. caller object+0x0Eのwriter／初期化元を逆引きし、上位nibbleとselector 0～7の到達条件を特定する。
3. caller objectの生成元を追い、+0x14/+0x15/+0x16/+0x18のfield writerとpart-list index生成を接続する。
4. `0x001F5584`の全reader/writer、startup initializer、RAM copy／relocationを調べる。直接literalだけでなくcomputed address storeを対象にする。
5. slot targetがA20の場合、entry R4/R5/R6とrecord indexを同時に照合する。異なる場合は実targetを追跡する。
6. `0x00134BE6`の16-byte table baseとのaddress重複は、memory mapとdumpが得られるまで未解決として保持する。

**記録範囲:** docs branchの文書のみを更新。private-data dump、ROM、source codeは変更しない。


## 2026-12-09 Round 36 — SH displacementの10進表記補正とcaller gateの追加確認

### 36.1 displacementの基数を統一

SH listingの `@(14,R14)`、`@(15,R13))、`@(16,R13))、`@(18,R14)` にあるdisplacementは10進数である。Round 35の初稿ではこれを16進offsetとして転記したため、以下のように訂正する。

- `@(14,R14)` = object + decimal 14 = object + `0x0E`
- `@(15,R13)` = object + decimal 15 = object + `0x0F`
- `@(16,R13)` = object + decimal 16 = object + `0x10`
- `@(18,R14)` = object + decimal 18 = object + `0x12`

従ってRound 35の式は次のとおり（既に本文中の式もこの表記へ訂正済み）。

`selector = (byte[object+0x0E] >> 4) & 7`

`part_list_index = (byte[object+0x12] << 4) + (byte[object+0x0E] & 0x0F)`

callback引数はR5=`byte[object+0x0F]`、R6=`byte[object+0x10]`。

### 36.2 selector 7の実到達条件をcaller gateまで絞る

同じcaller関数の直前にある次の命令列を確認した。

```asm
12CC9E  MOV.B   @(14,R14),R0       ; byte[object+0x0E]
12CCA2  EXTU.B  R0,R0
12CCA4  CMP/GE  R3,R0              ; R3 = 0x00F0
12CCA6  BT      12CCEC             ; >= 0xF0ならcallback callsiteをskip
12CCA8  MOV     #18,R0
12CCAA  MOV.B   @(R0,R14),R1       ; byte[object+0x12]
12CCAC  EXTU.B  R1,R1
12CCAE  CMP/GE  R9,R1              ; R9 = 4
12CCB0  BT      12CCFA             ; >= 4ならcallback callsiteをskip
...
12CCE4  JSR     @R3                ; 0x00130ADC
```

従ってこの既知callsiteでは `byte[object+0x0E] < 0xF0` が必要。mask式だけなら上位nibble `0x7`／`0xF`の両方でselector 7になるが、`0xF0-0xFF`は直前gateで除外される。よって**このcallsiteでselector 7が実際に選ばれる条件は `byte[object+0x0E] ∈ [0x70,0x7F]`**。Round 35の「0x7または0xF」は算術的mask結果としては正しいが、実際のcall到達条件を含めると0x7のみとなる。

同様に `byte[object+0x12] < 4` が必要であり、part-list index式から得られる範囲は0～63。これはdispatcher側のR12<64 gateとも整合する。

### 36.3 object base候補を命令列から特定

`0x0012CB20`の関数prologue前で、R4にはPC-relative literalから次のいずれかが設定され、その後 `0x0012CB3A MOV R4,R14` でobject baseとして保持される。

- `0x00422420`（literal load at `0x0012CB0E`）
- `0x00422438`（literal load at `0x0012CB1A`）

従ってselector source byteは、選択されたbaseに応じて `0x0042242E` または `0x00422446`。part-list index high byteは `0x00422432` または `0x0042244A`。callback引数byteはそれぞれbase+`0x0F`／base+`0x10`にある。

関数内では `0x0012CBDA`、`0x0012CBE2`、`0x0012CBEC`、`0x0012CC28`などがobject+`0x0E`へbyteを書き込む。したがって次はこの2つのRAM objectの初期化元・writer、および各branchが書く値を追う。製品上のfield名はまだ付けない。

### 36.4 判定と次の作業

- **確認済み:** displacementを10進からbyte offsetへ正しく換算した式。
- **確認済み:** 既知callsiteの直前gateはobject+`0x0E`<`0xF0`、object+`0x12`<4。
- **確認済み:** このcallsiteでselector 7となるbyte範囲は`0x70-0x7F`。
- **確認済み:** object baseは`0x00422420`または`0x00422438`。
- **未解決:** 2 objectの生成元／writer、selector 0～7の実行時分布、8 callback slotの実target、A20接続。

**次の作業:**
1. `0x00422420`／`0x00422438`を参照・初期化するcallerを追い、object+`0x0E`／+`0x12`のwriterを確定する。
2. 既存RAM snapshotで`0x0042242E`／`0x00422446`、`0x00422432`／`0x0042244A`の値を照合できるdumpがあるか確認する。
3. `0x001F5584-0x001F5600`のraw dump／memory map取得を継続し、8 callback targetを確定する。
4. selector 7がA20に対応する場合は、上記byte範囲とA20入口R4/R5/R6を実行時traceで対応付ける。

**記録範囲:** docs branchのみ更新。ROM/RAM dumpとsource codeは変更しない。




## 2026-12-09 Round 37 — callback caller objectを11 RAM snapshotで照合

### 37.1 対象データと照合方法

private-data branch `data/split-rom-dump-0x4000` のRAM snapshotを取得し、RAM base `0x00400000`として次のbyteを抽出した。

- object base候補: `0x00422420`、`0x00422438`
- selector source: base+`0x0E`
- callback R5 source: base+`0x0F`
- callback R6 source: base+`0x10`
- part-list index high byte: base+`0x12`

対象はboot/play 4 snapshotとPART+系列7 snapshot。各fileは262,144 bytes。snapshot原本は変更していない。

### 37.2 抽出結果

| Snapshot | base `0x00422420` +0E | base `0x00422438` +0E | base `0x00422438` +0F | base `0x00422438` +0x12 | selector / part-list index | 判定 |
|---|---:|---:|---:|---:|---|---|
| boot-check | F5 | F5 | 02 | 01 | 7 / 21 | +0E gateでskip |
| play1-check | F5 | F5 | 02 | 01 | 7 / 21 | +0E gateでskip |
| play2-check | F5 | F5 | 02 | 01 | 7 / 21 | +0E gateでskip |
| play3-check | F5 | F5 | 02 | 01 | 7 / 21 | +0E gateでskip |
| baseline-before-part-00 | F5 | F5 | 7F | 00 | 7 / 5 | +0E gateでskip |
| baseline-before-part-01 | F5 | BF | 79 | 00 | 3 / 15 | 2つのbyte/index gateを通過 |
| after-part-plus-16 | F5 | F5 | 7F | 00 | 7 / 5 | +0E gateでskip |
| after-part-plus-32 | F5 | F5 | 7F | 00 | 7 / 5 | +0E gateでskip |
| after-part-plus-48 | F5 | F5 | 7F | 00 | 7 / 5 | +0E gateでskip |
| after-part-plus-64 | F5 | F5 | 7F | 00 | 7 / 5 | +0E gateでskip |
| after-part-plus-65 | F5 | F5 | 7F | 00 | 7 / 5 | +0E gateでskip |

全11 snapshotでbase `0x00422420`の+0EはF5。base `0x00422438`も10 snapshotではF5であり、唯一の例外は`baseline-before-part-01.bin`のBF。BFの上位nibble Bからselector=3、下位nibble Fと+0x12=0からpart-list index=15となる。+0E< F0、+0x12<4の2条件はこのsnapshotで成立する。callbackへ渡る候補byteはR5=79、R6=00。

### 37.3 実行条件上の留保

- callerは`0x0012CC9E-0x0012CCA6`で+0EがF0以上ならdispatchをskipする。F5はこの条件でskipされるため、selector式だけから「slot 7が実行された」と解釈しない。
- `baseline-before-part-01.bin`では+0E=BF、+0x12=00で、この2つのlocal gateは通過する。しかしその後の`0x0012CCB2-0x0012CCB8`はglobal byte `0x010730D4`を検査する。このaddressはsnapshot範囲`[0x00400000,0x00440000)`外なので、保存snapshotからglobal gateの値は確認できない。従ってcallback実行そのものは未証明。
- `baseline-before-part-01.bin`はprivate-data branch上でfetchでき、blob SHA-1 `9b046050b38119252300756fe3abbd5de400861c`を確認したが、現行`ram-dumps/README.md`および`manifest.json`には登録されていない。既存docsに記録された未掲載状態と一致するため、正式な6 snapshot seriesとは分けて扱う。
- 他10 snapshotのblob SHA-1は、boot-check `cd6e0d5d4f9b13cea30b1578acd46aacd3bfff9a`、play1 `256fe95f7b287b55c2d0a3e2e48c0c487a96b89a`、play2 `5264208b6e7001fa0349166901faaa88d364bbc2`、play3 `95d796905c1965bd1623ddd905cea17230a5024a`、baseline00 `6b0e50c2e57d3c2ec8f7e5a2587ed7b12b17d12a`、after16 `c73b91d17c9164749698651400c56e6627e077e3`、after32 `aed3fbf81d6ad869580a7cd7ae9faf86c3c43587`、after48 `abdf387ccecfdcc7ef0770199a6de3c352dded14`、after64 `7e1b92704a1e14ca355841ada414acff77ea2dd4`、after65 `6c003a36709c9570a95633a4099fdeb10aa9ea63`。

### 37.4 判定と次の作業

- **確認済み:** 11 snapshotのobject field値。base`0x00422420`は全点F5、base`0x00422438`はbaseline-before-part-01のみBF。
- **確認済み:** baseline-before-part-01の値からselector=3、part-list index=15、callback引数候補R5=79／R6=00が算出される。
- **未確認:** global gate `0x010730D4`、実際に`0x00130ADC`が実行されたか、selector3のcallback target。
- **未解決:** callback table 8 slotの実値、table初期化元、A20との接続、RAM objectの生成元。

**次の作業:**
1. `0x00422420`／`0x00422438`を設定する直前のbranchと、+0E/+0x12のwriterを逆引きする。
2. `0x010730D4`のwriter／readerと、対象snapshot外のmemory regionを調べる。
3. callback slot 3（`0x001F5590`）を含む`0x001F5584-0x001F5600`のraw dump／memory mapを取得する。slot 7だけに絞らず8 entryを読む。
4. `baseline-before-part-01.bin`はmanifest未掲載のため、採取条件と原本管理状態を確認してから証拠の重みを判断する。

**記録範囲:** docs branchのみ更新。private-data snapshot原本は変更しない。




## 2026-12-09 Round 38 — dispatcher caller objectの初期化元とbuffer pointerを確認

### 38.1 2つのobject baseを設定する処理

private-data listing `ram-dumps/chunks-0x4000/0x12C000-0x12FFFF.txt`（blob SHA-1 `12a0f92143a025d22c5ceae5f0bbbebe332a106e`）で、`0x0012C96C-0x0012C994`を確認した。

- `0x0012C96C`でR9=84を設定し、`0x0012CE04`を呼ぶ。
- 次にR5=`0x00422450`、R4=`0x00422420`を設定して`0x0012CA6A`を呼ぶ。
- 続いてR5=`0x00422578`、R4=`0x00422438`を設定して同じ`0x0012CA6A`を呼ぶ。
- 後続でbyte `0x00422545`を0、`0x0042266D`を1に設定し、`0x0012E980`へtail-jumpする。

このsetup pathは、dispatcher caller内で使われる2 object baseと、それぞれに対応する別buffer pointerを設定する。

### 38.2 `0x0012CA6A` initializerのfield書き込み

`0x0012CA6A-0x0012CA80`:

- R6=0を設定。
- object base+0、+2、+4、+8、+10、+12へzeroを書き込む。
- `MOV.B R6,@(18,R4)`でobject+decimal18=`+0x12`をzeroにする。
- `0x0012CA7E RTS`のdelay slot `0x0012CA80 MOV.L R5,@(20,R4)`でobject+decimal20=`+0x14`へbuffer pointerをlongword storeする。

従って確認済みの初期化対応は次のとおり。

| object base | +0x14 buffer pointer |
|---|---|
| `0x00422420` | `0x00422450` |
| `0x00422438` | `0x00422578` |

両object baseの差は`0x18` byte。object+0x14はbuffer pointer fieldであり、selector byteではない。selector sourceは引き続きobject+0x0E。initializerは+0x12をzeroにするが、+0x0Eはこのhelper内では書かない。

### 38.3 共通handlerとの接続

- `0x0012CB08`と`0x0012CB14`は、それぞれR4 input byteをstack経由でR5へ移し、object base `0x00422420`／`0x00422438`をR4へ設定してcommon body `0x0012CB20`へbranchする。
- `0x0012CB3A MOV R4,R14`でobject baseをR14へ保持する。
- 共通body内の`0x0012CCBC`が`0x00130ADC`を呼ぶ。selector sourceはobject+0x0E、part-list index high byteはobject+0x12、callback input bytesはobject+0x0F／+0x10。
- object+0x14 pointerは同じhandler内で`MOV.L @(20,R14),R4`（例:`0x0012CC50`）として読み出される。したがって+0x14はbuffer pointerとして使われることを、initializerとreaderの両方から確認できる。

### 38.4 判定と次の調査

- **確認済み:** `0x0012C96C` setup pathが2 objectを初期化するhelperへ渡すbase/buffer pair。
- **確認済み:** `0x0012CA6A`はobject+0x12をzero初期化し、object+0x14へbuffer pointerを設定。
- **確認済み:** `0x0012CB08`／`0x0012CB14`はそれぞれのobject baseをcommon handlerへ渡す。
- **未解決:** `0x0012CB08`／`0x0012CB14`への上位caller／登録元、object+0x0Eの全writer、object+0x12の後続writer、global gate `0x010730D4`。

**次の作業:**
1. `0x0012CB08`／`0x0012CB14`を呼ぶinterrupt／callback／table経路を追い、両objectの選択条件を確定する。
2. object+0x0Eを更新する入力経路と、object+0x12をzero以外へ変更するwriterを探す。
3. `0x00422450`／`0x00422578` bufferのreader/writerを追い、part-list indexの構成元を調べる。
4. `0x010730D4`のsetterとRAM snapshot外のmemory regionを確認する。

**記録範囲:** docs branchのみ更新。private-data dump／snapshotとsource codeは変更しない。




## 2026-12-09 Round 39 — global gate `0x010730D4`のsetter/getter/clearとcallerを特定

### 39.1 検索範囲

private-dataの全連続ROM listing `ram-dumps/0x00000000-0x160000.txt`（blob SHA-1 `9286e2818a866fe1d2b27b58c2a677453c295d6a`、範囲`[0x000000,0x160000)`）を対象に、literal `0x010730D4`およびroutine target `0x0013AF72`／`0x0013AF98`／`0x0013ADA4`／`0x0013AD94`の参照を抽出した。

### 39.2 setter `0x0013AF72`

命令列`0x0013AF72-0x0013AF96`:

- `0x0013AF72`でR4をunsigned byte化し、`0x0013AF76 TST`。
- `0x0013AF78 BT 0x0013AF7C`のdelay slot `0x0013AF7A MOV #1,R4`により、分岐の有無にかかわらずR4=1となる。
- `0x0013AF7C-0x0013AF84`で`0x010730D4`へR4=1をstoreする。
- R4=1のまま`0x0013AF80 CMP/EQ #1`を通過し、`0x0013AF86`で`0x00132068`を呼び、`0x0013AF8E`から`0x00044504`へtail-jumpする。

従って確認した命令列上、setterは入力R4の値にかかわらず`0x010730D4=1`を設定し、node/object initializer `0x00132068`を呼ぶ。

### 39.3 getter `0x0013AF98`

`0x0013AF98 MOV.L [literal],R3`で`0x010730D4`のaddressを取得し、`0x0013AF9A RTS`のdelay slot `0x0013AF9C MOV.B @R3,R0`でbyteを読み出す。R0が戻り値となる。

確認できた直接caller:

- `0x000D116C`（`0x0D0000-0x0D3FFF`）
- `0x0010AEB0`（`0x108000-0x10BFFF`）
- `0x00111798`（`0x110000-0x113FFF`）

さらに`0x0012CCB2`はgetterを介さず`0x010730D4`を直接readし、zeroなら`0x00130ADC`呼び出しをskipする。

### 39.4 clear path

- `0x0013ADA4`（`0x0013ADA4-0x0013ADC8`）は複数のshared stateをclearし、`0x0013ADC8`のRTS delay slotで`0x010730D4=0`をstoreする。
- callerは`0x00131786`。
- 別routine `0x0013AD94`は`0x010730D5`、`0x0042DBD8`、`0x010730EC`をclearするが、`0x010730D4`はclearしない。callerは`0x00131802`。

### 39.5 setter caller

- `0x0011330C`は`0x0013AF72`をJSRし、delay slotでR4=0を渡す。
- `0x001391BC`はrecord pointer R4の`+0xF6` byteをR4へloadして`0x0013AF72`へtail-jumpする。

setter側はどちらの入力でもR4=1へ上書きするため、現時点で`+0xF6` byteの値がglobal flagの設定値としてそのまま使われるとは解釈しない。両callerがどの条件・製品状態で実行されるかは別途追跡する。

### 39.6 判定と次の作業

- **確認済み:** `0x010730D4`のsetter `0x0013AF72`、getter `0x0013AF98`、clear path `0x0013ADA4`。
- **確認済み:** setterはR4を1へ強制し、`0x00132068`を呼ぶ。clear routineはRTS delay slotでD4へ0をstore。
- **確認済み:** setter callerは`0x0011330C`と`0x001391BC`、getter callerは`0x000D116C`、`0x0010AEB0`、`0x00111798`。clear callerは`0x00131786`。
- **未解決:** 各callerの上位caller・到達条件、D4の製品上の意味、RAM snapshot時点の値、D4とselector callbackの実行頻度の関係。

**次の作業:**
1. `0x001391BC`を呼ぶcallerを追い、record+`0xF6` byteの生成元とsetter到達条件を調べる。
2. `0x0011330C`のcallerと`0x00131786` clear pathの起動条件を追う。
3. getter caller `0x000D116C`／`0x0010AEB0`／`0x00111798`がD4を参照する目的を比較する。
4. D4が1となる状態で`0x0012CCBC`から`0x00130ADC`へ到達するか、実行時traceまたは該当RAM regionで確認する。

**記録範囲:** docs branchのみ更新。ROM/RAM dumpとsource codeは変更しない。

## 40. 追加調査 Round 40 — receive queueからselector／buffer parserまでの経路（2026-12-09）

### 40.1 object+0x0E writerの上流

object 0x00422420／0x00422438の+0x0E byteは、2つの独立したreceive ring bufferから読み出されたbyteをcommon handler 0x0012CB20へ渡す経路で更新される。

| path | ring buffer base | read index | write index | wrapper | object base |
|---|---:|---:|---:|---|---:|
| 1 | 0x00408412 | 0x0040840E | 0x00408410 | 0x0012CB08 | 0x00422420 |
| 2 | 0x00409820 | 0x0040981C | 0x0040981E | 0x0012CB14 | 0x00422438 |

- 0x00042D94はqueue 1、0x00042E5Cはqueue 2のreader。read indexとwrite indexを比較し、empty時はR0=0xF1A7を返す。
- dataがある場合はring bufferから1 byteをR4が指すstack localへcopyし、read indexを1増加して0x0FFFでwrapする。buffer長は0x1000 byte。
- caller 0x00116CFA／0x00116D46はreaderへR4=R15を渡す。R0=0の場合に限り、続く0x00116D02／0x00116D4Eがstack byteをR4として0x0012CB08／0x0012CB14を呼ぶ。
- wrappersはそれぞれobject base 0x00422420／0x00422438を選び、入力byteをcommon body 0x0012CB20へ渡す。common bodyがobject+0x0Eを更新し、selector gate／callback dispatchへ進む。

### 40.2 11 RAM imageでのqueueとselector state

- 11 imageすべてでqueue 1／queue 2のread indexとwrite indexは一致し、capture時点のqueueはempty。
- baseline-before-part-01.binではqueue 2のindexが0x0471/0x0471。最後に消費した位置のbuffer byteは0x00だが、object 0x00422438+0x0Eには0xBFが残っている。したがって0xBFは未読queue byteではなく、保持されたparser stateである可能性が高い。
- 同snapshotのobject 0x00422438では+0x0E=0xBF、+0x12=0x00、+0x0F=0x79、+0x10=0x00。local gateを通る場合、selector=(0xBF>>4)&7=3、part-list index=(0x00<<4)+(0xBF&0x0F)=15、callback args候補R5=0x79／R6=0x00となる。
- ただしglobal gate 0x010730D4のcapture時値はRAM image範囲外。local gate条件が満たされることだけで0x00130ADCが実行されたとは断定しない。

### 40.3 object+0x14 buffer parser

object+0x14はselectorではなくbuffer pointer。object 0x00422420はbuffer 0x00422450、object 0x00422438はbuffer 0x00422578を指す。

- 0x001212E4はbufferを初期化し、buffer+0xE1へ0xF0、buffer+0xC4へcallback 0x0012105Cを設定する。
- 0x0012130Cはbuffer+0xE1をbuffer+0xE0へ移し、入力R5をbuffer+0xE1へstoreした後、buffer+0xC4のfunction pointerへtail-jumpする。
- 0x00121334はbuffer+0xEE／+0xEDを検査し、stateに応じて0x000C91F8を呼ぶか、buffer+0xB4 descriptorの+4にあるcallbackを呼ぶ。
- 既存extract 0x001E1800-0x001E4DFFで、buffer 0x00422578の+0xB4 descriptor 0x001E4600を確認。descriptor+4は0x001214D0。buffer+0xB8 descriptor 0x001E46CCの+4は0x001226E6。buffer+0xBCは0x001E0D30を指すが、このaddressを覆うextractは現行archiveにない。
- 0x001214D0はbuffer+0xD8の上位nibbleに応じてparser handlerを選ぶ。snapshotのbuffer 0x00422578+0xD8=0x10はhandler 0x00121556に対応する。buffer+0xC4には0x00121252が格納されている。
- buffer baseから始まる42-longword callback arrayを0x001219C4が走査するが、既存11 imageではbuffer 0x00422578／0x00422450の両arrayとも42 entryすべてzero。

### 40.4 part-record index／flags path

- 0x001213F8はbuffer+0xEF flagsとbuffer+0xE8 part indexを読み、flagsが立っている場合にpart-record array 0x00428D64 + index*0x134を選び、0x0012C5FC／0x0012C662／0x0012C61A／0x0012C6D8／0x0012C632／0x0012C744を呼ぶ。
- 0x00122900 familyのhandlerはmapping table 0x001F528Cを参照し、buffer+0xDB／+0xE8へmapped indexをstoreし、buffer+0xEF flagsを更新する。0x00122900の一経路ではpart-record pointer 0x00428D64 + index*0x134をbuffer+0xC0へstoreする。
- buffer+0xC0は他handlerで0x00410F24／0x00410F45等の別table pointerにも使われるため、常にpart-record pointerとは限らない。
- snapshotのbuffer 0x00422578は+0xDB=1、+0xDD=0x1A、+0xE8=0、+0xEF=0、+0xED=3、+0xE1=1。従ってこのsnapshotでは0x001213F8のpart-record update flagsは立っていない。
- 0x001F528C mapping tableの実dataと0x00122900 familyの動的callback登録元は未取得。buffer+0xE8 indexは0x0012CB20のselector／part-list index式とは別fieldであり、混同しない。

### 40.5 Round 39 gate semanticsの訂正

Round39 §39.5の「setterはどちらの入力でもR4=1へ上書きする」という記述は誤り。0x0013AF72の命令列は次の動作。

- EXTU.B R4,R3 → TST R3,R3 → BT 0x0013AF7C。入力R4=0ならBTでMOV #1,R4をskipし、0のまま。
- 入力R4がnonzeroならBTは不成立でMOV #1,R4を実行し、1へ正規化。
- したがって0x0011330C（R4=0）はD4をclearする。0x001391BCはrecord+0xF6がzeroならD4=0、nonzeroならD4=1として0x0013AF72へ渡す。
- D4=1 branchは0x00132068 node pool initializerを呼ぶ。0x0012CCB2はD4=0の場合にcallback dispatchをskipする。

この訂正により、Round39の「両callerがD4=1を設定する」という解釈を撤回する。0x001391BCの上位callerとrecord+0xF6の生成元は引き続き未解決。

### 40.6 16-byte record pointer snapshotの補足

baseline-before-part-01.binの0x0043FB4C（workspace 0x0043FB28+0x24）には0x001FB9B0が格納されている。他の10 imageではzero。0x001FB9B0 = 0x001F55A0 + 0x641*0x10であり、0x00134BE6の16-byte table branchと整合する。pointerを設定した正確なcaller／イベント、reader、record内容は未確定。

### 40.7 次の調査

1. 0x001F528C-0x001FB9C0を同一bank情報付きでdumpする。mapping table、mask table、callback slots、0x001F55A0 record tableのindex 0x641までを含める。
2. 0x001E0D30-0x001E0D60を追加取得し、buffer+0xBC descriptorとcallback targetを確認する。
3. 0x00122900 familyの動的caller／callback registrationを追い、mapping table 0x001F528Cのindex変換とbuffer+0xE8／+0xEF writerを確定する。
4. 0x001391BC／0x0011330C／0x00131786の上位callerを追い、D4の実行条件とselector dispatchへの影響を確認する。
5. 0x0043FB28+0x24に保存された0x001FB9B0のreaderを追い、mapped record tableの用途を確定する。

**記録範囲:** docs branchのみ更新。source code、private-data ROM/RAM dump、実機状態は変更していない。
