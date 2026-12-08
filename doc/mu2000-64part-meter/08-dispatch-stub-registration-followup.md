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

