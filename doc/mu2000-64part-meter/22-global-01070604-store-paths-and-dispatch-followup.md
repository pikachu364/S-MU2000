# Round 68-A — global [0x01070604] のStore経路分離とdispatch追跡

調査日: 2026-12-11  
ソース解析基準コミット: `4032712f56184d795e8d739036dd6b4915d524ab`  
ROM listing ref: `data/split-rom-dump-0x4000`

## 1. 調査範囲と結論

対象は `[0x01070604]` への4つのStore site:

- `0x00136892`
- `0x001377EE`
- `0x00138C88`
- `0x001390B2`

**確認できた結論:** 4箇所は同じ値を単純に保存する重複writerではない。命令列上、初期化range base、table entry由来word、R12から得た計算値、record payloadをpackしたtag付き値という異なる生成経路がある。したがって `0x01070604` を恒常的な単一用途pointerとみなすことはできない。phase共有のscratch/global、または用途を切り替えて使う状態である可能性があるが、同時利用・排他・lifetimeは未確認であり、意味を確定しない。

**Round 68-Aの完了判定:** Store直前の値と局所条件は4経路とも分類できた。一方、4 routineそれぞれの完全な上位caller、実行時条件、storeと `0x001390BC` readの時系列関係はまだ揃っていない。よってRound 68-Aは部分完了であり、caller分類をもって完了とはしない。

## 2. ROM listingの根拠

| listing | address range | Git blob SHA-1 |
|---|---|---|
| `0x134000-0x137FFF.txt` | `[0x134000,0x138000)` | `abd346a2bee6a57ab3b48b98b17df316d67df2cd` |
| `0x138000-0x13BFFF.txt` | `[0x138000,0x13C000)` | `cc02e9cb799c2251a643e485b1b779f3974789ca` |
| `0x110000-0x113FFF.txt` | `[0x110000,0x114000)` | `fbdc1669f2ce65818f2d3ce54d135fe24935e00f` |

参照元: private-data repository `pikachu364/S-MU2000-private-data`、ref `data/split-rom-dump-0x4000`、`ram-dumps/chunks-0x4000-0x00100000-0x00180000/`。本書には必要な命令と結果だけを転記し、ダンプ本文は複製しない。

## 3. Store経路の比較

| Store site | 直前値の生成元 | routine内で確認できる条件 | 直接caller／上位caller | 判定 |
|---|---|---|---|---|
| `0x00136892` | literal `0x01000000` をR3へloadし、R3をglobalへstore | routine `0x00136870` がR14=0から`0x0200`まで2回ずつ `0x001368A0` をcallするloop完了後。続けて `[0x01070608]=0x01100000` を設定 | `0x00135994` からのindirect JSR（literal load `0x001359A6`、JSR `0x001359A8`）を確認。さらに `0x00135994` の上位callerは未確認 | range初期化の一部 |
| `0x001377EE` | `R3 = word[0x0106BE04 + sign_extend(index*36) + 0x10]`。indexはentry時R4 | routine `0x001377D6` 内で該当wordを読み、無条件store。その後 `0x001368A0` をcall | `0x001377D6` のcaller未確認。caller側のgateも未確認 | table entry由来word |
| `0x00138C88` | R12。loop内の `0x00138DA0` の戻り値R0をR12へ保持 | routine `0x00138C34`。R13で与えられる件数に対しR10=0からloop。1回以上なら最後のiterationのR12をstore。0件ならentry時R12がそのままstoreされる可能性 | caller routine `0x001132DE`、`0x001382C6`、`0x001383BC` からのindirect JSRを確認（JSR site `0x001132E2`／`0x001383A0`／`0x001383D6`）。これらの上位caller／R12設定元は未確認 | loop由来の計算値 |
| `0x001390B2` | `0x00139C40` がrecord `+0xF6..+0xFA` のbyte群をpackしてR0へ返す。R4=packed値+`0x01000000` | routine `0x0013909E` 内に追加gateなし。record pointerはentry時R4 | routine caller未確認。隣接payload updater `0x001390BC` のcaller `0x0013A13A` は別経路 | tag付きpayload表現 |

### 3.1 `0x00136892`: base/end初期化

`0x00136870` はR14をzero初期化し、`0x0200`（512）を上限としてloopする。各iterationで `0x001368A0` を2回callし、R14をincrementする。loop終了後に次を実行する。

- `0x0013688C`: literal `0x01000000` をR3へload。
- `0x0013688E`: `0x01070604` addressをR2へload。
- `0x00136892`: `R3` を `[R2]`、すなわち `[0x01070604]` へstore。
- `0x00136894`／`0x00136896`: `[0x01070608]=0x01100000`。

同routineの周辺処理 `0x001368E2`／`0x001368F2`／`0x00136900` は両globalを読み、差分・end比較・current側更新を行う。これはbase/endまたはcurrent/endに似たrange管理である。ただし他のstore pathまで含めたglobalの恒常的意味は未確定。

**caller:** routine `0x00135994` がliteral load `0x001359A6`、indirect JSR `0x001359A8` で `0x00136870` を呼ぶ。`0x00135994` はその前に `0x00138550`、`0x0013856A`、`0x001359BA` を呼び、`0x001359BA` は `0x0106AC00` の0x400 wordを `0x0FFF` で初期化する。その後 `0x00136870`、`0x001359D4`、`0x00135BE6` を呼び、最後に `0x00136822` へjumpする。よって `0x00136870` はこの初期化sequence内で呼ばれる。routine `0x00135994` 自体の上位callerと、そのsequence全体の実行条件は未確認。

### 3.2 `0x001377EE`: table entry word

routine `0x001377D6` では、R4をindexとして `0x0106BE04` の36-byte stride entryを計算し、entry `+0x10` のlongwordをR3へloadする。続く `0x001377EE` がR3を `[0x01070604]` へstoreする。

routine内にstore前の条件branchは見当たらない。したがって値の選択・有効性判定がある場合、それはcaller側または事前状態に依存する。直後に `0x001368A0` を呼ぶが、このcallがglobal値をさらに更新するかは別途確認が必要。

**caller:** `0x001377D6` の上位callerとR4 indexの生成元は未特定。store直前値は確定したが、entry `+0x10` の製品上の意味は未確定。

### 3.3 `0x00138C88`: R12計算値

routine `0x00138C34` はcallee-save registerを保存し、`0x00138C44` で `0x00138C9C` をcallする。続いて `0x00138C4E` で `0x00138CFC` をcallし、返値をR13へ保持する。R10=0、R14=R11でloopを開始し、R10がR13未満の間、各iterationで次を行う。

1. `R11 = word[R14++]`。
2. `R11 &= 0x01FF`。
3. `0x00138DA0` をR4=R11、R5=0x01000000でcall。
4. `R12 = R0`。
5. `0x00136C04` をR4=R11でindirect call。
6. R10をincrementし、R13と比較してloopする。

loop終了後 `0x00138C86` でglobal addressをloadし、`0x00138C88` がR12をstoreする。

`0x00138DA0` は `0x0106BE04 + index*36` のentry `+0x10`／`+0x14` を読み、値比較と関連処理を経てR0を返す。よってR12はこのroutine内の最後に実行された `0x00138DA0` の返値である。R13がzeroの場合はloopを通らないため、entry R12値が残る可能性を除外できない。

**直接caller:** ROM listing内で `0x00138C34` へのindirect JSRを次の4 routineから確認した。

- `0x001132DE` routineの `0x001132E2`。entry直後にR12を変更せず呼ぶ。
- caller routine `0x001382C6` の `0x0013839E`（literal load）／`0x001383A0`（JSR）。routine内ではR12をzero初期化する命令があるが、call時の実値と全経路は未検証。
- caller routine `0x001383BC` の `0x001383D4`（literal load）／`0x001383D6`（JSR）。このcallerはR12を変更せずentry値を引き継ぐ。
- caller routine `0x00137A96` の `0x00137A94`（literal load）／`0x00137A96`（JSR）。`0x00137A86` で `R12=long[R13+0x14]` を設定し、`0x001368F2` return値との比較後にcallする。

このため、`0x001132DE` だけを `0x00138C34` の唯一callerと扱ってはならない。3箇所はいずれも `JSR @Rn` であり、relative BSR検索だけでは見つからない。

### 3.4 `0x001390B2`: packed payload

routine `0x0013909E` はR4をrecord baseとしてstackに保存し、`0x001390A6` で `0x00139C40` をcallするdelay slotでR4へ `0x00F6` を加える。`0x00139C40` はrecord `+0xF6..+0xFA` のbyteを読み、4-bit＋7-bit単位のpacked 32-bit値をR0へ返す。routineはその値へ `0x01000000` を加え、`0x001390B2` で `[0x01070604]` へstoreする。

この処理自体にはstore前のstate gateが見えない。条件やrecord選択はcaller側にある可能性があるが、callerは未特定。

逆方向の `0x001390BC` はglobalをreadし、`0xFF000000` を加えてtag/baseを戻し、`0x00139C00` へtail-branchする。`0x00139C00` はR5=record+0xF6を基点としてoffset +1..+4へbyte storeする。つまり `0x001390BC` 経路はrecord `+0xF7..+0xFA` を復元し、`+0xF6` 自体はこのhelper内では更新しない。

`0x001390BC` の既知callsiteは `0x0013A13A`（literal loadは `0x0013A138`）。caller `0x0013A0EC` は `(byte[R4+0xD8] & 0xF0)==0x20` のgate内で呼ぶ。これは `0x001390B2` のpack writerとは別routineであり、同じrecord base・同じタイミングで対になる処理かは未確認。

## 4. `0x001132DE` 上位dispatch

既知の直接関係:

```text
0x001132DE
  0x001132E0: load 0x00138C34 into R3
  0x001132E2: JSR @R3
  0x001132E4: delay slot NOP
  ...
  0x001132E6 onward: read 0x0043E23A; compare with 0x54; conditional processing
```

call直前にR12を変更する命令はなく、R12は `0x001132DE` entry時点の値を `0x00138C34` へ渡す。したがってR12の生成元は `0x001132DE` の上位caller側にある。

ROM listing coverage `[0x000000,0x1F6000)` の126 chunkについて、`0x001132DE` のabsolute literal xrefと、これを直接targetとするrelative BSRを調査した結果、routine entry行以外のabsolute literalおよびBSR direct targetは検出されなかった。隣接halfword `0x0011,0x32DE` のpointer候補も以前の32 chunk監査では検出なし。

ただし、次は未監査である。

- register-indirect `JSR @Rn`／`JMP @Rn`
- `BSRF`／`BRAF` とcomputed address
- dispatch table／descriptor／trampoline
- RAM callback table、runtime registration、pointer copy
- ROM listing外または別bankの実行コード

したがって上位caller不存在とは結論しない。次はentry `0x001132DE` へのindirect dispatch readerとcallback registrationを探し、R12を設定する直前の命令経路を特定する。

## 5. Storeとreaderの時系列

静的に確認できるのは次の対応まで。

- `0x001390B2` がrecord `+0xF6..+0xFA` をpackしてglobalへ保存する。
- `0x001390BC` がglobalを読み、record `+0xF7..+0xFA` へunpackする。
- `0x00138C88` も同じglobalへ別の計算値をstoreする。
- `0x00136892` と `0x001377EE` も同じglobalを別形式の値で更新する。

しかし、これらが同一phaseで競合するのか、初期化・manager・record payloadの別phaseで用途を切り替えるのか、store後にどのreaderが実行されるのかは命令列だけでは確定できない。RAM snapshotの単発値や前後差分がない限り、`0x001390B2` と `0x001390BC` が連続して対になると断定しない。

## 6. Round 68-Aの未解決事項

1. `0x00135994` の上位callerとsequence全体の実行条件。`0x001377D6`、`0x0013909E` の上位callerも未特定。
2. `0x00138C34` の3 caller（`0x001132DE`、`0x0013839E`、`0x001383D4`）それぞれの上位callerとR12入力値の生成元。
3. `0x001132DE` のindirect dispatch／callback登録元とR12の設定元。
4. `0x001390B2` のpack writerと `0x001390BC` のunpack readerが同一record baseに対して実行されるか、実行順序・条件がどうなっているか。
5. `0x01070604` の4形式が同時に有効になり得るか、phase別のunion/scratchとして排他利用されるか。
6. 各routineが `0x001390BC` のreadより前／後のどちらで実行されるか。必要ならruntime traceまたは複数時点RAM snapshotで検証する。

## 7. 次の作業

- まず `0x00135994` の上位caller、および `0x001377D6`／`0x0013909E` のcallerを、direct BSRだけでなくliteral-loaded JSR、register-indirect、descriptor/callback経由まで追う。
- `0x00138C34` の3 callerの上位callerを個別に追い、entry時R12の生成元を確定する。
- `0x001132DE` のentry登録元を、既知のdispatch資料 `08-dispatch-stub-registration-followup.md` と照合する。
- 4 store routineと `0x001390BC` の実行時順序は、static xrefだけで結論せず、実機／emulator traceまたはRAM snapshot差分で検証する。
- 新しいcaller／条件が判明したら、本書・ACTIVE-TASK・CURRENT-FINDINGS・TECHNICAL-INDEXを同期更新する。

## 8. 確度

- **高:** 4つのStore直前値の生成命令、局所loop／branch、各Store instruction、`0x00135994`→`0x00136870` の直接caller関係、`0x001390BC` のunpack範囲。
- **中:** `0x00136892` のrange base初期化という解釈、`0x001377EE` のtable entry wordという役割。
- **未確定:** globalの単一の製品上の意味、4 path間の排他・lifetime、上位caller、`0x001132DE` のindirect dispatch、storeとreaderの動的順序。


## 9. 追加caller xref調査（2026-12-11）

### 9.1 調査範囲と根拠

private-data repositoryのROM listing chunk directory `ram-dumps/chunks-0x4000-0x00100000-0x00180000/` から、`0x100000-0x13FFFF` の16 chunkを取得し、対象addressのliteral参照行を検索した。今回の新規caller確認に直接関係するlistingは次の通り。

| listing | Git blob SHA-1 | 今回確認した参照 |
|---|---|---|
| `0x10C000-0x10FFFF.txt` | `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d` | `0x001377D6` へのliteral load |
| `0x130000-0x133FFF.txt` | `436c6e5362f8f020417e1376afea522169ad33d3` | `0x00135994` への2箇所のliteral load |
| `0x138000-0x13BFFF.txt` | `cc02e9cb799c2251a643e485b1b779f3974789ca` | `0x00135994` への2箇所、`0x00138C34` への2箇所 |

### 9.2 `0x001377D6` のcaller側条件

新規に `0x10D376` のliteral load、`0x10D378` の `JSR @R3` を確認した。直前の条件列は次の通り。

- `0x10D364`: `R5` をR0へcopy。
- `0x10D366`: `R0 == 16` をcompare。
- `0x10D368`: equalなら `0x10D376` へbranch。
- `0x10D36A`／`0x10D36C`: `R0 == 17` の別case。
- `0x10D36E`／`0x10D370`: `R0 == 19` の別case。
- `0x10D376`: `0x001377D6` をR3へload。
- `0x10D378`: `JSR @R3`。
- `0x10D37C`: 戻り値R0をstackへ保存し、zero/nonzeroに応じて後続処理を分岐。

したがって、少なくともこのcallsiteでは `R5 == 16` が `0x001377D6` 呼び出しの条件である。これはroutine `0x001377D6` 自体の無条件Storeに対するcaller側gateの具体例となる。呼び出し元routineのentryとR5の製品上の意味はまだ確定していない。

### 9.3 `0x00135994` の追加callsite

`0x00135994` へのindirect callsiteを4箇所確認した。次表の3箇所は `JSR @Rn`、後述の1箇所は `JMP @Rn` によるtail-dispatchである。

| callsite | literal load | call形式 | 周辺条件／順序 |
|---|---|---|---|
| `0x00131782` | `0x00131780` | `JSR @R1` | 直前に `0x0011D918` をcall。後続で `0x0013ADA4`、`0x00130BA6`、`0x00132950` 等を順次call |
| `0x001317FE` | `0x001317FC` | `JSR @R3` | `0x0011D9EC`、`0x0012EB52` のcall後。後続で `0x0013AD94`、`0x00130BA6`、`0x00132950` 等をcall |
| `0x001383E8` | `0x001383E6` | `JSR @R3` | caller sequenceの後、`0x00132068` へtail jump |

さらに `0x001391D8` のliteral load、`0x001391DA` の `JMP @R3` を確認した。これは `byte[R4+0xF6]` をreadする `0x001391D0`～`0x001391D6` の条件列の後にあり、`byte[R4+0xF6] != 0` の場合だけ `0x00135994` へtail-dispatchする。zeroなら `0x001391DE` でreturnする。従って今回の `[0x100000,0x180000)` literal xref監査で確認した `0x00135994` へのedgeは合計4箇所（JSR 3箇所、条件付きJMP 1箇所）である。`0x001359A8` は逆方向の `0x00135994` → `0x00136870` callsiteであり、`0x00135994` のcallerには数えない。`0x001391D8` 経路にはrecord field gateがある。

### 9.4 `0x00138C34` の別caller

既知3 callerに加え、`0x00137A94` のliteral load、`0x00137A96` の `JSR @R2` を確認した。直前では `0x001368F2` の戻り値をR4へ移し、R12との比較を行い、条件成立時に `0x00138C34` をcallする。よって `0x00138C34` の直接callerは少なくとも4箇所。

### 9.5 未検出の扱い

今回の `0x100000-0x13FFFF` 16 chunk内では、`0x0013909E` および `0x001132DE` を値とするabsolute literal loadは見つからなかった。これは当該範囲のliteral xref検索結果に限る。relative branch、register-indirect dispatch、BSRF/BRAF、descriptor、callback table、範囲外chunkはこの結果だけでは否定できない。また `0x0013909E` のcaller不存在を意味しない。

### 9.6 次の調査優先順位

1. `0x001377D6` のcaller `0x10D378` を含むroutineのentry、R5生成元、case 16の上位条件を追う。
2. `0x00135994` の各callsite（`0x00131782`、`0x001317FE`、`0x001383E8`、`0x001391DA`）のcaller entryと共通上位dispatcherを調べる。
3. `0x00138C34` の4 caller（`0x001132DE`、`0x001383A0`、`0x001383D6`、`0x00137A96`）それぞれのR12生成元を追う。
4. `0x0013909E` は残りROM範囲のliteral xrefだけでなく、indirect dispatch／callback／relative branch経路を継続調査する。


### 9.7 `[0x100000,0x180000)` 全32 chunkのliteral xref照合

`0x100000-0x17FFFF` の32個の0x4000-byte listing chunkすべてを取得し、対象address文字列を含む行を照合した。今回の検索対象について、範囲内で得られたliteral xrefは次の通り。

| target | literal xrefの確認結果 | 判定 |
|---|---|---|
| `0x001377D6` | `0x10D376` の1箇所 | caller gateは§9.2参照 |
| `0x00135994` | `0x131780`、`0x1317FC`、`0x1383E6`、`0x1391D8` の4箇所 | JSR 3箇所＋条件付きJMP 1箇所 |
| `0x00138C34` | `0x1132E0`、`0x137A94`、`0x13839E`、`0x1383D4` の4箇所 | 4 caller routine／site |
| `0x0013909E` | なし | この範囲のabsolute literal xrefは未検出 |
| `0x001132DE` | なし | この範囲のabsolute literal xrefは未検出 |

この照合はlisting中のtarget address表記（literal値、およびdisassemblerが明示するbranch target文字列）の検索である。register-indirect JSR/JMPの実target、BSRF/BRAF、computed pointer、descriptor、RAM callback、pointer copyによるdispatchはこの方法では列挙できない。したがって、`0x0013909E`／`0x001132DE` のcaller不存在や、ROM全域でのcaller不存在を意味しない。`0x001132DE` の全ROM範囲監査については既存の§4記載を維持し、今回の32 chunk照合をその代替とはしない。


### 9.8 `0x001377D6` caller routine内の追加gate

callsite `0x10D378` はroutine `0x10D10A` 内にある。`0x10D10A` はentry R4をR0へcopyし、byteとしてstackへ保存した後、`0x10D12A` でR5へ戻して `EXTU.B` する。従って後段のR5はentry R4の下位byteに由来する。

さらに `0x10D130` はglobal byte `0x0043E23B` をreadし、値が0なら `0x10D17C`、1なら `0x10D2DA`、2なら `0x10D304` へ分岐し、それ以外で `0x10D364` へ進む。そこで `R5==16` のcaseだけ `0x10D378` から `0x001377D6` をcallする。

よってこの経路で確認できる条件は、(1) `byte[0x0043E23B]` が0/1/2のいずれでもない、(2) entry R4の下位byteが16、の両方である。routine `0x10D10A` の上位callerとentry R4の生成元、global byteの製品上の意味は未確認。

### 9.9 `0x00135994` caller routine entryの切り分け

callsite周辺のprologue／epilogueと制御フローから、今回確認した3つのJSR callsiteは次のroutine内にある。

| caller routine (暫定entry) | callsite | 直前／後続 |
|---|---|---|
| `0x00131712` | `0x00131782` (`JSR @R1`) | `0x0013171A` でPRをsave。`0x0013171E` でR4をstackへ退避。call前に `0x0011D918` を実行し、call後 `0x0013ADA4`、`0x00130BA6`、`0x00132950` 等へ続く |
| `0x001317B2` | `0x001317FE` (`JSR @R3`) | `0x001317B2` でPRをsave。`0x001317F0` で `0x0011D9EC`、`0x001317F6` で `0x0012EB52` をcallした後、対象をcall。後続 `0x0013AD94`、`0x00130BA6`、`0x00132950` 等 |
| `0x001383E4` | `0x001383E8` (`JSR @R3`) | `0x001383E4` でPRをsave。対象call後 `0x00132068` へtail-jump |

4つ目のedge `0x001391DA` はroutine `0x001391B8` 近傍にある。`0x001391D0`～`0x001391D6` でrecord `+0xF6` を読み、zeroならreturn、nonzeroなら `0x001391D8` で `0x00135994` をloadし `0x001391DA` の `JMP @R3` でtail-dispatchする。routineの厳密なentry境界は近傍の先行命令との関係を含め追加確認が必要なため、`0x001391B8` は暫定entryとして扱う。

### 9.10 `0x001377D6` caller `0x10D10A` の上位参照状況

`0x0010D10A`／`0x0010D10B` の値を含むliteral参照行は、`0x100000-0x13FFFF` の16 chunkでは検出されなかった。`0x10D10A` はlisting上、直前routineの `RTS` delay slotにあたる `0x10D108` の次から始まる別の処理列であり、entry R4をR0へcopyして処理を開始する。`0x10D1A8`～`0x10D1AC` には `MOVA`、indexed `MOV.W`、`BRAF` によるtable dispatchが存在するが、これが `0x10D10A` へ到達する経路であるとは未確認。従って上位callerは依然未確定であり、absolute literal xref不在をcaller不存在と解釈しない。


### 9.11 `0x001383E4` caller routineの上位edge

追加のliteral xref照合で、`0x10FEFA` に `0x001383E4` のliteral load、`0x10FEFC` に `JSR @R3` を確認した。callsiteはroutine `0x10FDF2` の内部にある（`0x10FDF2` 以降でR14/R13/R12/R11/R10/R9/R8/PRをstackへ保存するprologue）。

routine `0x10FDF2` はentry R4をbyteとしてstackへ保存し、`0x10FE14` でR7へ取り出してzero-extendする。`0x10FE1C`～`0x10FE24` では `0x0043E1A8` のwordのbit `0x80` を検査し、setなら別経路へbranchする。clearの場合、`R7==16` または `R7==17` のcaseを選別し、global `0x0043E23B` のbyte値や `0x0043E194` のbit状態をさらに検査する。対象 `0x001383E4` callはこの条件分岐群の後、`0x10FEFA`～`0x10FEFC` で実行される。

従って `0x001383E4` が無条件に呼ばれるわけではなく、少なくともentry R4 low byteのcase分岐と複数のglobal state gateを通る経路にある。call直前の全path predicateを完全に簡約したものではないため、個別のstate値を必須条件と断定しない。`0x10FDF2` 自体の上位caller／dispatch tableと、entry R4の生成元は未解決。


### 9.12 `0x00131712`／`0x001317B2` の上位dispatchと `0x001383E4` gate精査

#### `0x00131712`／`0x001317B2` の上位edge

`0x12E980`～`0x12E994` に対象routineへの上位edgeを確認した。

| edge address | target | transfer | 周辺動作 |
|---|---|---|---|
| `0x12E986` load／`0x12E988` | `0x001317B2` | `JMP @R2` | `0x12E980` でPRをsaveし、`0x12E982` で `0x12EA40` をBSRした後にtail-jump |
| `0x12E98C` load／`0x12E98E` | `0x00131712` | `JMP @R3` | R4の新規設定なし。直前の呼び出し側R4を引き継ぐ |
| `0x12E992` load／`0x12E994` | `0x00131712` | `JMP @R3` | `0x12E990` で `R4=0` を設定してからtail-jump |

`0x12E980` は独立したentry候補（PR save、helper call、tail dispatch）として読める。一方 `0x12E98C`／`0x12E992` は短いdispatch stubであり、これらの上位選択元と厳密なcaller routine境界は未確定。`0x00131712`／`0x001317B2` から `0x00135994` までの呼び出し順序は、各routineの内部で確認した通り。

#### `0x001383E4` callsiteのpredicateを命令経路から精密化

`0x10FDF2` entryでは、引数R4のlow byteをstack経由でR7へzero-extendして保持する（`0x10FE0E`～`0x10FE16`）。別途 `0x0043E23B` のbyteをR4へ読み込む（`0x10FE18`）。callsite `0x10FEFC` は次の分岐経路を通る。

1. `0x0043E1A8` のwordについてbit `0x0080` がsetであるため、`0x10FE22` から `0x10FE7C` 側へ進む。
2. 保存していたentry R4 low byte（R7）が `16`（`0x10FE8C`～`0x10FE8E`）。
3. `0x00421C50` のbyte（R6）が `1`（`0x10FE98`～`0x10FEA0` のcase）。
4. `0x0043E23B` のbyte（R4）が `1`（`0x10FED6`～`0x10FEDE`）。
5. `0x0043E194` のbyteのbit 0がset（`0x10FEEE`～`0x10FEF2`）。
6. `0x10FEF4` で `0x00132064` をcallした後、`0x10FEFA`～`0x10FEFC` で `0x001383E4` をcallする。

上記はlisting上の静的control-flowから導いた、当該callsiteへ到達する経路条件である。`0x00132064` がglobal stateを変更する可能性は別途評価が必要で、call時点の値をすべて事前条件と断定しない。また `0x10FDF2` 自体の上位dispatchは未解決。

#### `0x10FDF2`／`0x10D10A` の上位参照範囲

`0x100000-0x13FFFF` の16 chunkに対するliteral target文字列照合では、`0x0010FDF2` と `0x0010D10A` を値とする参照行は検出されなかった。これは当該16 chunk内のabsolute literal xrefに限定した結果であり、`BRAF`／`JMP @Rn`、table entry、pointer copy、ROM範囲外からの参照は未解決。


### 9.13 `0x001317B2` 経路の上位routineまで追跡

`0x12C96C` のroutine（`STS.L PR,@-R15` で開始）から `0x0012E980` への上位edgeを確認した。

- `0x12C96C` でPRをsaveし、`0x12C96E`～`0x12C972` で `0x0012CE04` をcall。
- `0x12C974`～`0x12C982` で `0x12CA6A` を2回呼び、引数はそれぞれ `R4=0x00422420, R5=0x00422450` と `R4=0x00422438, R5=0x00422578`。
- `0x12C984`～`0x12C98E` で `0x00422545` に0、`0x0042266D` に1を書き込む。
- `0x12C990` で `0x0012E980` をloadし、`0x12C992` の `JMP @R2` でtail-dispatch。
- `0x12E980` は `0x12EA40` をBSRした後、`0x12E988` から `0x001317B2` へtail-jump。
- `0x001317B2` は内部処理後 `0x001317FC`～`0x00131800` で `0x00135994` をJSRする。

従って、`0x001317B2` → `0x00135994` の一経路について、上位routine `0x12C96C` からの静的call/dispatch chainをつなげられた。`0x12C96C` 自体の上位callerと、`0x12E98C`／`0x12E992` stubの到達元は未確定。なお、`0x12C990` はliteral load＋indirect JMPであり、通常のrelative branchではない。


### 9.14 `0x0012C96C` の上位caller `0x001169D6`

`0x1169EE` のliteral load、`0x1169F0` の `JSR @R3` から `0x0012C96C` を呼ぶ経路を確認した。caller routineは `0x1169D6`（`STS.L PR,@-R15` で開始）と読める。

- `0x1169D6`～`0x1169DA`: PR save後、`0x00116B30` をBSR。
- `0x1169DC`～`0x1169E6`: `0x00043AD0`、`0x00043AEA` を順次call。
- `0x1169E8`～`0x1169EC`: `0x0011666E` を `R4=1`（JSR delay slot）でcall。
- `0x1169EE`～`0x1169F0`: `0x0012C96C` をcall。R4はこの時点で1のまま。
- `0x1169F4` 以降も後続処理が続く。

これにより、`0x00135994` の一経路は `0x1169D6` → `0x12C96C` → `0x12E980` → `0x1317B2` → `0x135994` と接続できた。`0x12C96C` のcallsite entry時にR4=1が渡されることは確認できる。ただし `0x12C96C` は途中で `0x12CA6A` を2回callし、R4を別引数として使用するため、entry時のR4=1が `0x12E980`／`0x1317B2`／`0x135994` まで保持されるとは断定できない。下流のR4は各helper callの副作用を含めて別途追跡が必要。


### 9.15 上位caller候補のROM範囲追加照合

literal target文字列検索を `0x140000-0x17FFFF` の16 chunkにも拡張した。次のtargetは、この追加範囲内ではabsolute literal xref行が検出されなかった。

- `0x001169D6`
- `0x0012C96C`
- `0x0012E980`
- `0x00131712`／`0x001317B2`
- `0x0010D10A`／`0x0010FDF2`

この結果は `[0x140000,0x180000)` のlisting文字列検索に限る。`0x000000-0x0FFFFF` のlower ROM範囲はこの追加検索に含まれていない。また、literalを介さないindirect dispatch、BSRF/BRAF、computed address、RAM callback、descriptor tableは未解決。従って上記routineの上位callerがROM全域で存在しないとは結論しない。


### 9.16 `0x0013909E` writer本体とROM全域literal xref範囲

#### writer本体の再確認

`0x0013909E` はPRをsaveし、record baseをentry R4から受け取る。

1. `0x1390A0` でoffset `0x00F6` を取得。
2. `0x1390A4` でentry R4をstackへ保存し、`0x1390A6` の `BSR 0x139C40` のdelay slot `0x1390A8` でR4へ `record+0xF6` を設定。
3. helper return R0をR4へ移し、`0x1390AC`～`0x1390AE` で `0x01000000` を加える。
4. `0x1390B0` で `0x01070604` をloadし、`0x1390B2` で `[0x01070604]=R4` をstore。
5. `0x1390B4`～`0x1390B8` でstack／PRをrestoreしてreturn。

従って、このwriterのglobal値は `0x01000000 + pack(record[0xF6..])`。entry引数はrecord base R4である。直後の `0x1390BC` はglobalを読み、`0xFF000000` を加えてtag/baseを戻し、保存したrecord baseに `0xF6` を加えて `0x139C00` へbranchするreader側helperである。ただし、この並びだけではwriter／readerが必ず同じrecordに対して連続実行されるとは証明できない。

#### literal xref監査範囲の拡張

対象ROM listingのchunkを追加取得し、次のtarget address文字列のabsolute literal xrefを `[0x000000,0x100000)` と `[0x180000,0x1F6000)` で検索した。両範囲とも次のtargetに一致する参照行は検出されなかった。

- `0x001169D6`
- `0x0012C96C`
- `0x0012E980`
- `0x00131712`／`0x001317B2`
- `0x0010D10A`／`0x0010FDF2`
- `0x0013909E`

これらのうち `0x0012C96C`、`0x0012E980`、`0x00131712`／`0x001317B2`、`0x0010D10A`／`0x0010FDF2`、`0x0013909E` については、既存の `[0x100000,0x180000)` literal xref監査結果も併用する。`0x001169D6` は `[0x100000,0x180000)` 内の `0x1169A0` からのBSRが存在するが、これより上位のliteral callerは今回追加した範囲では検出なし。

この監査はdisassembly listing内のtarget文字列／absolute literal参照を対象とする。register-indirect JSR/JMP、BSRF/BRAF、computed address、relative dispatch、pointer copy、descriptor／callback table、RAM registrationは否定しない。従って `0x0013909E` を含む各routineのcaller不在とは結論しない。


### 9.17 `0x10D10A` のBRAF table dispatchを実証（ただし `0x001377D6` call pathとは別）

`0x10D10A` routine内の近傍BRAFは、同routine内のtable dispatchであることを確認した。

- `0x10D198` でR5をR0へ移し、`0x10D19A`～`0x10D1A0` で `R5 < 43` を確認。
- `0x10D1A4` でR0を2倍、`0x10D1A8` の `MOVA` がtable base `0x10D1C0` を取得、`0x10D1AA` が `table[R5]` のsigned word offsetを読み、`0x10D1AC` の `BRAF R0` で分岐する。
- tableは43 entries（index 0..42）。offsetはBRAF後PC基準で、index 0..5は `0x10D286`、6..9は `0x10D2BE`、10は `0x10D264`、11は `0x10D276`、12は `0x10D28E`、13は `0x10D298`、14は `0x10D2A6`、15は `0x10D2AA`、16は `0x10D216`、17は `0x10D260`、18..40は `0x10D2BE`、41は `0x10D2AE`、42は `0x10D2B8`。
- R5はentry R4のlow byteから生成される（`0x10D10A`～`0x10D12E`）。従ってこのtable indexはentry R4 low byteと同値。

重要な経路分離：`0x001377D6` のcallsite `0x10D378` は、global byte `0x0043E23B` が0/1/2のどれでもない場合に進む `0x10D364` 側で、R5==16のcaseから呼ばれる。一方BRAF tableは `0x0043E23B==0` のbranch (`0x10D136`→`0x10D17C`側) 内にある。従ってBRAF tableは `0x10D10A` routine内のdispatchと確定したが、index16 table entry `0x10D216` を `0x001377D6` call pathと同一視してはならない。両者はglobal-state分岐で分かれる。

この解析により、以前の「近傍BRAF tableとの接続は未証明」という記述を更新する。ただし `0x10D10A` routine自体の上位caller／dispatch元は依然未確定。

## 10. Round 68-A caller入力とdispatch経路の追加分離（2026-12-11）

### 10.1 調査根拠

今回再確認したprivate-data listing:

| listing | 対象 | Git blob SHA-1 |
|---|---|---|
| `0x10C000-0x10FFFF.txt` | `0x10D10A`、`0x10D378)、BRAF table | `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d` |
| `0x110000-0x113FFF.txt` | `0x001132DE` entryと `0x00138C34` call | `fbdc1669f2ce65818f2d3ce54d135fe24935e00f` |
| `0x12C000-0x12FFFF.txt` | `0x12C96C`、`0x12E980) dispatch chain | `12a0f92143a025d22c5ceae5f0bbbebe332a106e` |
| `0x130000-0x133FFF.txt` | `0x131712`／`0x1317B2` callers | `436c6e5362f8f020417e1376afea522169ad33d3` |
| `0x134000-0x137FFF.txt` | `0x136870)、`0x1377D6)、`0x137A96) | `abd346a2bee6a57ab3b48b98b17df316d67df2cd` |
| `0x138000-0x13BFFF.txt` | `0x138C34) callers、`0x13909E)／`0x1390BC) | `cc02e9cb799c2251a643e485b1b779f3974789ca` |

### 10.2 `0x00138C34` の4 direct callerとR12入力

従来の3 callerに `0x00137A96` を加え、listing上のdirect callerは少なくとも4箇所と整理する。ここでいうcallerはliteral-loaded register-indirect JSRを含む。

| caller routine | call instruction | call時R12について確認できたこと | caller側条件・注意 |
|---|---|---|---|
| `0x001132DE` | `0x001132E2 JSR @R3` | call直前にR12を変更しない。entry時R12をそのまま引き継ぐ | 上位callerとentry R12生成元は未確認 |
| `0x001382C6` | `0x001383A0 JSR @R2` | entry prologueで `R12=0` を明示設定し、その後callまでR12を変更しない | 内部の512件走査／条件処理後にcall |
| `0x001383BC` | `0x001383D6 JSR @R2` | prologueでR12を設定せず、callまでR12を変更しない。entry時R12を引き継ぐ | 上位callerとentry R12生成元は未確認 |
| `0x00137A96` のcaller routine | `0x00137A96 JSR @R2` | `0x00137A86` で `R12=long[R13+0x14]` をloadし、`0x001368F2` の戻り値との比較後にcall | 条件付きcall。R13が指すtable/objectの製品上の意味は未確定 |

callee `0x00138C34` は `0x00138C6A` でR13件数を判定し、R10=0からloopする。iterationごとに `0x00138DA0` の戻り値R0をR12へ代入し、loop終了後 `0x00138C88` でglobalへstoreする。従って、**1回以上iterationした場合は最後の `0x00138DA0` return値がstoreされる。zero iterationの場合はcallerから入ったR12値が残る。**

この区別により、`0x00138C88` の値を常に `0x00138DA0` 由来とする説明は不正確である。callerごとのR12初期値と件数R13の実値が必要になる。

### 10.3 `0x001377EE` のcaller gateとBRAF経路の分離

`0x001377D6` のStore自体には局所gateがないが、既知callsite `0x10D378` はroutine `0x10D10A` 内にあり、次のcaller-side条件を通る。

- `0x10D10A` entry R4のlow byteをR5へzero-extendする。
- `byte[0x0043E23B]` が0／1／2のいずれでもないbranchへ進む。
- `R5==16` のcaseで `0x10D376` がtarget `0x001377D6` をloadし、`0x10D378` でindirect JSRする。

同じ `0x10D10A` 内には43-entry BRAF table（base `0x10D1C0`）があるが、これは `byte[0x0043E23B]==0` 側の別branchに属する。BRAF tableの存在をもって `0x001377D6` がそのtableからdispatchされるとは言えない。また `0x10D10A` 自体の上位caller／entry R4生成元は未確認。

### 10.4 `0x00136892` と `0x00135994` のcaller chainの到達範囲

`0x00136870`（Store `0x00136892` を含むroutine）は `0x00135994` の `0x001359A8` からindirect JSRされる。`0x00135994` には、現時点で次の4 edgeを確認している。

- `0x00131712` 内 `0x00131782`（JSR）。
- `0x001317B2` 内 `0x001317FE`（JSR）。
- `0x001383E4` 内 `0x001383E8`（JSR）。
- `0x001391DA`（`byte[R4+0xF6] != 0` のgate後のtail JMP）。

このうち `0x001317B2` へ至る一経路は `0x001169D6` → `0x0012C96C` → `0x0012E980` → `0x001317B2` → `0x00135994` と接続できる。他のedgeも含めた全上位caller／sequence実行条件は未確定であり、`0x00136892` の実行タイミングをPART操作に結び付ける証拠はまだない。

### 10.5 `0x001132DE` の上位dispatch：今回の到達点

再確認できたentry処理は次の通り。

- `0x001132DE` はPRをstackへ保存する。
- `0x001132E0` でliteral pool `0x00113374` から `0x00138C34` をR3へloadする。
- `0x001132E2` で `JSR @R3`。この直前にR12を変更しない。
- call後も `0x0043E23A==0x54` の条件処理を続ける。

既存のROM listing全126 chunk（`[0x000000,0x1F6000)`）監査では、entry自身以外のabsolute literal xrefと、`0x001132DE` を直接targetとするrelative BSRは検出されていない。これはregister-indirect JSR/JMP、BSRF/BRAF、computed address、trampoline、descriptor／callback registrationを除外しない。

Round 35以降の `08-dispatch-stub-registration-followup-history.md` には、別のgeneric callback機構として `base+0xBC` descriptor cursor、descriptor `+0x00/+0x04` callback、`+0x08` slot index、`+0x09/+0x0C` flagsを使う仕組みが記録されている。しかし、そのdescriptor chainが `0x001132DE` を登録・選択するという接続証拠は今回確認していない。既知dispatcherが存在することと、対象entryへの接続が証明されたことを混同しない。

**判定:** `0x001132DE` の上位dispatchとR12 entry値の生成元は未解決のまま。次はROM listing内のindirect transferだけを追加検索するのではなく、候補dispatcherのtable base／registration writerと、runtime時のdescriptor値を同じwork base・同じcapture条件で照合する必要がある。

### 10.6 Store path分類の更新

| Store site | 値生成元 | routine内条件 | caller／入力元の現状 |
|---|---|---|---|
| `0x00136892` | literal `0x01000000` | 512-count loop完了後 | `0x00135994` → `0x00136870`。上位callerは複数確認中 |
| `0x001377EE` | `word[0x0106BE04 + index*36 + 0x10]` | routine内Store前の条件branchなし | `0x10D10A` 内の `R5==16`／global-state gate付きcallsiteを確認 |
| `0x00138C88` | loop最終iterationの `0x00138DA0` return値。zero iterationならentry R12 | R13件数が0かどうかで入力値の由来が変わる | direct caller 4箇所。R12入力のうち0設定とtable由来loadを確認、2 callerはentry継承 |
| `0x001390B2` | `0x01000000 + pack(record[+0xF6..+0xFA])` | writer内にstate gateなし | routine caller未特定。reader `0x001390BC` とのrecord同一性・実行順序未確認 |

**Round 68-A状態:** Store直前値・routine内条件に加え、既知callerの一部入力条件を追加できた。全caller／indirect registration／runtime orderが未解決のため、完了ではない。


### 10.7 `0x10D10A`／`0x10FDF2` へのrelative BSR direct-target確認

SH BSR命令の12-bit signed displacementを復号し、`target = instruction_address + 4 + sign_extend(disp12) * 2` で直接targetを確認した。

- `0x10D10A`: BSRで到達可能なsource範囲を含むlisting `0x10C000-0x10FFFF.txt`（blob SHA-1 `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d`）にdirect targetなし。
- `0x10FDF2`: BSRで到達可能なsource範囲を含むlisting `0x10C000-0x10FFFF.txt` と `0x110000-0x113FFF.txt`（blob SHA-1 `fbdc1669f2ce65818f2d3ce54d135fe24935e00f`）の両方にdirect targetなし。

この結果は対象entryへrelative BSRで直接入るedgeを除外するだけであり、literal-loaded JSR/JMP、register-indirect、BSRF/BRAF、table／descriptor、callback登録は未解決。上位caller不存在とは結論しない。



### 10.8 既知descriptor cursor候補 0x001E1E84 のROM table内容照合

#### 根拠と読み方

既存資料08では、RAM snapshotの候補work base 0x00422028について、long[0x00422028+0xBC] = 0x001E1E84 が複数snapshotで観測されている。またgeneric dispatcher 0x00121A6Cはdescriptor +0x04をcallback addressとして読み、JSR @R3する。

今回はprivate-data branchのram-dumps/0x001E1800-0x3600.txtを確認し、CPU address 0x001E1E84からのROM listing内容を16-byte strideで再構成した。source file blob SHA-1は ebe0202fa81714d403d73608f3c3790fc2bd8d61。注意: このファイルはram-dumps配下だが、READMEの定義上[0x1E1800,0x1E4E00)のaddress-range disassembly extractであり、runtime RAM descriptor captureではない。以下はROM上の静的bytesのdecodeである。

#### 先頭32 descriptor相当recordのdecode

descriptor形式は既存dispatcher命令列に合わせ、+0x00/+0x04を32-bit pointer、+0x08をslot index byte、+0x09をflags byte、+0x0Cをcontrol byteを含むlongwordとして読んだ。SH listingの16-bit wordをbig-endian byte順に連結した値。

| descriptor address | +0x00 pre-callback | +0x04 callback | +0x08 index | +0x09 flags | +0x0C longword |
|---|---:|---:|---:|---:|---:|
| 0x001E1E84 | 0x001208FC | 0x0012090E | 0x00 | 0x00 | 0x40000000 |
| 0x001E1E94 | 0x00120144 | 0x00120916 | 0x01 | 0x00 | 0x00000000 |
| 0x001E1EA4 | 0x00120144 | 0x0012091E | 0x02 | 0x00 | 0x00000000 |
| 0x001E1EB4 | 0x00120144 | 0x00120926 | 0x03 | 0x00 | 0x00000000 |
| 0x001E1EC4 | 0x00120144 | 0x0012092E | 0x04 | 0x00 | 0x00000000 |
| 0x001E1ED4 | 0x00120144 | 0x00120936 | 0x05 | 0x00 | 0x00000000 |
| 0x001E1EE4 | 0x00120144 | 0x0012093E | 0x06 | 0x00 | 0x00000000 |
| 0x001E1EF4 | 0x00120144 | 0x00120946 | 0x07 | 0x00 | 0x00000000 |
| 0x001E1F04 | 0x00120144 | 0x00120144 | 0x00 | 0x00 | 0x00000000 |
| 0x001E1F14 | 0x00120144 | 0x0012094E | 0x09 | 0x00 | 0x00000000 |
| 0x001E1F24 | 0x00120144 | 0x00120956 | 0x0A | 0x00 | 0x00000000 |
| 0x001E1F34 | 0x00120144 | 0x0012095E | 0x0B | 0x00 | 0x00000000 |
| 0x001E1F44 | 0x00120144 | 0x00120144 | 0x00 | 0x00 | 0x00000000 |
| 0x001E1F54 | 0x00120144 | 0x00120966 | 0x0C | 0x00 | 0x00000000 |
| 0x001E1F64 | 0x00120144 | 0x0012096E | 0x0D | 0x00 | 0x00000000 |
| 0x001E1F74 | 0x00120144 | 0x0012097C | 0x0E | 0x00 | 0x00000000 |
| 0x001E1F84 | 0x00120144 | 0x00120144 | 0x00 | 0x00 | 0x00000000 |
| 0x001E1F94 | 0x00120144 | 0x00120984 | 0x0F | 0x00 | 0x00000000 |
| 0x001E1FA4 | 0x00120144 | 0x0012098C | 0x10 | 0x00 | 0x00000000 |
| 0x001E1FB4 | 0x00120144 | 0x00120994 | 0x11 | 0x00 | 0x00000000 |
| 0x001E1FC4 | 0x00120144 | 0x0012099C | 0x12 | 0x00 | 0x80000000 |
| 0x001E1FD4 | 0x00120C38 | 0x00120C72 | 0x00 | 0x00 | 0x40000000 |
| 0x001E1FE4–0x001E2074 | 0x00120C38 | 0x00120C72 | 0x00 | 0x00 | 0x00000000 |

#### Round 68対象entryとの照合

上記32 record相当範囲([0x001E1E84,0x001E2084))で、+0x00/+0x04 pointerに次のRound 68対象entryは含まれなかった: 0x001132DE、0x00138C34、0x0013909E、0x0010D10A、0x0010FDF2、0x001377D6。

従って、既知generic descriptor cursor候補base+0xBC = 0x001E1E84と、その先頭32 record相当範囲は、Round 68対象routineを直接callbackとして保持するtableとは一致しない。これは「このdescriptor機構が対象routineをdispatchしない」とROM全域・全descriptorについて証明するものではない。runtime snapshotのbase/descriptor pointerと0x00121A6C dispatch callを同一record・同一時点で結ぶ証拠もまだない。

#### 次の調査

1. 0x001E2084以降を含むdescriptor列の終端・cursor進行条件を調べ、先頭32 record範囲外に対象entryがあるか確認する。
2. 0x0012090E以降のcallback群と0x00120C72のroutineを確認し、このtableの機能範囲を分類する。
3. 0x001132DEは引き続き別dispatcher／別descriptor／RAM-generated pointerの候補を探す。既知generic descriptor機構と接続済みとは扱わない。
4. runtime captureでは0x00422028+0xBC、descriptor bytes、0x00121A6C call時のR3/R4を同一時点で取得する。現状のROM listingはdescriptorの静的内容であり、実行時選択recordの証拠ではない。

**確度:** listing上の先頭32 record bytesのdecodeは高。RAM snapshotの0x00422028+0xBCが当該tableを指すという既存候補との関連は中。Round 68対象entryへの接続がないという結論は、確認した32 record範囲に限定。


### 10.9 descriptor callback stubの実体を追跡

private-data listing 0x120000-0x123FFF.txt（blob SHA-1 f9c51cd63af4948af7ddd6336447f55b6af6b9e0）で、descriptor tableの+0x04に入っていたcallback群の一部を確認した。

- 0x0012090E: R5=0を設定し、0x000ACC8Cへtail JMP。
- 0x00120916: R5=1を設定し、同じ0x000ACC8Cへtail JMP。
- 0x0012091E: R5=2を設定し、同じ0x000ACC8Cへtail JMP。
- 0x00120926: R5=3を設定し、同じ0x000ACC8Cへtail JMP。
- 0x0012092E以降も同じstub列の形式でslot番号を設定して共通helperへ渡す。
- descriptor群後半のcallback 0x00120C72は、R4へ0x0042DB71をloadし、0x000C502Eへtail JMPする別形式。

したがって、0x001E1E84先頭側descriptorの+0x04 callbackは、少なくとも確認した範囲では0x120xxx内のslot-specific stub群であり、Round 68対象entryではない。先頭descriptor群は共通helper 0x000ACC8Cへのslot選択stub群、後半record群は0x00120C72経由の別callback群を含む可能性がある。ただし0x000ACC8Cおよび0x000C502Eの製品上の機能名は未確定。

この追加確認も既知descriptor機構とRound 68の0x001132DE等を直接結ぶものではない。対象dispatchは別table／別base／RAM-computed pathを引き続き探索する。



### 10.10 descriptor chainの終端とpre-callbackの動作を確認

ROM listing 0x120000-0x123FFF.txt（blob SHA-1 f9c51cd63af4948af7ddd6336447f55b6af6b9e0）で、descriptor iteratorの終端判定と先頭callbackを照合した。

- 0x001220E8 routineはdescriptor=long[base+0xBC]を読み、descriptor+0x00をJSRする。その後0x00121E48を呼んでdescriptor+0x04 callbackをdescriptor+0x08 indexに対応するbase slotへ登録する。
- 0x00122118..0x00122120はbyte[descriptor+0x0C]を読み、TST #0x80する。bit7が1ならcursorを進めずに終了処理へ進み、base+0xC4へ0x00121252を設定してreturnする。bit7が0なら0x00122130..0x00122136でdescriptor cursorを16 byte進め、countをincrementして次recordへ進む。
- ROM listing上、0x001E1E84からのdescriptor recordでは、0x001E1FC4の+0x0C longwordが0x80000000。従ってこのrecordのbyte+0x0Cでbit7が立ち、コード上の終端条件と一致する。0x001E1E84から0x001E1FC4までの21 records（16-byte stride）が一つのchain候補。
- 直後の0x001E1FD4からはpre-callback=0x00120C38、callback=0x00120C72の別patternが始まり、最初のcontrol longwordは0x40000000。これは0x001E1E84 chainのterminator後にあるため、同一chainに含めない。別base／別chainから参照されるかは未確認。

先頭recordのpre-callback 0x001208FCは、R4=baseのままbase+0xA8 byteを読み、値が4を超える場合はR5=0へclampし、RTS delay slotでbase+0xA8へ書き戻す。従ってこのdescriptor chainの初期pre-callbackはbase+0xA8を0..4の範囲へ正規化する処理と読める。

callback群0x0012090E以降はR5へslot番号を設定し、JMP delay slotでR4=3を渡して0x000ACC8Cへtail JMPする。従ってこのchainは、少なくとも先頭側でbase+0xA8を正規化し、その後slot別callbackを登録する構造を持つ。0x000ACC8Cの製品上の意味は未確定。

**Round 68との関係:** 0x001E1E84 chainの21 recordsにある+0x00/+0x04 pointersはRound 68対象entryと一致しない。既知generic descriptor chainを0x001132DE／0x00138C34等のdispatch sourceとする仮説は、現時点で支持されない。ただし別chain・別base・後続descriptor／別dispatcher／RAM-computed dispatchは未除外。


### 10.11 0x00121A6C dispatcherのdescriptor buffer操作を再確認

ROM listing 0x120000-0x123FFF.txt（blob SHA-1 f9c51cd63af4948af7ddd6336447f55b6af6b9e0）と0x12C000-0x12FFFF.txt（blob SHA-1 12a0f92143a025d22c5ceae5f0bbbebe332a106e）から、generic dispatcher 0x00121A6Cの前半を再追跡した。

- 0x00121A74: R6 = byte[base+0xD2]
- 0x00121A78: R4 = base+0xA8
- 0x00121A7E: R5 = long[base+0xBC]
- 0x00121A80: JSR 0x0012F57C。delay slotでR4=base+0xA8を渡す。
- 0x0012F57CはR6を長さ／境界カウンタとして扱い、R4からbyteを読み、R5が指す領域へbyte storeしながらR4/R5を進めるcopy loop。
- 0x00121A84～0x00121A8C: long[base+0xBC]を再読し、そのrecordの+0x04にあるcallback pointerへJSR @R3。delay slotでR4=baseを渡す。
- 0x00121A92～0x00121A9A: base+0xF2およびbase+0xF1のbyteをR5/R4へ渡し、0x000ACC8Cへtail JMP。

この順序は重要。0x00121A6C dispatcherは、callbackを呼ぶ前にbase+0xA8からdescriptor pointer（base+0xBCの値）へbyte列をcopyし、その後descriptor+0x04をcallbackとして呼ぶ。したがってdescriptor pointerの静的ROM listingだけを見ても、runtime時点のdescriptor bytesが不変とは限らない。

また、既存snapshot候補long[0x00422028+0xBC]=0x001E1E84と、今回のROM listing上の静的table候補0x001E1E84を同一視しない。0x00121A6Cが実行された同一base・同一時点で、copy先pointerが0x001E1E84だったことを示すcaptureは未取得。仮にcopy先がROM領域なら書き込み可否／memory mapの確認も必要になる。snapshotのbase identityとaddress-space mappingを確定するまで、両者の関連は未確定とする。

**次の検証:** (1) 0x00121A6Cの全callerとbase R4の生成元、(2) runtime captureにおけるbase+0xBCとbase+0xA8 bytes、(3) 0x001E1E84のmemory region属性／書き込み可能性、(4) 0x0012F57Cが実際にcopyするbyte countの正確な境界条件。


### 10.12 0x0012F57C copy loopのbyte countを確定

前節で保留にしたcopy境界をlistingで再確認した。0x0012F57Cはentryで`R3 = EXTU.W(R6)`としてR6の下位wordを保持し、`CMP/PL R3`で0以下なら即returnする。loop内ではR6を1 decrementし、`@R4+`からbyteを読み`@R5`へstore、R5を1 incrementした後、再度`R3 = EXTU.W(R6)`して`CMP/PL R3`する。従ってR6の初期値をNとすると、N>0の場合は正確にN byteをcopyし、N=0なら0 byteでreturnする。R6はbyte[base+0xD2]からzero-extendしてloadされるため、copy lengthは0..255 byte。

従って0x00121A6C dispatcherのcopy lengthはbyte[base+0xD2]であり、前節の「exact copy count/boundary未確定」は解消。destination address spaceとruntime pointer identityは引き続き未解決。



### 10.13 0x00121A6Cへのwrapper callerを確認

ROM listing `0x120000-0x123FFF.txt`（blob SHA-1 `f9c51cd63af4948af7ddd6336447f55b6af6b9e0`）で、`0x00121A6C`への直接edgeを追加調査した。

- `0x00121EDC` の `BRA 0x00121A6C` が、今回のlisting範囲で確認できた直接edge。
- このbranchはwrapper routine `0x00121ED0` 内にある。`0x00121ED0` はPRを保存し、`0x00121D74` をBSRで呼ぶ。delay slotでR4をstackへ保存し、helper return後にR4を復元してstackを解放し、`0x00121EDC` からdispatcherへtail-branchする。
- 従ってdispatcher entry R4は、wrapper entryで受け取ったbaseを `0x00121D74` の前処理に通した後の値。listing上、wrapper自身はR4を別のpointerへ置き換えず、baseを引き継ぐ。
- `0x00121D74` は `byte[base+0xD2]` を判定する。値が1の場合は `base+0xA8` と `base+0xE4`／`base+0xE6` のbyteを比較し、条件に応じてbase内のbyteを補正する。値が1以外の場合は `long[base+0xBC]` のdescriptorを読み、descriptor+9のflag群とbase+0xA8、base+0xE4..0xE7のbyteを使って範囲検査・補正を行う。helperの全製品上の意味は未確定。
- `0x00121ED0` は、同chunk内の選択stub群（`0x00121E94`、`0x00121E9C`、`0x00121EA4`、`0x00121EAC`、`0x00121EB4`）から共通setup routine `0x00121F68` へ渡されるcallback候補の一つとして現れる。`0x00121E9C` はR6=`0x00122258`、R5=`0x00121ED0`を設定して `0x00121F68` へ分岐する。`0x00121F68` はbase+0xBC descriptorを参照し、descriptor+9のbyteをbase+0xF3へ写して後続判定へ進む。
- 対象ROM listing `[0x100000,0x180000)` の16 chunkをliteral xref検索した範囲では、`0x00121ED0`／`0x00121A6C` を外部から直接指すliteral loadは確認できなかった。これは当該範囲のliteral表記検索に限り、relative branch、register-indirect、descriptor、callback、範囲外コードを除外しない。

**今回の更新で確定した範囲:** `0x00121A6C` は少なくともwrapper `0x00121ED0` から到達し、dispatcher直前に `0x00121D74` によるbase内metadataの検査・補正が入る。一方、`0x00121ED0` を選択・登録する最上位caller、実行条件、base R4の生成元は未解決。既存の `0x001E1E84` descriptor-chain候補との接続も未証明であり、別callback chainとして扱う。

**次:** `0x00121F68` の呼出し側／descriptor選択条件をさらに追い、`0x00121ED0` wrapperが選択される条件とbase生成元を特定する。また `0x00121A6C` を含むgeneric dispatcher群とRound 68対象entry群の接続は、runtime captureなしに同一視しない。



### 10.14 0x00121F68のcallback選択bitを確認

同じlistingの `0x00121F68`～`0x00122054` を追い、`0x00121ED0` が選択される局所条件を確認した。

- `0x00121F7A`～`0x00121F7E` は `long[base+0xBC]` のdescriptorを読み、descriptor+9のbyteをbase+0xF3へ保存する。
- `0x00121F80` で `0x00122070` をcallした後、`0x00121F84`～`0x00121F8A` でbase+0xF3のbit0をtestする。
- bit0がsetの場合、`0x00121F8E`～`0x00121F92` でstackに保存していたR5 callbackを `JSR @R2` する。該当選択stub `0x00121E9C` はR5=`0x00121ED0`を設定するため、この分岐でwrapper `0x00121ED0` が呼ばれる。
- bit0がclearの場合は `0x00122032`～`0x00122036` でstackに保存していたR6 callbackを呼ぶ。該当stub `0x00121E9C` ではR6=`0x00122258`なので、clear側はwrapperではなく `0x00122258` を呼ぶ。
- したがって、このstub選択経路に限れば、descriptor+9 bit0がsetのとき `0x00121ED0` wrapper、clearのとき `0x00122258` callbackとなる。これは `0x00121ED0` の呼出条件をdescriptor flagまで具体化するが、`0x00121E9C` stub自体がどのruntime descriptor／baseで選ばれるかは未解決。
- 同routineはdescriptor+0x0Cのbit7も終端判定に使い、終端時はbase+0xC4へ `0x00121252` を設定する。bit7 clear時は `0x00121F10` の判定を経てdescriptor cursorを16 byte進める経路がある。descriptor+9 bit0（callback選択）とdescriptor+0x0C bit7（chain終端）は別field／別判定として扱う。

**判定:** `0x00121ED0` の直接呼出条件として、少なくともこのsetup経路ではdescriptor+9 bit0 setが確認できた。最上位のstub選択元、descriptorのruntime address/content、base生成元は未確定。



### 10.15 callback slot登録helper 0x00121E48を解析

ROM listing `0x120000-0x123FFF.txt`（blob SHA-1 `f9c51cd63af4948af7ddd6336447f55b6af6b9e0`）から、`0x00121E48`の処理とcallerを確認した。

- callerは少なくとも `0x00121EC0` と `0x00122114` の2箇所（relative BSR）。このhelperはR4=baseを受け取る。
- `0x00121E48` は `descriptor = long[base+0xBC]` を取得し、`descriptor+4` のcallback pointerを `0x00120144` と比較する。一致すれば `0x00121E66 RTS` で登録せず終了。
- 一致しない場合、descriptor+8のbyteをslot indexとしてzero-extendし、index*4 + baseをcallback slot addressとして計算する。descriptor+4のcallback pointerをそのslotへlongword storeする（`0x00121E54`～`0x00121E64`）。
- したがって、このhelperはdescriptor+4 callbackをbase内のfunction-pointer slotへ登録する処理。slot番号はdescriptor+8 byte由来。sentinel callback `0x00120144` は登録対象外。
- callback候補stub群は次の組で構成される。各stubはR6にalternate callback、R5に登録候補callbackを設定し、共通setup `0x00121F68`へbranchする。
  - `0x00121E94`: R6=`0x00120144`, R5=`0x00121EBC`
  - `0x00121E9C`: R6=`0x00122258`, R5=`0x00121ED0`
  - `0x00121EA4`: R6=`0x00122258`, R5=`0x00121EE0`
  - `0x00121EAC`: R6=`0x00122258`, R5=`0x00121EF0`
  - `0x00121EB4`: R6=`0x00120144`, R5=`0x00121F00`
- `0x00121F68` はdescriptor+9をbase+0xF3へ保存してbit0をtestし、setならR5 callback、clearならR6 callbackを実行する。これは登録slotへの登録処理（`0x00121E48`）と別段階のcallback実行選択である。
- `0x00121E48` の直接caller `0x00121EC0` は `0x00121EBC` callback内、もう一つの `0x00122114` は別routine内にある。今回のlisting範囲で `0x00121E9C` への直接BSRや外部literal xrefは確認できない。stub addressは共通setupに渡されるcallback値として現れるが、どの上位descriptor／tableがこのstubを選ぶかは依然未確定。
- 同chunk内のrelative BSR全件をtarget計算式 `instruction+4+sign_extend(disp12)*2` で照合したところ、`0x00121E48` へのBSRは上記2箇所のみ。`0x00121F68`／`0x00121E9C`へのrelative BSRは検出されず、stub群からはBRAで共通setupへ入る構造と一致する。

**判定:** descriptor+4 callbackをdescriptor+8 slotへ登録する処理は確認できた。descriptor+9 bit0は登録先slot番号ではなく、共通setup内でR5/R6のどちらを実行するか決めるflag。stub `0x00121E9C` の最上位選択元とruntime descriptor/baseの同定は未解決。


### 10.16 descriptor iterator 0x001220E8とcallback 0x00121EBCの実体

private-data listing `ram-dumps/0x00120000-0x6000.txt`（blob SHA `ec8122b759bbd9d43b452e3428c72a7529e447d3`）を取得し、従来の0x120000-0x123FFF範囲を含むlarger extractで命令列を再確認した。

#### 0x001220E8 iterator内の0x00122114

- `0x001220E8` はR4=baseをR14へ保持し、descriptor pointer=`long[base+0xBC]`を取得する。
- `0x001220F2`～`0x001220F4` でdescriptor+0x00 pre-callback pointerをindirect callする。したがって、pre-callbackはslot登録より先に実行される。
- 続いてbase+0xF3をzero clearし、base+0xDFへbyte[base+0xE0]を加算、word[base+0xCE]を1 decrementする。
- `0x00122114` はここで `0x00121E48` をBSR callし、delay slotでR4=baseを渡す。従って0x00122114は独立した登録ルーチンではなく、このdescriptor iteratorの各record処理中にslot登録helperを呼ぶ箇所。
- 登録後、descriptor+0x0C byteに `TST #0x80`。bit7 setならbase+0xC4へ `0x00121252` を設定してreturn。bit7 clearならdescriptor cursorを16 byte進め、base+0xEC countをincrementしてreturnする。
- したがって0x001220E8のrecord順序は、pre-callback → base metadata更新 → descriptor+4 callbackのslot登録 → +0x0C bit7によるchain終端判定。bit7 set recordは終端recordとして扱われる。

#### callback候補0x00121EBCの後続処理

stub `0x00121E94` はR6=`0x00120144`（sentinel）、R5=`0x00121EBC`を設定して `0x00121F68`へ入る。既確認のbit選択に従い、descriptor+9 bit0 setならR5 callbackの `0x00121EBC`、clearならsentinel側を選ぶ。

`0x00121EBC` callback本体は次の順序。

1. `0x00121EC0` で `0x00121E48` をcallし、descriptor+4 callbackをdescriptor+8 slot indexに従ってbase内slotへ登録。
2. `0x00121EC4` で `0x00121C2E` をcall。helperはdescriptor+9 bit1をtestし、descriptor fieldsとbase+0xA8／base+0xAC／base+0xB0周辺を参照してmetadata補正を行う。全製品上の意味は未確定。
3. `0x00121ECC` から `0x00121A54`へtail-branch。
4. `0x00121A54` はbyte[base+0xEC]をcount、long[base+0xC0]をdestination、base+0xA8をsourceとして `0x0012F57C`へtail-jumpする。copy helperはcount分のbyteをsourceからdestinationへcopyする。したがってこのcallbackは、slot登録とmetadata補正の後、base+0xA8からbase+0xC0が指す領域へbase+0xEC byteをcopyする構造。

この経路は `0x00121ED0` wrapperとは別のcallback候補である。どの上位descriptor/tableがstub `0x00121E94`を選択し、どのruntime base/descriptorで呼ぶかは依然未確定。

#### 0x0012217Cの上位callerと分岐条件

同extractでliteral pool xrefを照合したところ、`0x0012217C`へのindirect-call siteは少なくとも次の2箇所。

- `0x00121618`: routine `0x00121600`内。先にlong[base+0xC4]を `0x00121252` と比較し、一致する場合はdispatcher callをskip。一致しない場合に `0x0012217C`をcallする。
- `0x00124E32`: routine `0x00124DCE`内。metadataを書き込んだ後に `0x001223E0`をcallし、その後 `0x0012217C`をcallする。`0x00124DCE`は今回確認した範囲で `0x00124D64`、`0x00124D8E`、`0x00124DB8`から呼ばれる。

`0x0012217C`自身は `0x00122146`のpredicateを実行し、base+0xDA==3、base+0xDC<4、base+0xDEが48..66の範囲内という全条件を満たす場合にreturn 1。それ以外は0を返す。return 0なら `0x001221C8`、return 1なら `0x00122200`へ分岐する。

`0x001221C8`側はlong[base+0xC0]が指すsourceからbase+0xA8へbyteをcopyし、source pointerを進める。各iterationでdescriptor+9 bit0をtestし、bit0 setの間はdescriptor cursorを16 byte進めてloopを継続、bit0 clearで終了してcopy countをbase+0xD2へ保存する。これは `0x001220E8`のdescriptor+0x0C bit7終端判定とは別routine・別条件である。両者を同じflag／同じiteratorとして扱わないこと。

**重要な区別:** `0x001220E8`はdescriptor+0x00 pre-callbackを実行してからdescriptor+4をslot登録し、+0x0C bit7でchainを終端する。一方、`0x0012217C`はbase+0xC0 sourceからbase+0xA8へのcopy処理を条件付きで選択し、`0x001221C8`側ではdescriptor+9 bit0をloop継続条件として使う。descriptor+9 bit0は `0x00121F68`でもR5/R6 callback選択に使われるため、同じbyteの別用途を混同しないよう各routine単位で記録する。

**Round 68との関係:** 今回のextractで確認した `0x00121EBC`、`0x001220E8`、`0x0012217C`の経路から、Round 68対象Store／`0x001132DE`への直接接続は確認できない。既知generic descriptor機構のcallerと内部処理が増えたが、対象entryへのdispatch sourceが特定されたわけではない。


### 10.17 global 0x01070604のwriter/reader変換とreader call gate

ROM listing `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x138000-0x13BFFF.txt`（blob SHA `cc02e9cb799c2251a643e485b1b779f3974789ca`）および全ROM extract `ram-dumps/0x00000000-0x160000.txt`（blob SHA `9286e2818a866fe1d2b27b58c2a677453c295d6a`、720,897 lines）を照合した。

#### writer 0x0013909E

- `0x001390A6` は `0x00139C40` をcallし、delay slotで入力record pointerに0xF6を加える。従ってhelper入力はrecord+0xF6。
- `0x00139C40` はrecord+0xF6..+0xFAの5 byteを32-bit値へpackする。先頭byteのlow nibbleと後続4 byteのlow 7 bitsを連結する形式。
- helper return R0に `0x01000000` を加え、`0x01070604`へlongword Storeする（`0x001390AC`～`0x001390B2`）。
- 形式を式で書くと、`P = (((((b0 & 0x0F) << 7) | (b1 & 0x7F)) << 7 | (b2 & 0x7F)) << 7 | (b3 & 0x7F)) << 7 | (b4 & 0x7F)`、global値は `P + 0x01000000`。

#### reader 0x001390BC

- `0x001390C4`でglobal `0x01070604`を読み、`0xFF000000`を加算する。32-bit wraparound上これは `global - 0x01000000`。
- その値をR4、destinationを入力R4+0xF6として `0x00139C00`へtail-branchする。
- `0x00139C00`はpack値を逆変換し、先頭4-bit nibbleと後続4個の7-bit fieldをrecord+0xF6..+0xFAへbyte storeする。
- 従ってreaderはwriterの逆変換であり、global値からrecordの5 byte fieldを復元する。

#### readerへの唯一確認できたliteral xrefと条件

全ROM extract `[0x000000,0x160000)`を検索した結果、`0x001390BC`へのabsolute literal xrefは `0x0013A138`の1箇所のみ。`0x0013909E`へのabsolute literal xrefは検出されず、両entryをtargetとするrelative BSRも検出されなかった。これはliteral/relative-BSR xrefの範囲であり、register-indirect・computed dispatch・descriptor callbackを除外しない。

`0x0013A0EC` routine（R4=base）内では、`byte[base+0xD8] & 0xF0`を検査する。mask結果が0x20と等しい場合だけ `0x0013A138`からreader `0x001390BC`をindirect callする。それ以外のnonzero high-nibble caseはreturn 0。mask結果が0の場合は別branchでbase+0xDDを補正し、base+0xC0へbase+0xF6 pointerを設定してreturnする。reader callのdelay slotでも `long[base+0xC0] = base+0xF6`を設定する。

**現時点の分類:**
- writer: record+0xF6..+0xFA → pack → +0x01000000 → global Store。上位caller／実行gateは未特定。
- reader: global → -0x01000000 → unpack → record+0xF6..+0xFA。確認できたcall siteは0x0013A138、local gateはbyte[base+0xD8] high nibble == 0x20。
- writer/readerが同一recordに対してどの順序で実行されるか、またreader後にwriterが走るかは未確認。Store/readerの時間的対応づけは引き続き未解決。


## 10.18 Round 68-A再検証 — listing命令列の直接照合（2026-12-11）

今回、既存の要約表だけに依存しないよう、private-dataの分割listingを再取得し、対象routineの命令列をアドレス範囲で再照合した。

参照:
- repository: `pikachu364/S-MU2000-private-data`
- ref: `data/split-rom-dump-0x4000`
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x110000-0x113FFF.txt`
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x134000-0x137FFF.txt`
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x138000-0x13BFFF.txt`

### 10.18.1 `0x001132DE` のentry処理とR12

listing `0x110000-0x113FFF.txt` の `0x001132DE-0x00113306` を再確認した。

- `0x001132DE`: PRをstackへ保存。
- `0x001132E0`: `0x00138C34` をR3へload。
- `0x001132E2`: `JSR @R3`。
- `0x001132E4`: delay slot NOP。
- `0x001132E6`以降: `0x0043E23A` をreadし、byte値 `0x54` と比較。等しくない場合は `0x00113304` へ分岐し、等しい場合だけ `0x0042155E/0x0042155F` 周辺の処理へ進む。

このentry区間には、`0x00138C34` のcall前にR12を設定する命令がない。従ってcalleeへ渡るR12はentry時点の値であり、値の生成箇所は `0x001132DE` の上位dispatch／caller側に残る。ここで確認できたのはentryからcalleeへの引継ぎであって、上位callerやdispatch方式の特定ではない。

### 10.18.2 `0x00136892` のstore直前命令を再照合

listing `0x134000-0x137FFF.txt` の `0x00136870-0x0013689C` を再確認した。

- `0x00136870`: routine prologue。
- `0x00136878`でloop上限 `0x0200` を設定し、`0x0013687A`／`0x00136880` から `0x001368A0` を各iteration 2回call。
- loop完了後、`0x0013688C`でliteral `0x01000000` をR3へload。
- `0x0013688E`でglobal address `0x01070604` をR2へload。
- `0x00136892`でR3を `[0x01070604]` へstore。
- 続けて `0x00136894-0x00136896` で `[0x01070608]=0x01100000` を設定。

これはstore前の値がtable entryやcaller入力ではなく固定literalであることを再確認する。caller `0x00135994` からのindirect callと、その上位caller未確定という既存判定は変更しない。

### 10.18.3 `0x001377EE` のtable参照を再照合

listing `0x134000-0x137FFF.txt` の `0x001377D6-0x001377F8` を再確認した。

- R4をindexとして `0x0106BE04 + index*36` のentry baseを計算。
- `0x001377EC`: `MOV.L @(16,R5),R3` によりentry `+0x10` のlongwordを取得。
- `0x001377EE`: R3をglobal `[0x01070604]` へstore。
- `0x001377F0-0x001377F2`: `0x001368A0` をindirect call。

routine内にstore前の条件branchはない。caller `0x10D378` 側のgate（`byte[0x0043E23B]` が0/1/2以外、かつentry R4 low byte由来のR5が16）を含める必要がある。entry `0x10D10A` の上位callerとR4生成元は未解決。

### 10.18.4 `0x00138C88` のR12 lifecycleを再照合

listing `0x138000-0x13BFFF.txt` の `0x00138C34-0x00138C98` を再確認した。

- routine prologueでR12をstackへ退避するが、zero初期化はしない。
- `0x00138C44`／`0x00138C4E` のhelper call後、R13をiteration countとして使用。
- loop内で `0x00138DA0` のreturn R0を `0x00138C7A` でR12へ移し、その後 `0x00136C04` をcall。
- loop終了後 `0x00138C86` でglobal addressをloadし、`0x00138C88` でR12をstore。

従ってiteration countが1以上なら最後の `0x00138DA0` return値がstoreされる。0件の場合、routine内でR12は書き換わらずentry値がstoreされる。caller別R12供給元は§10.2の分類を維持する。

### 10.18.5 `0x001390B2` pack writerを再照合

listing `0x138000-0x13BFFF.txt` の `0x0013909E-0x001390D0` を再確認した。

- entry R4をrecord baseとして保存。
- `0x001390A6`で `0x00139C40` をcallし、delay slotでR4に `0x00F6` を加算。
- return R0をR4へ移し、`0x01000000` を加算。
- `0x001390B2`でglobal `[0x01070604]` へstore。
- reader `0x001390BC` は同globalをreadして `0xFF000000` を加え、record `+0xF7..+0xFA` の復元helperへbranchする。

writerとreaderの間に静的な直接連続callはなく、writerの上位caller、同一record base、実行順序は引き続き未確定。

### 10.18.6 今回の結論と監査境界

今回の再照合で4 Store siteの命令列に関する既存分類に矛盾は見つからなかった。新たに上位callerやruntime orderingを確定する証拠は得られていない。従ってRound 68-Aは未完了のままとする。

特に `0x001132DE` については、entry内のR12生成命令がないことを再確認しただけで、entryへのindirect dispatchを発見したわけではない。ROM listingのliteral/BSR監査結果を、register-indirect／BSRF・BRAF／computed pointer／RAM callback経路の不存在へ拡張してはならない。

次の具体作業は、`0x001132DE` への登録・選択元を探すことと、`0x001169D6`／`0x00131712`／`0x001317B2` 等のstub chainの上位側を個別に追うこと。併せて `0x0013909E`、`0x001377D6`、`0x00135994` の未解決callerを維持する。


## 10.19 `0x00138C34` callerの追加分離 — 1132xx wrapperとR12供給元

Round 68-AのR12経路をcaller側へ一段戻し、private-data listingの該当命令列を照合した。

参照したprivate-data listing（ref `data/split-rom-dump-0x4000`）:
- `0x110000-0x113FFF.txt` — blob SHA `fbdc1669f2ce65818f2d3ce54d135fe24935e00f`、確認範囲 `0x00113244-0x00113306`
- `0x134000-0x137FFF.txt` — blob SHA `abd346a2bee6a57ab3b48b98b17df316d67df2cd`、確認範囲 `0x00137A38-0x00137AAA`
- `0x138000-0x13BFFF.txt` — blob SHA `cc02e9cb799c2251a643e485b1b779f3974789ca`、確認範囲 `0x001382C6-0x001383E2`

### 10.19.1 `0x00137A38` 経由 — R12の構造体field由来を特定

- wrapper `0x00113244` は `0x0043E1A0` に0をword storeし、`R5=long[0x0043E1BC]` を設定する。
- `0x00113252` は `R4=long[0x0043E1D0]` をdelay slotで設定し、`0x00137A38` をindirect JSRする。
- `0x00137A38` はentry R4をR13へ保持する。
- `0x00137A86` は `R12=long[R13+0x14]` を実行する。従ってこの経路の `0x00138C34` 呼出し（`0x00137A96`）に渡るR12は、`long[0x0106BE04 + signext16(36 * long[0x0043E1D0]) + 0x14]` に由来する。
- `0x00137A96` のcallは、先行する `0x001368F2` return値とR12の比較を通過したbranchで実行される。後続でも `0x001368F2` を再度callして比較する。

ここで確定したのは、`0x0043E1D0` の値を36-byte strideのtable indexとして使い、`0x0106BE04 + index*36` のentry `+0x14` からR12を読む式と局所gateである。`0x0043E1BC` から渡るR5も別entry indexとして同じtable内のflag検査に使われる。table entry `+0x14` の製品上の意味、wrapper `0x00113244` の上位callerは未確定。

### 10.19.2 `0x001383BA` 経由 — R12はentry値を引き継ぐ

- wrapper `0x00113286` は `0x001383BA` をindirect JSRする。
- `0x001383BA` はR14を0初期化し、`0x001377FC` をindex 0..511で2回ずつcallするloopを実行した後、`0x001383D6` から `0x00138C34` をindirect JSRする。
- `0x00113286` と `0x001383BA` の該当区間にR12を設定する命令はない。

従ってこのcaller chainでは `0x00138C34` へentry時R12が引き継がれる。R12を最初に設定する上位callerは未確認。なお、wrapper `0x00113286` から `0x001383BA` への到達を確認したものであり、`0x001132DE` との接続を示すものではない。

### 10.19.3 `0x001382C6` 経由 — R12=0の初期値を再確認

- wrapper `0x001132B2` は `0x001382C6` をindirect JSRする。
- `0x001382C6` はentry直後に `R12=0` を設定する。
- 同routineは512-count loopを実行し、最後に `0x001383A0` から `0x00138C34` をindirect JSRする。

従ってこの経路では、loop内でR12が別値へ更新されない限り、`0x00138C34` entry時のR12初期値は0。実際には `0x00138C34` 内のiterationが1件以上なら最後の `0x00138DA0` return値がR12を上書きしてStoreされ、0件ならcallerからの0がStoreされる（§10.18.4）。

### 10.19.4 caller分類の更新と未解決境界

| `0x00138C34` caller | R12供給 | 確認状態 |
|---|---|---|
| `0x001132DE` | entry時R12を維持 | 上位dispatch／R12設定元未確認 |
| `0x001383A0` 内（routine `0x001382C6`） | entryで0を設定 | wrapper `0x001132B2` から到達 |
| `0x001383D6` 内（routine `0x001383BA`） | entry時R12を維持 | wrapper `0x00113286` から到達。上位R12設定元未確認 |
| `0x00137A96` 内（routine `0x00137A38`） | `long[long[0x0043E1D0]+0x14]` | wrapper `0x00113244` から到達。object identity／上位caller未確認 |

これら3 wrapperは同じ近傍ROM領域にあるが、`0x001132DE` がこれらをdispatchする、または同一callback tableに登録される証拠はまだない。ROM listing `0x100000-0x13FFFF` のabsolute literal xref検索では、`0x001132DE` を指す外部literalは今回も確認できなかった。register-indirect／BSRF・BRAF／RAM callback経路の不存在は意味しない。

**次:** (1) `0x00113244`／`0x00113286`／`0x001132B2` wrapperの上位callerと登録元を追う、(2) `0x00137A38` のR4 object生成元と `0x0043E1D0` writerを追う、(3) `0x001132DE` 自体のdispatch機構は別途独立に追い、近傍wrapperとの接続を推定で補わない。


## 10.20 `0x0043E1D0`／`0x0043E1BC` index writerと`0x00137A38` table lookupの再解析（訂正含む）

§10.19.1の式を、caller `0x00137A38` のindex演算を追って厳密化した。以前の記述にある `long[long[0x0043E1D0]+0x14]` は誤りである。`0x0043E1D0` はpointerではなくtable indexとして使われる。

参照したprivate-data listing（ref `data/split-rom-dump-0x4000`）:
- `0x108000-0x10BFFF.txt` — SHA `27f5e1c4d6831164e37951dc8a3345b167ce2344`
- `0x10C000-0x10FFFF.txt` — SHA `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d`
- `0x134000-0x137FFF.txt` — SHA `abd346a2bee6a57ab3b48b98b17df316d67df2cd`
- 全ROM extract `0x00000000-0x160000.txt` — SHA `9286e2818a866fe1d2b27b58c2a677453c295d6a`。加えて分割listingの `0x160000-0x1F5FFF` 32 chunkを対象global／routine addressで照合。

### 10.20.1 `0x00137A38` のindex計算

- entry R4をR3へ保存し、R5をR14へ保存する。
- R13は `R4 * 36` を計算し、`EXTS.W` 後にtable base `0x0106BE04` を加える。従ってentry pointerは `0x0106BE04 + signext16(36 * R4)`。
- R14も同様に `0x0106BE04 + signext16(36 * R5)` を計算する。
- `0x00137A60`／`0x00137A78` は各entry `+0x02` のbyteを読み、mask `0x40` を検査する。
- `0x00137A84` はR13 entryの `+0x10` longwordをR3へloadし、`0x00137A86` はR13 entryの `+0x14` longwordをR12へloadする。
- 従って `0x00113244` chainのR12供給式は `long[0x0106BE04 + signext16(36 * long[0x0043E1D0]) + 0x14]`。R5側のindexは `long[0x0043E1BC]` で、もう一つのentryのflag gateに使われる。

### 10.20.2 `0x0043E1D0` writer

- routine `0x0010C4B0` はR4のbyteをstackへ保存し、`&0x7F` で7-bit化してR14へ保持する。
- `0x0010C4C0`～`0x0010C4D8` のgateは `byte[0x0043E23A] == 58`、`byte[0x0043E23B] == 0`、`word[0x0043E1A8] & 1 == 0`。
- `0x0010C4E4` は `0x00137524` をR4=R14、R5=stack+4でcall。return R0のlow wordが16ならstoreをskipし、それ以外なら `0x0010C4F0` でR14（7-bit化した入力値）を `[0x0043E1D0]` へstoreする。
- これはindex値の生成・更新条件を示すが、`0x0010C4B0` の上位caller／実行時選択元は未特定。

### 10.20.3 `0x0043E1BC` writer

今回の `[0x000000,0x160000)` 全ROM extractでは、global `0x0043E1BC` のabsolute literal xrefは3箇所:
- `0x0010AF14` はglobal addressをR3へloadし、`0x0010AF1A` のJSR delay slotでR4をstoreする。直前の `0x0010AEF6` は `0x0011044C` をcallし、そのreturn R0をR4へ移している。さらに `0x0013AF9E` をcallする。後続gateと上位callerは未確定。
- `0x0010FF1C` はglobal addressをR3へloadし、`0x0010FF20` のBRA delay slotでR11をstoreする。このstoreはroutine `0x0010FDF2` 内で、R11はprologue `0x0010FDFE` の `MOV #0,R11` により0初期化され、その間にR11を変更する命令は確認範囲にない。従ってこのpathでは `[0x0043E1BC]=0`。storeに至る上位caller／runtime phaseは未確定。
- `0x0011324C` はwrapper `0x00113244` でglobalをreadしR5へ渡す。

`0x0043E1D0` のabsolute literal xrefは今回の全ROM extractで `0x0010C4EE` のwriter側と `0x00113250`／`0x00113278` のread側のみ。`0x0010C4B0` へのabsolute literal xrefは今回照合した `[0x000000,0x1F6000)` listingでは検出しなかった。同entryへのrelative BSR direct targetも全ROM extract `[0x000000,0x160000)` では検出しなかった。これはregister-indirect／computed／BRAF・BSRF／RAM callback経路の不存在を意味しない。

### 10.20.4 修正後のcaller分類

- `0x00113244` → `0x00137A38` → `0x00137A96` → `0x00138C34`：R12は `0x0106BE04 + signext16(36*index[0x0043E1D0]) + 0x14` のlongword。
- `0x0043E1D0` は `0x0010C4B0` から条件付きで更新される7-bit index。
- `0x0043E1BC` は少なくとも `0x0010AF1A` と `0x0010FF20` の2 Store siteで更新されるindex候補。
- `0x0010C4B0` とwrapper `0x00113244` の上位caller／runtime ordering、両globalが同じtable epochを指す条件は未確定。

**訂正範囲:** §10.19.1のR12 source式を修正。製品上のfield意味と上位callerは依然未確定とし、index/table構造の確認を超えて意味づけしない。

## 10.21 Round 69候補 — `0x0010C4B0` の上位caller静的xref監査（2026-12-11）

### 目的

`0x0010C4B0` がどこから呼ばれ、entry R4にどのbyteが渡されるかを追跡する。これにより、条件成立時に `0x0043E1D0` へ保存される7-bit indexの入力イベント／状態変化を特定する。

### 参照したprivate-data listing

- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x10C000-0x10FFFF.txt`
  - ref: `data/split-rom-dump-0x4000`
  - blob SHA: `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d`
  - `0x0010C4B0-0x0010C4F6` の命令列と近傍branch tableを再確認。
- `ram-dumps/0x00000000-0x160000.txt`
  - ref: `data/split-rom-dump-0x4000`
  - blob SHA: `9286e2818a866fe1d2b27b58c2a677453c295d6a`
  - address range `[0x000000,0x160000)` のROM listingを対象にliteral表記とrelative BSR targetを監査。

### 確認できた命令列

- `0x0010C4B0` entryはR14をstackへ退避し、R4のbyteをstackへ保存する。
- `0x0010C4BC` の `AND #127` により入力byteを7-bit化し、R14へ保持する。
- `0x0010C4C0`～`0x0010C4D8` のgateは次の3条件:
  - `byte[0x0043E23A] == 58`
  - `byte[0x0043E23B] == 0`
  - `word[0x0043E1A8] & 1 == 0`
- gate通過後、`0x0010C4E4` で `0x00137524` をcallする。R4=7-bit化した入力R14、R5=stack+4。
- return R0のlow wordが16ならStoreをskip。それ以外は `0x0010C4F0` でR14を `[0x0043E1D0]` へStoreする。
- 従って、ここで保存されるのはR4由来byteの下位7 bitであり、`0x0043E1D0` は後段で36-byte stride tableのindexとして使われる（§10.20）。

### 上位caller xref監査

1. 全ROM extract `[0x000000,0x160000)` で、`0x0010C4B0` を指すabsolute 32-bit literal表記 `0010C4B0` は検出されなかった。address labelとしての `10C4B0` はroutine entry自身のみ。
2. 同extract内のSH `BSR` 7,547命令をdisplacement decodeし、direct targetが `0x0010C4B0` となる命令を検索したが0件。
3. 同extractで隣接halfword `0x0010`／`0xC4B0` の32-bit absolute pointer候補も検出されなかった。
4. 近傍 `0x0010C730` にBRAF dispatchがあるが、indexは `0x00421F08` 由来byteから生成され、table baseは `0x0010C738`。これは別の36-entry branch tableであり、`0x0010C4B0` へのcallerを示す証拠ではない。

### 判定と限界

**確認済み:** `0x0010C4B0` の入力変換、局所gate、`0x00137524` の戻り値によるStore抑止、`0x0043E1D0` へのStore条件。対象listing `[0x000000,0x160000)` ではabsolute literal xref、relative BSR direct caller、split-halfword absolute pointer候補はいずれも未検出。

**未確認:** 上位caller不存在ではない。register-indirect `JSR/JMP @Rn`、`BSRF/BRAF`、computed address、ROM/RAM dispatch table、callback registration、runtimeで構築されるfunction pointer、listing範囲外からのcallerは未解決。今回の調査でcallerやR4の製品上の意味は特定できていない。

### 次の調査

- `0x0010C4B0` を選択し得るregister-indirect call／jumpとdispatch table readerを追う。
- `BSRF/BRAF` のtable base・entry値を調べ、`0x0010C4B0` またはそのtrampolineへ到達する可能性を検証する。
- RAM callback／function pointer registrationのwriterとreaderを調べる。
- callerが見つかった場合は、R4設定命令、直前のevent/state gate、call時点の `0x0043E23A`／`0x0043E23B`／`0x0043E1A8` を同じ経路上で記録する。
- `0x00113244` wrapperとの実行時順序は、静的な近接・index値の一致だけで結び付けず、別途検証する。


### 10.21.1 近傍BRAF dispatchの照合（Round 69継続、2026-12-11）

追加でprivate-dataの分割listingを再取得し、全ROM extractの該当範囲と照合した。

- listing: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x10C000-0x10FFFF.txt`
- ref: `data/split-rom-dump-0x4000`
- blob SHA-1: `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d`
- 全ROM extract: `ram-dumps/0x00000000-0x160000.txt`、blob SHA-1 `9286e2818a866fe1d2b27b58c2a677453c295d6a`

#### `0x0010C4B0` entryの再照合

`0x0010C4B0` は `MOV.L R14,@-R15`、`STS.L PR,@-R15` で始まり、直後にR4のbyteをstackへ保存して7-bit化する。R4自体を別値で上書きする前に入力byteを取得しているため、少なくともこのroutineのentry ABI上、R4はbyte入力として渡される。routineはR14とPRを退避・復元する。これは入力レジスタと局所処理の再確認であり、呼出元や製品上のイベント種別を示すものではない。

#### 近傍 `0x0010C730` BRAF tableの範囲確認

- `0x0010C714` でglobal `0x00421F08` のbyteを読み、`0x0010C71A` でR9由来値から7を引く。
- `0x0010C71E`～`0x0010C722` で36-entry範囲を検査する。
- `0x0010C728` でindexを2倍し、`0x0010C72C` のMOVAでtable base `0x0010C738` を取得する。
- `0x0010C72E` がtableからword offsetを読み、`0x0010C730` の `BRAF R0` で分岐する。
- tableは `0x0010C738-0x0010C77E` の36 halfword。確認できるentry値は正のoffsetで、branch先は `0x0010C7D4`～`0x0010C9B8` のhandler領域に収まる。`0x0010C4B0` はこのtableのbranch先ではない。

**判定:** 近傍の36-entry BRAFは `0x00421F08`／R9由来indexで選択される別dispatchであり、`0x0010C4B0` のcallerを示さない。Round 69のcallerは今回も特定できていない。

#### 今回の追加監査で未解決の範囲

- 全ROM extractには多数のregister-indirect `JSR/JMP` と `BSRF/BRAF` が存在する。命令の存在だけでは、どのregisterに `0x0010C4B0` が設定されるかは分からない。
- 各indirect callsiteの直前まで遡ったregister dataflow、ROM/RAM table entryの生成・登録、runtime callback内容の照合は未完了。
- `0x00113244` wrapperと `0x0010C4B0` writerの実行順序・同一table epochも未確認。

**次:** `JSR @Rn`／`JMP @Rn`／`BSRF`／`BRAF` のうち、target registerへROM/RAM table由来の値を設定する経路を絞り込み、`0x0010C4B0` またはそのtrampolineへの到達可能性を検証する。R4生成元はcallerが特定できるまで未確定とする。


### 10.21.2 indirect branch／callback候補の範囲拡張（2026-12-11）

#### 監査範囲と再現根拠

- 主listing: `ram-dumps/0x00000000-0x160000.txt`、ref `data/split-rom-dump-0x4000`、Git blob SHA-1 `9286e2818a866fe1d2b27b58c2a677453c295d6a`。対象 `[0x000000,0x160000)`。
- 後半listing: `ram-dumps/0x160000-0x96000.txt`、Git blob SHA-1 `b4224f25f2dcff82b9d4ec72e2b19ed75f5737b0`。分割manifest `ram-dumps/chunks-0x4000-0x160000-0x1F6000-manifest.json`、SHA-1 `f645d8e3a01a723a9672e3e1be53d4cb680543af`。38 chunk、対象 `[0x160000,0x1F6000)`。
- 既存の `[0x000000,0x160000)` listingと合わせ、今回の静的監査範囲は `[0x000000,0x1F6000)`。高位側38 chunkの各ファイルも個別取得し、pointer pair・direct branch候補を照合した。

#### absolute pointer／direct branchの追加結果

- 高位側 `[0x160000,0x1F6000)` では、文字列表記 `0010C4B0`、隣接halfword `0x0010`／`0xC4B0` のpointer候補はいずれも未検出。
- 高位側のSH `BSR` 1,830命令および `BRA` 1,829命令をdisplacement decodeしたが、target `0x0010C4B0` は0件。低位側の既監査分（BSR 7,547、BRA 21,360）も0件のため、両範囲を通じたdirect BSR/BRA callerは今回のlisting上では検出されない。
- 以上はROM listingに表現されたstatic literal/direct edgeの監査結果である。register-indirect call、register-relative call、RAM上のpointer、実行時に組み立てるaddressを否定しない。

#### 低位側BRAF tableのdecode結果

- `[0x000000,0x160000)` のlistingにある `BRAF` opcode siteは158箇所。直前の `MOVA`／indexed `MOV.W` と対応する151 siteについて、table halfwordをsign-extendして `BRAF` PC-relative targetを計算した。いずれのtable entryにも `0x0010C4B0` はない。
- 残る7 siteも個別に前後を確認。6 site（`0x0012C2E8`、`0x0012D28E`、`0x00140ADE`、`0x0014177A`、`0x00141E1E`、`0x0015EFF0`）は、`RTS` 後のword列またはopcode値を並べたdata領域内に現れるため、実行可能なbranch edgeとして扱わない。
- 例外の `0x00145F86` は実コードのcomputed branch。R5でtable base `0x0014610C` からlongword offsetを選び、`BRAF R0` する。table値はこのroutine内のhelper offset群であり、branch base `0x00145F8A` から `0x0010C4B0` へ飛ぶentryではない。
- よって低位側BRAFのdecode範囲でも `0x0010C4B0` へのstatic table edgeは確認できなかった。これは未decodeのregister-indirect JSR/JMPやruntime RAM tableの不存在を意味しない。

#### BSRF／register-indirect callの扱い

- 低位側listingには `BSRF` mnemonicが440箇所、高位側chunkには1,237箇所ある。ただし `BSRF` opcode表記の一部はdata列中に現れ、すべてを実callと分類できない。各siteでsource registerの値をdef-use追跡し、PC相対targetを確定する作業は未完了。
- `JSR/JMP @Rn` も多数存在するが、mnemonic検索だけでは実行コード／dataの区別やRnのruntime値を確定できない。今回の調査結果から `0x0010C4B0` へのregister-indirect callがある／ないとは判定しない。

#### generic callback descriptor候補との照合

- 既知のgeneric dispatcherは、`0x00121A6C` がdescriptor+4のcallback pointerをR3へ読み、`JSR @R3` する構造。登録側 `0x00121E48` はdescriptor+4 callbackをdescriptor+8のslot indexでbase内function-pointer slotへ登録し、`0x001220E8` はdescriptor chainを走査する（詳細は§10.15–10.16および08-dispatch-stub-registration-followup-history.md）。
- `ram-dumps/0x001E1800-0x3600.txt`（blob SHA-1 `ebe0202fa81714d403d73608f3c3790fc2bd8d61`）はROM listing extractであり、runtime RAM snapshotではない。既知chain候補 `0x001E1E84..0x001E1FC4` のrecord callback値は `0x001208FC`、`0x00120144`、`0x0012090E`以降、`0x00120C38`／`0x00120C72` などで、`0x0010C4B0` pointerは確認できない。
- この静的descriptor chainは今回対象のcallerとは接続できなかった。一方、dispatcherがbase+0xBC pointer先へdescriptor dataをcopyし、base内slotへcallbackを登録する既知構造のため、ROM上の初期descriptorだけでruntime slotの値を確定することはできない。別base／別descriptor chain／runtime callbackの可能性は残る。

#### 判定・未解決事項

**確認済み:** `0x0010C4B0` の処理内容とR4 byte入力ABI、3条件gate、`0x00137524` return !=16時のStore、`[0x000000,0x1F6000)` listing上のabsolute pointer／split-halfword pointer／direct BSR・BRA監査、低位側BRAF tableのdecode、および既知generic descriptor chain先頭候補との不一致。

**未確認:** 上位caller、R4に渡すbyteの生成元、register-indirect `JSR/JMP`／`BSRF` のtarget register dataflow、runtime RAM function-pointer slot、別dispatch table、実行時のcallback登録順。したがって `0x0043E1D0` を更新する具体的なイベント／状態変化は未特定。

#### 次の調査

1. `JSR @Rn`／`JMP @Rn` のうち、RnをROM/RAM tableからロードする実コードsiteを絞り、load元・slot writer・caller chainを追う。
2. `BSRF` はdata領域の誤認を除外してから、実コードsiteのRn生成元と相対targetを追う。
3. generic descriptorの静的ROM値だけで結論せず、実行時にcopy後のdescriptor／base内callback slotが分かるRAM snapshotまたはregister traceがあれば照合する。
4. callerが確定した後、entry R4の定義元、event/state gate、`0x0043E23A`／`0x0043E23B`／`0x0043E1A8` の同時点値を追う。wrapper `0x00113244` とwriter `0x0010C4B0` の実行順序は別途検証し、静的な近接だけで結び付けない。


### 10.21.3 BRAF／BSRFの32-bit relative offset候補照合（2026-12-11）

`BRAF`／`BSRF` は `PC+4+Rn` へ分岐／callするため、各siteについてtargetを `0x0010C4B0` と仮定した場合の必要offset `0x0010C4B0-(site+4)` を計算し、全listing内の隣接halfword pair（big-endian longword候補）と照合した。

- 対象: `ram-dumps/0x00000000-0x160000.txt`、ref `data/split-rom-dump-0x4000`、blob SHA-1 `9286e2818a866fe1d2b27b58c2a677453c295d6a`。
- 対象instruction表記はBRAF 158 site、BSRF 440 site（合計598）。必要offsetと同じlongword候補は2箇所だけ一致したが、いずれもbranch siteからそのword pairを読む経路ではなかった。
  - BRAF `0x00048E2C` の必要offsetは `0x000C3680`。一致word pair `0x000C3680` は `0x000CDC40` に現れるが、当該BRAFは `0x00048E28` MOVAで `0x00048E4C` をtable baseにし、`0x00048E2A` のindexed MOV.Wでoffsetを取得する。18-entry tableは16-bit値であり、必要offset `0x000C3680` をそのまま表現できない。
  - BRAF `0x00108D88` の必要offsetは `0x00003724`。一致word pair `0x00003724` は `0x00003360` に現れるが、当該BRAFは `0x00108D84` MOVAで `0x00108DA0` をtable baseにし、`0x00108D86` のindexed MOV.Wでoffsetを取得する。R4入力を0..40に制限する41-entry halfword tableの値に `0x3724` はない。
- この2件は必要offset値の単なる数値一致であり、`0x0010C4B0` へのcaller edgeを示さない。
- 同じ低位listing内のBSRF 440 siteについては、siteごとに必要となる32-bit offsetと一致する隣接word pairは検出されなかった。ただしRnがruntime計算／RAMから供給される可能性は残る。

**判定:** low listing範囲では、BRAF／BSRFの固定32-bit relative offset tableから `0x0010C4B0` へ到達する証拠は得られなかった。すべてのregister dataflowやruntime pointerを調べ終えたわけではなく、upper caller／R4生成元は引き続き未確定。


### 10.21.4 高位側BRAF／BSRFの相対offset候補（限定範囲照合、2026-12-11）

- 高位側manifest `[0x160000,0x1F6000)` の38 chunkから、listing上の `BRAF` 190 site／`BSRF` 1,237 siteを抽出した。これらはdisassemblerのmnemonic分類であり、全siteが実行コードとは限らない。
- 各siteについてtargetを `0x0010C4B0` とした場合の32-bit必要offsetを算出し、低位全listing `[0x000000,0x160000)` と、当該siteを含む連続chunk群（最大9 chunk）内の隣接word pairを照合した。今回の照合では一致なし。
- ただし、高位側の別chunk群にあるword pairとの全組合せ照合は行っていない。また、実コードsiteの判定とRnのdef-use追跡も未完了である。

**判定:** 高位側の今回照合範囲から `0x0010C4B0` への固定32-bit relative offset表は発見できなかったが、chunk群をまたぐtable参照とruntime計算を排除した結論ではない。upper caller／R4生成元は未確定のまま。



### 10.21.5 保存済みRAM snapshot内のexact pointer scan（2026-12-11）

#### 目的と方法

ROM listing側のabsolute literal／split-halfword pointer／direct branch監査では `0x0010C4B0` への静的edgeを確認できていないため、保存済みRAM snapshotに同routineの32-bit addressがcallback／function-pointer値として残っているかを限定的に確認した。

- 対象manifest: `ram-dumps/manifest.json`、ref `data/split-rom-dump-0x4000`、blob SHA-1 `2c68af10c466a82b63a39e83f3b6fe85c18da437`。
- manifestに登録された10個の `.bin` snapshotを対象に、raw byte列 `00 10 C4 B0`（32-bit big-endian表現）の完全一致を検索した。
- 対象ファイルとGit blob SHA-1:
  - `ram-dumps/baseline-before-part-00.bin`: `6b0e50c2e57d3c2ec8f7e5a2587ed7b12b17d12a`
  - `ram-dumps/after-part-plus-16.bin`: `c73b91d17c9164749698651400c56e6627e077e`
  - `ram-dumps/after-part-plus-32.bin`: `aed3fbf81d6ad869580a7cd7ae9faf86c3c43587`
  - `ram-dumps/after-part-plus-48.bin`: `abdf387ccecfdcc7ef0770199a6de3c352dded14`
  - `ram-dumps/after-part-plus-64.bin`: `7e1b92704a1e14ca355841ada414acff77ea2dd4`
  - `ram-dumps/after-part-plus-65.bin`: `6c003a36709c9570a95633a4099fdeb10aa9ea63`
  - `ram-dumps/boot-check.bin`: `cd6e0d5d4f9b13cea30b1578acd46aacd3bfff9a`
  - `ram-dumps/play1-check.bin`: `256fe95f7b287b55c2d0a3e2e48c0c487a96b89a`
  - `ram-dumps/play2-check.bin`: `5264208b6e7001fa0349166901faaa88d364bbc2`
  - `ram-dumps/play3-check.bin`: `95d796905c1965bd1623ddd905cea17230a5024a`

#### 結果

- 10 snapshotすべてで `00 10 C4 B0` の一致数は0件。
- したがって、今回のsnapshot採取時点に、`0x0010C4B0` の完全な32-bit addressがそのままbyte列として保存されていた証拠は得られなかった。

#### 判定と制限

- これは保存済み10 snapshotに対する完全一致検索の結果であり、RAM上の全callback slot・全時点を網羅した調査ではない。
- function pointerが相対値／分割field／実行時計算値として保持される場合、またはsnapshot採取時点でslotが未登録・別値である場合は、この検索では検出できない。
- READMEに記録されたとおり、boot/play snapshotの詳細capture条件は不明。各binaryのmemory mappingもこの検索だけでは確定しない。
- よって、`0x0010C4B0` へのregister-indirect call／RAM callback経路の不存在を意味しない。callerとR4生成元は引き続き未確定。

**次:** ROM listing上の `JSR @Rn`／`JMP @Rn`／実コード `BSRF` のtarget register dataflow、およびcallback slotのwriter／readerを調査する。snapshot検索は追加の否定的根拠として扱い、caller不存在の根拠へ拡張しない。



### 10.21.6 writer gate fieldsとPART+ RAM snapshotの照合（2026-12-11）

#### snapshot上の値

`ram-dumps/manifest.json`（ref `data/split-rom-dump-0x4000`、blob SHA-1 `2c68af10c466a82b63a39e83f3b6fe85c18da437`）に登録された10 binary snapshotを、RAM base `0x00400000` の既知mappingで読み出した。追加で、manifestには含まれないが旧解析で使われた `ram-dumps/baseline-before-part-01.bin`（blob SHA-1 `9b046050b38119252300756fe3abbd5de400861c`）も確認した。

| snapshot群 | `0x0042158F` | `0x0043E1A8` | `0x0043E1BC` | `0x0043E1D0` | `0x0043E23A` | `0x0043E23B` |
|---|---:|---:|---:|---:|---:|---:|
| baseline-before-part-00 | `00` | `0000` | `00000000` | `00000000` | `00` | `00` |
| PART+16 | `10` | `0000` | `00000000` | `00000000` | `00` | `00` |
| PART+32 | `20` | `0000` | `00000000` | `00000000` | `00` | `00` |
| PART+48 | `30` | `0000` | `00000000` | `00000000` | `00` | `00` |
| PART+64 | `40` | `0000` | `00000000` | `00000000` | `00` | `00` |
| PART+65 | `41` | `0000` | `00000000` | `00000000` | `00` | `00` |
| boot-check / play1-check / play2-check / play3-check | 4点すべて `00` | 4点すべて `0000` | 4点すべて `00000000` | 4点すべて `00000000` | 4点すべて `00` | 4点すべて `00` |
| baseline-before-part-01（manifest外） | `00` | `0000` | `00000000` | `00000000` | `00` | `00` |

PART+系列の `0x0042158F` は既存の差分解析にある `00 → 10 → 20 → 30 → 40 → 41` と一致し、今回のoffset読出しが既知RAM mappingと整合することを再確認した。各値の詳細なsnapshot SHAは §10.21.5 を参照。

#### writer gateとの照合

`0x0010C4B0` の3つの前段gateを正しい極性で照合すると、snapshot採取時点ではE23A gateだけが全11点で不成立。

- `byte[0x0043E23A] == 0x3A`: 全点 `00` のため不成立。
- `byte[0x0043E23B] == 0`: 全点 `00` のため成立。
- `word[0x0043E1A8] & 1 == 0`: 全点 `0000` のため成立。

helper `0x00137524` のreturn値はsnapshotからは得られないため、Store条件全体のruntime成立は未確認。

従って、これらのsnapshot状態から `0x0010C4B0` が `0x0043E1D0` を更新したと説明することはできない。逆に、snapshotはイベント間の離散時点のRAM像であり、snapshot間に一時的にgateが成立した可能性や、別の実行条件を否定しない。`0x0043E1D0` が全点zeroであることも、この限定された採取時点の観測である。

#### `0x0043E23A` の供給経路を既存ROM解析と照合

既存の [01-display-and-meter-core-history.md §21.24.17–18](01-display-and-meter-core-history.md) は、`0x0043E23A` を次の経路で書くことを記録している。

1. routine `0x000F9Fxx` の `0x000F9F34` が `0x000D0C92` をR2へloadする。
2. `0x000F9F40` の `JSR @R2` で `0x000D0C92` を呼び、戻り値R0に選択レコードへのpointerを受ける。
3. `0x000F9F4A` が `byte[R0+1]` をloadし、`0x000F9F4C` がそのbyteを `0x0043E23A` へstoreする。

private-dataで再照合したlisting:
- `ram-dumps/chunks-0x4000-0x00080000-0x00100000/0x0F8000-0x0FBFFF.txt`、ref `data/split-rom-dump-0x4000`、blob SHA-1 `ed3e43fb2df51f099ec0db0e7c413784d9c4191d`、確認範囲 `0x000F9F34-0x000F9F4C`。
- `ram-dumps/chunks-0x4000-0x00080000-0x00100000/0x0D0000-0x0D3FFF.txt`、同ref、blob SHA-1 `f95559f2f0a4a7fb7a00bac6e4a6281c5f03f5c7`、確認範囲 `0x000D0C92-0x000D0D6A`。
- `0x000D0C92` は `0x0043DFF8` のmodeと関連index byteを使い、mode別の12-byte-stride record tableを選択する。確認したtable baseは `0x001D23F0`（mode 0）、`0x001D2450`（mode 1）、`0x001D24EC`（mode 2）、`0x001D2570`（mode 3）、`0x001D2654`（mode 4）、`0x001D26FC`（mode 5）。

これにより `0x0043E23A` は、少なくともこのwriter pathでは「mode別に選ばれたrecordの+1 byteを保持するstate byte」と分類できる。`0x3A` の製品上の名称、record fieldの意味、どのmode/indexで値 `0x3A` が設定されるかは未確定。table内容の見た目だけからUI event名や機能を推定しない。

#### 判定と次の調査

**確認済み:** 11 snapshotの対象field値、PART+系列の既知selector値とのmapping整合、E23A gateが全snapshotで不成立、E23B=0およびE1A8 bit0 clearが全snapshotで成立、`0x0043E23A` の既知writer供給式。

**未確認:** snapshot間の動的state変化、`0x0043E23A=0x3A` となるrecord/mode/index条件、`0x0010C4B0` のcallerとR4入力生成元、`0x00137524` return値のruntime状態。

**次:** `0x0043E23A` に `0x3A` が設定されるrecord field／mode／indexのwriter chainを追う。ただしRound 69の主軸は引き続き `0x0010C4B0` のindirect caller／target register dataflowであり、`0x00113244` との実行順序を推定で接続しない。



### 10.21.7 `0x0043E23A==0x3A` となるmode/index候補の特定（2026-12-11）

§10.21.6で確認した `0x0043E23A` の供給経路を、mode 5 tableまで追った。ROM命令列とtable内容を合わせると、次の入力組合せでstate byte `0x3A` が生成される静的経路が成立する。

#### mode 5 / index 6 の計算

`0x000D0C92` は `0x0043DFF8` のmode byteをR0へ読み、mode値に応じてrecord tableを選択する。mode 5の分岐は次のとおり。

- `0x000D0C9E` でR13 = `0x0043DFF9`、`0x000D0CA0` でR6 = `0x0043DFF8` を設定し、delay slot `0x000D0CA8` でR6 += 2。従ってR6は `0x0043DFFA` を指す。
- `0x000D0D08`／`0x000D0D0A` のmode==5分岐から `0x000D0D56` へ進む。
- `0x000D0D56` は `byte[0x0043DFFA]` をR4へ読む。`0x000D0D58` はtable base `0x001D26FC` をR2へloadする。
- `0x000D0D5A`～`0x000D0D60` でindexを12倍（`index*12`）し、`0x000D0EA8` のBRA delay slot `ADD R2,R4` でbaseを加算する。
- 選択pointerは `0x000D0F0C` でsentinel `0x001D260C` と比較される。`0x001D2744` はsentinelではないため、通常return path `0x000D0F1E` でR4がR0へ移され、選択record pointerとして返る。

よって、mode=5かつindex=6なら、

`0x001D26FC + (6 * 12) = 0x001D2744`

となる。

#### table entryのbyte照合

private-data listing `ram-dumps/chunks-0x4000-0x00180000-0x00200000/0x1D0000-0x1D3FFF.txt`（ref `data/split-rom-dump-0x4000`、blob SHA-1 `680a39170c2272bafed676c441f4829f70168f5d`）の `0x001D2744` は `word 0x003A`。SH big-endian wordのbyte列は `00 3A` であり、record pointer +1のbyteは `0x3A` となる。

前段で確認した `0x000F9F4A` はreturn pointer R0の `+1` byteを読み、`0x000F9F4C` が `0x0043E23A` にstoreする。従って、

`mode[0x0043DFF8]=5` かつ `index[0x0043DFFA]=6`
→ return pointer `0x001D2744`
→ `byte[pointer+1]=0x3A`
→ `byte[0x0043E23A]=0x3A`

という静的データフローが接続できる。これにより `0x0010C4B0` の最初のgate `byte[0x0043E23A]==0x3A` は、少なくともこのmode/index選択状態と整合する。

#### 判定と限界

**確認済み:** mode 5 branchが `0x0043DFFA` をindexとして読むこと、stride 12の計算、table base `0x001D26FC`、index 6のentry address `0x001D2744`、その先頭word `0x003A`、return pointer+1から `0x0043E23A` へのStore。

**未確認:** 実機で `0x0043DFF8=5`／`0x0043DFFA=6` が同時に成立する頻度・操作条件、両globalのwriter／上位caller、mode 5 index 6 recordの製品上の意味。今回の11 snapshotでは両gate入力fieldと `0x0043E23A` がzeroで、この状態は観測されていない。

これは `0x0043E23A==0x3A` の供給元候補を絞った結果であり、`0x0010C4B0` のcallerやR4入力生成元を特定したものではない。残る `0x0043E23B!=0`、`word[0x0043E1A8]&1!=0`、`0x00137524` return !=16のgateは独立に満たす必要がある。

**次:** `0x0043DFF8`／`0x0043DFFA` のwriterと上位callerを追い、mode5/index6の到達条件を確認する。同時にRound 69主軸のregister-indirect call target register dataflowは未完了として継続する。



### 10.21.8 `0x0043DFFA` writer候補とindex入力元の整理（2026-12-11）

§10.21.7のmode 5/index 6に関係するindex byte `0x0043DFFA` について、ROM listingで確認できたwriter候補と値の供給元を整理する。以下は現時点で確認したsiteであり、未取得chunk／間接writeを含む全writer一覧とはしない。

#### 確認できたstore site

| store site | store値の供給元 | 条件・補足 |
|---|---|---|
| `0x00107196` | `byte[0x00421574]` | routine `0x00107168` 系。入口引数をstack localに退避し、parameter code `16` のbranchで `0x0043DFF8+2` にstore。source pointer `0x00421574` は `0x00107178` でR14へload、`0x00107184` delay slotでbyteをR5に読む。 |
| `0x0010893E` | `byte[0x00421C51]` | routine `0x0010891C`。入口引数が `16` のbranch（`0x00108938`）でR5をDFFAへstore。R5は `0x0010892E` delay slotで `byte[0x00421C51]` から取得。 |
| `0x000F5E7A` | `byte[0x0042156D]` | routine `0x000F5E4C`。入口引数が `16` のbranch（`0x000F5E72`）でR4をDFFAへstore。R4は `0x000F5E6C` delay slotで `byte[0x0042156D]` から取得。後続 `0x000F5F16–0x000F5F2E` はmode DFF8=1かつDFFA=5の場合にDFF8へ2をstoreする別条件処理。 |
| `0x000D4830` | R13（この経路では0） | routine `0x000D472C`。入口直後の `0x000D4742` delay slotでR13=0。helper `0x000CF044` の戻り値が3なら `0x000D4748` から `0x000D482A` へ分岐し、DFFAへR13をstoreした後、`0x000DAD64` をcallする。これはDFFAを0にするreset path。 |

#### writerではないread／copy site

- `0x000F5F20` はDFFAをreadし、条件判定に使う。
- `0x000F6122`、`0x000F687E`、`0x000F71CE`、`0x000F9306` はDFFAをreadして `0x0042156D` へcopyする。これらはDFFAへのstoreではない。
- `0x00107194`／`0x0010891C` のroutine上位callerは、この調査範囲では未接続。indirect dispatchを含むcaller不在の結論ではない。

#### snapshot照合

manifest掲載10 snapshotと追加 `baseline-before-part-01.bin` の計11点で次を確認した。

| field | PART+系列6点＋baseline-before-part-01 | boot/play 4点 |
|---|---:|---:|
| `0x0042156D` | 全点 `00` | 全点 `00` |
| `0x00421574` | 全点 `04` | 全点 `00` |
| `0x00421C51` | 全点 `00` | 全点 `00` |
| `0x0043DFF8` | 全点 `00` | 全点 `00` |
| `0x0043DFFA` | 全点 `00` | 全点 `00` |

従って、保存時点の観測値を上記writerにそのまま入力した場合、DFFAへ供給される値は0または4であり、index 6ではない。これは離散snapshotでの値であり、操作中の一時値や未採取時の変化は未確認。

#### 判定

**確認済み:** 4つのDFFA store site候補、各storeの局所条件と値供給元、read-only copy site、11 snapshotのsource/DFFA値。

**未確認:** 各writer routineの最上位caller、`0x00421574`／`0x00421C51`／`0x0042156D` の全writer、実機でDFFA=6になる条件。従ってmode5/index6の静的生成経路は接続できたが、実行時到達は未証明。

**次:** `0x0043DFF8`／`0x0043DFFA` のcaller／source writerを追跡する作業と並行し、`0x0043E23B!=0` のwriter・供給元を特定する。Round 69本来の `0x0010C4B0` indirect callerとR4 def-useも未解決のまま維持する。



### 10.21.9 `0x0043E23B` writer／increment／clear pathの分類（2026-12-11）

`0x0010C4B0` のgate `byte[0x0043E23B] == 0` に対し、E23Bをnonzeroへ変える経路はこのgateを不成立にする候補となる。ROM listingでE23Bを指す絶対アドレスliteralを追い、store／increment／decrementを分離した。以下は確認したchunk範囲の静的命令経路であり、RAM indirect writerを含む全writer一覧ではない。

#### 非zero値を作る候補

| site | 生成値 | 確認できた局所条件 | 判定 |
|---|---:|---|---|
| `0x00109D50` | `byte[E23B] + 1`。今回の経路では0→1 | routine `0x00109C82`。入口R4のbyteが17。helper `0x00111164`（R4=1）の戻り値／E23B初期値で分岐するが、increment直前の合流時点ではE23B=0。さらに `byte[0x0043E194]&1 != 0` が必要 | **E23B=1を作る有力な供給経路。E23Aの値を直接条件にしていない。** |
| `0x00111782` | 定数2 | routine `0x001113A0` 系。まず `byte[E23A] == 0x49`、次に `word[0x0043E1AA]` が0/1/2のいずれか | 非zero writerだが、E23Aは0x49。E23A=0x3Aのgate状態と同時成立する経路ではない |
| `0x00111F84` | 定数2 | routine `0x00111EF8`。`long[0x0043E198+4] == 0`、`long[0x0043E1A8+8]` が0または `0x00010001`、さらにhelper `0x000B1F6E` の戻り値が1 | **E23Aを直接検査しない非zero writer候補。E23A=0x3Aとの同時成立可能性は残るが、runtime caller／到達は未確認** |

##### `0x00109D50` のincrementデータフロー

- `0x00109C82` はR14=1、R12=0を設定し、R13に `0x0043E23B` のaddressを保持する。
- `0x00109C9E` は `0x00111164` をR4=1で呼ぶ。
- 引数byte（R11）が17以外なら `0x00109CAC` の `BF/S` からexitへ進む。R11=17の場合はdelay slot `0x00109CAE MOV.B R12,@R13` を実行し、E23Bを0にする。
- helper戻り値が0の場合は `0x00109CA6 BT 0x00109CB6` で直接合流し、この経路では合流時点のE23Bが0であることを確認する。helper戻り値がnonzeroの場合も、R11=17経路のdelay slotがE23Bを0にしてから合流する。
- `0x00109CCE` で `byte[0x0043E194]` を読み、R14=1とのTSTが成立する（bit0 set）場合に後続処理へ進む。
- `0x00109D4C`～`0x00109D50` がE23Bを1増やす。したがってこの経路は、条件成立時にE23Bを0から1へする。
- これは `0x0043E23A==0x3A` を直接検査しない。mode5/index6でE23A=0x3Aとなる状態と同時に成立するかは、上位caller・実行順序が未確認。

#### clear／decrement path

| site | 更新 | 確認できた条件・入力 |
|---|---|---|
| `0x000DAA80` | 0をstore | `0x000DAA1C` 系。R14=0。helper `0x000CF044` return==2、record wordが8/25/26/39/40のいずれかの分岐後、再選択recordの `+1` byteが現在E23Aと異なる場合 |
| `0x00109DDA` | R11=0をstore | routine `0x00109DAC` 系。R11はprologueで0。helper `0x00111164` の戻り値がnonzeroとなるbranch |
| `0x001112DA` | R4をstore（このdispatch pathではR4=0） | `0x00111234` のE23A-index BRAF dispatch。R4は `0x00111252` で0設定。table offset `0x006C` がこのE23B storeへ、`0x0070` はE04E storeへ分岐する。E23A=0x3Aではindex=13、table entry `0x0070` なので、この状態ではE23B store先へ分岐しない |
| `0x001114F6`／`0x001117D0`／`0x0011181E` | R12=0をstore | routine `0x001113A0` の `0x001113BE MOV #0,R12`（BT/S delay slot）後の処理 |
| `0x00111EEE` | R3=0をstore | routine `0x00111EC8`。`long[0x0043E198]` がnonzeroとなる経路。続けてDFF8=1をstore |
| `0x001121F4`／`0x0011223A`／`0x001123C2` | R14=0をstore | 各routine prologueでR14=0を設定した後のreset path |
| `0x001100EA`／`0x001110F2`／`0x00111A58` | E23Bを1減算 | 各routineの状態処理に伴うdecrement。特に `0x00111A58` は `long[0x0043E198]==1` のときE04E/E051/E050/E04Fを更新後にdecrement |

#### E23A stateとの関係

- `0x00111782` はE23A=0x49（73）を要求するため、E23A=0x3A（58）を要求する `0x0010C4B0` と同じ瞬間のgate供給経路にはならない。
- `0x00109D50` と `0x00111F84` はE23A=0x3Aを直接条件にしていない。したがって、これらがE23Bをnonzeroにした後、E23Aが0x3Aのまま保持される可能性は静的には排除できない。ただし実行時の同時成立・順序・callerは未確認。
- `0x000DAA80` や複数のreset/decrement pathがE23Bを0へ戻し得るため、E23Bは単純な固定flagではなく、複数routineから設定・加減算されるstate byteとして扱う。

#### xref scopeと判定

- E23B absolute literalを含む主要listing: `0x0D0000-0x0D3FFF`、`0x0D8000-0x0DBFFF`、`0x108000-0x10BFFF`、`0x10C000-0x10FFFF`、`0x110000-0x113FFF`。
- `0x114000-0x173FFF` のchunk listingでは追加の `0x0043E23B` absolute literalを検出しなかった。register-held pointer／computed address／範囲外chunkのwriteは排除しない。
- **確認済み:** E23B=0→1候補 `0x00109D50`、E23B=2候補 `0x00111782`／`0x00111F84`、zero/decrement sites、各local gate。
- **未確認:** `0x00109C82`／`0x00111EF8`／`0x001113A0` の上位caller、E23B=1/2とE23A=0x3Aの実機同時成立、RAM indirect writer、writer間のruntime ordering。
- **次:** `0x00109C82` と `0x00111EF8` の上位caller・入力生成元を追い、E23B非zero化がE23A=0x3Aのstate区間に重なる条件を確認する。Round 69主軸の `0x0010C4B0` caller／R4 def-useも引き続き未解決として追う。


### 10.21.10 E23B nonzero writer候補routineのdirect xref監査（2026-12-11）

§10.21.9で抽出した非zero候補routine `0x00109C82` と `0x00111EF8` の上位callerについて、ROM listingの印字address／direct branch targetを検索した。

- 対象listing範囲: `[0x000000,0x174000)`、0x4000-byte chunk 93件。
- 検索対象: `109C82、`111EF8` のaddress表記。disassemblerの `BSR`／`BRA` 表記も同じ文字列検索に含まれる。
- 結果: 各routine自身のentry行以外に一致なし。従って、この範囲ではabsolute literal caller／direct BSR/BRA callerを新規接続できなかった。
- entry所在listing:
  - `0x00109C82`: `0x108000-0x10BFFF.txt`、blob SHA-1 `27f5e1c4d6831164e37951dc8a3345b167ce2344`。
  - `0x00111EF8`: `0x110000-0x113FFF.txt`、blob SHA-1 `fbdc1669f2ce65818f2d3ce54d135fe24935e00f`。

**制限:** `[0x174000,0x1F6000)` は今回のcaller xref検索対象外。BSRF／register-indirect JSR/JMP、computed pointer、BRAF/dispatch table、RAM callback slot、ROM中の分割halfword pointer dataflowはこのnegative scanで網羅していない。したがってcaller不存在とはしない。

**判定:** E23Bを1または2にするlocal writer gateは特定できたが、両routineの上位caller・イベント入力生成元・実行順序は未解決。次はE23B writerの入力global `0x0043E194`／`0x0043E198`、および `0x0043E1A8` のwriterを調べ、`0x0010C4B0` の3番目gateと同一state区間に重なるかを検証する。



### 10.21.8 `0x0043DFFA`（record index）のwriter候補とDFF8 mode setterの分離（2026-12-11）

#### DFFA writer A: `0x00107168`

private-data listing `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x104000-0x107FFF.txt`（ref `data/split-rom-dump-0x4000`、blob SHA-1 `49b7f477eff8a97bfd0938d05b0fb237bf3b2fe3`）で確認。

- routine entry `0x00107168` はR4のbyteをstackに保存し、`0x00107180` でunsigned化した引数コードをdispatchする。
- `0x00107184` のdelay slotで `byte[0x00421574]` をR5へ読む。
- 引数コードが16の場合、`0x00107192`～`0x00107196` でR5をR0へ移し、`R4=0x0043DFF8` を設定し、`MOV.B R0,@(2,R4)` により `0x0043DFFA` へstoreする。
- その後の `0x001071A0`～`0x001071A8` では `0x00421574` を3と比較する。別分岐では `0x0043DFF9` に6を書き、他のflagを更新する。この `+1` byte storeはDFFAへのstoreとは別である。

#### DFFA writer B: `0x0010891C`

同chunk系列 `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x108000-0x10BFFF.txt`（blob SHA-1 `27f5e1c4d6831164e37951dc8a3345b167ce2344`）で確認。

- routine entry `0x0010891C` はR4引数コードをstackへ保存し、`0x00108924` で `0x00421C51` のpointerをR4へ設定する。
- `0x0010892E` のdelay slotで `byte[0x00421C51]` をR5へ読む。
- 引数コードが16の場合、`0x0010893C`～`0x0010893E` でR5を `0x0043DFFA` へstoreする。
- 続けて同じ `byte[0x00421C51]` を読み、値2の場合は `0x001072BE` をcallする。従ってDFFAへのstore値と後続の値2判定は同じsource byteに依存するが、これはmode5/index6を示すものではない。

#### snapshot照合

manifest登録6 PART+系列snapshotと、boot/play系4 snapshot、manifest外 `baseline-before-part-01.bin` の計11点では次の値だった。

| snapshot群 | `0x00421574` | `0x00421C51` | `0x0043DFF8` | `0x0043DFFA` |
|---|---:|---:|---:|---:|
| PART+系列6点 | `04` | `00` | `00` | `00` |
| boot/play系4点 | `00` | `00` | `00` | `00` |
| baseline-before-part-01 | `04` | `00` | `00` | `00` |

従ってsnapshot採取時点ではmode5/index6は観測されていない。PART+系列の `0x00421574=04` は、仮にwriter Aの引数コード16経路が実行されればDFFAへ04を供給する値だが、snapshotのDFFAは00であり、snapshotからそのstore実行を推定しない。

#### DFF8（mode byte）writerの部分確認

DFFAとDFF8を混同しないため、同じlisting群でDFF8の直接store例を分離して確認した。

- `0x001084DC/0x001084DE` 周辺では、`0x0043DFF8` をpointerとしR13下位byteをDFF8へstoreする。該当routineのprologue `0x00108316` はR13=0を設定するため、この局所pathではDFF8=0。
- routine `0x0010930C` はprologue `0x0010931A` でR9=1を設定する。引数コード17の経路では `0x001095B4`～`0x00109642` に進み、`0x0010963E` でDFF8 pointerを取得、`0x00109642` でR9=1をstoreする。
- 別routine `0x0010991C`／`0x00109B08` の各経路でも、引数コード17に対しR11=1をDFF8へstoreするsite（`0x00109994/0x00109996`、`0x00109B3C/0x00109B40`）を確認した。

これはDFF8のwriterの一部であり、DFF8全writerを列挙したものではない。現在確認した例は0または1で、mode=5を設定するwriterはまだ特定できていない。

#### caller監査の限定結果

`0x00107168` と `0x0010891C` の各entryについて、直接 `BSR` で到達可能な±4 KiB内のlisting（`0x00104000–0x0010BFFF`）を確認したが、entry定義を除く直接 `BSR` targetは見つからなかった。従って、今回見た近傍範囲ではregister-indirect call／dispatch経由の可能性が残る。これだけでcaller不存在とは判断しない。

**確認済み:** DFFA writer 2経路とsource byte、各local gate、11 snapshotのsource/destination値、DFF8の部分的store例。

**未確認:** 両routineの最上位caller、R4引数コード16の生成元、`0x00421574`／`0x00421C51` の全writer、DFF8=5のwriter、mode5/index6の実機到達条件。

**次:** DFF8への値5のstore siteとその入力元を特定する。並行して `0x00107168`／`0x0010891C` のindirect target registerとcallback slot writerを調べる。



### 10.21.9 DFF8–DFFB 4-byte record copier 0x000FA1C4 と呼び出し元tableの照合（2026-12-11）

#### helperの確定動作

private-data listing ram-dumps/chunks-0x4000-0x00080000-0x00100000/0x0F8000-0x0FBFFF.txt（ref data/split-rom-dump-0x4000、blob SHA-1 ed3e43fb2df51f099ec0db0e7c413784d9c4191d）の 0x000FA1C4–0x000FA208 を確認した。

- R4はsource record配列のbase、R5はbyte index。
- R5をunsigned化し、21以上なら即returnするため有効indexは0～20。
- R6 = R4 + 4*R5。従ってsourceは4-byte stride。
- byte[R6+1]、byte[R6+2]、byte[R6+3] をそれぞれDFF9、DFFA、DFFBへコピーする。ただし各source byteが 0xFF の場合は該当destinationを更新しない。
- byte[R6+0] は 0xFE 以上なら更新をskipし、0xFE未満ならDFF8へcopyする。
- したがって本helperはDFF8/DFF9/DFFA/DFFBの4-byte state recordを、fieldごとの0xFF sentinelを考慮して適用する汎用writerである。

#### 確認できた呼び出しsiteとsource base

listing上のliteral-based callsiteを確認した。少なくとも以下ではR4へ固定source baseを設定し、JSR delay slotまたは直前命令でR5 indexを渡す。

| callsite | source base (R4) | index (R5) | listing |
|---|---|---|---|
| 0x000F42B4 | 0x001DB978 | R11 | 0x0F4000-0x0F7FFF.txt |
| 0x000F46A0 | 0x001DB9CC | stack byte @(4,R15) | 同上 |
| 0x000F4BA8 | 0x001DB9CC | stack byte @R15 | 同上 |
| 0x000F503C | 0x001DBA20 | R11 | 同上 |
| 0x000F537A | 0x001DBA74 | R11 | 同上 |
| 0x000F92FC | 0x001DBE14 | stack byte @R15 | 0x0F8000-0x0FBFFF.txt |
| 0x000F97B2 | 0x001DBE68 | stack byte @(4,R15) | 同上 |
| 0x000F9D8A | 0x001DBEBC | stack byte @(4,R15) | 同上 |
| 0x000FA8EC | 0x001DBF10 | stack byte @R15 | 同上 |
| 0x000FAC80 | 0x001DBF64 | stack byte @R15 | 同上 |
| 0x000FB0A0 | 0x001DBFB8 | stack byte @R15 | 同上 |
| 0x000FB524 | 0x001DC00C | stack byte @R15 | 同上 |
| 0x000FB7A0 | 0x001DC060 | stack byte @R15 | 同上 |

追加確認したlisting SHA:
- 0x0F4000-0x0F7FFF.txt: 5ff3ce1e8e8ccad29260127b94bbd12d8ce93004
- 0x0F8000-0x0FBFFF.txt: ed3e43fb2df51f099ec0db0e7c413784d9c4191d
- source table 0x1D8000-0x1DBFFF.txt: dbe5e2aeb4a3eda145dbf2f08042fde9aab7609c
- source table 0x1DC000-0x1DFFFF.txt: 8ae90c2502c1908319b3dd7ddb516f7b58196afd

#### 固定source table内容の部分確認

ROM listing上の各baseを4-byte strideで読むと、確認した先頭entry群には次のbyte列がある（word listingをbig-endian byteへ分解）。

- 0x001DB978、0x001DB9CC、0x001DBA20、0x001DBA74、0x001DBE14、0x001DBE68、0x001DBEBC、0x001DBF10、0x001DBFB8、0x001DC00C、0x001DC060では、共通してrecord先頭byteは確認範囲で00、または未定義／無効値としてFF。DFFA候補のrecord[2]はFF sentinelのentryが多い。
- 0x001DBF64は確認したrecord先頭がFFで、helperはDFF8を更新しない。
- 代表的な先頭record列は、base 0x001DBE14で 00 00 FF FF、00 04 FF FF、00 05 FF FF、00 01 FF FF、00 FF FF FF、00 03 FF FF。この例ではDFF8へ5を書き込むentryはない。
- これらは各tableの先頭付近だけの値照合であり、全source table・全index・全runtime baseを網羅したものではない。列挙したbaseのR5が実行時にどのindexになるかも未確定。

#### Round 69への影響

- 0x000FA1C4はDFF8=5を含む任意のmode byteを、R4/R5が指すsource recordから供給し得る一般writerである。ただし今回確認した固定ROM baseの先頭entry群はmode 0または0xFF skipであり、mode 5を実際に供給する証拠は得ていない。
- 従って0x0043DFF8=5／0x0043DFFA=6という静的なmode/index条件は依然成立候補だが、これらのcallsiteから到達するとは未確認。
- DFF8=5の実writer候補は未解決。0x0010C4B0 caller/R4生成元も未解決であり、今回のhelper探索で両者を接続したものではない。

**次:** source base群に対するR5 index生成元を追い、全21 recordを対象にmode byte=5を含むsourceがあるかを確認する。さらにsource baseがROM固定値以外となる呼び出し経路、およびDFF8の直接storeを別途監査する。



### 10.21.10 0x000FA1C4全literal callsiteのsource table全21-entry scan（2026-12-11）

#### 調査範囲

0x000FA1C4を指すPC-relative literal loadは、private-data listingの次の3 chunkで合計35箇所を確認した。

- 0x0F4000-0x0F7FFF.txt（SHA-1 5ff3ce1e8e8ccad29260127b94bbd12d8ce93004）: 10箇所
- 0x0F8000-0x0FBFFF.txt（SHA-1 ed3e43fb2df51f099ec0db0e7c413784d9c4191d）: 15箇所
- 0x0FC000-0x0FFFFF.txt（SHA-1 d21504ba7f2e69d509744bbb37ac1be3a5b42b24）: 10箇所

35 callsiteで確認したsource baseは以下の29種類。重複して同じbaseを使うsiteがある。

- 0x001DB978、0x001DB9CC、0x001DBA20、0x001DBA74、0x001DBAC8
- 0x001DBB20、0x001DBB74、0x001DBBC8、0x001DBC1C、0x001DBC70
- 0x001DBCC4、0x001DBD18、0x001DBD6C、0x001DBDC0、0x001DBE14
- 0x001DBE68、0x001DBEBC、0x001DBF10、0x001DBF64、0x001DBFB8
- 0x001DC00C、0x001DC060、0x001DC0B4、0x001DC108、0x001DC15C
- 0x001DC1B0、0x001DC22C、0x001DC280、0x001DC2F8

#### 全21-entry scan

helperがR5を0..20に制限し、各entryを4-byte strideで読むため、上記29 baseそれぞれについて21 record全てを展開した。合計は29×21 = 609 record。

- source chunk 0x1D8000-0x1DBFFF.txt（SHA-1 dbe5e2aeb4a3eda145dbf2f08042fde9aab7609c）
- source chunk 0x1DC000-0x1DFFFF.txt（SHA-1 8ae90c2502c1908319b3dd7ddb516f7b58196afd）

word listingから各recordをbig-endian byte順に再構成し、record[0]をDFF8 source byteとして判定した。

**結果:** 609 record中、record[0] == 0x05 は0件。従って、今回特定した29個の固定ROM source baseとその有効index範囲から、DFF8=5を供給するentryは確認できない。

record[0]が00のentry、FF sentinelでskipされるentry、FEなどDFF8更新条件でskipされるentryは存在する。DFFA側record[2]に05を持つentryはあるが、それはDFF8=5を意味しない。DFF8はrecord[0]、DFFAはrecord[2]で独立に供給されるため、フィールドを混同しない。

#### 判定と限界

- 0x000FA1C4 helper自体はDFF8=5を含むsource recordを適用できる汎用writer。
- しかし、確認済み35 literal callsiteが使う29固定baseの全609 entryにはDFF8=5 sourceが存在しない。
- 従って「0x000FA1C4がDFF8=5を生成する」とする仮説は、今回確認した固定base callsite群については支持されない。
- 35 callsiteのcaller上位chain、R5 indexの実行時値、listing範囲外の別callsite、固定base以外を使うcomputed call、DFF8への別writerは未監査／未確定。全ROMでDFF8=5 sourceが存在しないという結論には拡張しない。

**次:** 0x000FA1C4以外のDFF8 write siteを直接Store・構造体copy・汎用memory copyに分けて調査する。並行して0x0010C4B0のregister-indirect caller探索は独立課題として継続する。



### 10.21.11 0x0F帯のDFF8直接writerとmode遷移（2026-12-11）

0x0F ROM listingのDFF8 pointer xrefを確認し、record copier 0x000FA1C4とは別に、DFF8への直接byte storeを行う経路を分離した。

#### writer A: 0x000F3B14 / 0x000F3B6A — mode 1設定

private-data listing:
- ram-dumps/chunks-0x4000-0x00080000-0x00100000/0x0F0000-0x0F3FFF.txt
- ref data/split-rom-dump-0x4000、blob SHA-1 5bd14746e251e4f699664ca5df99534ff0e5eddb

確認できた局所経路:
- routine 0x000F3A98内で入力引数byteをstackへ退避し、0x000F3AF8で引数コード16を判定する。
- routine prologueの0x000F3AC2はR11=1、0x000F3ACAはR12=0を設定する。
- code16の分岐は0x000F3B08へ入り、条件分岐の一方で0x000F3B14 MOV.B R11,@R4、別の合流側で0x000F3B6A MOV.B R11,@R4を実行する。R4は0x0043DFF8を指すため、両siteはDFF8=1をstoreする。
- 同じ経路内の0x000F3B1A～0x000F3B1Cおよび0x000F3B6C～0x000F3B6Eは、byte[0x00421563]をDFFA（DFF8+2）へstoreする。
- code16 branchの判定だけでは全store条件は確定しない。R10とmode/state等の追加条件があるため、entryからstoreまでの全実行条件はこの節では断定しない。

#### writer B: 0x000F5F2E — mode 1からmode 2への遷移

private-data listing:
- ram-dumps/chunks-0x4000-0x00080000-0x00100000/0x0F4000-0x0F7FFF.txt
- ref data/split-rom-dump-0x4000、blob SHA-1 5ff3ce1e8e8ccad29260127b94bbd12d8ce93004

0x000F5F0Eで0x000FA1C4をcallした後、次の条件を確認する。
1. byte[0x0043DFF8] == 1
2. byte[0x0043DFFA] == 5

両条件を通ると、0x000F5F2AでR1=2、0x000F5F2CでDFF8 pointerを取得し、0x000F5F2E MOV.B R1,@R2でDFF8=2をstoreする。

従ってこれはDFF8=5を作るwriterではなく、既存mode=1かつDFFA=5という条件でmodeを2へ変更する遷移である。直前のrecord copierがDFF8/DFFAを更新する可能性はあるが、そのsource recordと実際のindexは別途検証が必要。

#### writer C: 0x000F9758 / 0x000F975A — DFFA=4とmode 1の設定

private-data listing:
- ram-dumps/chunks-0x4000-0x00080000-0x00100000/0x0F8000-0x0FBFFF.txt
- ref data/split-rom-dump-0x4000、blob SHA-1 ed3e43fb2df51f099ec0db0e7c413784d9c4191d

0x000F9730以降でbyte[0x00421570]を参照し、値がzeroの分岐へ入ると、
- 0x000F9750でDFF8 pointerをR4へ設定
- 0x000F9752でR1=1
- 0x000F9754でR5=4
- 0x000F9758でDFFA（R4+2）へ4をstore
- 0x000F975AでDFF8へ1をstore

となる。従ってこのpathは、少なくとも局所gate byte[0x00421570]==0 の場合にDFF8=1／DFFA=4を生成する。

#### Round 69に対する結論

- 今回確認した直接writer A/CはDFF8=1を設定する。writer BはDFF8=1かつDFFA=5を条件としてDFF8=2へ遷移させる。
- これら3経路はいずれもDFF8=5を生成しない。
- 0x0043E23A=0x3Aを生成するmode5/index6経路の静的算術は維持されるが、そのmode5を設定するwriterはまだ未特定。
- 0FAD領域については今回の再検索でDFF8への直接store siteを確認できなかったため、writer候補として数えない。

**次:** DFF8=5を直接storeするsite、record copy以外の汎用writer、またはR13/R14等の可変値をDFF8へstoreする経路を追加監査する。DFF8=1→2の遷移条件にあるDFFA=5の供給源も独立に追う。



### 10.21.12 0x10C000–0x10FFFF帯のDFF8可変writer候補をprologueまで逆追跡（2026-12-11）

前回のDFF8 pointer xrefでsource registerがR11/R12/R13/R14となっていたsiteを、同一routineのprologueまで戻して値を確認した。今回確認したsiteの多くは可変値ではなく、routine entryで1に初期化されたregisterをstoreする経路だった。

#### 0x10Cxxx

- 0x0010C78CはDFF8 pointerをR1へloadし、delay slot 0x0010C790でR11をstoreする。
- enclosing routineのprologue 0x0010C526はR11=1を設定する。
- したがってこのsiteのDFF8書き込み値は1。0x0010C730のBRAF dispatch内にあるが、0x0010C4B0へのcallerではない。dispatch tableのentryと上位呼び出し関係は別課題。

#### 0x10Dxxx

| DFF8 store site | source register | local initialization | 値 |
|---|---|---|---:|
| 0x0010D7A8 | R14 | routine 0x0010D778で0x0010D77E MOV #1,R14 | 1 |
| 0x0010D7EA | R14 | 同上 | 1 |
| 0x0010D874 | R14 | routine 0x0010D83Cで0x0010D83E MOV #1,R14 | 1 |
| 0x0010DA64 | R13 | routine 0x0010DA26で0x0010DA2A MOV #1,R13 | 1 |
| 0x0010DD5E | R13 | routine 0x0010DD22で0x0010DD26 MOV #1,R13 | 1 |
| 0x0010DD72 | R13 | 同上 | 1 |
| 0x0010DF42 | R13 | routine 0x0010DF02で0x0010DF0A MOV #1,R13 | 1 |

なお、0x0010D5E8のMOV.B R0,@(3,R12)はDFF8 base+3、すなわちDFFBへのstoreであり、DFF8 writerとして数えない。

#### 0x10Exxx

| DFF8 store site | source register | local initialization | 値 |
|---|---|---|---:|
| 0x0010E244 | R12 | routine 0x0010E204で0x0010E212 MOV #1,R12 | 1 |
| 0x0010E574 | R12 | routine 0x0010E548で0x0010E552 MOV #1,R12 | 1 |
| 0x0010E61E | R12 | routine 0x0010E5DEで0x0010E5EE MOV #1,R12 | 1 |
| 0x0010E926 | R12 | routine 0x0010E8FAで0x0010E90A MOV #1,R12 | 1 |
| 0x0010E9FC | R14 | routine 0x0010E9CCで0x0010E9D2 MOV #1,R14 | 1 |
| 0x0010EA3E | R14 | 同上 | 1 |

上記はlocal prologueとstore siteの直接接続がlistingで確認できたもの。別途、同じstate handler系列にはDFF8へのR13 storeがあるが、この節でprologueまで値を確定していないsiteは未判定として残す。

#### 0x10Fxxx

- 0x0010F2BEと0x0010F35Cは、routine 0x0010F280のprologueで0x0010F286がR13=1を設定した後のDFF8 store。
- 0x0010F58Cはsource R13を使うが、この節ではそのstore pathに対する最上位def-useをまだ完全確認していないため、値を確定しない。
- 0x0010F7FE／0x0010F86E、0x0010FA64／0x0010FAD4もstoreは確認済みだが、個々のpathでのsource register定義を追加照合するまで値を確定しない。
- 0x0010FCA8はroutine 0x0010FC7A内でR12=1を設定するprologue 0x0010FC8Aの後、DFF8へR12をstoreするため、値は1。

#### 判定

今回prologueまで値を確定した0x10C/0x10D/0x10E/0x10F帯のsiteは全てDFF8=1。これらはmode5 writerではない。一方、同帯の未判定R13/R12 storeを一括して1と推定しない。register def-useと制御分岐が確認できるまで未判定として扱う。

private-data listingは0x10C000-0x10FFFF.txt、ref data/split-rom-dump-0x4000、blob SHA-1 a9a4f38ea3cfc6823430b4f12e44e95a23727d5d。

**次:** 未判定の0x10Fxxx DFF8 storeのsource registerをprologue／途中defまで追う。DFF8=5が見つからない場合も、register-indirect callerの追跡とは分離して記録する。



### 10.21.13 0x0010C4B0のR4はbyte値でありpointerではない（2026-12-11）

0x0010C4B0 entryを再確認し、callerから受けるR4の意味を明確化した。

- 0x0010C4B8 MOV.B R4,@R15 は、R4下位byteをstackへ保存する。
- 0x0010C4BA MOV.B @R15,R0 で同byteを読み戻す。
- 0x0010C4BC AND #127,R0 でbit7を落とし、0x0010C4BEでmasked byteをstackへ保存する。
- 0x0010C4E0 MOV.B @R15,R14、0x0010C4E2 EXTU.B R14,R14 により、masked byteをunsigned 0..127へ拡張する。
- 0x0010C4E4は0x00137524へのJSR、delay slot 0x0010C4E6はR14をR4へ渡す。従ってhelperにも同じunsigned 7-bit値が渡される。
- gate成立時の0x0010C4F0 MOV.L R14,@R3 は、0..127の値を32-bit longとして0x0043E1D0へstoreする。

**結論:** caller側で生成・設定される必要があるのはR4の下位byte値であり、R4にRAM pointerを渡す呼び出し規約ではない。上位callerの探索では、call直前にR4へ設定されるbyte値と、その値のイベント／状態上の意味を追う。

**未確認:** R4下位byteを設定するcaller、入力値が具体的にどの状態・record field・eventから作られるか、0x0010C4B0がregister-indirect callされる実際のsite。



### 10.21.14 保存RAM snapshot内の16-bit function-offset候補scan（2026-12-11）

absolute 32-bit pointer byte列 00 10 C4 B0 が保存snapshot内で見つからなかったため、module-relative offset候補を追加で検索した。

- 0x00100000をmodule baseと仮定したoffset候補: 0xC4B0
- 0x0010C000をchunk baseと仮定したoffset候補: 0x04B0
- byte-swapped候補: 0xB0C4

manifest内10 snapshotとmanifest外 baseline-before-part-01.bin の全11 binaryを対象に、raw byte列 C4 B0、04 B0、B0 C4 の隣接一致を検索した。

**結果:** 全11 snapshotで3 byte patternの一致数はそれぞれ0件。

対象:
- baseline-before-part-00.bin
- after-part-plus-16.bin
- after-part-plus-32.bin
- after-part-plus-48.bin
- after-part-plus-64.bin
- after-part-plus-65.bin
- boot-check.bin
- play1-check.bin
- play2-check.bin
- play3-check.bin
- baseline-before-part-01.bin（manifest外）

各snapshotのblob SHAは §10.21.5を参照。

**判定と制限:**
- 今回検索した3つの16-bit patternは、保存RAM snapshot内ではfunction-offset候補として確認できなかった。
- snapshot上でoffsetが存在しないことは、runtime dispatch時に一時生成される可能性、別のrelative base、別encoding、あるいは未採取領域・時点を否定しない。
- したがってmodule-relative offset callback説は未立証であり、今回のzero-hitだけでindirect caller不存在とは判断しない。

**次:** 0x00137524のR4入力とreturn low wordの意味を解析し、0x0010C4B0がどのbyte値を受け取ることを想定しているかを絞る。その結果をcaller側R4生成元の調査条件へ戻す。



### 10.21.15 0x00137524のtable lookupとreturn 16 gate（2026-12-11）

private-data listing:
- path: ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x134000-0x137FFF.txt
- ref: data/split-rom-dump-0x4000
- blob SHA-1: abd346a2bee6a57ab3b48b98b17df316d67df2cd
- routine entry: 0x00137524

#### R4 indexから36-byte entryを選択

0x00137524はR4をRAM pointerとして扱わず、indexとして使う。

- 0x00137526: R7=R4、R3=R4を作る。
- 0x0013752A: R7を4倍。
- 0x0013752C: R7を2倍し8倍。
- 0x0013752E: R3（元R4）を加えて9倍。
- 0x00137530: R7を4倍し36倍。
- 0x00137532: R7をsigned wordへ拡張。
- 0x00137534: base pointer 0x0106BE04を加算。

従ってentry addressは 0x0106BE04 + signext16(36 * R4)。これは0x00113244／0x00137A38で確認した36-byte stride tableと同じbase/index形式である。今回の0x0010C4B0経路ではR4は7-bit化済みなので0..127のindex値となる。routine自体にはこの位置で独立したentry-count bounds checkは確認できない。

#### entry validity bitとreturn 16

- 0x00137536は選択entry +2 byteを読む。
- 0x00137538でunsigned化し、0x0013753A TST #64,R0でbit6を検査する。
- bit6がclearの場合は0x0013753CのBFを通らず、0x0013753E RTSのdelay slot 0x00137540でR0=16となる。つまりこのentry状態ではreturn low word=16。
- bit6がsetの場合は0x00137542以降へ進み、entry +0x1C..+0x23 の8 bytesをR5 destinationへcopyする（0x00137544でR7+28、0x0013754Aでlength=8、0x0013754C..0x0013755Cのbyte copy loop）。
- その後、entry +2／+3 byteの追加flagを検査し、R0へstatus値を返す。追加flagの全組合せとstatus値の製品上の意味はこの時点では未確定としておく。

#### 0x0010C4B0 callerとの接続

0x0010C4B0は0x0010C4DA–0x0010C4E6で以下を行う。

- R5=SP+4を設定（helper output buffer）
- R4=正規化済み入力byte（0..127）を渡す
- JSR 0x00137524
- return low wordが16の場合はE1D0 Storeをskip
- return low wordが16以外ならR14（同じ正規化index）をlongとして0x0043E1D0へStore

従って、0x0010C4B0のreturn !=16 gateは、少なくとも選択された36-byte table entryの+2 byteにあるbit6がsetされていることを要求する。これは入力indexに対応するtable entryのvalid/active状態を調べるgateと整合する。ただしbit6の製品上の名称や、このtable内entryの個別の意味は未確定。

helperはentry +0x1C..+0x23 をSP+4へcopyするが、0x0010C4B0 callerはreturn test後にこのtemporary 8-byte areaを読み直さない。したがって今回の接続でcallerが直接利用していることを確認できたのはreturn valueであり、copy bytesの製品上の用途は未確定。

#### Round 69への影響

**確認済み:**
- 0x0010C4B0 R4はbyte値／table indexでありpointerではない。
- 0x00137524は同じindexで36-byte stride table 0x0106BE04を参照する。
- selected entry +2 bit6 clearならreturn 16。
- bit6 setなら8-byte field copyを行い、16以外のstatus pathへ進む。
- 0x0010C4B0がE1D0へStoreするためにはhelper return !=16、すなわちentry +2 bit6 setが必要。

**未確認:**
- 0x0106BE04 tableのruntime contentsと各index entryの意味。
- entry +2 bit6の製品上の名前・役割。
- 0x0010C4B0をcallする上位caller／register-indirect dispatch。
- call直前にR4へ設定されるindex byteの生成元と、E1D0の値がどのPART eventで使われるか。

**次:** ROM側でR4を設定するdispatch candidateのRn def-useとslot writerを追う。tableのruntime entry contentsが採取可能なら、E1D0候補indexとentry +2 bit6を同時に照合する。



### 10.21.16 0x0010C4FAから0x000FA1C4へのtail-callとsource base 0x001DCA74（2026-12-11）

#### 0x0010C4FAのR4/R8 input

private-data listing:
- path: ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x10C000-0x10FFFF.txt
- ref: data/split-rom-dump-0x4000
- blob SHA-1: a9a4f38ea3cfc6823430b4f12e44e95a23727d5d

routine 0x0010C4FAのprologue後:
- 0x0010C510でbyte[0x0043E0E6]を読む。
- 0x0010C514 BT/Sのdelay slot 0x0010C516でR8=R4を設定する。
- 0x0010C522でR9=EXTU.B(R8)。
- その後、R9を9、10、11、16、17、39、40などと比較してイベント別の分岐へ進む。

exit直前:
- 0x0010C9B8でR4へsource base 0x001DCA74をload。
- 0x0010C9BCでhelper 0x000FA1C4のaddressをR2へload。
- 0x0010C9BEでR5=R8を設定。
- 0x0010C9D0 JMP @R2で0x000FA1C4へtail-callする（delay slot側でcallerのregisterをrestore）。

従ってこの経路のhelper引数はR4=0x001DCA74、R5=入力R4由来のbyte index。0x0010C4FAは0x0010C4B0とは別entry／別処理であり、今回のlisting範囲では0x0010C4B0をcallしていない。

#### 0x001DCA74のsource table全21-entry

source listing:
- path: ram-dumps/chunks-0x4000-0x00180000-0x00200000/0x1DC000-0x1DFFFF.txt
- ref: data/split-rom-dump-0x4000
- blob SHA-1: 8ae90c2502c1908319b3dd7ddb516f7b58196afd

4-byte strideで21 entriesをbig-endian byte列に再構成した結果:

| index | record bytes | DFF8 source | DFFA source |
|---:|---|---:|---:|
| 0 | 00 00 FF FF | 00 | FF |
| 1 | 00 04 FF FF | 00 | FF |
| 2 | 00 FF FF FF | 00 | FF |
| 3 | 00 01 FF FF | 00 | FF |
| 4 | 00 02 FF FF | 00 | FF |
| 5 | 00 03 FF FF | 00 | FF |
| 6–20 | FF FF FF FF | FF (skip) | FF (skip) |

helper 0x000FA1C4はindex 0..20を許可するため、table index 6..20はentry自体がsentinelで全field更新なし。index 0..5はDFF8=0をsourceとし、DFFA/DFFBはFF sentinelでskipする。

0x0010C4FAがdispatch比較で扱うR9 values（9、10、11、16、17、39、40）は、R8=R4の同値byteから来る。これらの値をR5 indexに渡した場合、9/10/11/16/17はtableのsentinel entry、39/40はhelperのindex上限20を超える。従って今回確認したtableとdispatch条件の範囲では、このtail-callによるDFF8=5またはDFFA=6の生成根拠はない。

#### Round 69への影響

- 0x000FA1C4のliteral callsite監査を0F帯だけに限定すると、0x0010C9D0のような別chunkからのtail-callを取りこぼす。今回のcallsiteは新規追加の範囲外callerとして記録する。
- 0x001DCA74はmode5/index6供給元ではない。
- 0x0010C4FAはイベント別handlerを持つが、0x0010C4B0との同一性・親子関係は未確認。
- 0x0010C4B0の上位caller、register-indirect dispatch、R4 byte生成元は引き続き未解決。

**次:** 0x000FA1C4へのliteral-based tail-call/callsiteを0F帯以外も含むROM全範囲で追加確認し、helper source baseの一覧を拡張する。別途、0x0010C4B0のregister-indirect callerを探す。



### 10.21.8 `0x0043DFFA` の2つの実Store経路と条件（2026-12-12）

private-data ROM listingで `0x0043DFFA` の直接storeを再確認し、2つの関数内経路を特定した。

#### A. `0x00107174`（listing chunk `0x104000-0x107FFF`）

- `0x00107178` で `R14=0x00421574`、`0x00107194` で `R4=0x0043DFF8` を得る。
- `0x0010717A`～`0x0010717E` で引数R4をstack byte経由でR0へ戻し、unsigned byte化する。
- `0x0010718A`～`0x0010718E` の比較により、引数が16のとき `0x00107192` へ進む。
- `0x00107192` でR5=引数16のケースに対応する `byte[0x00421574]`。`0x00107194` が `R4=0x0043DFF8` をloadし、`0x00107196` `MOV.B R0,@(2,R4)` が `byte[0x0043DFFA]=R5` をstoreする。
- 従ってこの経路のDFFA値は `byte[0x00421574]` であり、引数R4==16が必要。以降の `0x0010719A`～は別のflag／mode条件で後続処理を制御する。

#### B. `0x0010891C`（listing chunk `0x108000-0x10BFFF`）

- `0x00108924` で `R4=0x00421C51`、`0x0010892E` delay slotで `R5=byte[0x00421C51]` を読む。
- 引数R4==16の分岐は `0x00108938` のCMPと `0x0010893A` BFで選択される。
- `0x0010893C` で `R3=0x0043DFFA`、`0x0010893E` `MOV.B R5,@R3` が `byte[0x0043DFFA]=byte[0x00421C51]` をstoreする。
- その後 `byte[0x00421C51]` が2かどうかを検査し、2の場合だけ別処理へ進む（`0x00108940`～`0x0010894E`）。それ以外は `0x001089B0` 側へ進む。

#### 解釈・制約

両方ともDFFAのwriterであるが、入力sourceは別global。Aは `0x00421574`、Bは `0x00421C51`。Aでは関数引数16、Bでも関数引数16のdispatch branchがDFFA storeの入口条件となる。mode5/index6候補に必要なindex=6は、Aなら `byte[0x00421574]=6`、Bなら `byte[0x00421C51]=6` のとき生成され得る。

現時点で未確認なのは、両関数の上位caller、引数16を渡すcall site、source globalのwriterと実際のイベント意味。なお `0x0043DFF8` mode byteのwriterも未特定であり、DFFA=6だけではmode5 branch成立を証明しない。

**次:** `0x00107174`／`0x0010891C` のcaller callsiteを探し、引数R4とsource globalの生成元を追う。同時にDFF8 writerを独立に追跡する。



### 10.21.9 `0x0043DFF8` mode byteのwriter候補と現状（2026-12-12）

ROM listingの4 chunk（`0x100000-0x103FFF`、`0x104000-0x107FFF`、`0x108000-0x10BFFF`、`0x10C000-0x10FFFF`）で `0x0043DFF8` への参照を抽出した。読み出しだけの参照も多いが、少なくとも次の直接byte storeが確認できた。

- `0x001084DC` でR3=`0x0043DFF8`、`0x001084DE` `MOV.B R13,@R3`。直前の `0x001084D8` は別global `0x00421154` の値を2へ更新する条件分岐で、その後mode byteへR13をstoreする。
- `0x00100B??` ではなく、別chunk内の `0x001007DA`／`0x001008C6`／`0x00100BA8` はDFF8のreadであり、writerとして数えない。
- `0x0010C78C` はDFF8 pointerを得るが、storeは分岐先の `0x0010C790` `MOV.B R11,@R1`。これは条件付きwriter。
- `0x0010D5E8` はDFF8 base+3（DFFB）へのstoreであり、mode byte DFF8 writerではない。offsetを混同しないこと。
- `0x0010D120` はDFF8 pointerをloadするだけで、ここで確認した範囲ではread側。

`0x001084DE` の直前周辺では、R13を `0x0043E098` 等の状態更新にも使用しているが、R13の上位設定元とこの関数のcallerはまだ未確定。したがって `R13=5` とmode5が実際に設定されると結論してはいけない。

また `0x0010C000-0x0010FFFF` と `0x00108000-0x0010BFFF` には、mode 16/17などの分岐に応じてDFF8へbyteをstoreする箇所が複数ある。これはDFF8が固定初期値ではなく、複数のevent/command pathから更新されるstate byteであることを示す。ただし、今回の4 chunkだけの参照抽出でありROM全体のwriter網羅を意味しない。

**次:** `0x001084DE` の関数入口・callerとR13の生成元を追う。併せて `0x0010C790` を含むDFF8 writer候補を、store元registerと分岐条件ごとに分類する。DFF8=5とDFFA=6の同時成立は未確認のまま。


### 10.21.10 DFF8 writer 0x001084DEの値確定と0x0010C790の未解決入力（2026-12-12）

`0x001084DE` のstore元R13は、同一routine内の `0x001084BA` でliteral `0x420B0009` からロードされる。`MOV.B R13,@R3` は下位byteのみを保存するため、このwriterが `0x0043DFF8` に書く値は `0x09` である。従ってこのwriterはmode=5を生成しない。これは以前の「R13の生成元未確定」という記述を更新する確定事項である。

store直前の条件は `0x001084CA` の `CMP/EQ #1,R0` と `0x001084CC` の `BF 0x001084FE`。R0が1でない場合はDFF8 storeへ進まず、R0==1の場合は `0x001084D8`–`0x001084DA` で `0x00421154` を2へ更新する可能性がある。その後DFF8へ9をstoreし、`0x000AE372` と `0x000CFE7C` をcallする。callerとR0==1を作る上位条件は未確認。

別writer `0x0010C790` は、`0x0010C78C` でR1=`0x0043DFF8` を得た後、`0x0010C78A` の条件分岐を経由した `MOV.B R11,@R1`。このsiteではR11のdef-useがまだ解決していないため、store値をmode5と断定できない。周辺routine内ではR11が複数の分岐・処理で使用されるため、入口からのregister provenanceとcaller条件を続けて調べる。

なお `0x0010C4B0` 本体の入口は `0x0010C4B0`。R4をstackへbyte storeし、再読込後 `AND #127` で7-bit化する。従来のgate解析と整合するが、今回もこのroutineのcaller／R4 producerは未確定。

**次:** `0x0010C790` を含むroutineの入口まで戻りR11の定義を追跡する。同時に `0x0010C4B0` のregister-indirect callsite／dispatch tableを優先探索し、R4を設定する直前命令を特定する。


### 10.21.11 `0x0010C790` のstore値も1と確定（2026-12-12）

`0x0010C790` は直前に解析した `0x0010C4FA` 開始routine内にある。prologueでR11を保存し、`0x0010C526` `MOV #1,R11` でR11=1を設定する。その後、`0x0010C790` までの当該routine範囲でR11を再定義する命令は見つからず、R11の使用はTSTまたは別destinationへのbyte storeのみである。従って `0x0010C790` `MOV.B R11,@R1` はDFF8へ `0x01` をstoreする。

このstoreに至るbranchは `0x0010C788` `TST R4,R4` と `0x0010C78A` `BF 0x0010C792` の判定で、R4==0の経路が `0x0010C78C` でDFF8 pointerを取得し、branch delay slot `0x0010C790` で1をstoreする。R4!=0ならstoreをskipする。

したがって、今回確認した2つのDFF8 writerは `0x001084DE` が9、`0x0010C790` が1であり、どちらもmode5の供給元ではない。`0x0010C4FA` はこの別routineの入口であり、`0x0010C4B0` のcallerである証拠ではない。

**次:** DFF8=5を作る別writerを追跡する。ただし主タスクは引き続き `0x0010C4B0` のcallerとR4 producer特定。`0x0010C4FA` の入力event値R8/R9とdispatch tableの全branchは、DFF8 writer追跡とは切り離して扱う。


### 10.21.17 `0x0010C4B0` gate polarityとsnapshot判定の訂正（2026-12-12）

以前の§10.20.2、§10.21、§10.21.6におけるE23B／E1A8 gateの極性が誤っていたため訂正する。`0x0010C4D6-0x0010C4D8` のSH-2 `TST #1,R0; BF` は、bit0がsetならStoreをskipするbranchへ進む。従ってE1A8 bit0はclearが必要。E23B gateも命令列上 `byte[0x0043E23B] == 0` が必要である。

正しい3つの前段gateは `E23A==0x3A`、`E23B==0`、`(word[E1A8]&1)==0`。さらにhelper `0x00137524` のreturn low wordが16以外であることがStore条件となる。

11 snapshotではE23A=00のためE23A gateだけが不成立。E23B=00とE1A8=0000は正しいgate条件を満たす。E1D0は全点zeroだが、helper return値とsnapshot間の一時的stateは未確認である。したがって「3 gateすべて不成立」という以前のsnapshot判定は撤回する。

§10.21.9のE23B nonzero writer解析は削除せず、C4B0のE23B==0 gateを一時的に不成立にし得る経路として扱う。