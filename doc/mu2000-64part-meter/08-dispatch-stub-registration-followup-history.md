# 08-dispatch-stub-registration-followup.md — 詳細調査履歴

> このファイルは旧文書の本文・根拠・調査経緯を保存する履歴資料です。本文中の「現時点の結論」「未解決事項」「次の調査」は記録当時の状態であり、現在の結論を示すものではありません。現行のテーマ別整理は [08-dispatch-stub-registration-followup.md](./08-dispatch-stub-registration-followup.md)、調査全体の現行結論は [CURRENT-FINDINGS.md](./CURRENT-FINDINGS.md)、現在の作業は [ACTIVE-TASK.md](./ACTIVE-TASK.md) を参照してください。

---

# Dispatch stub登録・選択元の追跡（2026-12-08）

## 調査対象と目的

対象として指定されたアドレスは `0x0012CF98`、`0x0012CFB8`、`0x0012CFC0`、`0x0012CFC8`、`0x0012CFCE`。直接callsiteの探索ではなく、stub addressを保持するtable／descriptor、その初期化・登録、選択条件、record base／index、上位callerを追跡する。

## 今回確認した命令列

根拠ROM listing: private-data branch `data/split-rom-dump-0x4000`。

- `ram-dumps/chunks-0x4000/0x12C000-0x12FFFF.txt` — blob SHA `12a0f92143a025d22c5ceae5f0bbbebe332a106e`
- `ram-dumps/chunks-0x4000/0x128000-0x12BFFF.txt` — blob SHA `209f785aa6fe64c91ae5ccff1924d43594358e2f`
- `ram-dumps/chunks-0x4000/0x050000-0x053FFF.txt` — blob SHA `573aa057fa790cb2969a2e49d59309809ef535b1`

### 1. `0x0012CF98` は独立entryではない

`0x0012CF96 RTS` のdelay slotにある `0x0012CF98 MOV.L @R15+,R14`。したがって、指定リスト中のCF98をdispatch stubとして扱わない。隣接する `0x0012CF9A` は別処理の開始点で、record baseをR4として扱うhelperである。

### 2. `0x0012CF9A` helper

命令列の要点:

- `0x0012CF9C..0x0012CFA4`: `base+0xDE` byteと`base+0xDD` byteを読む。
- `0x0012CFA8`: literal `0x00F6`をR3へロード。
- `0x0012CFAA`: `base+0xF6` addressを作る。
- `0x0012CFAE..0x0012CFB0`: `byte[base+0xF6+byte[base+0xDE]]`をR5へ読む。
- `0x0012CFB2..0x0012CFB4`: `0x000CA0D0`へtail-jump。

これはCFB8等のentryと同一の選択経路だとはまだ証明されていない。

### 3. 指定された残り4 entryのtail-jump先

| entry | 命令列上の処理 | 次のtarget |
|---|---|---|
| `0x0012CFB8` | R0=`0xF6`、R3にtargetをload、`JMP @R3`。delay slotで`R4=byte[base+0xF6]` | `0x000D0C40` |
| `0x0012CFC0` | R0=`0xF7`、`JMP @R3`。delay slotで`R4=byte[base+0xF7]` | `0x000D0BA4` |
| `0x0012CFC8` | `0x0012B6F8`をR3へloadして`JMP @R3` | `0x0012B6F8` |
| `0x0012CFCE` | `0x0012B704`をR3へloadして`JMP @R3` | `0x0012B704` |

さらに `0x0012B6F8` は `0x0005337E` をR3へloadして `JMP @R3`、`0x0012B704` は `0x00053208` をR3へloadして `JMP @R3`。従ってCFC8／CFCEの命令上の経路はそれぞれ `CFC8 → 12B6F8 → 05337E`、`CFCE → 12B704 → 053208` とつながる。target routineの製品上のイベント名や、これらを選ぶ条件は未確定。

### 4. 登録table／descriptor探索の現在地

- 既存のROM listing 88 chunkに対するstub address文字列literal参照探索では、別chunkからの通常の直接参照は未検出。
- 連続big-endian 32-bit word pairとしての `0012 CFB8`、`0012 CFC0`、`0012 CFC8`、`0012 CFCE` 等も既存走査では未検出。
- これらの未検出は、word順序違い、relative offset、分割descriptor、RAM上での組み立て・登録、tableを介する間接選択の不存在を意味しない。
- 現時点で、stub群を保持するtable／descriptor、初期化・登録処理、selector条件、上位caller、record baseの生成元、record indexは特定できていない。
- `0x0012CFB8`のdelay slotが読む値は命令列上 `byte[base+0xF6]`。ただし、fieldの製品上の意味・PART操作との対応は未確定。

## 次の調査手順

1. CFB8/CFC0/CFC8/CFCEそれぞれのentryに入るR4・他引数の定義域を、間接JSR/JMP caller側から追う。entryを一つの共通callerに属すると仮定しない。
2. `0x000D0C40`、`0x000D0BA4`、`0x0005337E`、`0x00053208`の呼出し規約と、呼出し側が期待するrecord layoutを比較する。
3. absolute pointer以外の候補（16-bit relative offset、word order違い、tagged descriptor、RAM runtime registration）を調べる。特にtable baseをPC-relativeで取得する処理と、table entryをindexで選ぶ処理を追う。
4. record stride／indexが確定するまでは、隣接する64件・stride `0x134` の別走査routineとの接続を推定しない。
5. `base+0xF6` writer／readerを逆引きし、PART＋／PART－の実機前後snapshotまたは実行traceと照合する。

## 完了条件に対する進捗

| 項目 | 状態 |
|---|---|
| stub実体・tail target | 一部確認済み（CF98はentryではない） |
| 登録table／descriptor | 未特定 |
| 初期化・登録処理 | 未特定 |
| 選択条件 | 未特定 |
| record base／index | 未特定 |
| `base+0xF6`の命令上の読み出し | CFB8で確認済み |
| fieldの製品上の意味 | 未確定 |
| 上位callerとの関係 | 未特定 |

現時点では完了条件未達。確認済みの命令列と未解決事項を分離して継続する。


## 追加調査 Round 2 — 直前の64-record loopを命令列で分離

追加根拠: `ram-dumps/chunks-0x4000/0x12C000-0x12FFFF.txt`（SHA `12a0f92143a025d22c5ceae5f0bbbebe332a106e`）。

`0x0012CF26..0x0012CF96`のroutineは、次のrecord走査を行う。

- `0x0012CF32`: R10=64。
- `0x0012CF38`: R14=`0x00428D64`を初期baseとしてロード。
- `0x0012CF2A`: R13=0。
- `0x0012CF3C`／`0x0012CF60`: R4=R14として、それぞれR12=`0x00132150`、R11=`0x00134644`を間接JSR。
- `0x0012CF5C`／`0x0012CF80`: literal stride `0x0134`をR3へロード。
- `0x0012CF5E`／`0x0012CF84`: R14をstride `0x134`ずつ進める。
- `0x0012CF82`: R13を2ずつ増やし、`0x0012CF88 CMP/GE R10,R2`で64に達するまで反復。

従ってこのroutine自体は、base `0x00428D64`からstride `0x134`で64 records（index 0..63）を2 recordsずつ処理する。各record baseは `0x00428D64 + index*0x134`。ただしR13はrecord indexそのものではなく、2ずつ進むループカウンタ。

**重要な分離:** このloopは `0x0012CF96 RTS`で終了し、次の `0x0012CF9A` helperへfall-throughしない。またloop内で間接JSRされる先は `0x00132150`／`0x00134644`であり、CFB8/CFC0/CFC8/CFCEを呼ぶ命令はこのloop内にない。したがって、`0x00428D64`／stride `0x134` は現時点でstub群のrecord baseと同定できない。**候補となる別routineのrecord table**として記録し、stub群への接続は未確認のままとする。



## 追加調査 Round 3 — 候補record領域のRAM field snapshot照合

対象: private-data branch `data/split-rom-dump-0x4000/ram-dumps` の7 RAM snapshot（baseline-before-part-00、baseline-before-part-01、PART+ 16/32/48/64/65）。

snapshotは262,144 bytesで、RAM address `0x00400000`をoffset 0とする対応を、既知差分byte `0x00422357`（baseline00で`0x30`、baseline01で`0x90`）との照合で確認した。この対応で、仮候補record table `0x00428D64`（offset `0x28D64`）、stride `0x134`、64 recordsを抽出した。

7 snapshot全てで、64 recordsそれぞれの `+0xF6` byteと `+0xF7` byteは全件 `0x00`。また `+0xDD` の非zero値はindex 1=29、2=65、4=51、9=69、10=80、11=76、`+0xDE` の非zero値はindex 4=56で、7 snapshot間で同じだった。

**判定:** `0x00428D64 + index*0x134` はCF26 loopが処理する64-record領域として確定するが、この領域のF6/F7は現存7 snapshotでは全件0。従って、これをCFB8/CFC0のselector byte供給元と結び付ける根拠は弱く、現時点ではstub群のrecord baseと同定しない。capture時点の値であるため、別時点・別record base・実行中の一時値まで否定するものではない。

RAM snapshot file SHA:

| Snapshot | Blob SHA |
|---|---|
| baseline-before-part-00.bin | `6b0e50c2e57d3c2ec8f7e5a2587ed7b12b17d12a` |
| baseline-before-part-01.bin | `9b046050b38119252300756fe3abbd5de400861c` |
| after-part-plus-16.bin | `c73b91d17c9164749698651400c56e6627e077e3` |
| after-part-plus-32.bin | `aed3fbf81d6ad869580a7cd7ae9faf86c3c43587` |
| after-part-plus-48.bin | `abdf387ccecfdcc7ef0770199a6de3c352dded14` |
| after-part-plus-64.bin | `7e1b92704a1e14ca355841ada414acff77ea2dd4` |
| after-part-plus-65.bin | `6c003a36709c9570a95633a4099fdeb10aa9ea63` |



## 追加調査 Round 4 — RAM上の絶対pointer候補と既存descriptor資料の照合

### 1. 7 RAM snapshot内のstub address検索

baseline-before-part-00/01、after-part-plus-16/32/48/64/65の7ファイルをbase64 decodeし、次のentry addressについて32-bit big-endian、16-bit word順swap、32-bit little-endianの各byte列を全262,144 bytesから走査した。

- `0x0012CF9A`、`0x0012CFB8`、`0x0012CFC0`、`0x0012CFC8`、`0x0012CFCE`
- chain中継点 `0x0012B6F8`、`0x0012B704`

7 snapshotすべてで一致位置なし。これは保存されたRAM imageにこれらの値が通常の32-bit absolute pointer形式で現れないという結果であり、runtime時の一時登録、別capture条件、relative/tagged形式の不存在を証明しない。

### 2. 既存の0x001F系descriptor／table extractsとの照合

以下の既存RAM dump extractsを調べ、stub entryのaddress文字列と、連続16-bit word pair `0012 CFB8`等（word順逆も含む）を検索したが一致しなかった。

- `0x001F4100-0x200.txt` SHA `91c7f6d8905c9980208dd4540a263e6487eed1cc`
- `0x001F41A0-0x20.txt` SHA `6a63122ce5df711cad799843df27bc933d20c5a5`
- `0x001F41C0-0xA00.txt` SHA `e36afe33fe352fb12e2b05979d652023910d41bd`
- `0x001F4728-0x20.txt` SHA `901a880900abb9433ffbe77df73154ffa404d8a4`
- `0x001F4B00-0x200.txt` SHA `cd2ea48b4760d7d108e4ab664b1f967d948de135`
- `0x001F4BB8-0x400.txt` SHA `fd44eaeb7fb358460b7a145876c0a2fb16dbd93c`

既存資料§20.56の `0x001F41C0` 12-record callback tableは、`+0x04`に `0x0012D5C0`以降のcallbackを保持する別descriptorであり、今回のCF9A/CFB8/CFC0/CFC8/CFCEとは一致しない。これを今回のstub群の登録元とみなす根拠はない。

**判定:** 既知の1F系descriptor extractsと保存RAM snapshotsから、対象stub群を保持するabsolute pointer tableは見つかっていない。次の焦点は、未調査のdescriptor領域・relative/tagged offset形式・table baseを動的に組み立てる共通dispatcher。



## 追加調査 Round 5 — `work+0xBC` descriptor cursorの発見

### 1. 共通dispatch経路

ROM listing `0x00120000-0x123FFF`（private-data chunk SHA `f9c51cd63af4948af7ddd6336447f55b6af6b9e0`）で、次の命令列を確認した。

**`0x00121A6C` dispatch routine**

```asm
121A6C  2FE6  MOV.L   R14,@-R15
121A6E  6E43  MOV     R4,R14          ; R14=record base
121A70  9017  MOV.W   @(46,PC),R0     ; = 00D2
121A74  06EC  MOV.B   @(R0,R14),R6   ; R6=byte[base+0xD2]
121A76  70EE  ADD     #-18,R0        ; 00D2 -> 00C0
121A7C  D30B  MOV.L   @(44,PC),R3    ; = 0012F57C
121A7E  05EE  MOV.L   @(R0,R14),R5  ; R5=long[base+0xC0]
121A80  430B  JSR     @R3             ; call 0012F57C
121A82  34EC  ADD     R14,R4          ; delay: R4=base+0xA8
121A84  900E  MOV.W   @(28,PC),R0     ; = 00BC
121A86  02EE  MOV.L   @(R0,R14),R2  ; R2=long[base+0xBC]
121A88  5321  MOV.L   @(4,R2),R3    ; R3=long[descriptor+4]
121A8A  430B  JSR     @R3             ; call selected descriptor callback
121A8C  64E3  MOV     R14,R4          ; delay: callback receives record base
121A8E  900A  MOV.W   @(20,PC),R0     ; = 00F2
121A92  05EC  MOV.B   @(R0,R14),R5
121A94  D306  MOV.L   @(24,PC),R3    ; = 000ACC8C
121A98  04EC  MOV.B   @(R0,R14),R4  ; R0 decremented to 00F1
121A9A  432B  JMP     @R3
```

従って、descriptor callbackは `*(long *)(base+0xBC) + 0x04` から取得され、`JSR @R3`される。delay slotでR4=record baseが渡る。CFB8のように`base+0xF6`を読むstubと呼出し規約が整合する。ただし、現時点ではdescriptor+4の実値がCFB8等のどれかは未確認。

### 2. descriptor cursorの更新と登録処理

- `0x00121E48`: `descriptor=long[base+0xBC]`を読み、`callback=long[descriptor+4]`を`0x00120144`と比較。異なる場合は`index=byte[descriptor+8]`を取り、`long[base+index*4]=callback`を書き込む。
- `0x00122038..0x0012203E`: `long[base+0xBC]`を読み、+16して同じフィールドへstore。
- `0x00122130..0x00122136`: 同様に`long[base+0xBC]`を+16してstore。

これは、base+0xBCが単なる固定descriptor pointerではなく、16-byte単位で進むdescriptor cursorとして使われることを示す。descriptorの少なくとも`+0x04`はcallback address、`+0x08`はcallback登録先indexとして読まれる。descriptor`+0x09`は別routine `0x00121D74`でflag byteとして参照される。

### 3. pre-dispatch gate

`0x00121ED0` wrapperは `0x00121D74` をBSRした後、R4を保持して `0x00121A6C`へBRAする。

`0x00121D74`は、まず`byte[base+0xD2]`を検査する。値が1でない場合はdescriptor=`long[base+0xBC]`の`byte[descriptor+9]`を読み、上位nibbleを4-bit右シフトして0かどうかを判定し、base+0xA8/+0xE4/+0xE5/+0xE6/+0xE7の値から計算した範囲条件でrecord内byteを更新する。値が1の場合もbase+0xA8/+0xE4/+0xE6の比較を行う。

このroutineはdescriptor flagとrecord fieldを使うpre-dispatch条件処理と見られるが、どの条件でCFB8/CFC0/CFC8/CFCEの各entryを選ぶかはdescriptor実データがないため未確定。

### 4. RAM snapshot上の有力候補baseとdescriptor address

RAM snapshot 7点でCPU address `0x00422028` のrecord fieldを読むと、全て次の値で一致した。

| field | value | 命令上の候補用途 |
|---|---:|---|
| `base+0xBC` | `0x001E1E84` | descriptor cursor pointer |
| `base+0xC0` | `0x00422025` | pointer/working field（用途未確定） |
| `base+0xDD` | `0x00` | 12CF9A helperが読むfield |
| `base+0xDE` | `0x00` | 12CF9A helperが読むfield |
| `base+0xF6` | `0x00` | CFB8が読むfield |
| `base+0xF7` | `0x00` | CFC0が読むfield |

`0x0012CF9A`はR4=baseとして+0xDE/+0xDDを読み、`0x0012CFB8`／`0x0012CFC0`は同じR4=baseから+0xF6/+0xF7を読む。これと`0x00121A6C`のdescriptor callback calling conventionは整合する。

**重要な未確認点:** `0x00422028`が実際に`0x00121A6C`／`0x00121ED0`へ渡るrecord baseであること、および`0x001E1E84`のdescriptor+4が対象stubのいずれかであることは、まだ命令列・descriptor dataの連続した証拠で結べていない。現時点では有力候補として記録する。

### 5. 必要な追加dump

現在のprivate-data branchには`0x001E1E84`を含むdump extractがなく、recursive treeにも同範囲のファイルは存在しない。descriptor内容を確定するには、少なくとも次の範囲が必要。

- CPU address `0x001E1E80-0x001E1F80`（推奨。16-byte descriptorを複数件含む）
- 可能なら`0x001E1E84`から次のpointer cursorが進む範囲（複数descriptor分）

このdumpで各descriptorの`+0x04` callback pointer、`+0x08` index、`+0x09` flagsを照合すれば、対象stubの登録順・選択候補を確定できる見込み。



## 追加調査 Round 6 — 16-byte descriptor列の走査・継続条件

同じ`0x120000-0x123FFF` listingで、descriptor cursorを使う別routineも確認した。

### 1. `0x001220E8`：descriptor+0の前処理callbackと+4登録

命令列の要点:

- `0x001220EC..F0`: `descriptor=long[base+0xBC]`。
- `0x001220F2..F4`: `long[descriptor+0]`をR2に読み、`JSR @R2`。
- `0x00122114`: `0x00121E48`をBSR。ここでdescriptor+4のcallbackをdescriptor+8のindexでbase側のfunction slotへ登録する。
- `0x00122118..22`: descriptor+12 byteのbit7を検査。bit7が1なら`base+0xC4=0x00121252`としてreturn。
- bit7が0なら`0x00122130..36`でdescriptor cursor（base+BC）を16 byte進め、`base+0xF0`側のcount byteをincrement。

したがってdescriptor recordは少なくとも+0x00（前処理関数）、+0x04（callback関数）、+0x08（登録slot index）、+0x09（flags）、+0x0C（継続／終了flagを含むbyte）を使う。

### 2. `0x001221C8`：descriptor+9 bit0で配列を走査

このroutineはR5=0から開始し、descriptor cursorを参照して次を繰り返す。

- `base+0xC0`のlongword pointerからbyteを1つ読み、`base+0xA8+R5`へstore。
- `base+0xC0` pointerを1 byte進める。
- `descriptor=long[base+0xBC]`の`byte[descriptor+9]`を読む。
- bit0が1ならdescriptor cursorを16 byte進めてloop継続。
- bit0が0ならloopを終了し、R5を`base+0xD2`へstoreしてreturn。

これにより、descriptor列の継続条件の一つは`descriptor+9 bit0`であり、16-byte descriptorを順に消費することが確認できる。

### 3. `0x00121D74`との役割分担

`0x00121D74`はdescriptor+9の上位nibbleを検査し、base+0xD2の値およびbase+0xA8/+0xE4/+0xE5/+0xE6/+0xE7の範囲条件でrecord fieldを更新するpre-dispatch gate。一方、`0x001221C8`はdescriptor+9のbit0を使ってdescriptor列の継続／終了を決める。両者は同じbyteの異なるbit領域を使う。

### 4. stub選択に関する現時点の結論

- callback実行位置：`0x00121A6C`の`JSR @R3`。R3=`long[descriptor+4]`、R4=record base。
- 登録位置：`0x00121E48`。descriptor+4をdescriptor+8 indexに対応する`base+index*4` slotへstore。
- descriptor cursor：`long[base+0xBC]`。複数routineがこれを16 byteずつ進める。
- 継続条件：descriptor+9 bit0。別gateではdescriptor+9上位nibble、base+0xD2および他のfield値も判定。
- 終了条件の一つ：descriptor+12 bit7。

これでstub群を保持し得るdescriptorの形式と、generic dispatcherの選択・登録方式は命令列から確認できた。ただし、`0x001E1E84`のdescriptor内容が未取得のため、各recordの+4にCFB8/CFC0/CFC8/CFCEのどれが入るか、各stubの具体的な順番・index・flagsは未確定。



## 統合整理 Round 7 — descriptor+0／+4の二段callbackモデル

追加確認した`0x001220E8`と`0x00121A6C`を接続すると、descriptor recordの二段callbackモデルが成立する。

1. `0x001220E8`は`long[base+0xBC]`からdescriptor pointerを読み、`long[descriptor+0]`を`JSR @R2`する。
2. descriptor+0 callbackから戻った後、`0x00121E48`を呼び、descriptor+4 callback pointerをdescriptor+8 indexで`long[base+index*4]`へ登録する。
3. descriptor+12 bit7が1なら処理終了。0ならdescriptor cursorを16 byte進めて次entryへ進む。
4. 別経路の`0x00121ED0`は`0x00121D74`のpre-dispatch gate後に`0x00121A6C`へBRA。
5. `0x00121A6C`は同じ`long[base+0xBC]` descriptorの`+0x04`を読み、callbackとして`JSR @R3`。R4にはbaseを渡す。

このため、descriptor+0は前処理／状態処理callback、descriptor+4はrecord baseを受け取る実処理callbackという役割分担が有力。descriptor+0に`0x00121ED0`等のwrapper、descriptor+4にCFB8/CFC0/CFC8/CFCEのstubが入る構成は命令列と整合するが、実データ未取得のためまだ仮説。

### 有力候補recordとtable address

RAM snapshot上の`0x00422028`は、既存20.53/20.54資料で+DD/+DE等を書き込むwork baseとして扱われている。同じ7 snapshot全てで`long[0x00422028+0xBC]=0x001E1E84`。またCF9A helperが読む+DD/+DEと、CFB8/CFC0が読む+F6/+F7は同じbase相対fieldである。

従って、現時点の最有力候補は:

- record base候補: `0x00422028`
- descriptor cursor初期値候補: `0x001E1E84`
- descriptor stride: `0x10`
- callback field: descriptor `+0x04`
- callback slot index field: descriptor `+0x08`
- callback flags: descriptor `+0x09`、`+0x0C`

ただし、R4=`0x00422028`が実際に`0x001220E8`／`0x00121A6C`へ渡るcaller chain、および`0x001E1E84`の各descriptor内容は未確認。したがってこの組合せは「最有力候補」であって完了条件上の確定事項ではない。

### ROM dump範囲の制約

`doc/dump/hardware.md`のCPU memory mapではprogram ROMは`0x000000-0x3FFFFF`。一方、private-data branchのsplit listingは`0x000000-0x15FFFF`までで、`0x001E1E84`を含まない。これはRAM snapshotの不足ではなく、現在のROM listing coverageの不足。

次に必要なのは元の4 MiB program ROMからの`0x001E1E80-0x001E1F80` extract。これによりdescriptor+0/+4/+8/+9/+0Cの実値を読める。



## 追加調査 Round 8 — `base+0xB8` object dispatcherとselector fieldの対応

### 1. 別系統の間接callback dispatcher

`0x001222FE`は、`base+0xB8`のpointer先`+0x04`をcallbackとして呼び出す。

```asm
122302  MOV.W   @(28,PC),R0       ; = 00B8
122304  MOV.L   @(R0,R4),R14    ; R14=long[base+0xB8]
122306  MOV.L   @(4,R14),R14    ; R14=long[object+4]
122308  TST     R14,R14
12230A  BT      122330          ; nullならskip
12230C  JSR     @R14            ; callback(base)
12230E  NOP
```

caller側`0x001223E0`は`byte[base+0xD7]`を読み、値2のbranch（`0x00122446`）で追加条件を処理する。`0x0012246E`から`0x0012233A`を呼び、戻り値1の場合に`0x0012247E BSR 0x001222FE`を実行。callback戻り値が1の場合はさらに`0x0012226A`へ進む。

従ってこの経路の選択条件は少なくとも`base+0xD7 == 2`、`0x0012233A`のreturn==1、`base+0xB8` object+4がnon-null。RAM snapshotの候補base `0x00422028`ではD7=2。

### 2. snapshotで確認した別のobject pointer

7 RAM snapshot全てで候補base `0x00422028`のpointer fieldは次のとおり。

| field | value | code use |
|---|---:|---|
| `+0xB4` | `0x001E4600` | 12233A等が参照するdata object |
| `+0xB8` | `0x001E485C` | 1222FE／124F48が参照するcallback object |
| `+0xBC` | `0x001E1E84` | 16-byte descriptor cursor候補 |
| `+0xC0` | `0x00422025` | working pointer |
| `+0xC4` | `0x00121E6A` | state callback pointer |
| `+0xD7` | `0x02` | 1223E0 branch selector |

`0x00124F48`側にも`long[base+0xB8]`を読み、object+8 callbackをR13に取り、最大4回まで呼ぶ経路がある（`0x00124FCC..0x00125004`）。したがってB8 objectには少なくとも+4と+8のcallback slotがある。

**重要:** B8 object dispatcherとBC descriptor cursorは同じbase内にある別pointer field。どちらか一方がstub群の唯一の登録元だと仮定しない。CFB8等がB8 object+4/+8、BC descriptor+4、または双方のどこに格納されるかはROM dataが必要。

### 3. `base+0xF6`の処理上の役割を下流writerから確定

- `0x0012CFB8`は`R4=byte[base+0xF6]`をdelay slotで作り、`0x000D0C40`へtail-jump。
- `0x000D0C40`は`0x000CF044`のgate戻り値が1であること、入力値がunsigned 0..65であること、`0x0043E23A` stateに応じた条件を満たすことを確認し、`0x0042158F`へ入力byteをstoreする（store命令`0x000D0C8A`）。
- 従って`base+0xF6`は、Firmwareの`0x0042158F` selector-state更新経路へ渡す入力値である。PART＋snapshotで同addressが`0x10/0x20/0x30/0x40/0x41`となる観測とは値域上整合する。
- `0x0012CFC0`は`R4=byte[base+0xF7]`を`0x000D0BA4`へ渡す。D0BA4は入力を0..2に制限して`0x0042158D`へstoreするため、F7は16／32／64 display mode byteの更新経路に対応する。

ただし`0x0042158F`の製品上の意味は既存資料どおり「selector state（part番号／表示ページのどちらかは未確定）」に留める。従ってF6の命令上の役割は確定したが、F6がPART＋操作そのものか、選択中part番号か、表示ページかはdescriptor/callerと実機traceの照合が必要。

### 4. 追加で必要なROM extract

現在のprivate-data treeには以下の範囲がない。

- `0x001E1E80-0x001E1F80`: BC descriptor列の+0/+4/+8/+9/+0C fields。
- `0x001E4850-0x001E48A0`: B8 objectの+4/+8 callback slotsと周辺field。

この2範囲を元の4 MiB program ROMから抽出すれば、CFB8/CFC0/CFC8/CFCEの登録位置を直接照合できる。



## 追加調査 Round 9 — 3つのwork baseとdescriptor pointerの対応

ROM listing `0x00124D50..0x00124DCA`で、同じ初期化routine`0x00124DCE`を3つのwork baseに適用するwrapperを確認した。

| wrapper | work base | 初期化前に設定する`base+0xF5` | RAM snapshotでのB8 object | BC descriptor cursor |
|---|---:|---:|---:|---:|
| `0x00124D50` | `0x00422028` | `0x20` (32) | `0x001E485C` | `0x001E1E84` |
| `0x00124D7A` | `0x00422278` | `0x21` (33) | `0x001E47F8` | `0x001E1850` |
| `0x00124DA4` | `0x00422150` | `0x22` (34) | `0x00000000` | `0x00000000` |

7 RAM snapshot全てでこの対応は同じ。各work baseの`+0xC4`は`0x00121E6A`（first two initialized structures）、D7はfirst twoとも2。base`0x00422278`では`+0xDE=32`、base`0x00422028`では`+0xDE=0`。

`0x00124DCE`はR4=work base、R5=wrapperから渡されたinputを受け、`0x00121034`でwork領域をclearした後、D4/D5/D7/D8/DA-DF等を初期化し、`0x001F4BB8` tableから`base+0xB4` object pointerを設定する。B8/BC pointerの最終設定元はこのroutine内では確認できていない。

**解釈:** 32/33/34という3つのwork typeごとに別のB8 object／BC descriptor chainが割り当てられている可能性が高い。今回のstub群は少なくともwork base`0x00422028`または`0x00422278`のどちらか、あるいは両方のdispatch objectに登録される可能性がある。第三base`0x00422150`は現在のsnapshotでは未初期化。

従って、descriptor内容を取得する際は次の4範囲をまとめて確認する必要がある。

- `0x001E1850`（base 00422278のBC cursor）
- `0x001E1E84`（base 00422028のBC cursor）
- `0x001E47F8`（base 00422278のB8 object）
- `0x001E485C`（base 00422028のB8 object）

元ROMから`0x001E1800-0x001E4900`を一括抽出すれば4箇所を含む。



## 追加調査 Round 10 — work baseからB8 callbackまでの上位caller chain

`0x00124D50`からB8 object callbackまでの連続した命令列を確認した。

### work type 32

1. `0x00124D5E MOV.L @(296,PC),R4`でliteral`0x00422028`をR4へ。
2. `0x00124D64 BSR 0x00124DCE`。
3. `0x00124DCE`はR14=R4を保持し、`0x00121034`でwork領域を初期化。base+F5は直前に`0x20`へ設定されており、clear範囲0..F2の外なので保持される。
4. `0x00124E28`でbase+0xD7=2をstore。
5. `0x00124E2A..2E`で`0x001223E0`をJSR、delay slotでR4=R14=base。
6. `0x001223E0`はD7==2 pathに入り、`0x0012233A`のreturn==1なら`0x0012247E BSR 0x001222FE`。
7. `0x00122480` delay slotでR4=base。
8. `0x001222FE`は`long[base+0xB8]`を読み、object+4のcallback pointerを取得して`JSR @R14`。

従って、work type 32のB8 callbackは、少なくとも次の条件で実行される。

- work base=`0x00422028`
- `base+0xD7 == 2`
- `0x0012233A` return==1
- `long[base+0xB8]`がnon-null
- object+4 callback pointerがnon-null

callbackのR4は`0x00422028`。

### work type 33

`0x00124D7A` wrapperは`0x00124D88`でR4=`0x00422278`を設定し、`0x00124D8E`から同じ`0x00124DCE`へ入る。従って同じB8 callback dispatcherへwork base=`0x00422278`を渡す。snapshotでは`base+0xB8=0x001E47F8`。

### 2×2 stub mapping仮説

対象stubがB8 objectの+4/+8 method slotにあるなら、work type 32と33の2 objectで4 stubを構成する可能性がある。仮の配置候補は次のとおり。

| object | +4 | +8 |
|---|---|---|
| `0x001E485C` (type32) | CFB8候補 | CFC0候補 |
| `0x001E47F8` (type33) | CFC8候補 | CFCE候補 |

これはstubの機能（F6 selector update／F7 mode update／別target）とwork type 32/33の2 object構造から立てた仮説であり、descriptor bytes未取得のため未確認。逆順やBC descriptor側への格納も排除できない。

### B8／BC pointerの初期化元

`0x00124DCE`は`0x00121034`でwork領域をclearし、`base+0xB4`を`0x001F4BB8` tableから設定するが、同routine内でB8／BC pointerを直接設定する命令は確認できない。snapshotではB8／BCともnonzeroなので、後続処理または別の初期化経路による設定が必要。setterは未特定。



## 追加調査 Round 11 — `0x0012233A`の多段lookupと20-byte object index確定

これは今回のstub群の登録・選択元を追う上での主要な命令列。

### 1. B4 type descriptorの実データ

RAM snapshotで両work baseの`base+0xB4`は`0x001E4600`。private-data extract `ram-dumps/0x001E4400-0x240.txt`（SHA `0dd853514aefb0ffdfb29e8a8a96b48649b5ab0c`）の`0x001E4600`以降を32-bit big-endianで読むと次のpointer tableが得られる。

| B4 object offset | pointer | 12233Aでの用途 |
|---|---:|---|
| `+0x08` | `0x001E4618` | 最終object table |
| `+0x0C` | `0x001E494C` | selector level 1 table |
| `+0x10` | `0x001E49CC` | selector level 2 table |
| `+0x14` | `0x001E4DCC` | selector level 3 table |

### 2. selectorの多段lookup

`0x0012233A`は`base+0xB4`のtype descriptorから上記table pointersを取得し、次の順でselectorを解決する。

1. **Level 1:** `selector1 = byte[0x001E494C + byte[base+0xF2]]`。値`0xFF`ならno-selection。bit7=0ならこのselectorがfinal object index。bit7=1なら次levelへ。
2. **Level 2:** `selector2 = byte[0x001E49CC + ((selector1 & 0x7F) << 7) + byte[base+0xDB]]`。値`0xFF`ならno-selection。bit7=0ならfinal object index。bit7=1なら次levelへ。
3. **Level 3:** `selector3 = byte[0x001E4DCC + ((selector2 & 0x7F) << 7) + byte[base+0xDD]]`。値`0xFF`ならno-selection。それ以外はfinal object index。
4. **Object select:** `base+B8 = 0x001E4618 + finalIndex*0x14`。
5. **Descriptor link:** `base+BC = long[base+B8+0]`。

bit7が1のselectorは次のlookup levelへ進むtag、bit7が0のselectorはfinal indexとして使われる。各levelの`0xFF`はno-selection。

### 3. object indexをsnapshotと命令列から確定

`0x0012233A`のpointer arithmeticは、selector indexに20 byte（`0x14`）を掛けてobject table baseへ加算する。RAM snapshotのB8 pointerを照合すると:

| work base | B4 type descriptor | object table base | B8 object pointer | index |
|---|---:|---:|---:|---:|
| `0x00422028` (F5=32) | `0x001E4600` | `0x001E4618` | `0x001E485C` | **29** |
| `0x00422278` (F5=33) | `0x001E4600` | `0x001E4618` | `0x001E47F8` | **24** |

検算:

- `0x001E485C - 0x001E4618 = 0x244 = 29 * 0x14`
- `0x001E47F8 - 0x001E4618 = 0x1E0 = 24 * 0x14`

これは推測ではなく、命令列のstrideとsnapshot pointerから得たobject index。

### 4. selected objectの構造とcallback経路

選択された20-byte objectは少なくとも次のfieldを持つ。

| object offset | 用途／参照箇所 |
|---|---|
| `+0x00` | BC descriptor cursor pointer。12233Aがbase+BCへコピー |
| `+0x04` | callback pointer。1222FEが取得してJSR |
| `+0x08` | second callback pointer。124F48が取得して最大4回呼ぶ |
| `+0x10` | 12D5C0系等が読むbyte property |
| `+0x11` | 12226Aが読むbyte property |

従ってB8 objectとBC descriptor cursorは別々の独立tableではなく、**selectorが20-byte objectを選び、そのobject+0からBC descriptor chainを設定する親子構造**。

- B8 object+4は`0x001222FE`から呼ばれる。
- B8 object+8は`0x00124F48`から呼ばれる。
- object+0が指すBC descriptor chainは、`0x00121A6C`／`0x00121E48`等から処理される。

### 5. 対象stub群への結び付け状況

選択object index 29（`0x001E485C`）とindex 24（`0x001E47F8`）までは確定。対象stubがこれらobjectの+4/+8に配置される2×2仮説は依然有力だが、+4/+8の実pointer valuesは現在のROM extractに含まれず未確認。また、object+0から始まるBC descriptor chain内に対象stubがある可能性も残る。

**必要ROM extractを統合:** `0x001E1800-0x001E4E00`。この範囲なら、BC descriptor chains（1E1850/1E1E84）、B8 object records（1E47F8/1E485C）、object table、3-level selector tables（1E494C/1E49CC/1E4DCC）をまとめて確認できる。



### 6. snapshot上のlookup input values

7 RAM snapshot全てで、lookup入力fieldは次の値だった。

| work base | F5 | F2 (level 1 index) | DB (level 2 offset) | DD (level 3 offset) | DE (CF9A helper field) | D7 |
|---|---:|---:|---:|---:|---:|---:|
| `0x00422028` | 32 | 0 | 0 | 0 | 0 | 2 |
| `0x00422278` | 33 | 0 | 15 | 0 | 32 | 2 |

従ってtype32/33はlevel1で同じindex 0を使い、level2でDB offsetが0／15に分かれる。最終object index 29／24を返す実table bytesは未取得なので、どのlevelでfinal selectorが決まるかはまだ未確定。



## 追加調査 Round 9 — ROM listingのcoverage再確認と1E領域の既存extract

### 確認したこと

- private-data branchの`ram-dumps/README.md`は、元の大きなdisassembly listingを`0x00000000-0x160000.txt`として記録し、固定長chunkのexclusive upper boundを`0x160000`としている。
- この24,087,035-byte listingを取得し、`1E1E84`、`001E1E84`、`1E485C`、`001E485C`、`1E1E80`、`1E4850`を全文検索したが、いずれも見つからなかった。
- 一方、同じprivate-data treeには独立extract `ram-dumps/0x001E4400-0x240.txt`（blob SHA `0dd853514aefb0ffdfb29e8a8a96b48649b5ab0c`）が存在する。冒頭は`0x1E4400`から始まり、`0x1E4434`以降に"Voice Name Dump Start"等のASCII labelとaddress/pointerらしきword列が含まれる。

### 修正・限定

以前の「split listingは0x15FFFFまで」という説明は、**chunk化された連続disassembly listingのcoverage**については正しい。ただし、repository全体に1E領域のextractが全くないという意味ではない。

正確には、`0x1E4400-0x1E463F`付近の個別extractは存在するが、今回必要な`0x1E1E80-0x1E1F80`と`0x1E4850-0x1E48A0`は現在のmanifest/treeには見当たらない。元のlisting全文にも該当address表記はなかった。

従って、descriptor pointer候補`0x001E1E84`とB8 object候補`0x001E485C`を検証するには、元のROM imageまたは同じdump生成元から、これら2範囲のaddress extractを追加する必要がある。



## 追加調査 Round 10 — 対象stub群の実体とtail targetを再確認

`0x12C000-0x12FFFF` listing（private-data chunk `0x12C000-0x12FFFF.txt`）から対象entryを再取得した。

### `0x0012CF98`周辺

```asm
12CF96  000B  RTS
12CF98  6EF6  MOV.L   @R15+,R14
12CF9A  7FFC  ADD     #-4,R15
12CF9C  901B  MOV.W   @(54,PC),R0   ; 00DE
12CF9E  034C  MOV.B   @(R0,R4),R3
12CFA0  901A  MOV.W   @(52,PC),R0   ; 00DD
12CFA2  2F30  MOV.B   R3,@R15
12CFA4  054C  MOV.B   @(R0,R4),R5
12CFA6  655C  EXTU.B  R5,R5
12CFA8  9317  MOV.W   @(46,PC),R3   ; 00F6
12CFAA  334C  ADD     R4,R3
12CFAC  64F0  MOV.B   @R15,R4
12CFAE  353C  ADD     R3,R5
12CFB0  6550  MOV.B   @R5,R5
12CFB2  D31C  MOV.L   @(112,PC),R3  ; 000CA0D0
12CFB4  432B  JMP     @R3
12CFB6  7F04  ADD     #4,R15
```

ここではR4をbase pointerとして、`byte[base+0xDE]`、`byte[base+0xDD]`、`byte[base+0xF6]`を読む。`R5 = byte[base+0xDD] + byte[base+0xF6] + byte[base+0xDE]`相当の加算値を作って`0x000CA0D0`へtail-jumpする（実際の式は命令上、DD byteをstackに退避し、DEをunsigned拡張してF6加算後、stack上のDDをR4へ戻す構成）。

ただし`0x12CF98`の先頭は`MOV.L @R15+,R14`であり、独立した通常prologueの先頭ではない。entry boundaryと呼出し規約はcaller側をさらに確認する必要がある。

### `0x0012CFB8`／`0x0012CFC0`

```asm
12CFB8  900F  MOV.W   @(30,PC),R0   ; 00F6
12CFBA  D31B  MOV.L   @(108,PC),R3 ; 000D0C40
12CFBC  432B  JMP     @R3
12CFBE  044C  MOV.B   @(R0,R4),R4  ; delay: R4=byte[base+F6]

12CFC0  900C  MOV.W   @(24,PC),R0  ; 00F7
12CFC2  D31A  MOV.L   @(104,PC),R3 ; 000D0BA4
12CFC4  432B  JMP     @R3
12CFC6  044C  MOV.B   @(R0,R4),R4  ; delay: R4=byte[base+F7]
```

この2つは明確なtail-dispatch stubで、record baseをR4に受け、field値をdelay slotでR4へロードして下流関数へ渡す。

### `0x0012CFC8`／`0x0012CFCE`

```asm
12CFC8  D319  MOV.L   @(100,PC),R3 ; 0012B6F8
12CFCA  432B  JMP     @R3
12CFCC  0009  NOP
12CFCE  D319  MOV.L   @(100,PC),R3 ; 0012B704
12CFD0  432B  JMP     @R3
12CFD2  0009  NOP
```

それぞれの中継先はさらにtail-jumpする。

- `0x0012B6F8 → 0x0005337E`
- `0x0012B704 → 0x00053208`

`0x00053208`は`0x0040C36E`のwordを読み、R0入力byteと比較し、異なる場合は値をstoreして`0x00053A68`へ処理を渡す。
`0x0005337E`は初期化／描画・hardware register更新を含む長いroutineで、冒頭から`0x00064898`、`0x000423E8`、`0x00053A68`等を呼び、複数の`0x0080xxxx` hardware addressへwordを書き込む。

この2stubはR4=record baseやbase+F6/F7を読む命令を持たず、上記のB8/BC descriptor経由のrecord callbackとは別の可能性がある。descriptor table実値がないため、これらが同一dispatch群に登録されるかは未確定。

### 現時点でのstubごとの確定度

| stub | 確認できた処理 | record base/field |
|---|---|---|
| `12CF98` | DD/DE/F6から値を合成し`0CA0D0`へtail-jump | R4=base、+DD/+DE/+F6 |
| `12CFB8` | `0D0C40`へtail-jump | R4=base+F6 byte |
| `12CFC0` | `0D0BA4`へtail-jump | R4=base+F7 byte |
| `12CFC8` | `12B6F8 → 5337E`へtail-jump | record base未確認 |
| `12CFCE` | `12B704 → 53208`へtail-jump | R0入力、`0040C36E`比較・更新。record base未確認 |

したがって、CFB8のF6 selector-state経路とCFC0のF7 display-mode経路は別々の下流処理に接続される。CFC8/CFCEは現段階で同じrecord field dispatchと断定しない。



## 追加調査 Round 11 — 元listingでのstub address literal検索

元listing `ram-dumps/0x00000000-0x160000.txt`（24,087,035 bytes）を再取得し、`0012CF98`、`0012CFB8`、`0012CFC0`、`0012CFC8`、`0012CFCE`およびprefixなしの各6桁address文字列を検索した。検出されたのは各stubの定義行だけで、別箇所のliteral address参照は検出されなかった。

このnegative resultは、直接callsiteがないという既知状況と整合する。stub addressがdescriptor/object内にbinary pointerとして保持されている場合、listing全文のaddress文字列検索では参照が見えない可能性がある。従って引き続き、descriptor data（1E1E84付近）とB8 object（1E485C付近）の実バイト取得が必要。


## 追加調査 Round 12 — selector object選択・B8/BC設定・callback実行条件をROM命令列で再確認（2026-12-08）

### 1. `0x0012233A`：selector tableから20-byte objectを選択

元listing `ram-dumps/0x00000000-0x160000.txt`（blob SHA `9286e2818a866fe1d2b27b58c2a677453c295d6a`）の`0x0012233A-0x001223DC`を再取得した。命令列上、type descriptor=`long[base+0xB4]`からselector table pointerを読み、3段階でindexを解決する。

- Level 1 table pointer：`long[type_descriptor+0x0C]`。index inputは`byte[base+0xF2]`。値`0xFF`はno-selection、bit7=0ならfinal index、bit7=1なら次levelへ進む。
- Level 2 table pointer：`long[type_descriptor+0x10]`。offsetは`((selector1 & 0x7F) << 7) + byte[base+0xDB]`。値`0xFF`はno-selection、bit7=0ならfinal index、bit7=1なら次levelへ進む。
- Level 3 table pointer：`long[type_descriptor+0x14]`。offsetは`((selector2 & 0x7F) << 7) + byte[base+0xDD]`。値`0xFF`はno-selection、それ以外はfinal index。
- Object table pointer：`long[type_descriptor+0x08]`。selected object addressは`object_table + final_index * 0x14`。

### 2. 選択結果をwork baseへ設定する命令列

`0x001223B0-0x001223D2`で、上記selected object addressを次のように設定する。

```asm
1223B0  MOV.L   @(R0,R4),R3       ; type descriptor
1223B4  MOV     R5,R2             ; final selector index
1223B8  MOV.L   @(8,R3),R3        ; object table base
1223BC  SHLL2   R5
1223BE  ADD     R2,R5
1223C0  SHLL2   R5                ; index * 0x14
1223C2  ADD     R3,R5
1223C4  MOV.L   R5,@(R0,R4)       ; base+0xB8 = selected object
1223C6  MOV.L   @(R0,R4),R3
1223C8  MOV.L   @R3,R2            ; selected object+0
1223CA  ADD     #4,R0
1223CC  MOV.L   R2,@(R0,R4)       ; base+0xBC = object[0]
1223CE  MOV.L   @(R0,R4),R3
1223D0  TST     R3,R3
1223D2  BF      1223DA            ; non-nullならreturn 1
```

したがって、B8 objectとBC descriptor cursorは独立に任意設定されるのではなく、selectorで選ばれた20-byte objectの`+0x00`がwork baseの`+0xBC`へ連結される。`+0x04`と`+0x08`は別のcallback slotとして別routineから参照される。

RAM snapshotと20-byte strideの照合で、選択済みobjectは引き続き次のとおり。
- type32 / base `0x00422028`：object `0x001E485C`、index 29
- type33 / base `0x00422278`：object `0x001E47F8`、index 24

ただし、selector tableの実byteとobject `+0x04/+0x08`の実pointer値はdump未取得のため、各stubへのmappingは未確定。

### 3. B8 object `+0x04` callbackの実行条件

`0x001223E0`のD7分岐で、`base+0xD7 == 2`の経路は`0x00122446`へ進む。ここで`base+0xC4`へ`0x00121252`を設定し、`0x0012233A`を呼ぶ。戻り値が1の場合だけ`0x001222FE`を呼ぶ。

`0x001222FE`の命令列は次のとおり。
- `R14 = long[base+0xB8]`
- `R14 = long[object+0x04]`
- nullならskip
- non-nullなら`JSR @R14`。callerから渡された`R4=base`をcallbackが受け取る。

よってobject+4 callbackの実行条件は、少なくとも`D7==2`、selectorが有効なobjectを選択して`0x0012233A`が1を返すこと、object+4 pointerがnon-nullであること。callback slotの実値が対象stubのどれかは未確認。

### 4. B8 object `+0x08` callbackの別実行経路

`0x00124F48`はwork baseを受け、work領域初期化後に`long[base+0xB8]`からobject pointerを取得し、`long[object+0x08]`をcallbackとして読む。

- object+8 callbackがnull、または`0x00121252`なら呼び出さない。
- それ以外は`JSR @R13`し、delay slotで`R4=base`を渡す。
- callback後は`base+0xC4`を読み、nullまたは`0x00121252`ならloop終了。それ以外はcounterを増やし、最大4回までcallbackを呼ぶ。
- type32 wrapper `0x00124EAA`とtype33 wrapper `0x00124ED6`が、この`0x00124F48`経路を呼ぶ。

したがってobject+8はobject+4とは別の実行経路・条件を持つ。ここもobject slotの実pointerが未取得であり、CFC8/CFCE等への割当ては断定しない。

### 5. BC descriptor chainの登録・実行との接続

既存命令列と今回のselector選択を接続すると、確認できる構造は次のとおり。

1. `0x00124DCE`がwork baseを初期化し、type descriptorを`base+0xB4`へ設定する。
2. `0x001223E0`から`0x0012233A`が呼ばれ、selector tableに従って20-byte objectを選択し、`base+0xB8`と`base+0xBC`を設定する。
3. `0x0012217C`は`0x00122146`の戻り値に応じてdescriptor処理routine（`0x001221C8`または`0x00122200`）へ進む。
4. `0x001220E8`は`long[base+0xBC]`のdescriptor+0 callbackを呼び、その後`0x00121E48`でdescriptor+4 callbackをdescriptor+8 indexに従って`long[base+index*4]`へ登録する。
5. `0x00121A6C`はdescriptor+4を`JSR`し、R4=record baseを渡す。descriptor列の走査は16-byte strideとdescriptor flagに従う。

このため、今回の登録／選択機構には少なくとも二層ある。
- selector table → 20-byte object → B8 `+4/+8` callback slots
- selected object `+0` → BC 16-byte descriptor chain → descriptor `+4` callback registration／dispatch

両層を混同しない。対象stubがB8 object slotにあるか、BC descriptor+4にあるか、複数層に分かれているかは実pointer値の照合が必要。

### 6. 今回の追加確認で残った未解決事項

- selector table `0x001E494C`／`0x001E49CC`／`0x001E4DCC`の実byte（final indexを生成する実データ）。
- object `0x001E47F8`／`0x001E485C`の`+0x00/+0x04/+0x08`実pointer値。
- descriptor `0x001E1850`／`0x001E1E84`から始まる16-byte record列の実データ。
- `0x0012CFB8`／`0x0012CFC0`／`0x0012CFC8`／`0x0012CFCE`のどれが、どのobject slotまたはdescriptor+4に登録されるか。
- `0x0012CF9A` helperおよび`0x0012CFB8`のrecord baseを供給する最上位caller、record indexと実イベントの対応。
- `base+0xF6`の命令上の意味は`0x0042158F` selector-state更新入力。PART＋／PART－操作そのものとの対応、selectorの0始まり／1始まりは未確定。

### 7. dump coverage

現行private-data branchのmanifest/treeには`0x001E1850`、`0x001E1E84`、`0x001E47F8`、`0x001E485C`およびselector table領域を含む連続extractがない。既存の`0x001E4400-0x001E4640` extractだけではobject table index 24/29の実体とselector tablesを読めない。次に必要な元ROM extractは`0x001E1800-0x001E4E00`。これが得られればdescriptor、object slots、selector tablesを同時に照合できる。

## 追加調査 Round 13 — type32/33 work baseを使う2系統のwrapperを追加確認（2026-12-08）

根拠listing: private-data branch `data/split-rom-dump-0x4000`。

- `ram-dumps/chunks-0x4000/0x124000-0x127FFF.txt` — blob SHA `2f73da78ffbce8b5f27c35e7b145422f8960be9c`
- `ram-dumps/chunks-0x4000/0x120000-0x123FFF.txt` — blob SHA `f9c51cd63af4948af7ddd6336447f55b6af6b9e0`

### 1. type32/33/34 work baseの固定値を2系統で照合

`0x00124D50`、`0x00124D7A`、`0x00124DA4`の3 wrapperは、共通初期化routine `0x00124DCE`を呼び、それぞれ次のwork baseとtype値を使う。

| wrapper | work base | base+F5へ設定 | 後段 |
|---|---:|---:|---|
| `0x00124D50` | `0x00422028` | 32 | `0x00124DCE` → `0x001156B4` |
| `0x00124D7A` | `0x00422278` | 33 | `0x00124DCE` → `0x001156B4` |
| `0x00124DA4` | `0x00422150` | 34 | `0x00124DCE` → `0x001156B4` |

今回、別系統のwrapperも同じwork base/type pairを使うことを確認した。

| wrapper | work base | base+F5へ設定 | 後段 |
|---|---:|---:|---|
| `0x00124EAA` | `0x00422028` | 32 | `0x00124F48` → `0x0011568A` |
| `0x00124ED6` | `0x00422278` | 33 | `0x00124F48` → `0x0011568A` |
| `0x00124F04` | `0x00422150` | 34 | `0x00124F48` → `0x0011568A` |

したがって、type32/33/34ごとに固定work baseを共有するwrapper familyが少なくとも2系統ある。これはbase `0x00422028`／`0x00422278`が実際のROM codeから参照されることの独立した裏付けである。

### 2. 2系統の初期化・callback経路は別routine

- family A（`124D50/124D7A/124DA4`）は、先に`0x0011569C`を呼び、type値をbase+F5へ設定し、`0x00124DCE`を実行した後、`0x001156B4`を呼ぶ。
- family B（`124EAA/124ED6/124F04`）は、先に`0x00115658`を呼び、type値をbase+F5へ設定し、`0x00124F48`を実行した後、`0x0011568A`を呼ぶ。
- `0x00124DCE`はselector/object/descriptor初期化を行う既知経路。family Bの`0x00124F48`もB8 object+8 callbackを使うが、family Aのobject+4およびBC descriptor dispatchと同一の実処理とはみなさない。

### 3. 今回の結果の意味と限界

- type32/33のwork baseがそれぞれ`0x00422028`／`0x00422278`であることは、複数のwrapperから命令列上確認できる。
- 既存snapshotでは両baseのB8 object pointerとBC descriptor pointerも確認済み。したがって、これらは偶然一致したRAM候補ではなく、ROMのwrapperが明示的に扱うwork areaである。
- ただし、wrapperの上位callerがどのUI操作・イベントから起動されるか、また各B8 object slot／BC descriptor+4に対象stubのどれが入るかは依然未確定。
- `0x00124DCE`／`0x00124F48`を呼ぶwrapperが2系統あることから、stub群全体を一つのdispatch pathと仮定せず、family A/Bを分けてcallerとtable dataを追う。

### 4. 次の調査対象

1. `0x0011569C`、`0x001156B4`、`0x00115658`、`0x0011568A`の実体と、それぞれの上位callerを追う。
2. `0x001E1800-0x001E4E00`のROM dataを取得し、type32/33 object slotsとdescriptor chainの実pointerを照合する。
3. family A/Bを別々に扱い、対象stubの登録先と実行条件を確定する。


## 追加調査 Round 14 — wrapper前後のSR割込みマスク操作を確認（2026-12-08）

根拠listing: `ram-dumps/chunks-0x4000/0x114000-0x117FFF.txt`（private-data branch `data/split-rom-dump-0x4000`）。

### 1. family Aの`0x0011569C`／`0x001156B4`はSR IMASK操作

`0x0011569C`の命令列:

- `STC SR,R0`でSRを読み、右へ4 bitシフトして`& 0x0F`。現在のSR.IMASK[7:4]をR4へ退避する。
- SRを再読し`AND #0xFF0F`でIMASK fieldをクリア。
- `OR #0xB0`後に`LDC R0,SR`。IMASKを`0xB`へ設定する。
- R4に退避した元のIMASK値を返してreturn。

`0x001156B4`はR4の下位4 bitを左へ4 bitシフトし、SRのIMASK[7:4]を置換する。従ってこれは任意のIMASK値を設定／復元するhelper。

family A wrapper `0x00124D50/0x00124D7A/0x00124DA4`は、処理開始時に`0x0011569C`を呼び、その戻り値（元IMASK）をstackへ保存する。`0x00124DCE`と後段`0x001156B4`より前に行う処理を含め、wrapperの最後に保存した値をR4で渡してIMASKを復元する。

**命令列からの結論:** family Aはwork-base初期化・selector/object処理・後段callbackを、SR.IMASK=0xBに設定した区間内で実行し、終了時に元のIMASKへ戻す構造。これは単なる一般callback wrapperではなく、割込みマスクを伴う保護区間である。

### 2. family Bの`0x00115658`／`0x0011568A`は別の前後処理

- `0x00115658`は`0x00042384`を呼び、その戻り値をwordで読み、2との大小比較を行う。比較結果に応じて`0x00042240`を呼ぶか、R0=`-1`を返す。
- `0x0011568A`はR4入力が`-1`ならR4=0としてreturnし、それ以外は`0x00042240`を呼んで結果をR4へ受け取る。
- family B wrapper `0x00124EAA/0x00124ED6/0x00124F04`は、前者をwork処理前に呼び、`0x00124F48`後に後者を呼ぶ。
- この2 helperはfamily AのSR.IMASK save/set/restore helperとは異なる。両familyを同じ同期・排他機構と解釈しない。

### 3. stub追跡への影響

- family Aの`0x00124DCE`経路は、少なくともwrapper単位で割込みマスク区間に包まれている。登録・dispatch中のRAM table更新と割込みの関係を調べる際の重要な条件となる。
- family Bは`0x00115658`の戻り値gateと`0x0011568A`の`-1`正規化／後処理を持つ。`0x00124F48`内のB8+8 callback反復と合わせて、別の制御フローとしてcaller chainを追う。
- これらhelperの上位callerと、0x42384／0x42240の製品上の意味は未確定。命令列だけで機能名を付けない。


## 追加調査 Round 15 — family B helperのVBR経由dispatchを確認（2026-12-08）

根拠listing: private-data branch `data/split-rom-dump-0x4000`。
- `ram-dumps/chunks-0x4000/0x040000-0x043FFF.txt` — blob SHA `7c5a4f43c8a279cf7466f9462821438d64b96034`
- `ram-dumps/chunks-0x4000/0x114000-0x117FFF.txt` — blob SHAはRound 14参照。

### 1. `0x00042384`はSRとVBRを参照するdispatch routine

命令列で確認できる処理:
- `STC SR,R0`後に`TST #0xF0,R0`を実行し、SRのIMASK fieldが0かどうかで分岐。
- 一方の経路は`STC VBR,R1`後にR1へ`-8`を加えてlongwordを読み、もう一方はVBRへ`-4`を加えてlongwordを読む。
- 前者は読み出したpointerへ`JMP`し、delay slot側でstackからR1を復元。もう一方も同様にVBR由来pointerへ間接jumpする。
- したがって、SR.IMASK状態に応じてVBR近傍のvector pointerを選択し、間接dispatchする構造である。VBR領域の正確なvector名・製品上の役割は未確定。

### 2. `0x00042240`はVBR+0xFC pointerへのindirect dispatch

`0x00042240`はSRをstackへ退避し、VBRを読み、VBR+0xFCのlongwordをfunction pointerとして読み出して`JMP @R1`する。`0x00042384`の一部経路と同じVBR+0xFC entryを利用する。

### 3. family B wrapperの前後処理の再解釈

- `0x00115658`は`0x00042384`を呼び、その結果を2と比較し、条件によって`0x00042240`を呼ぶかR0=-1を返す。
- `0x0011568A`は入力R4=-1なら0へ正規化し、それ以外は`0x00042240`を呼ぶ。
- よってfamily B（`124EAA/124ED6/124F04`）は、単純な値チェックだけでなく、SR状態とVBR経由の低レベルdispatchを含む前後処理を持つ。
- ただし、これが割込みenable/disable、例外処理、または別のvector管理のどれに相当するかは、VBR周辺の実データと上位callerを確認するまで断定しない。

### 4. 調査上の扱い

- family AはSR.IMASKを明示的に0xBへ設定して元値へ戻す。
- family BはSR.IMASKを参照し、VBR由来のpointerへ分岐するhelperを前後に持つ。
- 両familyはCPU状態／vector dispatchとの関係を持つ可能性が高く、stub登録・callback選択だけでなく、割込み／例外コンテキストとの関係も別途検証対象とする。


## 追加調査 Round 16 — wrapper helperの実callerを複数箇所で確認（2026-12-08）

今回、`0x0011569C/0x001156B4`および`0x00115658/0x0011568A`の直接callerを、ROM listingのPC-relative literalまで追って確認した。検索対象はprivate-data branch `data/split-rom-dump-0x4000`の各0x4000-byte chunk。

### 1. family B helperのcaller群

| caller routine / address | helper sequence | 確認できる処理上の特徴 |
|---|---|---|
| `0x001080DC` | `0x00115658` → `0x000CF044` → branch別処理 → `0x0011568A` | 入力byteが16のときだけ処理。`0x000CF044`の戻り値1/2/3で後続routine群を切替。 |
| `0x001082xx`（entryはlistingで要再確定） | `0x00115658` → `0x0012EA3A` → `0x0011568A` | R14由来byteをcallbackへ渡し、前後helperで囲む。 |
| `0x001250A4` | `0x00115658` → `0x00121034` → work record構築 → `0x001223E0` → `0x00121E6A` → object+8 callback反復 → `0x001219C4`／`0x001213F8` → tail `0x0011568A` | record baseはR14。`base+F5=32`ではなく、別のcaller supplied work recordを初期化する経路。 |
| `0x001251C0` | `0x00115658` → type32 work base `0x00422028` → `0x001223E0` → `0x001216D8` → tail `0x0011568A` | `base+F5=32`を設定し、type32 work baseを直接使う。 |
| `0x00125244` | `0x00115658` → type33 work base `0x00422278` → `0x001223E0` → `0x001216D8` → `0x0011568A` | `base+F5=33`を設定し、type33 work baseを直接使う。 |
| `0x0012DB08` | `0x0011569C` → `0x0013B216` → loop → tail `0x001156B4` | `0x00421F79`のbyte gateがnonzeroの場合に実行。R4 byteを保存し、複数のroutineをloop内で呼ぶ。 |
| `0x0013AE96` | `0x0011569C` → `0x0011DF10`（R4=0/1の2回）→ global byte update → `0x001156B4` | 入力を1..2にclampし、`0x0042DBCD`へ書き込む。 |

注：`0x001080DC`はlisting上の明確なentry。`0x001082xx`の関数開始境界は前後のdata/literal混在のため、開始addressを確定せず参照位置として記録する。

### 2. type32/33の実work-base callerを追加確認

- `0x001251C0`は`0x00115658`の戻り値を保存し、`0x00422028+0xF5`へ32を書き、`0x001223E0`と`0x001216D8`を呼び、保存値をR4に戻して`0x0011568A`へtail-jumpする。
- `0x00125244`は同型で、work base=`0x00422278`、type=33を使う。
- これは前述Round 13の`0x00124EAA/0x00124ED6` wrapper familyとは別に、同じtype32/33 work areaへ到達する実callerがあることを示す。
- `0x001250A4`も同じhelper pairを使うが、R14をwork record baseとしてselector/object dispatchを実行する別形態。`0x001223E0`の共通呼出しだけで同じtype familyとは判定しない。

### 3. family A helperの実caller

- `0x0011DB08`は`0x00421F79`のbyteを検査し、nonzeroなら`0x0011569C`を呼ぶ。続いて`0x0013B216`、`0x0011CFC4`、`0x0011D4F6`、`0x0011D388`等をloop内で呼び、終了時に保存していたIMASKを`0x001156B4`へ渡して復元する。
- `0x0013AE96`は入力値を1..2へclampした後、`0x0011569C`を呼び、`0x0011DF10`をR4=0とR4=1で呼ぶ。最後にglobal byteを更新してから`0x001156B4`でIMASKを復元する。
- よってfamily AのSRマスク区間はtype32/33 wrapperに限定されず、別の状態更新・loop routineにも使われている。family A helper自体を特定のstub dispatcher専用とみなさない。

### 4. 現時点の結論と次の追跡点

- family A helper pairはSR.IMASKのsave/set/restore primitiveとして複数callerに共有される。
- family B helper pairはVBR dispatch前後処理として複数callerに共有される。`0x001251C0/0x00125244`はtype32/33 work areaを使う実例。
- したがってhelper利用だけではstub群との直接関係を証明できない。stub mappingを確定するには、`0x001223E0`後のobject/descriptor callback pointerと、`0x001216D8`の実処理、または`0x001E1800-0x001E4E00`のdata dumpが必要。
- 次は`0x001216D8`、`0x001219C4`、`0x001213F8`、`0x0013B216`、`0x0011DF10`を追い、どの経路が対象stub群へ到達するかを調べる。


## 追加調査 Round 17 — type32/33後段routineのcallback構造を分解（2026-12-08）

根拠listing: `ram-dumps/chunks-0x4000/0x120000-0x123FFF.txt`（private-data branch `data/split-rom-dump-0x4000`、blob SHA `f9c51cd63af4948af7ddd6336447f55b6af6b9e0`）。

### 1. `0x001216D8`はrecord callbackそのものではなく、状態・descriptor検査後に分岐する後段routine

命令列から確認:
- R4をrecord/work baseとしてR14へ保持。
- `base+0xC4`がsentinel `0x00121252`と一致する場合はearly return pathへ進む。
- 一致しない場合は`long[base+0xBC]`（selected objectの+0から得たdescriptor pointer）を参照し、`byte[descriptor+0x0C] & 0x40`を検査。条件により処理をskipする。
- `0x0042DB6E`のword値を上限16で制限し、recordのD8/D5等のfieldを参照して一時buffer（`0x0042DA64`）を構築する。
- buffer内容が特定条件（byte列の値76,3,4,48）を満たすと`0x001218CC`、それ以外は`0x001217B8`を呼ぶ。
- その後、`base+0xF5`が33でない場合のみ`0x000432E0`を呼び、R0を返す。

このため`0x001251C0/0x00125244`の`0x001216D8`は、selector lookup直後のobject callbackではなく、selected descriptor flagsとrecord fieldsに依存する後段処理。stub群の登録先を直接示す証拠はまだない。

### 2. `0x001219C4`は最大42個のfunction pointerを順に実行するcallback-array dispatcher

- R4をrecord baseとしてR13へ保存し、R12をcallback array pointerとして走査。
- 各longwordをR11へ読み、nullおよびsentinel `0x00120144`をskip。それ以外は`JSR @R11`で実行し、delay slotでR4=record baseを渡す。
- まず40 entries（counter 0..39）を走査し、さらに42 entriesに達するまで追加2 entriesを処理する。
- このroutineがどこからcallback array pointerを受け取るか、対象stubのいずれかがarray内にあるかは未確定。

### 3. `0x00121A6C`はBC descriptor+4 callbackを呼ぶ経路

- R4=record base。`base+0xD2`のbyteをR6へ読み、`base+0xC0`のlongwordをR5へ読む。
- `0x0012F57C`をR3としてtail-jumpし、R4=`base+0xA8`相当のaddress、R5=descriptor由来pointer、R6=byte fieldを渡す。
- 先行する`0x00121EDE` wrapperは`0x00121D74`を呼んでから`0x00121A6C`へbranchする。`0x00121EE0`は同様に`0x00121B26`へ、`0x00121EF0`は`0x00121AB4`へ接続する。
- `0x00121EBC` wrapperは`0x00121E48`、`0x00121C2E`、最後に`0x00121A54`へつながる。descriptor registration/dispatch群は複数のrecord-field-specific pathを持つ。

### 4. stub追跡に関する現時点の意味

- type32/33のwork base wrapperはselector/objectを初期化した後、record descriptor flag・field validationやcallback array／descriptor callback処理へ進む。
- `0x001219C4`のcallback arrayと`0x00121A6C`のBC descriptor+4 callbackは別経路。B8 object+4/+8 callbackとも同一視しない。
- 次に、`0x001217B8`、`0x001218CC`、`0x00121D74`、`0x0012F57C`の実体を追い、callback array／descriptor pointerの出所と対象stubとの接点を確認する。

## 追加調査 Round 18 — `0x001216D8`分岐後の`0x001217B8`／`0x001218CC`とcallback経路の切分け（2026-12-08）

根拠listing: private-data branch `data/split-rom-dump-0x4000`。

- `ram-dumps/chunks-0x4000/0x120000-0x123FFF.txt` — blob SHA `f9c51cd63af4948af7ddd6336447f55b6af6b9e0`
- 照合対象: `0x001216D8`、`0x001217B8`、`0x001218CC`、`0x00121962`、`0x001219C4`、およびtype32/33 caller `0x001251C0`／`0x00125244`。

### 1. `0x001216D8`からの条件分岐と引数

`0x001216D8`はR4をR14へ退避してwork/record baseとして保持する。先に`long[base+0xC4]`を読み、sentinel `0x00121252`と一致すればバッファ生成処理を行わずreturnする。一致しない場合は`long[base+0xBC]`をdescriptor pointerとして読み、`byte[descriptor+0x0C]`のbit 6（`0x40`）を検査する。

- descriptor `+0x0C` のbit 6が **1** の場合、`0x001216FC`以降のscratch buffer構築へ進む。
- bit 6が **0** の場合、`0x001216F8`からreturn pathへ進む。
- 従って、Round 17の「descriptor flagによるskip」という記載を補足する。正確には、sentinel一致またはbit 6 clearがskip条件であり、bit 6 setが後段処理へのgateである。

work baseは通常のtype32／33 wrapperからは次のように渡される。

| caller | R4として渡すbase | base+0xF5 | `0x001216D8`直前の処理 |
|---|---:|---:|---|
| `0x001251C0` | `0x00422028` | 32 | `0x001223E0`を呼んだ後に`0x001216D8` |
| `0x00125244` | `0x00422278` | 33 | `0x001223E0`を呼んだ後に`0x001216D8` |

別のcaller `0x001214D0`も`base+0xD8`上位nibbleが`0x20`のcaseで`0x001216D8`を呼ぶが、このcallsiteではR4を0に設定してから呼ぶ。従って、`0x001216D8`の全呼出しをtype32／33 work baseだけに限定して解釈しない。ここではtype32／33 wrapper経由の経路と、`0x001214D0`のR4=0経路を分けて記録する。

両分岐のcalleeにはR4=R14（元のbase）がdelay slotで渡される。両routineの主な戻り値R0は`0x00121962`が作るscratch bufferの終端／出力長として親側で使われる。`0x001216D8`は`base+0xF5 != 33`の場合にR4=scratch base、R5=R0を`0x000432E0`へ渡す。type33ではここを通らず、caller `0x00125244`がR0 byte分をscratchから呼出し側bufferへコピーする。

### 2. `0x001217B8` — BC descriptor列を消費するデータ処理

命令範囲は`0x001217B8`～`0x001218BA`（return後のliteral poolを除く）。R4=baseを受け、次のpointer／fieldを使用する。

| address expression | 命令上の使い方 |
|---|---|
| `long[base+0xBC]` | 現在のBC descriptor pointer。descriptor `+0x0C`を読む。各record後にpointerを`+0x10`して次の16-byte recordへ進む。 |
| `long[base+0xB8]` → `long[object+0x0C]` | object `+0x0C`のlongwordをデータtable pointerとして取得し、indexed byte readに使う。`JSR`先としては使わない。 |
| `long[base+0xC0]` | 入力byte stream pointer。1 byteを読み、処理後にpointerを`+1`してbaseへ書き戻す。 |
| `0x0042DA64` | `0x001216D8`が構築したscratch buffer。出力データと後段metadataの格納先。 |

descriptor `+0x0C` byteは、外側gateでbit 6が検査されるほか、このroutine内ではbit 7と下位6 bitが使われる。bit 7がclearの間はdescriptor cursorを16 byte進めて次recordを処理し、bit 7がsetになるとrecord列の通常loopを終える。下位6 bitは`&0x3F`後にbyte処理loopの上限として使用される。従ってこのbyteは少なくともcount相当fieldと制御flagを兼ねるが、製品上のfield名・各bitの意味までは未確定。

`0x001217F0`の`TST R7,R7`に続くopcode `0x0829`はSH命令形式から`MOVT R8`、後段の`0x0B29`は`MOVT R11`と読める（listingでは未decodeの`.word`表記）。前者でR8はobject+`0x0C`から得たdata table pointerのNULL判定結果になる。R8が0（pointer non-NULL）の場合はtableからbyteを読み、R8が非0（pointer NULL）の場合は0 byteを選ぶ。従ってR8は外部引数ではなくroutine内で生成する一時flagであり、上位callerのR8設定元を追う必要はない。後半のfallback loopでも`0x0012185E`のNULL判定後に`MOVT R11`を使い、同様にtable参照／zero fillを切り替える。

**callbackとの関係:** `0x001217B8`はBC descriptorを確かに読むが、読んでいるのはdescriptor `+0x0C`であり、descriptor `+0x04`のfunction pointerではない。routine内に`JSR @Rn`／`JMP @Rn`によるdescriptor callback実行はなく、object `+0x0C`もindexed byte sourceとして使われる。B8 objectの`+0x04`／`+0x08` callback slotを読む既知経路とも別である。

### 3. `0x001218CC` — 固定tableから40 byte列を構築

命令範囲は`0x001218CC`～`0x0012195E`。R4=baseを受け、次の処理を行う。

1. `byte[base+0xDB]`をunsigned indexとして読み、`index * 0x22`（34 byte）を計算する。
2. 固定data table base `0x00410F61`にoffsetを加え、そこから`+0x18`および`+0x02`の2つのbyte streamを参照する。
3. loop counterを0から9まで進め、10回の反復で2つのstreamから各2 byteずつ（計40 byte）読み、`0x0042DA64` scratch bufferの9 byte目以降へ配置する。読み出したbyte値をR14へ累積する。
4. 最後に`0x00121962`を呼び、生成したbufferの終端／長さ情報を確定してreturnする。

このroutineは`base+0xBC`や`base+0xB8`を読まず、descriptor列・object callback slotを参照しない。`0x00410F61`は命令上byte列を読む固定data tableであって、関数pointer tableではない。動的callback呼出しもない。

`0x001216D8`でこのroutineが選ばれる条件は、scratch buffer上のbyteが順に次を満たす場合である。

- scratch `+0x03` == `0x4C`（ASCII `L`）
- scratch `+0x06` == `3`
- scratch `+0x07` < `4`
- scratch `+0x08` == `0x30`（ASCII `0`）

全条件を満たせば`0x001218CC`、それ以外は`0x001217B8`へ進む。どちらも呼出し時のdelay slotでR4=元のbaseが渡される。

### 4. 共通helper `0x00121962`と`0x001219C4`の区別

`0x001217B8`と`0x001218CC`は共に`0x00121962`をBSRする。`0x00121962`はR4の出力位置／indexとR5のbyte累積値を受け、`0x0042DA64`内のheader・終端付近へ計算値を書き、最終位置をR0で返す。ここにも間接function callはない。type33 callerがR0 byteをcopy countとして使うこととも整合する。

一方、`0x001219C4`は別のcallback-array dispatcherである。R4で受け取ったlongword arrayを走査し、nullおよびsentinel `0x00120144`をskipし、それ以外のpointerを`JSR @R11`する。各callbackにはdelay slotでR4=元のR4値を渡す。走査はcounter 0～39に加え、最大42 entryまで行う。

同じ`0x120000-0x123FFF` chunk内で確認できる`0x001219C4`の直接callsiteは、`0x00121556`と`0x001215A0`。これらは`0x001214D0`の`base+0xD8`上位nibbleがそれぞれ`0x10`／`0x00`のcase側にあり、`0x20` caseで`0x001216D8`へ進む経路とは分岐が異なる。今回の`0x001217B8`／`0x001218CC`／`0x00121962`から`0x001219C4`へのcallは確認できない。

### 5. BC descriptor処理・対象stub群への接続判定

| 調査項目 | 今回確認できたこと | 判定 |
|---|---|---|
| `0x001217B8`のcallback pointer read | descriptor `+0x04`は読まない。descriptor `+0x0C`を読む。object `+0x0C`はbyte table pointerとして使う。 | callback pointerの取得・実行なし |
| `0x001218CC`のcallback pointer read | `0x00410F61`固定tableからbyteを読む。descriptor/object pointerを参照しない。 | callback pointerの取得・実行なし |
| `0x00121962` | scratch bufferの終端／長さmetadataを作る固定helper。 | callback dispatcherではない |
| `0x001219C4` | 別経路で配列内pointerを`JSR`する。 | 2 routineからの接続なし |
| BC descriptor `+0x04` | 既知の登録・実行は`0x001220E8`／`0x00121E48`／`0x00121A6C`系列。 | 今回の`0x001217B8`によるdescriptor消費とは別処理 |
| 対象stub `0x0012CF98`／`0x0012CFB8`／`0x0012CFC0`／`0x0012CFC8`／`0x0012CFCE` | 今回の2 routine内にstub address literal、stub先への直接branch、読み出したpointerをstubとして実行する命令は見つからない。 | 直接・命令列上の間接接続とも未確認 |

ただし、対象stubがB8 object `+0x04/+0x08`またはBC descriptor `+0x04`に格納されるかを確定するための実データ（`0x001E1800-0x001E4E00`）は現在のdump extractにない。従って、今回の命令列から対象stub群との接続がないと断定するのではなく、「この2 routine自身はstub callbackを実行しない。実data tableを介した別の接続は未検証」とする。

### 6. type32／33 wrapperから戻った後の別dispatch

`0x001251C0`（type32）は`0x001216D8`から戻った後、保存していた前段helperの結果をR4へ戻し、`0x0011568A`へindirect jumpする。`0x00125244`（type33）は`0x001216D8`のR0をbyte countとして`0x0042DA64`からcaller bufferへcopyした後、同じ`0x0011568A`を呼ぶ。

`0x0011568A`は既存Round 15のとおり、入力R4が`-1`なら0へ正規化し、それ以外では`0x00042240`を呼ぶ。`0x00042240`はVBR+0xFCにあるlongwordをfunction pointerとして間接jumpする。従ってtype32／33 wrapper全体では、`0x001216D8`後段にVBR経由のindirect dispatchが続くことは確認できる。ただし、そのVBR pointerの実値が対象stub群のいずれかを指す証拠はまだない。この経路を`0x001219C4`のcallback-array dispatchやBC descriptor `+0x04` callbackと同一視しない。

### 7. 今回の結論と次の確認

- `0x001217B8`はBC descriptor列のdata/count recordを16-byte strideで消費する処理。descriptor callback `+0x04`を実行する処理ではない。
- `0x001218CC`は`base+0xDB`で選ぶ固定data tableのbyte列を10回転記する処理。BC descriptorおよびB8 object callbackとは独立している。
- 両routineは`0x00121962`を共通呼出し、scratch bufferの終端／長さ情報をR0で返す。`0x001219C4` callback-array dispatcherへは直接接続しない。
- type32／33 wrapperの後段には`0x0011568A`→VBR+0xFC pointerの別indirect dispatchがあるが、対象stubとの対応は未確認。
- `0x001217B8`が参照するobject `+0x0C` data table pointerの実値・table内容、`0x001216D8`のR4=0 callsiteの上位caller、`0x0011568A`が最終的にjumpするVBR pointer実値、B8/BC実データとstub address mappingは未解決。

次は、(1) `0x001E1800-0x001E4E00`のROM extract取得後にB8 object／BC descriptorの実pointerとobject `+0x0C` data table内容を照合、(2) `0x001216D8`のR4=0 callsiteの上位callerを追跡、(3) VBR+0xFCの実pointerとstub群を照合する。

## 追加調査 Round 19 — type32／33のB8実体・BC callback列とstub群への間接経路（2026-12-08）

### 0. Round 18への訂正

Round 18では`0x001E1800-0x001E4E00`の実data extractが未取得と記録したが、これは誤り。`ram-dumps/chunks-0x4000/`だけを見ていたためで、private-data branchの`ram-dumps/0x001E1800-0x3600.txt`としてroot直下に存在する。以後のdata照合はこのextractを根拠とする。

- file SHA: `ebe0202fa81714d403d73608f3c3790fc2bd8d61`
- address span: `0x001E1800`～`0x001E4DFF`
- big-endian 16-bit listingを隣接wordで結合し、32-bit pointer／fieldを解釈。

### 1. type32／33で選択されるB8 objectの実体

既存Round 17のB4 selector解析で得たobject table base `0x001E4618`、stride `0x14`と、extract内のpointerを照合すると、選択objectは次のとおり。

| type | object index | B8 object address | `+0x00` BC chain head | `+0x04` callback | `+0x08` second callback | `+0x0C` data table ptr |
|---|---:|---:|---:|---:|---:|---:|
| 32 (`base=0x00422028`) | 29 | `0x001E485C` | `0x001E1E74` | `0x0012261A` | `0x00121E94` | `0x00000000` |
| 33 (`base=0x00422278`) | 24 | `0x001E47F8` | `0x001E1840` | `0x00122A7C` | `0x00121E94` | `0x00000000` |

index検算: `(0x001E485C-0x001E4618)/0x14=29`、`(0x001E47F8-0x001E4618)/0x14=24`。この実dataにより、Round 18の`0x001217B8`についてのobject+`0x0C`解釈も確定した。type32/33ではdata table pointerがNULLなので、同routine内の`MOVT R8` null flag経由でtable byteではなくzero-fill側を通る。したがってtype32/33の同routineの実入力dataは主として`base+0xC0` stream pointerに依存する。

### 2. type32／33のobject `+0x04` callbackと`base+0xC0`の設定

`0x001223E0`のselector後に`0x001222FE`が呼ばれるcaseでは、`0x001222FE`は`long[base+0xB8]` objectを取り、object `+0x04`をfunction pointerとして`JSR @R14`する。今回のselected objectの場合:

- type32: `0x0012261A`。global state、`base+0xF5`、`base+0xD8`等を検査し、条件成立時に`long[base+0xC0]=0x00422024`を設定してsuccessを返す。今回のtype32 `0x001217B8`が読むinput streamの供給元となる。
- type33: `0x00122A7C`。`base+0xDB`を`0x001F528C`で引き、選択値が64未満の場合、`long[base+0xC0]=0x00428DDC + selector*0x134`を設定する。加えてbase+DB/E8/D5/E7を更新してsuccessを返す。

両function自身に動的function-pointer callはない。いずれも対象stub `0x0012CF98`／`0x0012CFB8`／`0x0012CFC0`／`0x0012CFC8`／`0x0012CFCE`を直接参照しない。したがって`0x001217B8`の`base+0xC0`はcallback pointerではなく、byte stream/data source pointer。

### 3. type32／33のobject `+0x08`とBC descriptor chain

両selected objectの`+0x08`は共通して`0x00121E94`。このwrapperは`R6=0x00120144`、`R5=0x00121EBC`を用意して`0x00121F68`へ進む。`0x00121EBC`は`0x00121E48`（descriptor callback registration）と`0x00121C2E`を実行し、最後は`0x00121A54`経由で固定helper `0x0012F57C`へtail-jumpする。`0x00121E48`はcurrent descriptor `+0x04` pointerをdescriptor `+0x08` slotに応じてbase内callback slot tableへ登録する。ここは`0x001217B8`／`0x001218CC`とは別のBC descriptor後段管理経路。

object `+0x00`を起点にした実descriptor dataの先頭部分は次のとおり（各recordは16 byte）。

**type32 chain (`0x001E1E74`):**

| descriptor | `+0x00` | `+0x04` callback candidate | `+0x08` | `+0x0C` control |
|---|---:|---:|---:|---:|
| `0x001E1E74` | `0x00120144` | `0x0011D584` | `0x00000001` | `0xC0000000` |
| `0x001E1E84` | `0x001208FC` | `0x0012090E` | `0x0000007F` | `0x40000000` |
| `0x001E1E94` | `0x00120144` | `0x00120916` | `0x0100344C` | `0x00000000` |
| `0x001E1EA4` | `0x00120144` | `0x0012091E` | `0x02000428` | `0x00000000` |
| `0x001E1EB4` | `0x00120144` | `0x00120926` | `0x03000178` | `0x00000000` |
| `0x001E1EC4` | `0x00120144` | `0x0012092E` | `0x04000001` | `0x00000000` |
| `0x001E1ED4` | `0x00120144` | `0x00120936` | `0x0500344C` | `0x00000000` |
| `0x001E1EE4` | `0x00120144` | `0x0012093E` | `0x06000E36` | `0x00000000` |

**type33 chain (`0x001E1840`):**

| descriptor | `+0x00` | `+0x04` callback candidate | `+0x08` | `+0x0C` control |
|---|---:|---:|---:|---:|
| `0x001E1840` | `0x00120144` | `0x00120144` (sentinel) | `0x0000007F` | `0x40000000` |
| `0x001E1850` | `0x00120144` | `0x00120144` (sentinel) | `0x0000007F` | `0x80000000` |
| `0x001E1860` | `0x00120144` | `0x00120BA0` | `0x0000007F` | `0x80000000` |
| `0x001E1870` | `0x00120144` | `0x00120C26` | `0x0000007F` | `0x80000000` |
| `0x001E1880` | `0x00120144` | `0x00120BF8` | `0x0000007F` | `0x80000000` |
| `0x001E1890` | `0x00120144` | `0x00120144` (sentinel) | `0x0000007F` | `0x40000000` |

上表はextract上のchain先頭からのrecord並びであり、実行時に`base+0xBC`が常に先頭recordを指すという意味ではない。`0x00121F68`等がcursorを進めるため、snapshot時点のcurrent descriptorとobject内のinitial pointerは区別する。

### 4. BC descriptor callback実行後のtype32／33別経路

descriptor `+0x04`のcallbackは`0x001217B8`が実行するのではない。隣接するBC management／callback経路の中で実行される。今回確認したselected chainのhandlerについて:

- **type32 head `0x0011D584`:** table `0x00422024`／`0x00421F7C`を参照し、`0x0011D4EE`を呼ぶ。`0x0011D4EE`は`0x0011DF10`へ間接tail-jumpする。今回確認した範囲では対象CF stub群を呼ぶ記録はない。
- **type32続きの`0x0012090E`等:** 小さなwrapperでR4=3、R5=descriptor IDを設定して`0x000ACC8C`へtail-jumpする。`0x000ACC8C`のcase 3は`0x000AD11E`へ進み、最後に`0x0004B946`へtail-jumpする。
- **type33 `0x00120BA0`:** 固定call `0x0012CD3C`、`0x000C643E`、`0x001315F6`の後、`0x000BF886`へtail-jumpする。
- **type33 `0x00120BF8`:** 条件成立時に`0x00131A70`、`0x0012C6D8`を呼び、`0x0012C744`へtail-jumpする。
- **type33 `0x00120C26`:** 条件成立時に`0x001316AE`へtail-jumpする。

これらtype33の固定calleeを確認した範囲では、対象CF stub groupへの直接branch／literal pointerは見つからない。`0x0012C6D8`／`0x0012C744`は`0x00428D64`の64-entry/`0x134`-stride record群を走査して`0x0012C61A`／`0x0012C632`を呼ぶ処理であり、対象CF stub群を呼ぶ命令は確認できなかった。

### 5. 対象stub群への間接接続で残る一点 — `0x00162BC8`

type32のdescriptor wrapper `0x0012090E`等からの経路は、単に固定handlerへ終わるだけではない。実際に次のindirect dispatchへつながる。

`0x0012090E`等 → `0x000ACC8C`（R4=3のcase）→ `0x000AD11E` → `0x0004B946`。

`0x0004B946`はR4をunsigned indexとして、pointer table `0x00162BBC + R4*4`からlongwordを読み、その値へ`JMP @R3`する。type32 wrapperで用意されるR4=3では、着地点はtable entry `0x00162BC8`。従って、**type32 BC descriptor callback列から、table entry `0x00162BC8`経由の間接dispatchが存在する**ことまでは確認できた。

しかし、今回提供されたRAM dumpは`0x00000000-0x0015FFFF`までで、`0x00162BBC`／`0x00162BC8`を含まない。従ってentry実値が`0x0012CF98`等の対象stubを指すかは、このsnapshotからは確定できない。これは今後の最優先確認点。

同じdump範囲`0x00000000-0x0015FFFF`をbig-endian aligned 32-bit pointerとして走査した結果、次の対象stub addressを指す静的pointer entryは見つからなかった。

- `0x0012CF98`
- `0x0012CFB8`
- `0x0012CFC0`
- `0x0012CFC8`
- `0x0012CFCE`

ただしこれは、dump範囲内のstatic 32-bit pointer参照がないという意味に限る。範囲外table `0x00162BC8`やruntime-generated pointerを否定する証拠ではない。

### 6. `0x001219C4`との関係、および今回の結論

- `0x001217B8`はdescriptor `+0x0C`を読むdata/count routineで、descriptor `+0x04` callbackは実行しない。今回のtype32/33 objectではobject `+0x0C` data pointerはNULLなのでzero-fill側を通る。
- `0x001218CC`は固定tableから40 byteをscratchへ組み立てるroutineで、BC descriptor／B8 callback pointerを参照しない。
- 両routineは`0x00121962`でscratch length/check byteを確定する。`0x001219C4` callback-array dispatcherへの直接callはない。
- `0x001219C4`は別branchのcallback-array executor。`0x00121E48`は別のBC管理経路でdescriptor+4 callback pointerをbase内slotへ登録するが、今回の`0x001216D8`→`0x001217B8/0x001218CC`から`0x001219C4`へ渡すdirect connectionはまだ確認できない。
- type32/33のselected B8 object+4/+8 callback pointerは`0x0012261A`／`0x00122A7C`／`0x00121E94`であり、対象stub群そのものではない。type33 descriptor callbackも固定handler群で、今回追った範囲にCF groupへのdirect linkはない。
- type32 BC callback wrapperには`0x0004B946`→`0x00162BC8`というindirect dispatchがある。entry `0x00162BC8`の実値が欠けているため、対象stub群への最終接続は未確定。type32/33 wrapper末尾の`0x0011568A`→`0x00042240`→VBR+0xFC pointerも別個の未解決indirect path。

### 7. 次に必要なdump

優先して取得・照合すべき範囲は`0x00162BBC`を含むmemory/ROM extract（最低`0x00162BBC`～`0x00162C00`）。その値が対象CF stub群を指すか確認する。並行して`VBR+0xFC` pointerの実値もsnapshotから採取する。これら2つのindirect targetが確定すれば、type32 descriptor callback pathとtype32/33 wrapper末尾pathのstub接続を分離して判定できる。


## 追加調査 Round 20 — `0x00162BC8` 実値取得可否の確認（2026-12-09）

### 1. Round 19の未解決点を再確認

Round 19で確定したのは、type32 BC descriptor callback列から `0x0004B946` に入り、index 3によりpointer table `0x00162BBC + 3*4 = 0x00162BC8` を参照して間接jumpする構造までである。entry `0x00162BC8` の格納値そのものは未取得であり、対象stubへの最終接続は未確定のまま。

### 2. 指定private-data branchの収録範囲を確認

確認先:

- repository: `pikachu364/S-MU2000-private-data`
- branch: `data/split-rom-dump-0x4000`
- archive guide: `ram-dumps/README.md`
- chunk index: `ram-dumps/chunks-0x4000/README.md`
- chunk manifest: `ram-dumps/chunks-0x4000/manifest.json`
- full listing: `ram-dumps/0x00000000-0x160000.txt`（Git blob SHA-1 `9286e2818a866fe1d2b27b58c2a677453c295d6a`）

manifest上の固定chunkは半開区間 `[0x000000, 0x160000)` までで、最終chunkは `0x15C000-0x15FFFF.txt`。従って今回の対象 `0x00162BBC-0x00162C00` は既存full listingおよび固定chunk群の収録範囲外である。指定branchの `ram-dumps/` に、当該範囲を含む別のaddress extractも確認できなかった。

### 3. 今回の判定

- **確認済み:** 現在指定されているprivate-data branchの既存listing／chunkだけでは、`0x00162BC8` の実値を読み出せない。
- **未取得:** `0x00162BBC-0x00162C00` の実データ。従ってpointer value、endiannessを適用した値、stub候補との一致はいずれも未判定。
- **変更なし:** private-data原本、Firmware／Native source、既存dumpは変更していない。
- **注意:** listingの終端が `0x160000` であることは、address `0x162BC8` が実機上に存在しないことを意味しない。単に現在の提供archiveにその範囲が含まれていない。

### 4. 次に必要な入力と解析手順

`0x00162BBC-0x00162C00` を含む追加dump（少なくとも当該範囲、可能なら前後を含む）をprivate-data branchへ追加する。取得後はbig-endian longwordとして `0x00162BC8` を読み、`0x0012CF98`／`0x0012CFB8`／`0x0012CFC0`／`0x0012CFC8`／`0x0012CFCE` および既知のcalleeと照合する。table全体のentry境界と隣接indexも確認し、index 3だけの偶然一致を避ける。

この追加dumpが得られるまでは、Round 19の「間接dispatch構造までは確認、最終stub接続は未確定」を維持する。


## 追加調査 Round 21 — `0x0004B946`のtable境界・index範囲を命令列から確定（2026-12-09）

### 1. 参照した一次資料

- repository: `pikachu364/S-MU2000-private-data`
- branch: `data/split-rom-dump-0x4000`
- file: `ram-dumps/chunks-0x4000/0x048000-0x04BFFF.txt`
- Git blob SHA-1: `9af99a4befa72900cda32a7a36ed938def31aa4e`
- 対象命令: `0x04B946-0x04B95E`

### 2. `0x0004B946`の命令列

| Address | Instruction | 解釈 |
|---|---|---|
| `0x04B946` | `MOV #20,R2` | index上限値20 |
| `0x04B94C` | `EXTU.B R14,R3` | input indexをunsigned byte化 |
| `0x04B94E` | `CMP/GT R2,R3` | indexが20より大きいか比較 |
| `0x04B950` | `BT 0x04B960` | 20超ならtable dispatchせずreturn |
| `0x04B954` | `MOV.L @(128,PC),R0` | literal `0x04B9D8`からtable base `0x00162BBC`を取得 |
| `0x04B958` | `SHLL2 R1` | unsigned index×4 |
| `0x04B95A` | `MOV.L @(R0,R1),R3` | table[index]のlongwordを読む |
| `0x04B95C` | `JMP @R3` | 読んだlongwordへ間接jump |
| `0x04B95E` | delay slot `MOV.L @R15+,R14` | 保存したR14を復元 |

従ってtable entry数は21（index 0～20）、entry幅は4 byte。範囲は半開区間 `[0x00162BBC, 0x00162C10)`、すなわち84 byte。

### 3. 隣接tableとの境界を照合

同じlistingで直後の`0x0004B964` routineを確認した。

- `0x04B966`: `MOV #6,R2`（index上限6）
- `0x04B970`: PC-relative literalからtable base `0x00162C10`を取得
- `0x04B976`: index×4
- `0x04B978`: `MOV.L @(R0,R1),R3`
- `0x04B97A`: `JMP @R3`

これは`0x00162C10`が次の別table baseとして使われることを示す。直前tableの算術終端 `0x00162BBC + 21*4 = 0x00162C10`と完全に一致し、境界解釈を裏付ける。次tableはindex 0～6の7 entry（28 byte）で、次のtable終端候補は`0x00162C2C`。ただし後続routineがその先を使わないことやtable内容は未確認。

同じ周辺には別のroutineが`0x001628FC`をtable baseとして使い、unsigned indexを`0xB0`と比較している。これは別tableであり、今回の`0x00162BBC` tableと混同しない。

### 4. index 3への適用と必要dumpの修正

Round 19で確認したtype32 BC callback wrapperはR4=3を設定して`0x0004B946`へ到達する。今回の命令列により、index 3は有効範囲内で、entry addressは`0x00162BBC + 3*4 = 0x00162BC8`。ここから先の実targetは依然としてentry内容の実データがないため未確定。

最低限`0x00162BC8-0x00162BCB`の4 byteで対象entry値は読めるが、table構造・entry境界・隣接indexの妥当性も検証するため、次回取得範囲を`0x00162BBC-0x00162C0F`（84 byte）へ拡張する。`0x00162C10`以降は隣接tableに属するため、混入させず別tableとして扱う。

### 5. 結論

- **命令列で確認済み:** `0x00162BBC`は`0x0004B946`が使うlongword dispatch table base。
- **命令列で確認済み:** index 0～20を許可し、index×4でlongwordを読み、`JMP @R3`する。
- **算術・隣接routineで確認済み:** tableの終端は`0x00162C10`で、直後routineが同addressを別table baseとして使用する。
- **未確認:** `0x00162BC8`に格納された実targetと、対象stub groupとの一致。
- **次の入力:** `0x00162BBC-0x00162C0F`の実dump。実値取得後、21 entry全体のalignment・address range・target code validityを検証する。


## 追加調査 Round 22 — 全branch・旧式extractを含むdump所在の再確認（2026-12-09）

### 1. 確認したbranchと所在

private-data repository `pikachu364/S-MU2000-private-data` のbranch一覧を確認し、以下を調査した。

- `data/split-rom-dump-0x4000`: `ram-dumps/chunks-0x4000/manifest.json` とchunk directoryを確認。manifestはsource `ram-dumps/0x00000000-0x160000.txt`、半開区間 `[0x000000, 0x160000)`、92 directory entries。最終固定chunkは `0x15C000-0x15FFFF.txt`。
- `main` と `docs/ram-dump-index`: 旧式の `ram-dumps/` directory（それぞれ206／208 entries）を確認。個別extractは `0x001471A8`付近の次が `0x001CD664`／`0x001CD676`で、`0x00162BBC-0x00162C0F`を覆うファイル名・extractは見つからなかった。
- `analysis/recomposer95-disasm`: rootに `ram-dumps/` directoryはなく、`analysis-output/`にはRC30GS/RC30PLのstatic-hits fileのみ。対象addressのdump extractは確認できなかった。
- `pikachu364-patch-1`／`safety-check-workaround`: repository contents APIで当該branchの `ram-dumps/` は404。dump所在を示す根拠には使えない。

### 2. address表記の注意

今回の対象 `0x00162BBC` は数値 `0x162BBC`（約1.4 MiB）である。chunk名 `0x014000-0x017FFF` は数値 `0x14000-0x17FFF`（約80 KiB）であり、対象範囲とは別物。前者のchunkを誤って対象chunkとみなさないこと。対象を含むべき固定chunk名は、仮に同じ0x4000分割なら `0x160000-0x163FFF` だが、現行manifestには存在しない。

### 3. 結論と調査範囲の限界

- **確認済み:** 現在確認できたdump archive／旧式extract／analysis branchの範囲では、`0x00162BBC-0x00162C0F`の実データは見つからない。
- **未確認:** repository内の未調査フォルダに別形式のraw binaryや別名extractが存在する可能性までは否定しない。また、実機上のmemory/ROM領域の有無もこのarchive調査からは判断しない。
- **維持する結論:** `0x0004B946`のindirect dispatchとtable境界は命令列から確定済みだが、entry `0x00162BC8`の値および対象stubとの最終接続は未確定。
- **次の必要入力:** `0x00162BBC-0x00162C0F`を含む追加dump、または当該addressを含むraw image。


## Addendum — 0x001E1E84 descriptor table static decode (2026-12-11)

ram-dumps/0x001E1800-0x3600.txt (blob SHA-1 ebe0202fa81714d403d73608f3c3790fc2bd8d61) was rechecked at CPU address 0x001E1E84. Despite its directory location and filename, README identifies this as a ROM address-range disassembly extract for [0x1E1800,0x1E4E00), not a runtime RAM capture.

Using the 16-byte descriptor stride established by the 0x00121A6C / 0x00121E48 code, the first 32 records in [0x001E1E84,0x001E2084) were decoded from the SH listing words as big-endian bytes: +0x00 pre-callback pointer, +0x04 callback pointer, +0x08 slot index, +0x09 flags, and +0x0C control longword. The first record is {+0x00=0x001208FC, +0x04=0x0012090E, index=0, flags=0, control=0x40000000}. Records 0x001E1E94 through 0x001E1FC4 mostly use pre-callback 0x00120144 and callbacks 0x00120916 through 0x0012099C with indices 1..0x12, with sentinel entries at index 0. Records 0x001E1FD4 through 0x001E2074 repeat pre-callback 0x00120C38, callback 0x00120C72, index 0; the first has control 0x40000000.

None of the first 32 records' +0x00 or +0x04 pointers equals the Round 68 entries 0x001132DE, 0x00138C34, 0x0013909E, 0x0010D10A, 0x0010FDF2, or 0x001377D6. This narrows only the inspected descriptor range. It does not exclude later descriptors, another descriptor base, or RAM-computed dispatch.

The existing RAM-snapshot observation long[0x00422028+0xBC]=0x001E1E84 remains a candidate pointer relationship, not proof that the same record was active at the 0x00121A6C dispatch. Runtime capture must pair the work-base field, descriptor bytes, and dispatch-time R3/R4 to establish that link.


## Addendum — descriptor chain terminator and pre-callback (2026-12-11)

The descriptor iterator at 0x001220E8 calls descriptor+0, registers descriptor+4 at the slot selected by descriptor+8, then checks byte[descriptor+0x0C] with TST #0x80 at 0x00122120. If bit 7 is set, it sets base+0xC4 to 0x00121252 and returns; otherwise it advances base+0xBC by 16 and increments the count.

At ROM address 0x001E1FC4, the descriptor control longword is 0x80000000, so byte+0x0C has bit 7 set. This identifies 0x001E1E84 through 0x001E1FC4 inclusive as a 21-record, 16-byte-stride chain candidate. The next record at 0x001E1FD4 begins a different pattern (pre-callback 0x00120C38, callback 0x00120C72, control 0x40000000) and lies after the first chain terminator; do not include it in the same chain without another pointer/cursor reference.

The first pre-callback 0x001208FC reads base+0xA8, clamps values greater than 4 to zero, and writes the normalized byte back in the RTS delay slot. The first callback stubs 0x0012090E onward set slot values in R5 and pass R4=3 in the JMP delay slot before tail-jumping to 0x000ACC8C. This describes the generic descriptor chain, not the Round 68 targets.


## Addendum — 0x00121A6C copies descriptor bytes before callback

The listing shows this order at 0x00121A6C: load R6 from byte[base+0xD2], set R4=base+0xA8, load R5=long[base+0xBC], and call 0x0012F57C. The helper copies bytes from the R4 source into the R5 destination while advancing both pointers. The dispatcher then reloads long[base+0xBC], reads callback pointer at descriptor+0x04, and calls it with R4=base. Finally it tail-jumps to 0x000ACC8C with bytes from base+0xF1/+0xF2 in R4/R5.

This means descriptor memory may be populated/modified immediately before its callback. Do not treat the static listing at 0x001E1E84 as proof of runtime descriptor contents. The previous snapshot candidate long[0x00422028+0xBC]=0x001E1E84 is not yet tied to the same base and dispatch instant. If that pointer is truly a ROM address, writeability/memory-map evidence is required to reconcile it with the copy operation.


## Addendum — exact byte count for dispatcher copy helper

The 0x0012F57C loop copies exactly the initial zero-extended R6 count: byte[base+0xD2] is loaded into R6 by 0x00121A74, and 0x0012F57C copies N bytes when N>0, or returns without copying when N=0. It uses `@R4+` source reads and `@R5` stores with R5 incremented after each byte. The copy count is therefore 0..255 bytes. Destination address-space identity and runtime pointer mapping remain unresolved.


## Addendum — wrapper path into generic dispatcher 0x00121A6C

The listing at `0x120000-0x123FFF` shows a direct tail edge from `0x00121ED0`: after saving PR, the wrapper calls `0x00121D74`, restores R4 from its stack slot, and branches from `0x00121EDC` to `0x00121A6C`. The helper `0x00121D74` inspects `byte[base+0xD2]`; depending on its value, it checks and adjusts bytes around `base+0xA8` and `base+0xE4..0xE7`, or reads descriptor `long[base+0xBC]` and its byte at +9 before applying range checks. The wrapper keeps R4 as the base passed to the dispatcher.

The callback-selection stub at `0x00121E9C` supplies `0x00121ED0` as the callback candidate to shared setup routine `0x00121F68`. This establishes a local selection path, not the top-level registration source. The ultimate caller, runtime condition, and base construction remain unresolved. Do not equate this path with the separate static descriptor chain candidate at `0x001E1E84` without a runtime capture.


## Addendum — descriptor+9 bit0 selects wrapper callback

In setup routine `0x00121F68`, the byte at descriptor+9 is copied to base+0xF3 and bit0 is tested. If set, the routine calls the saved R5 callback; selection stub `0x00121E9C` supplies R5=`0x00121ED0`, reaching the wrapper into dispatcher `0x00121A6C`. If clear, it calls the saved R6 callback; that stub supplies R6=`0x00122258`. Separately, descriptor+0x0C bit7 is tested as a chain terminator. Do not conflate the callback-selection bit with the chain-termination bit. The runtime source selecting stub `0x00121E9C`, and the descriptor/base identity, remain unresolved.


## Addendum — callback pointer registration into base slots

Helper `0x00121E48` reads the descriptor pointer from `long[base+0xBC]`. It compares descriptor+4 with sentinel callback `0x00120144`; if equal, it returns without registration. Otherwise, the byte at descriptor+8 is zero-extended as a slot index, and the descriptor+4 callback pointer is stored at `base + 4*index`. The two direct relative-BSR callers found in this ROM chunk are `0x00121EC0` and `0x00122114`.

Keep this registration stage separate from `0x00121F68` execution selection: the latter tests descriptor+9 bit0 and chooses the saved R5 or R6 callback. The ultimate source selecting candidate stub `0x00121E9C` remains unknown.


## Addendum — descriptor iterator call order and callback 0x00121EBC

The larger private-data extract `ram-dumps/0x00120000-0x6000.txt` (blob SHA `ec8122b759bbd9d43b452e3428c72a7529e447d3`) confirms that `0x00122114` is inside iterator `0x001220E8`, not an independent registration routine. The iterator calls descriptor+0 pre-callback first, updates base metadata, then calls `0x00121E48` to register descriptor+4 at the slot selected by descriptor+8. It tests descriptor+0x0C bit7: set terminates and stores `0x00121252` at base+0xC4; clear advances the descriptor cursor by 16 and increments base+0xEC.

Stub `0x00121E94` supplies R5=`0x00121EBC` and R6=`0x00120144`. If descriptor+9 bit0 selects R5, callback `0x00121EBC` registers the slot, calls `0x00121C2E` for descriptor-flag-dependent metadata adjustment, then tail-calls `0x00121A54`. That routine tail-jumps to `0x0012F57C` with source base+0xA8, destination long[base+0xC0], and count byte[base+0xEC].

A separate routine `0x0012217C` is called indirectly at `0x00121618` after a base+0xC4 sentinel gate and at `0x00124E32`. It tests base+0xDA==3, base+0xDC<4, and base+0xDE in [48,66], then selects `0x001221C8` or `0x00122200`. The `0x001221C8` path copies from long[base+0xC0] to base+0xA8 and uses descriptor+9 bit0 as a loop-continuation condition. Keep this separate from the descriptor+0x0C bit7 chain terminator in `0x001220E8`.

These generic paths have not been connected to the Round 68 target stores or `0x001132DE`. The runtime descriptor/base identity and upper-level callback selection remain unresolved.
