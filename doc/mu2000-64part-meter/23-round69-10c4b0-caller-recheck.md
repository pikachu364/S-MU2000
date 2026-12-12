# Round 69 — 0x0010C4B0 caller再照合メモ

調査日: 2026-12-12  
ソース解析基準コミット: `4032712f56184d795e8d739036dd6b4915d524ab`  
ROM listing ref: `data/split-rom-dump-0x4000`

## 目的

既存のRound 69調査（[22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.21）を重複実施しないよう、caller監査の既存範囲と今回再照合したentry境界を整理する。

## 既存調査との重複確認

既存§10.21.1～10.21.5で、次を確認済み。

- ROM listing `[0x000000,0x1F6000)` のabsolute 32-bit literal、隣接halfword pointer候補、direct BSR/BRA targetから `0x0010C4B0` へのedgeは未検出。
- 低位側BRAF tableをdecodeし、`0x0010C4B0` へ到達するentryは未検出。
- BSRF/BRAFの固定relative-offset候補照合でもcaller edgeは確認されていない。ただし高位側はchunkをまたぐtable照合が限定的。
- 保存RAM snapshot 11点ではabsolute pointer `00 10 C4 B0`、候補offset `C4 B0`／`04 B0`／`B0 C4` の一致なし。
- register-indirect `JSR/JMP @Rn`、実コードBSRFのRn def-use、runtime RAM callback slotは未完了。

## 今回のlisting再照合

対象:
- private-data: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x10C000-0x10FFFF.txt`
- blob SHA-1: `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d`

確認内容:

1. `0x0010C49A` は `RTS`。直前routineから `0x0010C4B0` へ通常のfall-throughで入る構造ではない。
2. `0x0010C4B0` は独立entryとしてprologueを開始する。
3. entry内で確認できるJSRは `0x0010C4E4` → `0x00137524`。これはhelper呼出であり、`0x0010C4B0` 自身のcallerではない。
4. 近傍 `0x0010C730` のBRAF table（base `0x0010C738`）は別dispatch。既存§10.21.1でdecode済みのbranch先は `0x0010C7D4`～`0x0010C9B8` であり、`0x0010C4B0` へのedgeはない。

## 判定

今回、新しい上位callerは発見していない。既存のnegative xref結果を越えてcaller不存在と結論してはならない。

`0x0010C4B0` のR4はbyte入力（下位7 bitをindex化）であり、caller側で生成される値である。上位caller、R4 byte生成元、dispatch sourceは未確定。

## 次の作業

- 実コードの `JSR @Rn`／`JMP @Rn`／`BSRF Rn` siteを対象に、target registerのdef-useをtable readerまで逆追跡する。
- table／callback slotのwriter・登録元を特定し、runtime値またはsnapshotで照合する。
- caller edgeが接続するまでR4の生成元や製品上のevent意味を推定しない。
- `0x00113244` wrapperとの実行時順序は別課題として扱い、同一イベントと仮定しない。

## 参照

- [ACTIVE-TASK.md](ACTIVE-TASK.md)
- [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md)
- [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.20–10.21
- private-data listing SHA-1: `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d`


## 2026-12-12 追加再確認 — entry入力の型とgate順序

参照したprivate-data listing:
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x10C000-0x10FFFF.txt`
- blob SHA-1: `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d`
- 確認範囲: `0x0010C4B0-0x0010C4F8`

命令列を再確認した結果:

1. `0x0010C4B8` はR4の下位byteをstackへ保存し、`0x0010C4BA-0x0010C4BE` で `& 0x7F` を適用する。従ってこのroutineが後段へ渡す入力は、R4の下位byteを7-bit化したunsigned値 `0..127`。R4をpointerとしてdereferenceする処理はこのentry区間にない。
2. gateは順に `byte[0x0043E23A] == 0x3A`、`byte[0x0043E23B] == 0`、`word[0x0043E1A8] & 1 == 0`。どれかが不成立なら `0x0043E1D0` へのStoreへ進まない。
3. `0x0010C4E0-0x0010C4E6` で7-bit化済み値をR4として `0x00137524` に渡す。戻り値のlow wordが16ならStoreを抑止し、それ以外の場合に `0x0010C4F0` で `0x0043E1D0` へ値をStoreする。
4. この範囲内のJSRは `0x0010C4E4` の `JSR @R3` 一箇所で、literal poolから得たtargetは `0x00137524`。これはcallee内部のhelper callであり、`0x0010C4B0` のcaller edgeではない。

### 判定の更新

この再確認でcallerは新規発見していない。R4入力が「byte由来の7-bit index値」であること、およびStore直前までのgate順序を命令アドレス付きで再確認した。既存のRound 69 negative-xref結果を覆す材料はない。

### 次の調査範囲

次はROM全域のregister-indirect call siteを候補化し、target registerの直前def-useを追う。特に `JSR @Rn`／`JMP @Rn` の直前に、computed table read・callback slot load・descriptor由来loadがあるsiteを分離する。単なるliteral xrefの未検出をcaller不存在の根拠にしない。候補siteと監査範囲を列挙できた段階で本書へ追記する。

## 2026-12-12 追加調査 — 0x00113244 callback tableと上位caller

参照したprivate-data ROM listing（ref: `data/split-rom-dump-0x4000`）:

- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x110000-0x113FFF.txt`
  - blob SHA-1: `fbdc1669f2ce65818f2d3ce54d135fe24935e00f`
  - 確認範囲: `0x001124FC`、`0x00112638-0x001126CA)、`0x00113244-0x0011325A)、`0x001132DE-0x00113304`
- `ram-dumps/chunks-0x4000-0x00180000-0x00200000/0x1DC000-0x1DFFFF.txt`
  - blob SHA-1: `8ae90c2502c1908319b3dd7ddb516f7b58196afd`
  - 確認範囲: `0x001DCE4C` から35件、12-byte stride
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x114000-0x117FFF.txt`
  - blob SHA-1: `691da098df57e682448a07ac8028a6469aeca21c`
  - 確認範囲: `0x001169AC-0x001169BE`
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x134000-0x137FFF.txt`
  - blob SHA-1: `abd346a2bee6a57ab3b48b98b17df316d67df2cd`
  - 確認範囲: `0x00137A38-0x00137A8C`

### A. 0x001124FCのdispatch構造

- routine entryは `0x001124FC`。R14へ `0x0043E194` を設定する（`0x00112516`）。
- `0x00112658-0x0011265A` でunsigned byte `byte[0x0043E195]` を読み、35未満か検査する。
- indexを12倍し、table base `0x001DCE4C` に加算する。計算は `index*3` の後に4倍する形で、record strideは12 byte。
- record `+0x08` byteが0ならrecord `+0x00` のfunction pointerをcallする。
- `+0x08` byteがnonzeroならfallback `0x00115BD2` を先にcallし、その後record `+0x00` のfunction pointerをcallする。
- indexが35以上ならcallbackをcallせず、R13=-1側へ進む。

### B. table entryのdecode結果

`0x001DCE4C` から35 records（index 0..34）を12-byte strideでdecodeした。record `+0x00` のcallback pointerは次の通り。

| index | callback `+0x00` |
|---:|---:|
| 27 | `0x0011325E` |
| 28 | `0x00113244` |
| 29 | `0x00113286` |
| 30 | `0x001132B2` |
| 31 | `0x001132DE` |

record `+0x04` にも別pointer fieldが存在するが、今回確認した `0x001124FC` dispatcherは `+0x00` をcall targetとして使用する。 `+0x04` fieldの意味は別途解析対象とする。

この35 recordsの `+0x00`／`+0x04` pointerに `0x0010C4B0` は存在しない。この結果は当該tableだけを対象とし、別table／runtime callback slotからのcaller可能性は除外しない。

### C. 0x001124FCの直接caller

`0x001169AC` 内の `0x001169BC` に、literal pool経由で `0x001124FC` をcallするsiteを確認した。

同routineでは先に次をcallする。

- `0x001169B0`: `0x0012C9CC`
- `0x001169B6`: `0x000BDE76`
- `0x001169BC`: `0x001124FC`

さらに `0x001169A4` から `0x001169AC` へのBSRがあり、`0x001169A8` は `0x001169A4` へ戻るloop構造。従ってこのdispatcher callは当該loop内で反復される静的経路にある。上位の製品イベント意味や、前段2 routineがselectorを設定するかは未確認。

### D. 0x00113244との接続と0x0010C4B0への影響

- table index 28のcallbackが `0x00113244`。
- `0x00113244` は `R4=long[0x0043E1D0]`、`R5=long[0x0043E1BC]` を設定し、`0x00137A38` をcallする。
- `0x00137A38` は `0x0106BE04` 基点の36-byte stride tableを参照し、両index側entryの `+0x02` bit6を検査する。
- table index 31には `0x001132DE` も登録されている。ただしindex 28と31が同一イベントで選択される証拠はない。
- `0x0010C4B0` が `0x0043E1D0` を条件付き更新し、`0x00113244` が同globalをindexとして読む静的データ依存は確認できる。一方、`0x0010C4B0` が `0x001169AC`／`0x001124FC` のloop内で呼ばれること、両者のruntime ordering、同一イベント性は未確認。
- 今回decodeした35-entry tableに `0x0010C4B0` はない。従って、このtableは `0x00113244` のcaller経路を説明するが、`0x0010C4B0` のcallerを説明するものではない。

### 判定・次の調査

**新たに確認できたこと:** `0x00113244` のcallback table entry（index 28）、dispatch routine `0x001124FC`、その直接caller `0x001169AC` のcallsiteを接続した。

**未確認:** `0x0043E195` のwriter／selector生成元、`0x001169AC` のloopを起動する上位caller、`0x0010C4B0` のregister-indirect callerとR4生成元、writerとreaderのruntime ordering。

**次:** `0x0043E195` のwriterと `0x001169AC` の起動条件を追う。同時に `0x0010C4B0` については別dispatch table／RAM callback slotのwriter・登録元を調べる。今回の35-entry tableを `0x0010C4B0` のcallerと誤認しない。


## 2026-12-12 追加調査 — selector byte 0x0043E195の直接store候補

参照ROM listing（ref: data/split-rom-dump-0x4000）:
- ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x108000-0x10BFFF.txt — blob SHA-1 27f5e1c4d6831164e37951dc8a3345b167ce2344
- ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x110000-0x113FFF.txt — blob SHA-1 fbdc1669f2ce65818f2d3ce54d135fe24935e00f

### A. 直接store命令

0x0043E194を指すbase pointerに対し、MOV.B Rn,@(1,Rm)またはbaseを1増やした後のMOV.B Rn,@Rmがあり、実効store先が0x0043E195となる命令を確認した。

| store site | 書込値 | 命令形 | 確認できた周辺条件／処理 |
|---|---:|---|---|
| 0x0010895C | 34 (0x22) | MOV.B R0,@(1,R4) | 0x00108958でR0=34。BRA 0x001089B0のdelay slotでstore。 |
| 0x001091B2 | 15 (0x0F) | MOV.B R0,@(1,R4) | E194 bit maskをR13で検査した後の分岐経路。 |
| 0x0010A478 | 15 (0x0F) | MOV.B R2,@R3 | R3はE194、ADD #1,R3後にstore。 |
| 0x0010A4CC | 15 (0x0F) | MOV.B R2,@R3 | 同じroutine内の別分岐。R3はE194+1。 |
| 0x0010AF32 | 31 (0x1F) | MOV.B R0,@(1,R4) | 0x0010AF2EでR0=31。R13 maskの条件分岐後。 |
| 0x0010BD6A | 33 (0x21) | MOV.B R2,@R3 | 0x0010BD5AでR2=33。R3はE194+1。 |
| 0x00111142 | 9 (0x09) | MOV.B R0,@(1,R4) | 0x00111140でR0=9。直前のbyte比較で32と一致した場合はstoreをskip。 |

各系列ではselector byteを書き込む前にE194 byteを読み、bit0をORで立ててE194へ戻す命令列も確認できる。例: 0x0010A470-0x0010A478、0x0010AF28-0x0010AF32、0x0010BD60-0x0010BD6A、0x0011113A-0x00111142。従ってE194 bit0のsetとE195 selector更新が同じ局所処理内で行われる例が複数ある。

### B. 解釈上の制限

- これは確認したROM listing範囲内の直接store site候補であり、全ROM／全RAM callback経路の網羅を意味しない。
- 各store routineの製品イベント名、UI操作との対応、selector値がいつdispatcherに消費されるかは未確定。
- E194 bit0 setとE195更新が近接することは確認できるが、それだけで0x0010C4B0の実行を引き起こす／同じイベントであるとはいえない。
- 今回のstore候補は0x0010C4B0のcallerではない。Round 69最優先のregister-indirect caller／R4 producer追跡は継続。

### C. 次の追跡

1. 各store siteを含むroutineのentry／上位callerを確定し、selector値34/15/31/33/9の設定条件を命令列で説明する。
2. 0x001124FC dispatcherのselector読出しと各writerの実行順序を追う。index 28（0x00113244）が実際に選択される条件を確定する。
3. 0x0010C4B0は別途、ROM全域のJSR @Rn／JMP @Rnとcallback slot／table経由のtarget register def-useを調べる。selector writer発見をcaller発見と混同しない。


## 2026-12-12 追加調査 — selector store siteの追加検出（0x110000 chunk）

同じlisting（blob SHA-1 fbdc1669f2ce65818f2d3ce54d135fe24935e00f）を0x0043E194のbase pointer参照から再走査し、実効store先0x0043E195となる追加siteを確認した。

| store site | 書込値 | 根拠／局所条件 |
|---|---:|---|
| 0x00110596 | 4 | routine内0x0011050EでR12=4。0x00110592でR12をR0へ移し、BRAのdelay slotでstore。 |
| 0x0011081A | 12 | 0x00110818でR0=12。E194 byte bit0 set後にstore。 |
| 0x001108AC | 10 | 0x001108A2でR4=10、0x001108AAでR4をR0へ移しstore。 |
| 0x0011098E | 14 | 0x0011098CでR0=14。E194 byte bit0 set後にstore。 |
| 0x00110B70 | 0 | 0x00110B52でR4=0となる分岐経路。0x00110B6CでR4をR0へ移し、BRAのdelay slotでstore。 |

0x00110B70の経路は0x00110B48で0x00111164をcallした後、戻り値R0がnonzeroのときR4=0を設定する。戻り値zero側は0x00110B72へ分岐し、このselector storeを通らない。

### 更新したselector store候補一覧

既確認7 siteに今回の5 siteを加え、合計12 siteとなった。

| store site | selector value |
|---|---:|
| 0x0010895C | 34 |
| 0x001091B2 | 15 |
| 0x0010A478 | 15 |
| 0x0010A4CC | 15 |
| 0x0010AF32 | 31 |
| 0x0010BD6A | 33 |
| 0x00110596 | 4 |
| 0x0011081A | 12 |
| 0x001108AC | 10 |
| 0x0011098E | 14 |
| 0x00110B70 | 0 |
| 0x00111142 | 9 |

**重要:** 現在までに確認した12 siteの固定値には28がない。従ってindex 28（callback 0x00113244）を選ぶselector生成元は、この一覧以外のwriter、computed value store、または別の実行経路にある可能性が残る。これは全ROMの網羅調査ではなく、selector=28のwriterが存在しないという結論ではない。

また、これらは0x0043E195のwriterであり、0x0010C4B0のcaller証拠ではない。E1D0 writerのindirect caller／R4 producer追跡は独立して継続する。


## 2026-12-12 追加調査 — 0x10C000-0x10FFFF selector store site

ROM listing: ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x10C000-0x10FFFF.txt（ref data/split-rom-dump-0x4000、blob SHA-1 a9a4f38ea3cfc6823430b4f12e44e95a23727d5d）。0x0043E194へのPC相対ロードを起点に、同じbase registerの+1 offset byte storeを追跡し、次の14 siteを確認した。

| store site | selector value | 直前の値設定 |
|---|---:|---|
| 0x0010C5A6 | 29 | 0x0010C5A2: MOV #29,R0 |
| 0x0010D73C | 4 | 0x0010D738: MOV #4,R0（BRA delay slot） |
| 0x0010D7DA | 23 | 0x0010D7D6: MOV #23,R0（BRA delay slot） |
| 0x0010D90E | 23 | 0x0010D90A: MOV #23,R0（BRA delay slot） |
| 0x0010DAA8 | 23 | 0x0010DAA4: MOV #23,R0（BRA delay slot） |
| 0x0010DDA4 | 23 | 0x0010DDA0: MOV #23,R0（BRA delay slot） |
| 0x0010DF86 | 23 | 0x0010DF82: MOV #23,R0（BRA delay slot） |
| 0x0010E288 | 22 | 0x0010E286: MOV #22,R0 |
| 0x0010E5AE | 25 | 0x0010E5AC: MOV #25,R0 |
| 0x0010E662 | 22 | 0x0010E65E: MOV #22,R0 |
| 0x0010E99A | 25 | 0x0010E996: MOV #25,R0 |
| 0x0010EA2E | 23 | 0x0010EA2A: MOV #23,R0（BRA delay slot） |
| 0x0010EC0E | 4 | 0x0010EC0A: MOV #4,R0（BRA delay slot） |
| 0x0010FE64 | 32 | 0x0010FE62: MOV #32,R0 |

これら14 siteでも、複数経路でE194のbit0をOR #1によりsetしてからE195へselectorを書き込む。

### 集計更新

前回までの12 siteに今回の14 siteを加え、合計26 siteを確認。今回追加分にも固定値28はない。従って「確認済みの26個の直接store siteではselector 28を設定していない」とはいえるが、「selector 28のwriterがROMにない」とは結論できない。調査対象chunkは0x104000-0x107FFFと0x10C000-0x10FFFFを追加し、前者では該当形を検出せず、後者で14 siteを検出した。全ROMの網羅的なstore解析ではない。

今回も0x0010C4B0のcaller／R4 producerは特定していない。selector writer探索とE1D0 writerのindirect caller追跡は別課題として扱う。


## 2026-12-12 追加調査 — ROM listing 0x100000–0x17FFFFの横断literal scan

Round 69の未解決事項（selector base参照と0x0010C4B0の関数ポインタ参照）について、private ROM listingの0x4000-byte chunkを0x100000から0x17FFFFまで横断して文字列検索した。対象は次の32 chunkである。

- 0x100000–0x103FFF、0x104000–0x107FFF、0x108000–0x10BFFF、0x10C000–0x10FFFF
- 0x110000–0x113FFF、0x114000–0x117FFF、0x118000–0x11BFFF、0x11C000–0x11FFFF
- 0x120000–0x123FFF、0x124000–0x127FFF、0x128000–0x12BFFF、0x12C000–0x12FFFF
- 0x130000–0x133FFF、0x134000–0x137FFF、0x138000–0x13BFFF、0x13C000–0x13FFFF
- 0x140000–0x143FFF、0x144000–0x147FFF、0x148000–0x14BFFF、0x14C000–0x14FFFF
- 0x150000–0x153FFF、0x154000–0x157FFF、0x158000–0x15BFFF、0x15C000–0x15FFFF
- 0x160000–0x163FFF、0x164000–0x167FFF、0x168000–0x16BFFF、0x16C000–0x16FFFF
- 0x170000–0x173FFF、0x174000–0x177FFF、0x178000–0x17BFFF、0x17C000–0x17FFFF

### 結果

1. 文字列 `0043E194` の出現は、上記32 chunkでは0件。今回の検索はdisassembly listingに明示されたliteral表記を対象とする。register alias、別base pointer、計算で生成されるaddress、別のstore addressing formまで否定するものではない。
2. `C4B0` の文字列一致は、対象関数の入口 `0x0010C4B0` 以外に、別アドレス `0x0012C4B0`、`0x0013C4B0`、`0x0014C4B0`、`0x0015C4B0`、`0x0016C4B0`、`0x0017C4B0` などのlisting addressとして現れた。これらは命令アドレスであり、`0x0010C4B0` へのpointer referenceではない。
3. `0x0010C4B0` を指す明示的な関数ポインタliteral／直接xrefは、このlisting範囲では検出できなかった。したがってregister-indirect call、RAM callback slot、computed targetの探索は引き続き必要。
4. この横断検索から新しいselector=28 writerも得られていない。既確認26 direct store siteの固定値一覧に28がないという限定的結論は変わらない。

### 解釈上の制限と次の作業

- 文字列検索は静的な明示literalの検出であり、indirect callerの不在証明ではない。
- 次は `JSR @Rn`／`JMP @Rn` のcallsite側から、直前のRn定義、table load、RAM slot loadを追う。callee側のE1D0更新条件とR4のbyte def-useを別々に突き合わせる。
- selector writer探索は補助線として保持し、`0x0010C4B0` のcaller証拠として扱わない。


## 2026-12-12 追加調査 — 間接call命令側からの逆引き（pilot）

0x10C000-0x10FFFF listingを対象に、SH-2の `JSR @Rn`／`JMP @Rn` を抽出した。該当chunkには合計256箇所のindirect call/jump命令がある。数が多く、命令形式だけでは `0x0010C4B0` callerを特定できないため、target registerのdef-use／table load／RAM slot loadを個別に追う必要がある。

### 近傍確認で得た区別

- `0x0010C4B0` 本体の `0x0010C4E4` は `JSR @R3`。直前の `0x0010C4DC` でPC相対literalからR3へ `0x00137524` をロードしているため、これはC4B0がhelperを呼ぶ側のcallsiteであり、C4B0へのcallerではない。
- 同じchunk内の他のindirect call群にも、R4をbyte／小さな整数として設定して直後にcallする形がある（例: `0x0010D4B0` でR4=3、`0x0010D4B2` でR4=2を設定し、`0x0010D4B4`／`0x0010D4BC` で `JSR @R13`）。ただし、この例のtarget R13が `0x0010C4B0` である証拠はなく、caller候補としては未確定。
- `0x0010D56C`／`0x0010D580` もR13を使うが、近傍でR13へ `0x0013AF14` をロードする経路が見えるため、少なくともその経路はC4B0ではない。

### 現時点の結論

- 0x10C000-0x10FFFFのindirect call/jump 256箇所から、`0x0010C4B0` をtargetと確認できたsiteはまだ0件。
- これはtarget registerの全def-useを確定した結果ではなく、当該chunkで命令を列挙し、近傍の一部を確認したpilot段階である。
- 次は、`0x0010C4B0` のアドレスを生成・保持し得るR-register定義（PC-relative literal、table entry、RAM slot、相対offset変換）をcallsite単位で追う。R4の引数定義はtarget registerとは別に記録する。
- selector writer調査はcaller根拠として混ぜない。


## 2026-12-12 追加 — 近接chunkのC4B0 literal target再確認

private ROM listingの次の3 chunkで、PC-relative literalコメント／word表記に `0010C4B0` が現れるかを個別確認した。

- `0x10C000–0x10FFFF`（blob SHA: `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d`）
- `0x108000–0x10BFFF`
- `0x110000–0x113FFF`

3 chunkとも、`= 0010C4B0` または `.word 0010C4B0` の一致は0件。従って、これらの近接範囲でlistingに明示されたPC-relative function-pointer literalは確認できていない。

補助的にGitHub code searchでprivate-data repositoryのdefault branchに対し `0010C4B0`／`10C4B0`／`C4B0` を検索したが0件だった。ただしcode searchはdefault branch対象であり、split-ROM-dump branch上の全chunkを網羅する根拠としては扱わない。今回の根拠は上記3 chunkを直接fetchして調べた結果に限定する。

### 次の絞り込み

- literalがない場合も、table entry／RAM slotからR-registerへtargetをロードする経路は残る。
- 次はindirect callsiteのうち、target registerが直前の関数内で定数／PC-relative load以外から定義されるものを分類し、table index計算とRAM callback slot読み出しを優先する。
- R4の引数値はtarget register解決後に独立してdef-use追跡する。

## 2026-12-12 追加 — indirect-call target registerの部分def-use確認

0x10C000–0x10FFFF listingのJSR/JMP @Rn 256件から、複数の代表箇所でtarget registerの直前定義を確認した。

### 固定targetとして解決できた例

- `0x0010C01A`: R2は `0x00135E34`（PC-relative literal）
- `0x0010C02C`: R3は `0x0010FFCC`（PC-relative literal）
- `0x0010C036`: R2は `0x00135EAE`（PC-relative literal）
- `0x0010C068`: R3は `0x00135E34`（PC-relative literal）
- `0x0010C868`: R1は `0x001101F4`（PC-relative literal）
- `0x0010C896`: R1は `0x000D45C2`（PC-relative literal）
- `0x0010C9B4`: R1は `0x0011048E`（PC-relative literal）
- `0x0010CA62`: R2は `0x000C91F8`（PC-relative literal）

これらは間接call命令だが、targetは実行時RAM slotではなくROM中のliteralから固定値としてロードされる。いずれも `0x0010C4B0` ではない。

### R11 indirect-callの例

- `0x0010CEB0`付近の関数は `0x0010CEC4` でR11へ `0x0013768E` をロードし、`0x0010CEF8`、`0x0010CF06`、`0x0010CF10`、`0x0010CF2A`等で `JSR @R11`。
- `0x0010CFA6`付近の別関数は `0x0010CFC0` でR11へ `0x0013762C` をロード。
- `0x0010D03A`、`0x0010D064`、`0x0010D07E`、`0x0010D088`も同系統のR11 indirect call列に属する。上記ロード値を持つ関数内の呼出しとして追える範囲では、C4B0 targetではない。

### まだ未解決の範囲

これは256件全体のdef-use監査ではなく、代表箇所の部分確認。特にR13/R8などのtarget registerや、関数入口で引き継がれる値、table/RAM由来の値は未解決。従ってcaller未特定という結論は変わらない。

次は、残りのindirect callをtarget registerごとに分類し、関数入口での引数・保存復帰値と、メモリ経由ロードを優先して追跡する。R4引数解析はtarget解決と分離して継続する。

## 2026-12-12 追加 — R8/R10/R13 indirect-call target解決

前回未解決扱いとしていたtarget registerについて、呼出し箇所の前方定義を追加確認した。

### R8 callsite群（0x10C3B6 / 0x10C418 / 0x10C45E）

- 共通の関数内で `0x0010C35C` に `MOV.L @(52,PC),R8`。
- literal `0x0010C394` の値は `0x001361D6`。
- したがって上記3 callsiteのtargetは `0x001361D6`。RAM callback slot由来ではない。

### R10 callsite群（0x10D22A / 0x10D286 / 0x10D32E / 0x10D33E / 0x10D38A）

- 関数入口 `0x0010D10C` から始まる関数内で `0x0010D124` にR10へ `0x0013B08A` をロード。
- 後続の上記callsiteは同じ関数内でR10をtargetとして使用する。
- R10の値は関数内で他の用途にも使われる可能性があるため、全callsiteで同一値が維持されるかの厳密な全経路解析は別途必要だが、確認した直近範囲では再定義を検出していない。

### R13 callsite群（0x10D4B4 / 0x10D4BC / 0x10D56C / 0x10D580）

- `0x0010D490` でR13へ `0x0013AF14` をロードし、直後の `0x0010D4B4`／`0x0010D4BC` が `JSR @R13`。
- 別関数でも `0x0010D558` でR13へ `0x0013AF14` をロードし、`0x0010D56C`／`0x0010D580` が `JSR @R13`。
- よってこれらのR13 callsiteは `0x0010C4B0` ではなく `0x0013AF14` を呼ぶ。

### 追加で確定した点と限界

今回解決したR8/R10/R13の例は、いずれもPC-relative literalで固定targetを設定するパターン。これらはC4B0 caller候補から除外できる。ただし0x10C000–0x10FFFFの256件すべてを解析したわけではなく、未調査のR-registerや別関数から渡されるtargetは残る。C4B0 caller未特定の結論は維持する。

## 2026-12-12 追加 — R9/R12/R14 indirect-call監査

0x10C000–0x10FFFFのlistingで `JSR/JMP @R9`、`@R12`、`@R14` を再検索した。

- 該当はR9の `0x0010EBC6 JSR @R9` 1件のみ。
- R12またはR14をtargetとするJSR/JMPは、このchunk内では0件。
- R9は関数 `0x0010EA90` 内の `0x0010EAC6` で `MOV.L @(224,PC),R9` により設定され、literal `0x0010EBA8` は `0x000C91F8`。そのため `0x0010EBC6` のtargetは `0x000C91F8` であり、C4B0ではない。
- 同じ関数内の `0x0010EACA` ではR3に `0x0011033C` を設定し、別の通常JSRを行う。R9 targetとは別経路。
- なお `0x0010EBC6` の遅延スロット `0x0010EBC8` で `R4=29` が設定される。これはこのcallの引数設定だが、targetは0x000C91F8であり、C4B0のR4引数ではない。

### 結論・限界

今回のchunkではR9/R12/R14 targetのうち唯一の該当callを固定アドレスに解決できた。これで当該3 register群からC4B0への直接間接call候補は見つからなかった。ただし対象は0x10C000–0x10FFFFのlistingに限定され、他chunkや別の呼出し規約、関数ポインタtable経由の呼び出しを排除しない。C4B0 caller未特定は維持する。

## 2026-12-12 追加 — 隣接chunk (0x100000–0x103FFF / 0x110000–0x113FFF) の間接callパイロット

private listingの2 chunkを取得し、`JSR/JMP @Rn` と文字列 `10C4B0` を走査した。両chunkともlisting上に `10C4B0` の直接literalヒットはない。間接callは多数存在し、全件def-use解決は未実施。

### 個別に確認した経路

- `0x00102E18` 内のR12:
  - `0x00102E44` でR12 = `0x000CF3EC`。
  - `0x00102F00` の別分岐でR12 = `0x000CED52`。
  - それぞれ後続の複数の `JSR @R12` はこれらの固定アドレスをtargetとする。
- `0x00103040` 付近のR13:
  - `0x00103040` でR13 = `0x000CF044`。
  - `0x0010304E`、`0x00103068`、`0x001030AA` の `JSR @R13` はこのtargetを使う（同関数内でR13の再定義を確認していない範囲）。
- `0x00100C80` 近辺にはR13 indirect call群があるが、今回の切り出しではR13の関数入口定義を確定していないため、target未解決として保留。

### 解釈

上記で固定アドレスへ解決したR12/R13経路は `0x0010C4B0` ではない。一方、これらのchunkには多数の他の間接callがあり、ここでの抽出・個別確認は全件監査ではない。今回の直接literal検索の不検出も、table/RAM slot/計算target経由の呼び出しを排除しない。C4B0 callerは未特定のまま。

## 2026-12-12 追加 — 0x00100C80のR13定義元を確定

前回未解決としていた0x00100C80近辺のR13 indirect call群を、関数入口側まで逆追跡した。

- 関数の保存処理は0x00100BF4付近から始まる。
- 0x00100C0E: `MOV.L @(56,PC),R13`。literal位置0x00100C48の値は `0x000CED52`。
- 同関数内の0x00100C80、0x00100CA8、0x00100CB6、0x00100CC4、0x00100D1C、0x00100D32等の `JSR @R13` は、このR13値をtargetとする。確認範囲内にR13再定義はない。
- 0x00100C32–0x00100C3Aには `SHLL R0`、`MOVA`、`MOV.W @(R0,R1),R0`、`BRAF R0` の相対分岐テーブルがある。これはJSR @Rn型の関数ポインタ呼び出しと分けて解析する必要がある。

結論: このR13 call群は `0x000CED52` を呼び、`0x0010C4B0` callerではない。C4B0 caller未特定は維持。

## 2026-12-12 追加 — 0x100C32相対分岐テーブルの解決

Sh-2の `BRAF R0` は命令アドレス+4を基準にR0を加算する。0x100C32でR0を2倍し、0x100C38でテーブルからワードを読み、0x100C3AでBRAFする経路を対応付けた。

- BRAF基準PC: 0x100C3E
- MOVAで得るテーブル基点: 0x100C58
- R4(=0x0043E095から読み込んだ値)が0〜9のとき、テーブル値と分岐先:
  - 0: +0x002E -> 0x100C6C
  - 1: +0x0032 -> 0x100C70
  - 2: +0x0036 -> 0x100C74
  - 3: +0x003E -> 0x100C7C
  - 4: +0x004C -> 0x100C8A
  - 5: +0x0066 -> 0x100CA4
  - 6: +0x0074 -> 0x100CB2
  - 7: +0x0082 -> 0x100CC0
  - 8: +0x0090 -> 0x100CCE
  - 9: +0x00F0 -> 0x100D2E
- 0x100C2Aの比較で値が10以上なら0x100D40へ分岐し、テーブル外参照を回避する。

各分岐先は同関数内の個別処理ブロック。複数のブロックがR13経由で `0x000CED52` を呼ぶ。これは `0x0010C4B0` ではない。

### 同じ関数内の第2相対分岐テーブル
0x100E8C開始の別dispatchも確認。R4を0〜9に制限し、0x100E9Cでテーブル基点0x100EACを得て、0x100E9Eでワードを読み、0x100EA0でBRAFする。
- BRAF基準PC: 0x100EA4
- 値0〜9の分岐先: 0x100EC0, 0x100EC4, 0x100EC8, 0x100ECC, 0x100EDC, 0x100EEC, 0x100EF0, 0x100EF6, 0x101002, 0x101018。
- こちらはR13=0x000CE90C、R14=0x000CEEA8、R9=12の設定を使う別dispatch。C4B0への接続は確認されていない。

注: 2つ目の表の分岐先はlistingのワード値からSH-2 BRAFのPC相対規則で算出。個別ブロックの機能意味は未確定。

## 2026-12-12 追加 — 0x104000–0x107FFF の間接呼出しパイロット走査

private-data repo の listing chunk `0x104000–0x107FFF` を走査。
- listing中に `0x0010C4B0` / `10C4B0` / `C4B0` の明示的なリテラル一致は0件。
- `JSR @Rn` / `JMP @Rn` は合計333箇所を抽出。
- これは間接呼出し命令の抽出数であり、全333箇所について呼出し元レジスタのdef-useや実行時ターゲットを確定したものではない。
- 冒頭の `0x10401E`, `0x10403E`, `0x104054` はいずれも `JSR @R12`。関数開始位置・R12定義がchunk境界より前にある可能性があり、このchunk単独ではターゲット未確定。
- `0x1040C0` は `JSR @R2`、直前の `0x104090` でR2=`0x000CF044` をロード。C4B0ではない。
- `0x1040D4` / `0x1040E0` はR3経由。0x1040D2でR3=`0x000D1060`、0x1040D8でR3=`0x001068A4` をロードしており、いずれもC4B0ではない。
- `0x104102` / `0x104110` はR11経由で、0x1040CCでR11=`0x000BED0A` をロード。
- これらは冒頭の代表例に対する個別解決であり、残りの329箇所を解決したという意味ではない。
- 直接リテラルがないことは、RAM callback、テーブル、計算アドレス、レジスタ経由のC4B0呼出しを否定しない。

次段階: 333箇所を関数単位に分割し、chunk境界をまたぐレジスタ定義を含めてターゲットを追跡する。C4B0のcaller探索とselector byte探索は混同しない。


## 2026-12-12 追加 — 0x108000 chunkのindirect-call target追跡

参照ROM listing:
- path: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x108000-0x10BFFF.txt`
- ref: `data/split-rom-dump-0x4000`
- blob SHA-1: `e0d20a35a234e3c6fe537aaa1606c5ec60749f63`

### 確認したcallsite

1. `0x00108008 JMP @R3`
   - 直前routine内の `0x00107FFC` がR3へ `0x000FA1C4` をPC-relative literal loadする。
   - `0x00108000-0x00108006` は保存registerのrestoreであり、R3を変更しない。
   - よってこのtail-call targetは `0x000FA1C4`。C4B0ではない。

2. `0x00108054`／`0x0010806A`／`0x0010807C JSR @R13`
   - routine entry `0x0010800C` の処理中、`0x0010801E` でR13へ `0x000D44C0` をPC-relative literal loadする。
   - 3 callsiteまでの間にR13の再定義はない。
   - よって3 callsiteのtargetは `0x000D44C0`。C4B0ではない。
   - call条件はそれぞれ `0x00421579` のbyte値や入力R4の値による分岐で制御されるが、製品上のevent名は未確定。

3. 同chunkのindirect call/jumpは292件を抽出した。今回の個別確認は上記siteを含む一部であり、292件全体のdef-use完了を意味しない。

### 判定

このchunkで今回解決した上記4 callsiteは `0x0010C4B0` へのcallerではない。特に `0x00108008` は直前chunkから続くtail-callであり、chunk先頭だけを見てR3の値を未定義扱いしないよう、前chunkの末尾まで確認した。

未解決のcallsiteについては、関数境界をまたぐregister provenanceとbranch pathを確認するまでtargetを確定しない。R4引数の追跡はtarget registerの追跡と分離する。


## 2026-12-12 追加 — 0x0011267A／0x0011269Aのtarget sourceを確定

参照ROM listing:
- path: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x110000-0x113FFF.txt`
- ref: `data/split-rom-dump-0x4000`
- blob SHA-1: `fbdc1669f2ce65818f2d3ce54d135fe24935e00f`
- 確認範囲: `0x001124FC-0x001126CA`

### A. dispatcher entryとtable address生成

`0x001124FC` routineは次を初期化する。

- `0x00112508`: R12 = `0x00042240`
- `0x00112510`: R13 = `0x0043E236`
- `0x00112516`: R14 = `0x0043E194`
- `0x00112518`: R3 = `0x001261EE`（初期化helper）
- `0x0011251C`: delay slotでR11 = 2

後段 `0x00112638` では `byte[0x0043E194]` をR4へ読み込み、unsigned byte化する。selector indexは `byte[0x0043E195]` から取得する。

`0x00112660-0x00112670` はselectorを12倍し、base `0x001DCE4C` を加えてR11へrecord addressを設定する。したがってR11はRAM callback slotではなく、ROM上の12-byte stride table entryを指す。

### B. 2つのindirect call経路

- `0x00112672` でrecord `+0x08` を検査。
- zeroの場合、`0x00112678 MOV.L @R11,R13` → `0x0011267A JSR @R13`。targetはtable record `+0x00` のcallback pointer。
- nonzeroの場合、`0x00112682` でfallback `0x00115BD2` をcallし、`0x00112688-0x00112698` で同じselectorからrecord pointerを再計算して `MOV.L @(R0,R13),R13`、`0x0011269A JSR @R13`。こちらもrecord `+0x00` のcallback pointerをcallする。
- indexが35以上なら `0x001126A8` でR13=-1を設定し、table callbackへ進まない。

### C. 0x0010C4B0との照合

既存Round 69でdecode済みの35-entry table（`0x001DCE4C`、12-byte stride）を照合した。

- index 28: callback `0x00113244`
- index 31: callback `0x001132DE`
- index 0..34のrecord `+0x00) callback pointerに `0x0010C4B0` は存在しない。

従って `0x0011267A`／`0x0011269A` はselector dispatcherからcallbackを呼ぶ既知経路であり、`0x0010C4B0` のcallerではない。このtableに対する照合結果であり、別table／別callback registration経路の可能性までは否定しない。

### D. R4とindex 28の生成・消費境界

- dispatcher側のR4は `byte[0x0043E194]` の状態byte。callback selectorは別byte `byte[0x0043E195]`。
- index 28を選択した場合のcallback targetは `0x00113244`。同callbackはentry後にR4=`long[0x0043E1D0]`、R5=`long[0x0043E1BC]` を設定して `0x00137A38` をcallする（既存確認事項）。
- したがってdispatcher callsiteのR4は、`0x00113244` が後段へ渡すE1D0 indexではない。E1D0はcallback内で別途loadされる。
- `0x0010C4B0` のR4はcallerから受けるbyteを7-bit化したindexであり、`0x0106BE04` table lookupに使われる。dispatcher側R4（E194 byte）と同一値・同一意味と結論する根拠はない。

### 判定

**確認済み:** dispatcherのindirect target sourceはROM table `0x001DCE4C`。index 28は `0x00113244`、index 31は `0x001132DE`。この35-entry tableに `0x0010C4B0` はない。

**未確認:** `0x0043E195` を28にするwriter／実行条件、`0x001169AC` loopの起動元、`0x0010C4B0` の別dispatch／register-indirect callerとR4 producer、E1D0 writerとreaderのruntime ordering。

**次:** selector=28 writerの探索は `0x0010C4B0` caller探索と分離する。主タスクは他のROM/RAM callback registration・computed dispatch経路に対するC4B0 target追跡を続ける。


## 2026-12-12 追加 — 0x110000 chunk内の残るindirect-call target区別

参照ROM listing:
- path: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x110000-0x113FFF.txt`
- ref: `data/split-rom-dump-0x4000`
- blob SHA-1: `fbdc1669f2ce65818f2d3ce54d135fe24935e00f`

このchunkから `JSR @Rn`／`JMP @Rn` を275箇所抽出し、C4B0候補に関係するregister provenanceを確認した。

- `0x001124FC` dispatcher内のR13 callは、entryでR13=`0x000C66BE` を設定したhelper call、または既知ROM callback table `0x001DCE4C` から得たcallback pointerである。後者はindex 0..34のtable entryを使い、index 28=`0x00113244)、index 31=`0x001132DE`。このtableにC4B0はない。
- `0x00112540`／`0x00112562`／`0x00112588` 等のR12 callは、routine entry `0x001124FC` の `0x00112508` で設定されるR12=`0x00042240`。C4B0ではない。
- `0x00112BC2`／`0x00112BD2`／`0x00112BE6` のR12 callは、routine `0x00112B88` 内の `0x00112BBE` で設定されるR12=`0x0014716C`。
- `0x00112DC6`／`0x00112DCE`／`0x00112DDC` のR12 callは、routine `0x00112D30` 内の `0x00112D40` で設定されるR12=`0x0014716C`。
- 上記の固定targetは、今回確認した経路ではいずれもC4B0ではない。

### 判定と範囲

このchunkで抽出した275箇所すべてについてtarget registerの全path def-useを完了したわけではない。上記は対象関数のentry／prologueからtargetが確定できた関連site、および既知callback table経路の確認結果である。未確認siteは未解決のまま保持し、target不存在とは扱わない。

またdispatcher側のR4は `byte[0x0043E194]` をunsigned byteとして読み込んだ状態値であり、selector index `byte[0x0043E195]` とは別である。index 28 callback `0x00113244` は内部で `long[0x0043E1D0]` をR4へ再loadする。従ってdispatcherのR4をE1D0の生成元と解釈しない。

**次:** C4B0 caller探索は別のcomputed dispatch／callback registration経路へ戻す。既知 `0x001DCE4C` dispatcherはC4B0 caller候補から除外し、R4 byte producerはcaller targetが確定したsiteに限定して逆追跡する。


## 2026-12-12 追加 — 0x001DDEFC jump tableの新規確認

重複確認:
- Round 69記録内に `0x001DDEFC`／`0x0011AAC0` の記録なし。
- GitHub docs branch内検索でも両addressの既存記録なし。

参照ROM listing:
- code: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x118000-0x11BFFF.txt`
- table: `ram-dumps/chunks-0x4000-0x00180000-0x00200000/0x1DC000-0x1DFFFF.txt`
- ref: `data/split-rom-dump-0x4000`

### Dispatch sequence

`0x0011AABC-0x0011AACA`:

- `0x0011AABC`: R3 = `0x0043E8D7`
- `0x0011AABE`: R0 = byte[`0x0043E8D7`]
- `0x0011AAC2`: EXTU.B R0,R0
- `0x0011AAC4`: SHLL2 R0 (index * 4)
- `0x0011AAC6`: R0 = long[`0x001DDEFC` + index*4]
- `0x0011AAC8`: JMP @R0

これはbyte selectorによる4-byte strideのjump tableである。selector上限チェックはこのstub内では見えず、index byteが有効範囲に制限されるかはwriter／呼出側を別途調べる必要がある。

### Table contents

`0x001DDEFC` から連続する32-bit entriesを確認。index 0..32はすべてROM code addressを指し、targetは以下。

| index | target |
|---:|---:|
| 0 | 0x00117968 |
| 1 | 0x00117B86 |
| 2 | 0x00117D50 |
| 3 | 0x00117EF4 |
| 4 | 0x00118106 |
| 5 | 0x001182F8 |
| 6 | 0x00118850 |
| 7 | 0x00118854 |
| 8 | 0x00118858 |
| 9 | 0x0011885C |
| 10 | 0x001188A6 |
| 11 | 0x00118BE2 |
| 12 | 0x00118CEA |
| 13 | 0x00119060 |
| 14 | 0x001191BA |
| 15 | 0x001194F6 |
| 16 | 0x001196CC |
| 17 | 0x0011929E |
| 18 | 0x00119868 |
| 19 | 0x0011986C |
| 20 | 0x00119870 |
| 21 | 0x00119874 |
| 22 | 0x00119878 |
| 23 | 0x0011987C |
| 24 | 0x00119880 |
| 25 | 0x00119884 |
| 26 | 0x00119888 |
| 27 | 0x0011988C |
| 28 | 0x00119890 |
| 29 | 0x00119894 |
| 30 | 0x0011A2AA |
| 31 | 0x0011AEFC |
| 32 | 0x0011AFA4 |

index 33以降は `0x32303030` 等のASCII／データ領域に移るため、この連続領域全体をfunction pointer tableと誤認しない。少なくとも0..32が連続したcode target群である。

### C4B0 caller hypothesisとの関係

index 0..32の全targetは `0x0010C4B0` ではない。従ってこのtableは今回の目的addressへの直接jump sourceではない。別のtable base／別selectorのdispatchが存在する可能性は残る。

`0x0043E8D7` のwriter、index有効範囲、`0x0011AABC` へのcaller、および各target内からの二次callは未確認。これらはC4B0 caller探索の優先順位を下げ、まず他のindirect target sourceを探す。

**次:** `0x0011C000-0x0011FFFF` chunkを走査し、indirect call/jumpのtarget register provenanceを分類する。既知の `0x001DCE4C` dispatcherおよび `0x001DDEFC` jump tableは照合済み候補として除外する。


## 2026-12-12 追加 — 0x11C000 chunkのindirect-call/jump走査

参照ROM listing:
- path: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x11C000-0x11FFFF.txt`
- ref: `data/split-rom-dump-0x4000`
- blob SHA-1: `2966f7dea584d4812a10d194365246efc3da9392`

### Scan result

このchunkで `JSR @Rn`／`JMP @Rn` を151箇所抽出した。これはsite数であり、151件すべての全path def-use解析完了を意味しない。

今回、C4B0 caller候補の有無を判定するため、register provenanceが明確なsiteを優先して確認した。

- `0x0011D590`: R13 = `0x0011D4EE`。同routineの `0x0011D5C2`／`0x0011D5CA JSR @R13` は両方ともtarget `0x0011D4EE`。
- `0x0011D5E8`: R12 = `0x0011D4EE`。`0x0011D60A`／`0x0011D61A`／`0x0011D622 JSR @R12` は同targetを使用。各siteの条件分岐は異なるが、targetは同一。
- `0x0011D2A4`／`0x0011D2B8` 等のR1 callはPC-relative literalから `0x0012B29C`／`0x0012CE9C` をロードする固定target群。隣接call `0x0011D2C8`／`0x0011D352` は `0x000AB2F6`。
- `0x0011D78C` のR3=`0x0011E038`、`0x0011D79C` のR3=`0x0011DC34` はそれぞれ固定targetのtail jump。
- `0x0011DE94` のR10=`0x00115EAE`。loop内 `0x0011DEBC JSR @R10` はこの固定targetをcallする。
- `0x0011DF28` のR2=`0x0011D4B2` は固定targetへのjump。
- `0x0011CED4` はR0=`0x0011A770` へのjump。続く `0x0011CEE0` はR0=`0x00000BD4` へのjump。

上記の確定targetに `0x0010C4B0` はない。

### 保留site

- `0x0011D5C2` 等のtarget registerはcaller entryでliteral loadされており、RAM上のfunction pointerではない。
- `0x0011DFA8`／`0x0011DFB6` 等、直近window内だけではtarget registerの定義を解決できないsiteは、function entry／branch predecessorまで戻っていないため未解決扱い。
- `0x0011D794`／`0x0011D7A0` は直前にR3へliteral loadがあるが、branch delay slotとrestore pathを含むため、個々のpathの確認を続ける。
- 151件全体を除外済みとはしない。

### C4B0文字列検索

private-data repositoryのlistingに対して `0010C4B0` と `0x0010C4B0` のGitHub検索も行ったが、該当結果なし。これはlisting内の表記・index制約に依存するため、網羅的な不在証明ではない。

**次:** `0x0011C000` chunkの未解決register provenanceをfunction entryまで遡って分類し、特にR9/R10/R11/R12/R13のindirect siteを解決する。その後、次chunkへ進む。既知の固定target群はC4B0 caller候補から除外する。


## 2026-12-12 追加 — 0x120000 chunkのindirect-call/jump走査

参照ROM listing:
- path: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x120000-0x123FFF.txt`
- ref: `data/split-rom-dump-0x4000`
- blob SHA-1: `f9c51cd63af4948af7ddd6336447f55b6af6b9e0`

### Scan result

このchunkから `JSR @Rn`／`JMP @Rn` を173箇所抽出。site数であり、全173件の全path解析完了を意味しない。

優先して確認したtarget provenance:

- `0x001200E6` R2=`0x00134354` → `0x001200E8 JSR @R2`。R4はdelay slotでR14。
- `0x001200F8` R2=`0x00134478` → `0x001200FA JSR @R2`。
- `0x0012013E` R3=`0x00132150` → `0x00120140` call。
- `0x0012021A` R3=`0x000AD2E8`、`0x00120266` R3=`0x000AD336`、`0x0012029C` R3=`0x000AD384` はそれぞれ固定target。
- `0x001202E2`／`0x00120328` のR3=`0x000C0A94`。同じroutine周辺の別R3 callは `0x0012A7C2`。
- `0x001204EC` R3=`0x000AD20C` → `0x00120512 JSR @R3`。直前にR4は `0x00410F24` の2-byte valueを連結して生成されるが、call target R3はこの値から作られていない。
- `0x001206EC` R3=`0x0012A852` → `0x001206F2 JSR @R3`。R13は `0x00410F6D` をbaseとするbyte tableから取得し、delay slotでR4へ渡す。
- `0x0012072C`／`0x0012073C` R3=`0x000C0A94`。
- `0x00120A34`／`0x00120A3A`／`0x00120A40` はそれぞれ `0x0012A570`／`0x00130D3E`／`0x0012BE30` へのtail jump。
- `0x00120A5C` R3=`0x00130942`、`0x00120A78` R3=`0x00130910`。これらはR4に `0x00428D64 + index*0x0134` のrecord addressを作ってtail jumpするが、targetは固定である。
- `0x00120A84`／`0x00120A90`／`0x00120A98` は `0x000ACC8C`／`0x0012A570`／`0x0012A81C` への固定call/jump。

### 判定

今回解決した上記siteのtargetはすべて固定literal由来で、`0x0010C4B0` ではない。record addressやindexをR4に構築していても、indirect target registerとは別である点を確認した。

残りsiteのうち直近windowで定義が見つからないものは、function entryまで戻っていないため未解決。chunk全体のcaller不存在を証明したものではない。

**次:** `0x00124000-0x00127FFF` chunkを同じ方法で走査する。R3の固定literal targetが多い範囲では、call targetと引数R4のdataflowを混同しない。


## 2026-12-12 追加 — 0x124000 chunkのindirect-call/jump走査

参照ROM listing:
- path: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x124000-0x127FFF.txt`
- ref: `data/split-rom-dump-0x4000`
- blob SHA-1: `2f73da78ffbce8b5f27c35e7b145422f8960be9c`

### Scan result

このchunkから `JSR @Rn`／`JMP @Rn` を210箇所抽出。site数であり、全siteのpath-sensitive def-use解析完了を意味しない。

今回確認したtarget:

- `0x0012400E` R3=`0x000C63E2` → `0x00124010` call。
- `0x0012406C` R3=`0x00145398` → `0x0012406E` call。
- `0x0012408C` R3=`0x000C63E2` → `0x0012408E` call。
- `0x001240D4` R12=`0x0012C5FC`。同routineの `0x001240E2`／`0x001240F2`／`0x00124102`／`0x00124112` はR12固定targetをcallする。
- `0x0012426A` R2=`0x000C63E2` → `0x0012426C` call。
- `0x0012433C` R1=`0x0012C94C` → `0x0012433E` call。
- `0x00124352` R2=`0x000C4DEC` → `0x00124354` call。
- `0x00124434` R3=`0x00042240`、`0x0012443E` R2=`0x000C502E`、`0x00124448` R3=`0x00145AEC`。
- `0x001244C6` R2=`0x0014523C`、`0x001244D4` R3=`0x00145398`。後続の同routine内callsも同じ2固定targetを繰り返す。
- `0x00124490` でR8=`0x00134FA8` を設定し、`0x00124506`／`0x0012454E`／`0x00124596` 等の `JSR @R8` はこの固定targetをcallする。
- 同routineの他の固定targetは `0x00134AA8`、`0x00134A48`、`0x000432E0`、`0x000423E8`。
- `0x00124840` R2=`0x0014523C`、`0x0012484C` R2=`0x00145398`。この後の反復callも同じtarget群。
- `0x00124876` R3=`0x000C502E`、`0x0012487C` R3=`0x00134FA8`、`0x001248A6` R3=`0x000432E0`。
- `0x001248F8`／`0x00124982`／`0x001249CE` R1=`0x00134E52`。
- `0x00124A20` R3=`0x00134A48`、`0x00124A28` R2=`0x000432E0`、`0x00124A30` R8=`0x00134FA8`。
- `0x00124A58` R3=`0x00121252` はdescriptor-like slotへ保存され、`0x00124A5E` R3=`0x00042240`、`0x00124A66` R2=`0x000C502E`。

### 判定

今回解決したtargetはすべて固定literal由来で、`0x0010C4B0` ではない。特に `0x00124506` 等のR8 callはregister-indirect形式だが、routine内でR8=`0x00134FA8` と設定されるためC4B0 callerではない。

`0x00124A58` の `0x00121252` は `0x00C4` offsetのslotへ書き込まれるfunction-like pointerである。これはdispatch registration候補として記録するが、登録先base R1の生成元とslot利用側は未確認。現時点でC4B0との関係はない。

未解決siteはfunction entry／分岐 predecessorまで追跡する必要があり、このchunk全体のcaller不存在を証明したものではない。

**次:** `0x00128000-0x0012BFFF` chunkへ進む。併せて、`0x00121252` が保存される `+0x00C4` slotのbase pointerとconsumerを後続chunkで照合する。


## 2026-12-12 追加 — 0x128000 chunkのindirect-call/jump走査

参照ROM listing:
- path: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x128000-0x12BFFF.txt`
- ref: `data/split-rom-dump-0x4000`
- blob SHA-1: `209f785aa6fe64c91ae5ccff1924d43594358e2f`

### Scan result

このchunkから `JSR @Rn`／`JMP @Rn` を125箇所抽出。全siteの完全なpath-sensitive解析ではなく、caller候補を絞るためtarget provenanceを確認した。

- `0x00128264` R3=`0x0012B0A4`、`0x00128290` R3=`0x0012C360`、`0x0012829A` R3=`0x0012AFCE` は固定target。
- `0x00128444` R3=`0x0012C7B0` → `0x00128462 JSR @R3`。次の `0x00128468` R3=`0x0012C08A` → `0x00128474` call。
- `0x00128518` R3=`0x00128E78`、`0x0012852C` R3=`0x0012A404`、`0x0012857C` R3=`0x00127E08`、`0x00128584` R3=`0x001280B0`。
- `0x001285C0` R3=`0x00129CB0`、`0x001285CA` R2=`0x0012A0FC`、`0x00128670` R2=`0x0012B06C`。
- `0x001286DC` R3=`0x0012C110` → `0x001286F6 JMP @R3`。targetはdescriptor contents由来ではなくliteral固定。R4/R5/R6/R7はdescriptorから取得した引数。
- `0x00128694` R3=`0x0012B794`。
- `0x00128CE0`／`0x00128D08` R2=`0x0014523C`、`0x00128CEC`／`0x00128D16` R2=`0x00145398`。
- `0x00128EEC` R3=`0x0012C7FC`。
- `0x00129270` R2=`0x0011569C`、`0x00129278` R3=`0x0012C7FC`、`0x001292AC` R3=`0x001156B4`。
- `0x00129614` R3=`0x00132150`、`0x00129622` R3=`0x0012A570`、`0x00129650` R3=`0x0012C5FC`。
- `0x001296EA`／`0x001296F0`／`0x001296F6` のtargetはそれぞれ `0x0012C4BC`／`0x0012E198`／`0x0012981C`、`0x001296FC` は `0x00127704` へjump。
- `0x0012970A` R3=`0x0012E206`。
- `0x00129908` R3=`0x0012A404`、`0x00129910` R2=`0x0012E484`。
- `0x001299E2` R1=`0x0012B06C`。
- `0x00129A3A` R2=`0x0012A1B8`、`0x00129A58` R2=`0x0012B81C`、`0x00129A6A` R3=`0x0012C01A`。
- `0x00129AA6` R2=`0x00128710`、`0x00129ABE` R3=`0x0012806A`、`0x00129AE0` R3=`0x00127E08`、`0x00129AF8` R2=`0x0012E714`。
- `0x00129BA0` R2=`0x0012C8DC`、`0x00129C50` R2=`0x0012C86C`、`0x00129D68` R3=`0x0012C8A4`。
- `0x00129EAC`以降の複数callと `0x00129FAC`以降の複数callは、同一literal target `0x0014523C` を繰り返し使用する。

### C4B0との関係

今回確定したtargetは `0x0010C4B0` ではない。descriptor由来の引数を設定してから固定targetへjumpする例（`0x001286F6`）があり、引数が動的であることとcall targetが動的であることを区別できた。

直近windowでregister definitionが解決できないsiteは未解決として残す。125箇所すべてのcaller不存在を証明したわけではない。

**次:** `0x0012C000-0x0012FFFF` を走査する。前chunkで見つかった `0x0012C4BC`／`0x0012C5FC` 等のconsumer／producer関係も、必要に応じて後続コードと照合する。


## 2026-12-12 追加 — 0x0043DADC callback slotのwriter／caller確定

### A. slot readerとcallsite

ROM listing `0x00114000-0x00117FFF`:
- `0x00116CD4`: R9 = `0x0043DADC`
- `0x00116D0E`: R3 = `0x0043DADC`
- `0x00116D10`: R1 = `long[0x0043DADC]`、nonzero check
- `0x00116D16`: R1 = `long[R9]`（同じslot）
- `0x00116D18`: `JSR @R1`
- `0x00116D1A`: delay slotでR4 = R15
- 2つ目の経路は `0x00116D5A-0x00116D64`。同じslotを読み、`0x00116D64 JSR @R1`、delay slot `0x00116D66 MOV R15,R4)。

したがってこのcallbackにはstack context pointer（R4=R15）が渡される。これは `0x0010C4B0` の既知R4用途（下位byteを7-bit indexとして扱う）とは異なる引数形であり、このslotをC4B0 callerとする根拠はない。

### B.唯一確認できたliteral writer

ROM listing `0x00040000-0x00043FFF`:
- `0x00042570`: R3 = `0x0043DADC`
- `0x00042572`: `MOV.L R4,@R3` — R4をcallback slotへstoreする。

全126 ROM chunk（`[0x000000,0x1F6000)`）で `0x0043DADC` のabsolute literal xrefを走査した結果、検出は次の4箇所のみ。
- writer `0x00042570)
- reader側literal load `0x00116CD4)、`0x00116D0E)、`0x00116D5A)

### C. writerへのcallerとR4値

同じ全126 chunkで `0x00042570` のabsolute literal xrefを走査。検出したcallerは次の4箇所で、すべて `0x000AC000-0x000AFFFF` chunk内。

| caller callsite | R4 at call | 意味 |
|---|---:|---|
| `0x000AF3D0` | `0x000AEF54`（直前 `0x000AF3CC` literal load） | callback登録 |
| `0x000AF414` | `0x00000000`（delay slot `MOV #0,R4`） | slot clear |
| `0x000AF506` | `0x00000000`（delay slot `MOV #0,R4`） | slot clear |
| `0x000AF5D0` | `0x00000000`（delay slot `MOV #0,R4`） | slot clear |

このため、今回発見した全literal callerに限れば、slotへ登録されるnonzero targetは `0x000AEF54` のみ。clear callerは3箇所。別のalias経由storeがないことまでは、このliteral xrefだけでは証明しない。

### D. registered handlerの引数形

`0x000AEF54` は保存registerを積んだ後、`0x000AEF70 MOV.B @R4,R14` でR4が指すcontext dataを読む。よって `0x00116D18/0x00116D64` のR4=R15と整合する。C4B0の7-bit scalar index入力とは異なる。

このhandler bodyで確認したindirect callは、R12=`0x010001BC`、R2/R3=`0x000AFC74` 等の別targetであり、C4B0への直接callは今回のbody範囲では見つからない。helper先の全経路がC4B0へ到達しないという意味ではない。

### E. PART+ snapshotでのslot値

`ram-dumps/README.md` のPART-operation snapshot群をbase64で読み、各262,144-byte imageのoffset `0x3DADC`（RAM address base `0x00400000` を適用した `0x0043DADC`）を確認した。baseは既知の `0x0042158F` がoffset `0x2158F` で `00/10/20/30/40/41` になることで検証した。

| snapshot | `0x0042158F` | `0x0043DADC` |
|---|---:|---:|
| baseline-before-part-00 | `00` | `00000000` |
| after-part-plus-16 | `10` | `00000000` |
| after-part-plus-32 | `20` | `00000000` |
| after-part-plus-48 | `30` | `00000000` |
| after-part-plus-64 | `40` | `00000000` |
| after-part-plus-65 | `41` | `00000000` |

この6 capture時点ではcallback slotはclear状態。これだけで通常動作中の一時登録がないとは結論しない。

### 判定

**確認済み:** `0x00116D18/0x00116D64` は `long[0x0043DADC]` 経由のindirect call。literal writer `0x00042570` はR4をslotへstoreし、既知4 caller中nonzero登録値は `0x000AEF54`、残り3 callerはzero clear。6 PART+ snapshotではslotはzero。

**除外:** この `0x0043DADC` callback slotを `0x0010C4B0` の直接callerとする仮説。登録targetとcallsite R4形が一致しない。

**未確認:** `0x000AEF54` handlerからそのhelper先を含めたC4B0への二次到達有無、alias store、他のcallback slot／computed dispatch経路。

**次:** 他のregister-indirect targetでmemory-derived pointerを使うsiteを引き続き追い、C4B0のtarget equalityとcall直前R4を同一call pathで確認する。


## 2026-12-12 追加 — 0x0011AABC computed jump table

参照:
- ROM listing: `ram-dumps/chunks-0x4000-0x00180000-0x00200000/0x1DC000-0x1DFFFF.txt`
- blob SHA-1: `8ae90c2502c1908319b3dd7ddb516f7b58196afd`
- dispatch code: `0x0011AABC-0x0011AACA` in `0x00118000-0x0011BFFF)

命令列:
- `0x0011AABC`: R3 = `0x0043E8D7`
- `0x0011AABE`: R0 = `byte[0x0043E8D7]`
- `0x0011AAC0`: R1 = `0x001DDEFC`
- `0x0011AAC2`: unsigned byte化
- `0x0011AAC4`: R0 *= 4
- `0x0011AAC6`: R0 = `long[0x001DDEFC + R0]`
- `0x0011AAC8`: `JMP @R0`

ROM table `0x001DDEFC` は連続する33個の32-bit code pointer（index 0..32）を含む。index 33位置 `0x001DDF80` からはASCII/text dataが始まる。decodeした33 targetの中に `0x0010C4B0` はない。

### 判定

このcomputed jump tableはC4B0への直接target sourceではない。ただし `0x00117968`、`0x00117B86` 等の各handler内部の二次dispatch／callbackまで全件追跡したものではない。またdispatch code上ではselectorの明示的な範囲checkを確認できていないため、実行時selectorが常に0..32に制限されるとはまだ断定しない。

## 2026-12-12 追加 — 隣接callback slot 0x0043DAD8の照合

### A. reader／writer

ROM listing `0x00040000-0x00043FFF`:
- `0x00042562`: R2 = `0x0043DAD8`、R3 = `0x00115E94`、`JMP @R3`
- delay slot `0x00042568`: `MOV.L R4,@R2` — incoming R4をslotへstoreする。
- `0x000425C6`: R2 = `0x0043DAD8`
- `0x000425C8`: R0 = `long[0x0043DAD8]`
- `0x000425CA`: `JSR @R0`

全126 ROM chunksで `0x0043DAD8` absolute literal xrefを走査した結果、上記writer／readerの2箇所のみ。

### B. writer wrapperへのcallerとR4値

全126 chunksで `0x00042562` literal xrefを走査した結果、次の2 callerのみ。

| caller site | R4 at transfer | 登録target |
|---|---:|---|
| `0x000AE4F4` tail JMP | `0x000AE5FC`（直前 `0x000AE4E8` load） | `0x000AE5FC` |
| `0x000AF3C8` JSR | `0x000AF344`（直前 `0x000AF3C4` load） | `0x000AF344` |

- `0x000AE5FC` は `0x000AE5FC` entryから始まるhandler。R14へ `long[0x010001A0]` をloadし、そのrecord内のcounter／tableを更新する。
- `0x000AF344` は `long[0x010001D0]` の4 wordをincrementする小routine。
- どちらも登録targetは `0x0010C4B0` ではない。各handlerの二次helperをすべて追跡したという意味ではない。

### C. snapshot値

6 PART+ snapshotのRAM base `0x00400000` を適用し、`0x0043DAD8` の4 byteをbig-endian pointerとして読むと、全snapshotで `00 04 25 DE` = `0x000425DE`。

`0x000425DE` はROM listing上の `RTS` entry（直前 `0x000425DC` は別routineのdelay-slot instruction）。従って保存済み6 captureではこのslotはno-op return targetを指す。これはcapture時点の値であり、通常動作中に一時的に `0x000AE5FC`／`0x000AF344` へ切り替わる可能性は残る。

### 判定

このslotは別のregister-indirect callback経路だが、確認できた2登録targetはC4B0ではなく、保存snapshotの値も `0x000425DE`。今回のliteral xref範囲ではC4B0 caller候補から除外する。alias store／別の初期化機構までは否定しない。

## 2026-12-12 追加 — 0x118000–0x11BFFF indirect-call target pilot

参照ROM listing:
- private-data path: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x118000-0x11BFFF.txt`
- ref: `data/split-rom-dump-0x4000`
- blob SHA-1: `b4d83bede0ff28a3734ebdc28dca9a7ba886e1d9`
- chunk全体から `JSR @Rn`／`JMP @Rn` を487箇所抽出。今回の記録はそのうち個別にdef-use／CFGを確認した範囲であり、487件全体のtarget解決ではない。

### A. 0x00118022 routine内のR12/R14 indirect call

- routine prologue後、`0x00118056` がR12=`0x000C7CE6`、`0x00118058` がR14=`0x000C7C90` を設定する。
- `0x001180AA JSR @R12` はこの固定R12をtargetとする。直前の分岐ブロックでR4は0/1/2/3のいずれかを設定し、delay slotはNOP。
- `0x001180CE JSR @R14` は固定R14をtargetとする。分岐ブロックでR4は0/2/4/1/3/5のいずれか。
- 後続 `0x001180B4`／`0x001180D8`／`0x001180E6`／`0x001180EC` はPC-relative literalからそれぞれ `0x000C7D74`／`0x000C7D68`／`0x000C7D74`／`0x001173C8` をロードしてcallする固定target経路。
- これらの確認済みtargetに `0x0010C4B0` はない。

### B. 0x00118106 routine内のR12 call

- `0x0011812A` がR12=`0x0011C03C` をPC-relative literalから設定。
- `0x00118150`／`0x0011815E JSR @R12` はこの固定targetをcallする。delay slot `MOV R9,R4` によりR4はR9由来（同routineでR9=`0x1010`）。
- したがって、この2 callsiteもC4B0 callerではない。

### C. 0x001186E4 routineのR13/R14と見かけ上のstack load

- `0x00118728` でR13=`0x00042D94`、`0x0011872C` でR14=`0x00042E5C` を設定。
- R13 callsite: `0x00118742`、`0x0011875A`、`0x0011876A`、`0x001187DC`、`0x001187EC`、`0x001187FC`。各callのdelay slotは `MOV R15,R4`。
- R14 callsite: `0x001187A8`、`0x001187B8`、`0x001187C8`、`0x0011880C`、`0x0011881C`、`0x0011882C`。同じくdelay slotでR4=R15。
- `0x0011879E MOV.L @(16,R15),R13` が線形listing上に存在するため、初見ではstack-derived function pointer候補に見える。しかし、このroutineのcase dispatchは `0x0011873C BT 0x001187DC` で該当blockへ直接分岐し、`0x0011879E` を含む区間を通らない。従ってこのstack loadは上記R13 callsiteへ到達するdefではない。
- 確認したCFG pathではR13 target=`0x00042D94)、R14 target=`0x00042E5C`。R4はcontext pointer相当のR15であり、C4B0 entryが要求する7-bit scalar indexとは一致しない。
- この区間は「線形逆アセンブルに見えるload」をcaller pathのreaching definitionと誤認しないための注意例として記録する。別entryからの重なり実行や未確認pathまで一般化しない。

### 判定

**確認済み:** 上記3 routine内で個別確認したregister-indirect callsiteは固定ROM targetへ解決し、`0x0010C4B0` callerではない。特に `0x0011879E` の見かけ上のstack-derived targetは、該当call pathのdefではない。

**未確認:** chunk内487 indirect callの残り全件、他chunkのstack-passed callback、別のRAM slot／computed dispatch。C4B0 callerとR4 producerは引き続き未特定。

**次:** `0x118000–0x11BFFF` の未解決callsiteを関数境界ごとに整理し、stack/register引数由来targetとtable/RAM-derived targetを区別する。次chunkへ進む場合も、直前chunk境界を含めてprologueとbranch pathを追う。


## 2026-12-12 追加 — 0x11C000–0x11FFFF indirect-call scan pilot

参照ROM listing:
- private-data path: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x11C000-0x11FFFF.txt`
- ref: `data/split-rom-dump-0x4000`
- blob SHA-1: `2966f7dea584d4812a10d194365246efc3da9392`

### A. 抽出・近傍def-useの集計

- `JSR @Rn`／`JMP @Rn`: 151箇所。
- call直前100 listing行以内でtarget registerの直近らしい定義を機械的に拾えたもの: 138箇所。
- そのうちPC-relative `MOV.L @(disp,PC),Rn` が直近定義となるもの: 135箇所。literal commentのtarget値を抽出してC4B0と比較したが、`0x0010C4B0` は0件。
- 13箇所はこの単純な100行後方探索で直近定義を拾えず、未解決として残す。
- 3箇所はstack restore `0x0011EA40 MOV.L @R15+,R11` が線形上の直近定義に見えるが、実際のbranch pathではこのrestoreを通らない。以下で解決。

### B. R11 callsiteのbranch-path解決

- routine内 `0x0011E9E8` がR11=`0x000ACC8C` をPC-relative literalから設定。
- `0x0011EA00-0x0011EA16` のstate byte (`byte[R12+22]`) 分岐により、case 1は `0x0011EA4A`、case 3は `0x0011EAB4` へ直接分岐する。
- `0x0011EA6E JSR @R11` はcase 1 block内。delay slotでR4=2。
- `0x0011EAD4 JSR @R11` と `0x0011EAE0 JSR @R11` はcase 3 block内。R4はそれぞれ18、19。
- `0x0011EA40` のR11 restoreはcase blockへのbranch targetより前に位置するが、case 1／3のbranch pathはそこを通らない。したがってこれら3 callsiteのR11は `0x000ACC8C` のまま。
- よって3箇所もC4B0 callerではない。線形listingでnearest defを選ぶだけでは誤る例として記録する。

### 判定・範囲

**確認済み:** 135 PC-relative literal targetはすべてC4B0以外。R11の3 siteもCFG上 `0x000ACC8C` に解決。今回のpilotでC4B0 targetを確認したsiteは0件。

**未確認:** 13 siteのtarget register定義、その他のbranch-sensitive path、stack/table/RAM-derived target。151箇所すべての全path def-use完了とは扱わない。

**次:** 未解決13 siteのfunction entry／prologueを逆方向に追い、chunk境界をまたぐ定義とcomputed/table targetを確認する。R4はtarget registerとは別に、C4B0 targetが見つかったcall path上でのみ追跡する。


### 2026-12-12 補足 — 11C000 chunkのR11未解決13 siteを関数entryまで解決

前項で100行以内の単純な後方探索では未解決だった13 siteを、function prologueまで遡って再確認した。

- routine `0x0011E23E` は `0x0011E24C` でR11=`0x000ACC8C` をPC-relative literalから設定。`0x0011E262`、`0x0011E276`、`0x0011E28A`、`0x0011E29E`、`0x0011E2B2`、`0x0011E2C6`、`0x0011E2DA`、`0x0011E2EE`、`0x0011E302`、`0x0011E316` のJSR @R11はこのtargetを使用する。R11はroutine内でcallまで再定義されない。
- routine `0x0011E350` は `0x0011E360` で同じR11=`0x000ACC8C` を設定。`0x0011E374`、`0x0011E388`、`0x0011E39C`、`0x0011E3B0`、`0x0011E3C4`、`0x0011E3D8`、`0x0011E3EC`、`0x0011E400`、`0x0011E414`、`0x0011E428`、`0x0011E484`、`0x0011E4B4`、`0x0011E4E4`、`0x0011E514`、`0x0011E544`、`0x0011E574`、`0x0011E5A4`、`0x0011E5D4`、`0x0011E604`、`0x0011E634`、`0x0011E690`、`0x0011E6C0`、`0x0011E6F0`、`0x0011E720`、`0x0011E750`、`0x0011E780`、`0x0011E7B0`、`0x0011E7E0`、`0x0011E810`、`0x0011E840` のJSR @R11もこのtargetを使用する。
- call delay slotのR4は上記site群で18または19。targetはC4B0ではない。

従って、前項の13件は未解決のままではなく、function entry def-useで全て `0x000ACC8C` に解決済みへ更新する。なお、151 callsiteのうち135 PC-relative target、R11系call、branch-sensitiveな3 siteを合わせ、今回のpilot範囲でC4B0 targetは確認されていない。未確認の全ROM callback経路まで不存在とはしない。


## 2026-12-12 追加調査 — 0x128000–0x12FFFF indirect-call scan

Round 69のregister-indirect caller追跡を継続し、private-data ROM listingの2 chunkから `JSR @Rn`／`JMP @Rn` を抽出した。

### A. 0x128000–0x12BFFF

- path: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x128000-0x12BFFF.txt`
- blob SHA-1: `209f785aa6fe64c91ae5ccff1924d43594358e2f`
- indirect call/jump: 125箇所。
- 個別に確認した代表siteでは、target registerはPC-relative literalから固定ROM addressへ設定されている。例: `0x001286F6` はR3=`0x0012C110`、`0x00129EAC`以降の複数siteはR3=`0x0014523C`。
- 今回の抽出は125箇所すべてのCFG-aware def-use完了を意味しない。memory-derived／stack-derived target候補の全件判定は未完了。

### B. 0x12C000–0x12FFFF

- path: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x12C000-0x12FFFF.txt`
- blob SHA-1: `12a0f92143a025d22c5ceae5f0bbbebe332a106e`
- indirect call/jump: 135箇所。
- `0x0012CE30 JSR @R11` は直前routine prologueの `0x0012CE1C` でR11=`0x000BE1C0` をPC-relative literalから設定し、callまで再定義されない。従ってこのsiteのtargetは固定 `0x000BE1C0` であり、C4B0ではない。call delay slotでR4=R14となり、R14はloop counterとして0からincrementされる。C4B0が要求するscalar byte indexと値の由来が異なる。
- 他の確認例: `0x0012CF3C/0x0012CF60` はR12=`0x00132150`、`0x0012CF58/0x0012CF7C` はR11=`0x00134644`、`0x0012ED44` はR8=`0x0012F5A0`。いずれもPC-relative literalで固定targetを得る。
- 135箇所すべてのCFG-aware def-useを完了したわけではない。今回確認した範囲ではC4B0 targetを発見していないが、未確認site／二次dispatch／別chunkのcallback経路を否定しない。

### 判定と次

今回の2 chunkからC4B0 callerは特定できなかった。特に `0x0012CE30` はregister-indirect callだが、target registerは固定ROM helperであり、C4B0ではない。R4もloop counter由来である。

次は `0x130000–0x133FFF` chunkを同じ手順で抽出し、PC-relative fixed targetとmemory/table/RAM-derived targetを分離する。C4B0 targetが見つかった場合のみ、そのcall pathのR4をCFG-awareに遡り、7-bit scalar入力の生成元を確定する。


## 2026-12-12 追加調査 — 0x130B46 memory-derived callback tableの照合

ROM listing:
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x130000-0x133FFF.txt`
- blob SHA-1: `436c6e5362f8f020417e1376afea522169ad33d3`
- callback table listing: `ram-dumps/chunks-0x4000-0x00180000-0x00200000/0x1F4000-0x1F5FFF.txt`
- blob SHA-1: `88800c884aeded6da1f009313fcc4911a667ab8e`

### A. memory-derived indirect call

`0x00130B46 JSR @R1` は、単純なPC-relative literal callではないため候補として追跡した。

- routine `0x00130ADC` はR4→R12、R5→R9、R6→R10を保存し、R12 byteが64未満の経路へ進む。
- `0x00130B0C` でR1=`0x0043EAC0`、R8=`0x0043EAC0 + 9*R12` を計算する。
- `0x00130B20` でbyte[R8+R11]を読み、sentinel `0x7F` まで走査する。
- `0x00130B24-0x00130B2C` でR9をindexとする `0x001F5584 + 4*R9` のpointer slotを作り、stackへ保存する。
- `0x00130B40` でそのslotのlongwordをR1へloadし、`0x00130B46` でcallする。
- call直前のR4は `0x00428D64 + (unsigned byte[R8+R11])*0x134`。これはrecord base pointerであり、`0x0010C4B0` が要求するscalar byte indexとは異なる。

### B. ROM tableのdecode

`0x001F5584` から連続する7個の32-bit pointer候補をbig-endianでdecodeした。

| table index | target |
|---:|---:|
| 0 | `0x00132A16` |
| 1 | `0x00132A20` |
| 2 | `0x00130A86` |
| 3 | `0x00130A50` |
| 4 | `0x001309E2` |
| 5 | `0x001309CE` |
| 6 | `0x00130998` |

この7-entry範囲に `0x0010C4B0` は存在しない。index 6以降の領域はpointer列として連続していないため、table全長やR9の許容範囲はcaller側の確認なしに断定しない。

### 判定

`0x00130B46` はmemory-derived callback callsiteとして確認できたが、確認したROM table entryのtargetはすべてC4B0以外であり、R4もrecord pointerである。従って現時点ではC4B0 callerとして採用しない。

未確認は `0x00130ADC` の上位caller、R5/R9の生成元と範囲、table外slotの実行可能性、および各callback先からの二次到達である。今回の結果はこのtableの確認範囲に限定する。

### 同chunk内の区別例

- `0x00131522/0x00131528/0x0013152E` はroutine内のliteral target `0x001309EE`／`0x00130858`／`0x0013089C` を使用するcall sequence。literal poolと実行pathの重なりを考慮し、線形listing上の `MOV.B`／`MOV.L` をreaching definitionと誤認しない。
- `0x00135590`／`0x00135608`／`0x00135636` はR14=`0x00145AEC` の固定target経路であり、memory-derived C4B0候補ではない。
- `0x00139F50` はR9=`0x00134DC4` の固定target。 `0x0013D850` の該当pathはR8=`0x0013F2B0` の固定targetであり、いずれもC4B0ではない。

**次:** `0x00138000-0x0013FFFF` のmemory-derived候補のうち、未解決のcallsiteをCFGとprologueまで戻って整理する。その後、`0x00140000-0x00143FFF` へ進む。C4B0 targetが確定するまではR4生成元を推測しない。


## 2026-12-12 追加調査 — 0x142xxx RAM callback tableと0x145524 jump table

ROM listing:
- `0x140000-0x143FFF.txt`, blob SHA-1 `75177d50c107b2bae6340a58560cd3e5290439fd`
- `0x144000-0x147FFF.txt`, blob SHA-1 `f53ab27f7256b4b34ef28a12901d81136ba3fa14`

### A. RAM-resident indirect target table

`0x00142950`、`0x00142A08`、`0x00142A84`、`0x00142B00`、`0x00142B90` は、`0x0043FDD8 + R12` からlongwordをloadしてR2に置き、`JSR @R2` する。

このcaller routineでは `0x001428D6` でR13=R15、続いて `0x001428DE ADD #40,R13`。各callのdelay slotは `MOV R13,R4` なので、R4はstack上のbuffer pointer。

別のhelper `0x00142CC0` はR10=`0x0043FDEC` を設定し、`0x00142CF8`／`0x00142D18` で `long[R10+R0]` をR2へloadしてindirect callする。ここでも `0x00142CE8` でR13=R15+12としており、call delay slotのR4=R13はstack buffer pointer。

従ってこれらはRAM-resident callback dispatchの実例だが、確認したcall時R4はscalar byte indexではなくbuffer pointerであり、C4B0 callerとは判定しない。

### B. RAM snapshot cross-check

private-data repoの6 snapshot（各262,144 bytes、base `0x00420000` としてoffset換算）で、`0x0043FDD8-0x0043FDFC` の10 longwordを照合した。全snapshotで全10値が `0x00000000`。

| snapshot | blob SHA-1 |
|---|---|
| `baseline-before-part-00.bin` | `6b0e50c2e57d3c2ec8f7e5a2587ed7b12b17d12a` |
| `after-part-plus-16.bin` | `c73b91d17c9164749698651400c56e6627e077e3` |
| `after-part-plus-32.bin` | `aed3fbf81d6ad869580a7cd7ae9faf86c3c43587` |
| `after-part-plus-48.bin` | `abdf387ccecfdcc7ef0770199a6de3c352dded14` |
| `after-part-plus-64.bin` | `7e1b92704a1e14ca355841ada414acff77ea2dd4` |
| `after-part-plus-65.bin` | `6c003a36709c9570a95633a4099fdeb10aa9ea63` |

このzero状態は当該6 capture時点の観測に限る。別の実行時点でtableが初期化される可能性、別snapshotでの状態、callbackが一時的に登録される可能性を否定しない。

### C. 0x00145524 computed jump

`0x00145524 JMP @R3` はR3=`long[0x00145574 + R0]`。R0は0..63のbyte offset gateを通過し、tableの16 longword entryは `0x0014556E` から `0x00145532` の範囲にある同一copy routine内のentryを指す。C4B0をtargetに含む外部callback tableではない。

### D. 他の抽出候補のR4 shape

- `0x001423AE-0x001423F4` のR14 indirect callsはdelay slotでR4=R13、またはR4へ2-byte stride offsetを加えるbuffer field pointerを渡す。
- `0x001436E2/0x001436EE/0x00143700` のR10 targetは `MOV.L @(48,R14),R10` 由来。R4はR14+offsetのfield pointer。
- `0x001437DE` と `0x00143872` もR10 targetを使うが、R4はobject／stack buffer pointer。
- `0x00143A10` のR11 callはR4=R12のbuffer pointer。

いずれも現時点でC4B0 callerとして採用しない。register-indirect全件のCFG-aware def-use完了を意味しない。

### E. 既存調査との重複確認

`0x00130ADC`／`0x001F5584` はRound 09の `09-132aa8-caller-record-pointer.md` が既にcallback dispatcher／table候補として記録し、未解決事項に残している。今回の7-entry decodeはその既存課題への追加照合であり、新規caller発見として数えない。table候補のslot 7（`0x001F55A0`）は今回の7つのcode pointer列の後にあり、table全長・slot7の意味・R9範囲は未確定のまま。

**次:** `0x148000-0x14BFFF` 以降のindirect callを同じ手順で走査し、RAM/table-derived targetでR4がscalarとなるsiteだけを優先して追う。


## 2026-12-12 重要候補 — 0x00148724 indirect callback / R4 byte producer

ROM listing:
- `0x148000-0x14BFFF.txt`, blob SHA-1 `033624fd082949b345d76682c6e707db75da4270`
- `0x10C000-0x10FFFF.txt`, blob SHA-1 `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d`
- `0x134000-0x137FFF.txt`, blob SHA-1 `abd346a2bee6a57ab3b48b98b17df316d67df2cd`

### A. callsiteとR4生成元

`0x00148724 JSR @R0` は、これまで見たrecord-pointer型callsiteとは異なり、C4B0のargument shapeに一致する有力候補。

- routine entry `0x001486EC`: R14=R6（object pointer）、R11=R4（input buffer pointer）、R13=R5（input length）。
- `0x00148720 MOV.L @(12,R14),R0`: callback targetをobject+12から取得。
- `0x00148722 MOV.L @(4,R14),R5`: destination/buffer pointerをobject+4から取得。
- `0x00148724 JSR @R0` のdelay slot `0x00148726 MOV.B @R11+,R4`: R4はinput bufferから読んだ1 byte。R11はpost-increment。
- return後にR0==-1ならloopを終了。そうでなければR12を増やし、object+8のoffsetを更新して次byteへ進む。

### B. C4B0とのsignature照合

`0x0010C4B0` はR4をbyteとして受け、`AND #127` で7-bit化する。その後R5をstack上のbyte-buffer pointerとして `0x00137524` に渡し、helperはR5宛に8-byteデータをcopyする。

`0x00148724` はR4にinput byte、R5にobject+4のpointerを渡すため、引数の形は互換。従って `0x00148724` は現時点で最優先のregister-indirect caller候補とする。

ただし、`R0 = long[R14+12]` の実値が `0x0010C4B0` になる証拠はまだない。object+12のproducer、R6 objectの生成元、実行時のobject contentsが未解決。signature matchだけでC4B0 callerと確定しない。

### C. static xref / object source check

- `0x001486EC` のliteral/static xrefを、private-data repoの全126 ROM chunks（`[0x000000,0x1F6000)`）で検索したが、直接参照を発見していない。これはdynamic registrationやRAM-resident pointerを否定しない。
- 既存の `09-132aa8-caller-record-pointer.md`、Round 69の `23/24/25`、`TECHNICAL-INDEX.md` に `0x00148724` の記録はなく、今回の新規候補。
- `MOV.L Rn,@(12,Rm)` の全ROM chunk scanでは複数writerがあるが、`0x00148724` のR14 objectと同一構造だと確認できたwriterはまだない。
- `0x0013693C` は `0x0013B372` から呼ばれるが、そのR5はstack pointer。calleeは `0x0106BE04 + index*stride` のrecordにR5を+12で格納するため、現時点ではC4B0 callback pointer writerとは判定しない。
- `0x001024B8`〜`0x00102500` を+12に格納する別descriptor初期化も見つかったが、これらのtargetはC4B0ではなく、`0x00148724` のobjectとの同一性も未確認。

### 判定 / 次

`0x00148724` はR4 byte producerとR5 pointerの双方がC4B0のsignatureに合うため、Round 69の最優先候補へ昇格。ただしtarget R0は未解決で、C4B0 callerとしての確定は保留。

次は、(1) `0x001486EC` に渡されるR6 objectのproducer、(2) object+12の設定元、(3) object+4のbuffer pointer設定元、(4) callback target候補がC4B0になる実行条件を追う。特に `0x00148720` のobject+12 writerを、register provenanceとRAM snapshotで照合する。


## 2026-12-12 追加検証 — static pointer / snapshot search

### Full-ROM word-pair scan

private-data repoの全126 disassembly chunks（address interval `[0x000000,0x1F6000)`）を走査し、SH2 big-endian 32-bit pointer表現として隣接する16-bit wordsを照合した。

- `0x0010C4B0` に対応する `0010` → `C4B0` の隣接word pair: 0件。
- `0x001486EC` に対応する `0014` → `86EC` の隣接word pair: 0件。
- 文字列 `1486EC` の直接literal/static xrefも0件。

従って `0x00148724` のR0 targetがC4B0であることを示すROM内の静的pointer entryは今回の全chunk scanでは見つからない。computed target、RAM registration、外部設定を否定するものではない。

### RAM snapshot pointer search

10 snapshots（PART baseline/16/32/48/64/65、boot-check、play1-check、play2-check、play3-check）の全byte offsetを走査し、aligned/unalignedを問わず32-bit big-endian valueとして `0x0010C4B0` と `0x001486EC` を検索した。全10 snapshotで両値とも0件。

この結果は当該snapshotにpointer値が存在しないという観測に限る。objectが別memory regionにある、call時だけ一時登録される、snapshot取得時点が実行pathと異なる可能性は残る。

### object+12 writer false lead

- `0x0013B372 JSR @R1` はR1=`0x0013693C`。callerはR5=R13（stack pointer）を渡し、callee `0x0013693C` はそのR5を `0x0106BE04 + index*stride + 12` に保存する。今回確認したcaller pathではfunction pointer登録ではない。
- `0x001024B8`〜`0x00102500` の小関数群はそれぞれ固定RAM byteをzeroにするcallback。別routineがこれらのaddressをdescriptor+12へ保存するが、C4B0ではなく、`0x001486EC` のobjectとの同一性も未確認。
- `0x001394F0` の+12 storeは `0x00139C40` のbyte decode return R0を保存する経路であり、callback pointer storeではない。

**現在の結論:** `0x00148724` はR4 byte / R5 buffer pointerのsignatureがC4B0と一致するため有力なregister-indirect caller候補。ただしtarget R0、R6 object producer、object+12 writerのいずれも未確定。現時点でC4B0 callerと断定しない。

**次:** `0x001486EC` のR6 object producerを探す。静的xrefがないため、`0x00148724` を呼び得るruntime registration／table path、object+12のdynamic assignment、object+4 buffer setupを優先して確認する。


## 2026-12-12 最重要callback chain — 0x00154108 / 0x01079CF0

ROM listing:
- `0x150000-0x153FFF.txt`, blob SHA-1 `99afc4e07ad787999596bf345ce297ba8a32107d`
- `0x154000-0x157FFF.txt`, blob SHA-1 `94dc24d5e175f51374e9c481b0a7b628c461e7f4`
- C4B0 implementation: `0x10C000-0x10FFFF.txt`, blob SHA-1 `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d`

### A. callback invocation at 0x00154108

`0x00154108 JSR @R3` is the strongest currently found C4B0-compatible indirect caller.

- R3 = `long[0x01079CF0]` (R11 holds address `0x01079CF0`; `0x00154104 MOV.L @R11,R3`).
- R4 = `byte[@R14+]` (delay slot `0x0015410A MOV.B @R14+,R4`; R14 was loaded with `0x01079CCD`).
- R5 = R13 (`0x00154106 MOV R13,R5`; R13 was loaded with `0x01079A25`).
- R12 is the remaining byte count from `0x01079CEF`; after each callback it decrements. R13 advances by 20 bytes per iteration.
- The callback is optional: `0x001540F2 TST R3,R3`; if zero, branch to `0x00154114` and skip callback loop.

### B. callback pointer setter chain

The slot `0x01079CF0` is initialized to zero by `0x00152848 MOV.L R7,@R3` after R7=0 and R3=`0x01079CF0`.

A setter path is present:

1. `0x0015251C`: `MOV.L @(PC),R3` loads `0x00153AEA`; `JMP @R3` tailcalls it.
2. `0x00153AEA`: loads `0x001540BA`; `JMP @R3` tailcalls it.
3. `0x001540BA`: loads address `0x01079CF0` into R2; `0x001540BC RTS` has delay slot `0x001540BE MOV.L R4,@R2`. Thus the caller-supplied R4 is stored unchanged as the callback pointer at `0x01079CF0`.

Therefore the callback pointer's provenance is:

`external/API caller R4 → 0x0015251C → 0x00153AEA → 0x001540BA → [0x01079CF0]`.

The callback invocation path is:

`[0x01079CF0] → 0x00154108 JSR @R3`, with R4=input byte and R5=output buffer.

### C. C4B0 signature and confirmed E1D0 Store

`0x0010C4B0` copies incoming R4 to R14 and masks R14 to 7 bits. Its Store path is:

- `byte[0x0043E23A] == 58` is required.
- `byte[0x0043E23B] == 0` is required.
- `word[0x0043E1A8] & 1 == 0` is required.
- It sets R5=`SP+4` (a local stack buffer), then calls `0x00137524` with R4=R14.
- If helper return R0 is 16, it skips the Store. Otherwise `0x0010C4F0 MOV.L R14,@R3` writes the masked input byte to `[0x0043E1D0]`.

Important correction: C4B0 does **not** use the caller's R5 as the helper output buffer. Incoming R5 is ignored; `0x00137524` writes its 8-byte lookup block into C4B0's local stack buffer. The 8-byte copy is a validity/lookup step; the externally visible Store is the 7-bit R4 value to E1D0.

At `0x00154108`, R4 is a byte from input stream `0x01079CCD`; R5=`0x01079A25` is passed by the caller but ignored by C4B0. The byte is appended by `0x0015405A` from its caller's R5 parameter. At `0x00148724`, R4 is a byte from the input buffer pointer supplied to `0x001486EC`; R5 is object+4 and would likewise be ignored by C4B0. Both are signature-compatible dynamic callback candidates; neither target registration is confirmed.

### D. unresolved callback address argument

The setter chain preserves R4 unchanged, but no in-ROM caller of `0x0015251C` was found in the complete ROM chunk scan. No big-endian pointer pair `0015 251C` was found elsewhere in the ROM. The address therefore appears to be an external/API entry or dynamically invoked wrapper. The actual R4 supplied by that external caller is unknown.

The ten available RAM snapshots do not cover address `0x01079CF0` (they cover `0x00420000-0x0045FFFF`), so they cannot resolve the registered callback value. The earlier all-snapshot search for `0x0010C4B0` was limited to the captured RAM window and does not rule out this external slot.

### E. current ranking

1. `0x00154108`: highest-priority candidate. Both R4 byte and R5 output pointer match C4B0; target is a runtime callback slot with a concrete setter chain.
2. `0x00148724`: secondary candidate. R4 byte and R5 object buffer pointer match, but object+12 target and R6 producer remain unresolved; no static xref to `0x001486EC`.

**Next:** identify the external/API caller of `0x0015251C` or obtain runtime state for `0x01079CF0`. Specifically determine whether setter R4 is `0x0010C4B0`. Until then, report `0x00154108` as signature-compatible and strongly supported, not a confirmed C4B0 caller.


## 2026-12-12 R4 input-byte producer — 0x0015405A

The same subsystem contains an input-buffer append/reset routine at `0x0015405A`.

- R14 is loaded with count address `0x01079CEF`; R6 reads the current count.
- If count is at/above `0x22` (34), the routine exits without appending.
- If entry R4 is nonzero, original R5 is saved on stack and copied into R5; the routine computes the current byte offset, stores the saved R5 byte at `0x01079CCD + count`, then increments `byte[0x01079CEF]`.
- If entry R4 is zero, it resets `byte[0x01079CEF]` to zero.

Therefore the input stream consumed by `0x00154108` is populated by `0x0015405A`: the byte later delivered as callback R4 is the caller-supplied R5 byte of the append path, stored at `0x01079CCD + count`, then loaded by `MOV.B @R14+,R4`.

Combined candidate flow:

`external append caller R5 byte → 0x0015405A → [0x01079CCD + count] → 0x00154108 callback R4`

Callback target registration remains:

`external setter caller R4 → 0x0015251C → 0x00153AEA → 0x001540BA → [0x01079CF0]`

The two external callers (append caller and setter caller) have not been identified in ROM. Thus the callback input byte's immediate producer is known, but the higher-level source of the byte is still external/unresolved. The value stored into the callback slot is also external/unresolved.

**Next:** determine whether the external setter caller supplies `0x0010C4B0`, and identify the external append caller that supplies the byte in R5. This would complete both target provenance and R4 data provenance for the `0x00154108` candidate.


## 2026-12-12 index-28 investigation: event-code 28 vs selector E195

### 1. Selector E195: expanded full-ROM reference audit

Newly scanned regions outside the earlier 0x00100000-0x00113FFF writer audit:
- `0x0C8000-0x0CBFFF.txt` SHA-1 `f7c47e1e6e470cb39dc79aae770e4b85ea8ccd2b`
- `0x0CC000-0x0CFFFF.txt` SHA-1 `8d1c209557d845e8064c04f507614e39f740771b`
- `0x0D0000-0x0D3FFF.txt` SHA-1 `f95559f2f0a4a7fb7a00bac6e4a6281c5f03f5c7`
- `0x0EC000-0x0EFFFF.txt` SHA-1 `bd6ed86ad735ef72592acf00f2f682d9d08014e6`
- `0x0F0000-0x0F3FFF.txt` SHA-1 `5bd14746e251e4f699664ca5df99534ff0e5eddb`
- `0x110000-0x113FFF.txt` SHA-1 `fbdc1669f2ce65818f2d3ce54d135fe24935e00f`
- `0x1DC000-0x1DFFFF.txt` SHA-1 `8ae90c2502c1908319b3dd7ddb516f7b58196afd`

Additional references to `0x0043E194/0x0043E195` were found in 0x0C/0x0D/0x0EC/0x0F regions. Inspection shows these are selector/state readers or writes to adjacent state bytes, not new stores of a selector value to E195. Examples:
- 0x0EDAC4 and 0x0EDC2A read E195 and compare against 18/19.
- 0x0EE19A reads E195 and compares against 15.
- 0x0EF984 reads E195 and compares against 31.
- 0x0EFDD4 and 0x0EFEA0 read E195 and compare against 23/other state.
- 0x0F20D0 reads E195 and compares against 12.
- 0x0C/0x0D functions update E190/E194/E197 state bytes or read E195; no E195=28 store found.

A broader `0x0043E180-0x0043E1AF` literal scan also found E190/E191 state accesses in 0x0CC000. These update/read E190/E191 or other fields; no write to E190+5 (=E195) was identified.

### 2. Runtime snapshot check

All 10 supplied 256-KiB snapshots cover `0x00420000-0x0045FFFF`. In every snapshot:
- `byte[0x0043E194] = 0x00`
- `byte[0x0043E195] = 0x00`

Thus none of the supplied snapshots captures selector value 28. This is a snapshot fact only; it does not prove that E195 never becomes 28 at runtime.

### 3. Separate event-code-28 producer discovered

There is a second meaning of “28” in the event-queue subsystem. It must not be conflated with selector byte E195.

- `0x001121E2` is the +4 field of table records for indices 27, 28 and 29 (the same pointer is shared across these three records).
- This routine has a conditional path that sets `R4=28` and tail-jumps to `0x000C91F8`.
- A separate routine beginning at `0x0011214E` also has a conditional path that sets `R4=28` and tail-jumps to `0x000C91F8`.
- `0x000C91F8` uses R4 as an event index, updates bitmaps at `0x0043DE44` and `0x0043DE40`, and stores R5 at `0x00421094 + 4*R4`. For R4=28, the payload slot is `0x00421104`.
- The `0x0010CA04` mapper used by one branch maps other input codes to event indices (including 29/34/35/31/44/45); its fixed mapping does not produce 28. The explicit R4=28 branches are separate.
- Event consumer `0x000CDD94` reads the event code at `0x0043DE3C`, reads the corresponding payload from `0x00421094`, and calls `0x000C93B0`. The event-28 jump-table entry dispatches to `0x000C97D4`, which calls `0x001471A8` (string-length helper) and other event helpers. This path does not write E195.

This establishes a real event-code-28 generation/queue path, but **not** a writer of selector `0x0043E195`. The two “28” values belong to different mechanisms unless a further link is proven.

### 4. Index-28 selector dispatch conditions

The dispatcher `0x001124FC` is called repeatedly by the `0x001169AC` polling loop, after `0x0012C9CC` and `0x000BDE76`. The one-time setup path begins at `0x001169D6`. The two loop-neighbor routines do not directly reference E195; indirect helper side effects remain possible.

For the normal table-dispatch path, the decisive final gates are:
- bit 0 of `byte[0x0043E194]` must be clear; if set, control goes to the alternate branch at `0x001126CE`.
- `byte[0x0043E196]` must be zero; nonzero branches to the exit path.
- `byte[0x0043E195]` must be below 35. Value 28 selects the index-28 record.
- Index-28 record address is `0x001DCE4C + 28*12 = 0x001DCF9C`:
  - +0 = `0x00113244`
  - +4 = `0x001121E2`
  - +8 longword = `0x01000000` (the byte read at +8 is nonzero).
- Because +8 is nonzero, dispatcher calls `0x00115BD2` before the +0 callback, then calls `0x00113244`, then `0x00115BF0` after it; the post-handler result is written to record+4. The dispatcher itself does not call the initial +4 pointer.
- `0x00113244` reads `long[0x0043E1D0]` into R4 and `long[0x0043E1BC]` into R5, then calls `0x00137A38`.

There are additional preflight checks before these final gates: `0x001261EE` reads `0x0103F7D4`; `0x0015116A` checks bit 8 of word `0x00008380`; the dispatcher also tests flags in `0x0043E236`. Their exact combined state truth table remains to be documented.

### 5. Current conclusion and next step

- The event subsystem has explicit code-28 producers (`0x0011214E` and `0x001121E2`) that enqueue event 28 through `0x000C91F8`; they do not write E195.
- The index-28 table record selects `0x00113244`, with pre/post handlers because +8=1.
- The earlier 26 direct E195 writer sites still contain no fixed value 28. Expanded E194/E195 scans found readers and adjacent-state updates, but no additional E195=28 store.
- All supplied snapshots show E195=0.
- Therefore the actual writer of `0x0043E195=28` remains unlocated. It may be a dynamic/external writer or an alias-based store not yet traced. Do not equate the event-code-28 queue path with the E195 selector until a dataflow link is demonstrated.

Next: trace the caller(s) of `0x0011214E`/`0x001121E2` and the producer/consumer of `0x0043DE3C`; in parallel, complete the preflight truth table for `0x001124FC`. Keep the E195 writer as an explicit unresolved item.


## 2026-12-12 confirmed C4B0 → E1D0 dataflow

The C4B0 Store path is now directly verified from the instruction sequence at `0x0010C4B0-0x0010C4F6`:

`R4 → R14 → (R14 & 0x7F) → conditional 0x00137524 lookup → [0x0043E1D0] = R14`

Conditions: `byte[0x0043E23A]==58`, `byte[0x0043E23B]==0`, and bit0 of `word[0x0043E1A8]` clear; helper result must not equal 16. This is a confirmed Store, not merely a possible R5-buffer write.

The index-28 primary callback at `0x00113244` independently loads `long[0x0043E1D0]` into R4 and `long[0x0043E1BC]` into R5, then calls `0x00137A38`. Therefore the static data dependency `0x0010C4B0 → [0x0043E1D0] → 0x00113244 → 0x00137A38` is confirmed. What remains unproven is execution order/causality: the selector writer for `0x0043E195=28` is still unknown, and the runtime callback target in `0x01079CF0` is not captured by supplied snapshots.

The two indirect caller candidates remain:

1. `0x00154108 JSR @R3`: R3=`long[0x01079CF0]`; R4=input byte from `0x01079CCD`; callback pointer is registered through `0x0015251C→0x00153AEA→0x001540BA`. R4 source is `0x0015405A` append caller's R5 byte. This is the best traced registration/input pipeline, but the stored callback address is unknown.
2. `0x00148724 JSR @R0`: R0=`long[object+12]`; R4=`byte[@input_ptr+]`; R5=`long[object+4]` (ignored by C4B0); object and callback pointer provenance remain unknown.

All ten supplied RAM snapshots have `0x0043E1D0=0` and `0x0043E1BC=0`, so the confirmed dataflow is inactive in those captured states. This does not exclude runtime activation in an uncaptured state.


### C4B0 gate polarity correction

Rechecked SH-2 `TST #1,R0; BF 0x0010C4F2` at `0x0010C4D6-0x0010C4D8`: SH-2 sets T=1 when the AND result is zero; BF branches when T=0. Therefore the Store path requires **bit0 of `word[0x0043E1A8]` clear**, not set. The correct complete gate is E23A=58, E23B=0, E1A8 bit0=0, and helper return !=16. Earlier “bit0 set” wording is superseded.


### 154108 callback slot and R4 byte producer — refined

The callback executor at `0x00154108` reads the callback pointer from `long[0x01079CF0]`, reads each input byte from `0x01079CCD` into R4, and invokes the pointer with `JSR @R3`. The caller supplies R5=`0x01079A25`, but C4B0 ignores incoming R5.

The registration chain is:

`caller R4 → 0x0015251C → 0x00153AEA → 0x001540BA → [0x01079CF0]`

- `0x0015251C` loads literal target `0x00153AEA` into R3 and tail-jumps.
- `0x00153AEA` loads literal target `0x001540BA` into R3 and tail-jumps. This entry does not read `long[object+4]` and does not modify R4.
- `0x00153AE8 MOV.L @(4,R4),R0` is the delay-slot instruction of the preceding routine's `0x00153AE6 RTS`; it is not executed when control enters at `0x00153AEA` and must not be treated as setter R4 provenance.
- `0x001540BA` stores incoming R4 into `[0x01079CF0]`.
- The caller of `0x0015251C` and the R4 value supplied at runtime remain unknown.

The input-byte producer is `0x0015405A`: it uses `0x01079CEF` as the current length and, when its R4 control value is nonzero and length is below 34, stores incoming R5 byte to `0x01079CCD + length`; it then advances the length byte. The callback loop at `0x00154108` consumes those bytes as R4, advances its separate R13 output cursor by 20, and clears the length after processing. Subsequent full-ROM xref audit found six literal-load callsites and two direct BSR callsites to `0x0015405A` (eight callsites across seven caller routines); their detailed arguments and unresolved reaching definitions are recorded in the append/reset caller audit below.

Thus the most complete R4 provenance is `external input byte → 0x0015405A R5 → 0x01079CCD → 0x00154108 R4 → runtime callback slot 0x01079CF0`. If that slot contains `0x0010C4B0`, C4B0's own gates determine whether E1D0 is updated. This registration value has not been observed, so the target remains a candidate, not a confirmed runtime call.

The second candidate remains `0x00148724`: `0x001486EC` loops over a caller-supplied input pointer, loads each byte into R4, and calls the callback pointer at `object+12`; R5 is `object+4` and is ignored by C4B0. The object and callback target provenance are unknown.


## 2026-12-12 追加調査 — callback invoker 0x001540E4 と登録stubのcaller監査

参照ROM listing（private-data ref `data/split-rom-dump-0x4000`）:
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x150000-0x153FFF.txt` — blob SHA-1 `99afc4e07ad787999596bf345ce297ba8a32107d`
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x154000-0x157FFF.txt` — blob SHA-1 `94dc24d5e175f51374e9c481b0a7b628c461e7f4`
- xref対象はROM listing `[0x100000,0x180000)` の32 chunk。関連chunk以外も同じrefから取得して照合した。

### A. callback invoker 0x001540E4の直接caller

`0x001540E4`へのPC-relative literal loadと直後のindirect JSRを3箇所確認した。いずれもcaller側でR3/R2へtargetをロードしてからJSRする。

| caller routine | literal load | callsite | 直前の関連処理 |
|---|---:|---:|---|
| `0x00153274` | `0x00153312` | `0x00153314` (`JSR @R2`) | `0x0015330E`でappend/reset routine `0x0015405A`をR4=`R12`、R5=6でcallした後にinvokerをcall。routine内の`0x001532CA`ではR4=0で同append/reset routineをcallする。 |
| `0x0015351A` | `0x00153A04` | `0x00153A06` (`JSR @R3`) | `0x0015353C`で`0x0015405A`をR4=R11、R5=R11でcall。複数record処理後にinvokerをcallする。 |
| `0x00154688` | `0x00154736` | `0x00154738` (`JSR @R3`) | `0x001546B6`で`0x0015405A`をR4=0、R5=0でcallし、後段のstate処理後にinvokerをcallする。 |

この3箇所は、`0x001540E4`を直接callする静的edgeとして確認できた。`0x001540E4`自身の呼び出し元がこれら3箇所だけであるとは断定しない。今回の対象はROM listing `[0x100000,0x180000)`であり、indirect/computed dispatchや範囲外は別途監査が必要。

### B. invokerとinput bufferの処理

`0x001540E4` entryはcallback slot `long[0x01079CF0]`を読み、zeroならcallback loopをskipする。nonzeroならcount byte `byte[0x01079CEF]`を読み、input buffer `0x01079CCD`から1 byteずつR4へ渡す。R5にはoutput-side buffer `0x01079A25`を渡し、各iterationでR5側cursorを20 byte進める。loop終了後に`0x01079CEF`をzeroへ戻す。

call instruction `0x00154108`は、R3=`long[0x01079CF0]`、R4=`MOV.B @R14+,R4`（R14=`0x01079CCD`）、R5=R13（初期値`0x01079A25`）で実行される。したがってcallbackの即時R4 producerはinput buffer byteである。

### C. append/reset routine entryの訂正

既存メモでappend/reset routineを`0x0015405C`と表記していたが、routine entryは`0x0015405A`（`MOV #34,R2`）であり、`0x0015405C`はそのprologue最初のpush命令である。以後、routine entry表記を`0x0015405A`へ統一する。

`0x0015405A`はcount `byte[0x01079CEF]`を参照し、上限34の範囲でcallerのR5 byteを`0x01079CCD + count`へappendする。R4はappend/resetの制御値として使われ、R4=0の経路ではcountをresetする。`0x00154108`が後で同じbuffer byteをR4として読む。

### D. callback target setter chainとxref結果

- `0x0015251C`はPC-relative literalから`0x00153AEA`をR3へloadしてJMPする。
- `0x00153AEA`は`0x001540BA`をR3へloadしてJMPする。
- `0x001540BA`はslot address `0x01079CF0`をR2へloadし、RTS delay slot `0x001540BE`でcaller R4を`[0x01079CF0]`へstoreする。
- 2つのtrampolineはR4を変更しない。slotへ登録される値はsetter chain entry時のR4である。R4がどのobject field／tableから生成されるかは未確認。

ROM listing全126 chunk `[0x000000,0x1F6000)`でabsolute literal表記を走査し、setter entryについては隣接halfword pairとdirect BSR targetも照合した結果:
- `0x00153AEA`へのliteral referenceは`0x0015251C`内の1箇所。
- `0x001540BA`へのliteral referenceは`0x00153AEA`内の1箇所。
- `0x001540E4`へのliteral referenceは`0x00153312`、`0x00153A04`、`0x00154736`の3箇所。
- `0x0015251C`を指すabsolute literal／`0015 251C` halfword pair／direct BSR targetは全126 chunkで未検出。
- `0x0015405A`へのliteral loadは6箇所、direct BSRは2箇所を確認。計8 callsiteで、詳細は後続のappend/reset caller監査を参照。
- `0x001540E4`、`0x001540BA`、`0x0015251C`、`0x001486EC`をdirect BSR targetとする命令は対象中間32 chunkで未検出。BSR reachは当該関数近傍に限られる。

この結果はROM listing `[0x100000,0x180000)`に限定される。RAM callback registration、別ROM範囲、computed pointer、別table経由のcallerを否定しない。

### E. 判定と次の追跡

- `0x00154108`はcallback invoker内のcallsiteであり、`0x0010C4B0`へのcallerと確定したわけではない。`long[0x01079CF0]`のruntime valueが未確認である。
- setter chainはslotへcaller R4を保存することまで確認したが、`0x0015251C`のcallerとR4の生成元は未解決。
- `0x0015405A`への静的callsiteは8箇所（6 literal-load＋2 direct BSR）、caller routineは7個。R4/R5が確定する経路と、helper後のR4が未解決の経路がある。上位callerと外部R5 producerは未解決。
- 次は、`0x0015251C`のdynamic caller／registration元と`0x01079CF0` writer lifecycleを追う。並行して7 caller routineの上位caller・R5 producerを調べる。
- `0x00148724`のobject+12 callback候補は別dispatch系として維持し、`0x00154108`のslotと同一視しない。
- 実際のcallback pointerが`0x0010C4B0`と確認されるまでは、C4B0 callerは未特定のままとする。

## 2026-12-12 追加調査 — append/reset 0x0015405Aのstatic caller全件再照合

ROM listing全126 chunkでliteral `0015405A`を走査し、近傍32 chunk `[0x100000,0x180000)`ではdirect BSR targetも確認した。`0x0015405A`へのliteral loadは6箇所、direct BSRは2箇所、計8 callsiteを確認。以下はlistingで確認できた静的edgeであり、RAM callback／computed targetを含む全runtime callerの網羅ではない。

| callsite | caller routine | transfer | R4 / R5 at append entry |
|---|---|---|---|
| `0x001532CA` | `0x00153274` | `JSR @R3` via literal at `0x001532C8` | R4=0、R5=0。count reset path。 |
| `0x0015330E` | `0x00153274` | `JSR @R3` via literal at `0x0015330C` | R4=R12、R5=6。R12はroutine entry R4由来。R4がzeroかどうかはcaller入力に依存。 |
| `0x0015353C` | `0x0015351A` | `JSR @R3` via literal at `0x00153538` | R4=R11、R5=R11。R11はroutine内のloop index。 |
| `0x001546B6` | `0x00154688` | `JSR @R3` via literal at `0x001546B4` | R4=0、R5=0。count reset path。 |
| `0x00154D84` | `0x001547AA` | `JSR @R1` via literal at `0x00154D82` | R5=4。R4は直前の`0x00154F44` helper path等でclobberされ得るため未解決。append/resetどちらかは未確定。 |
| `0x00154E38` | `0x00154DE6` | tail `JMP @R1` via literal at `0x00154E34` | R5=5。R4は直前の`0x00154EEE` helper内で変更され得るため未解決。append/resetどちらかは未確定。 |
| `0x00154260` | `0x00154204` | direct `BSR 0x0015405A` | R13=entry R4。BSR delay slotでR4=R13+6。R5=2 if `word[R13+0x2C]==3`, otherwise 0。 |
| `0x00154380` | `0x00154304` | direct `BSR 0x0015405A` | R13=entry R4。BSR delay slotでR4=R13+6。R5=3 if `word[R13+0x2C]==3`, otherwise 1。 |

追加2 BSR siteでは、entry R4から作られたR13 baseに6を加えた値をappend routineのR4へ渡す。R5 byteはrecord `+0x2C` wordが3かどうかで2/0または3/1に分岐する。製品上のイベント名・byte意味は未確定。

6 literal siteのうち`0x00154D84`と`0x00154E38`はR4のreaching definitionがcalleeによって変化するため、call直前のR4を定数として分類しない。`0x0015405A`がR4=0でresetする仕様と合わせ、実際にbufferへappendされるかどうかは未解決。

### 判定

- append/reset routine entryは`0x0015405A`。`0x0015405C`はprologue最初の命令。
- static callerは8 callsite／7 caller routine。既知3 callsiteという以前の集計は不完全であり、この表で置き換える。
- `0x001540E4` invokerの直接caller3箇所（`0x00153314`／`0x00153A06`／`0x00154738`）とは別の監査結果である。append routine callerをinvoker callerと混同しない。
- setter `0x0015251C`のcallerとslot `0x01079CF0`に登録される実callback pointerは依然未解決。`0x0010C4B0` callerが確定したわけではない。

## 2026-12-12 追加追跡 — 1540E4 callerの上位経路とR4 provenance

参照ROM listing: private-data ref `data/split-rom-dump-0x4000`。
- `0x150000-0x153FFF.txt` SHA-1 `99afc4e07ad787999596bf345ce297ba8a32107d`
- `0x154000-0x157FFF.txt` SHA-1 `94dc24d5e175f51374e9c481b0a7b628c461e7f4`

### A. 0x0015351Aへ渡るR4の生成元 — 追跡結果

- `0x0015351A` の直接callsiteは `0x00152030` と `0x00152092`。両方のdelay slotは `MOV R14,R4`。
- 先行経路 `0x00153ADA` は `0x00155ED4` をJSRし、戻り値R0をR4へ移してreturnする。
- `0x00155ED4` は `MOV.L @(8,PC),R0` でliteral `0x0107A010` をR0へロードしてRTSする。**[0x0107A010]の内容を読むのではなく、アドレス値0x0107A010を返す。**
- よって両callsiteのR4は `0x0107A010`。
- `0x0015351A` は `R2=long[0x0107A00C]` を取得し、保存した入力R4を `long[R2+4]` へstoreする。
- 初期化routine `0x00152898` と `0x001528E2` は `long[0x0107A00C]=0x0107A010` を設定する。したがってこの初期化状態では、15351AのStoreは `long[0x0107A014]=0x0107A010` となる。

判定: `0x0015351A` に渡るR4はcallback code addressではなく、RAM state area `0x0107A010` のアドレス。これはC4B0をcallback targetとして登録する証拠ではない。15351Aはstate pointerを関連state構造へ設定する処理として扱い、C4B0 caller候補から除外する。

### B. 0x00153274 / 0x00154688側の上位caller確認

- `0x00153274` は `0x0015195A` からcallされる。delay slotの `MOV.L @R15,R4` は、同routineの `0x00151944` でR3へロードし `0x00151948` でstackへ保存した `0x010781CC` をR4へ渡す。R5はcallerから受けた値を `0x00151946` で保存したもの。
- `0x00154688` の静的callsiteは `0x001524F6` と `0x00152504`。また `0x0015342A` は `0x00154688` へのtail-JMP stub。
- `0x00154688` は `0x001546B6` でappend/reset routine `0x0015405A` をR4=0、R5=0で呼び、後段 `0x00154738` で `0x001540E4` を呼ぶ。callback slot `0x01079CF0` のruntime valueはこの経路からも特定できない。

### C. 0x0015251C xref false-positive correction

先ほどの追加探索で `0x0015234A` のlisting comment `[0x0015251C]=D32C432B` をpointer reference候補として誤認しかけたが、これはアドレス `0x0015251C` に存在する命令word `D32C 432B` の内容表示であり、値 `0x0015251C` を指すliteralではない。周辺はliteral/data poolとして扱うべきで、実行命令・xrefとして数えない。

隣接halfword `0015 251C` のexact pair scanをROM listing `[0x000000,0x100000)` に拡張したが該当なし。既存監査の `[0x100000,0x180000)` でもabsolute literal／pair未検出。したがって現時点で `0x0015251C` のstatic ROM callerは未発見。dynamic pointer/table registrationまたは範囲外callerは否定しない。

### D. setter semanticsを明確化

`0x00153AEA` entryはliteral `0x001540BA`をR3へloadしてtail-JMPする。`0x00153AE8 MOV.L @(4,R4),R0` は直前routineの`0x00153AE6 RTS`のdelay slotであり、`0x00153AEA` entryからのsetter pathでは実行されない。R4自体はtrampolineで変更されない。

`0x001540BA` はR2へ `0x01079CF0` のslot addressをロードし、RTS delay slot `0x001540BE` で **incoming R4そのもの** を `[0x01079CF0]` へStoreする。object+4からロードしたR0がslotへ保存されるわけではない。実際のslot値の生成元は、引き続き `0x0015251C` のcaller R4を追う必要がある。

### E. 現在の判定と次

1. `0x0015351A` のR4は `0x0107A010` state pointerと判明。C4B0 target候補から除外。
2. `0x00153274` のR4は `0x010781CC`、R5は上位caller由来。これはinvokerへ至るinput-processing経路だが、callback slot valueとは別。
3. `0x00154688` もinvokerを呼ぶが、slot valueは未解決。
4. 最優先は `0x0015251C` に渡るR4のruntime source／dynamic callerと、`0x01079CF0` のwriter lifecycle。次点で `0x001486EC` のobject+12 writerとR6 object producerを追う。
5. C4B0→E1D0→113244→137A38およびE195=28の実行条件は、既存の確定事項と仮説を分けたまま維持する。


## 2026-12-12 追加調査 — callback slot 0x01079CF0の初期化経路

同じROM chunk `0x150000-0x153FFF.txt`（blob SHA-1 `99afc4e07ad787999596bf345ce297ba8a32107d`）でslot clear pathを確認した。

- routine `0x001514B4` は`0x001514B6`で`0x001526D0`をR3へloadし、`0x001514B8`で`JSR @R3`する。call前にR4/R5を設定していない。
- `0x001526D0`はprologue後、`0x001526E2`で`BSR 0x00152836`を実行する。
- initializer entry `0x00152836`はR7=0を設定し、`0x00152838`で`0x01079CF0` addressをR3へload、`0x00152848`でR7を`[0x01079CF0]`へstoreする。従ってcallback slotのzero-clear pathが存在する。
- 同initializerは`0x0107A010`、`0x01079F18`等も初期化する。slot clearは`0x001526D0`のsetup sequence内で行われる。
- `0x001514B4`自体の上位callerは今回のchunk内ではliteral xref／direct BSRを確認できず、未解決。`0x0015251C` setterとの呼び出し順序、setterがslot clear後にいつ実行されるかも未確認。

これにより`0x01079CF0`について、少なくともROM上のclear writer（`0x00152848`）とsetter writer（`0x001540BE`）、invoker reader（`0x001540EE`）を分離できた。clear pathの確認は、slotに`0x0010C4B0`が登録されることを示さない。

## 2026-12-12 追加確認 — callback pointer snapshot scan

private-data ref `data/split-rom-dump-0x4000` の保存RAM画像11点を全byte offsetでbig-endian 32-bit scanした。

- `baseline-before-part-00.bin` / `baseline-before-part-01.bin`
- `after-part-plus-16.bin` / `after-part-plus-32.bin` / `after-part-plus-48.bin` / `after-part-plus-64.bin` / `after-part-plus-65.bin`
- `boot-check.bin` / `play1-check.bin` / `play2-check.bin` / `play3-check.bin`

検索値 `0x0015251C`、`0x001540BA`、`0x0010C4B0` は全11画像で0 hit。従って、これら保存画像内にsetter entry／setter trampoline／C4B0 pointerの直接値は見つからない。

重要な範囲制限: これらの画像は従来のPART snapshot解析で `0x00420000` 基点の領域として扱っている256 KiB imageであり、callback slot `0x01079CF0` 自体を含まない。従ってこのscanはruntime slotの中身を観測したものではない。slotのclear writer `0x00152848`、setter writer `0x001540BE`、reader `0x00154108` の静的関係は維持し、runtime valueは未解決。


## 2026-12-12 追加調査 — 0x00151940 caller entryの上位xref監査

`0x00153274`をcallする`0x0015195A`は、routine entry `0x00151940`内の`JSR @R3`である。周辺命令から次を確認した。

- `0x00151944`でliteral `0x010781CC`をR3へloadし、`0x00151948`でstack localへ保存する。
- `0x00151946`でentry R5をstackへ保存する。
- `0x00151958`で`0x00153274`をR3へloadし、`0x0015195A`で`JSR @R3`。delay slot `0x0015195C`でstack local `0x010781CC`をR4へ渡す。
- `0x00151956`で元のentry R5を復元し、`0x0015195A` callより前にR5へ戻す。
- 従って`0x00153274` entryはR4=`0x010781CC`、R5=caller `0x00151940`のentry R5。

ROM listing `[0x100000,0x180000)`の32 chunkで`0x00151940`のabsolute literal referenceを走査し未検出。direct BSR targetも近傍chunk `0x150000-0x153FFF`で未検出。split-halfword pair／BRAF relative table／RAM callback registrationは未監査であり、上位caller不存在とは結論しない。

判定: `0x00153274`の直前R4はstate/input buffer base `0x010781CC`、R5は上位caller由来まで追跡した。`0x00151940`自体のdispatch元とR5 producerは未解決。これらはinput-processing経路であり、setter `0x0015251C`へ渡すcallback target R4とは別のdataflowである。

## 2026-12-12 追加調査 — 0x001486EC object+12 writer候補の型照合

対象ROM listing: 
- `0x100000-0x103FFF.txt` SHA-1 `e35c4c91c1b911b9113880ac8fc546397c18435d`
- `0x0CC000-0x0CFFFF.txt` SHA-1 `8d1c209557d845e8064c04f507614e39f740771b`
- both from private-data ref `data/split-rom-dump-0x4000`

### A. 0x0043E604–0x0043E85C descriptor family

`0x001023CE–0x00102448` と並行routine `0x00103132–0x001031AC` は、16個のbase address `0x0043E604`〜`0x0043E85C`（stride `0x28`）へdescriptorを初期化する。各descriptorの `+12` へ `0x00102488`〜`0x00102500`（stride 8）のhandler addressをstoreする命令は `0x0010244E` と `0x001031B2`。

handler群 `0x00102488`〜`0x00102500` は各々literalで異なるbyte address `0x0043E88D`〜`0x0043E89C` を取得し、R2=0としてRTS delay slotでそのbyteへ0をstoreする。これはflag-clear handler群。

### B. 1486ECとの型不一致

このdescriptor familyの `+4` は `0x000CEE76` の戻り値 `0x0043E098` を `EXTU.B` した `0x98`（scalar byte）として保存される。`+8`はbyte state、`+12`はflag-clear handler pointer。従って `0x001486EC` が読む `+4` buffer pointer／`+8` offset／`+12` per-byte callbackというobject layoutとは `+4` の意味が一致しない。

また、descriptor初期化routineのindirect helper callは、
- `0x0010244E`側: R9=`0x000CEE76`、`0x00102458 JSR @R9`。
- `0x001031B2`側: R8=`0x000CEE76`、`0x001031BC JSR @R8`。

`0x000CEE76` はR4をbyte化し、R0へliteral address `0x0043E098` を返すhelper。どちらも `0x001486EC` targetではない。続く `0x000BED64` callも別descriptor processing pathであり、1486ECへの接続は確認できない。

### C. 誤検出防止と判定

`0x0010C2BA`／`0x0010C3B2`／`0x0010C4AE` などlisting上で `MOV.L Rn,@(12,Rm)` と見える行は、周辺literal pool内のhalfwordで、隣接wordと合わせると `0x00421C43` 等のliteral値になる。実行Storeとして数えない。

判定: `0x0043E604` descriptor familyは実在する+12 writerだが、`0x001486EC` objectと同一型である証拠はなく、+4 fieldの意味も不一致。C4B0 caller候補／1486EC object writerとしては採用しない。`0x001486EC` のR6 object producerと同一型の+12 writerは未解決のまま。

次は、実際のR6 object provenanceと、+4がbuffer pointerとして設定されるwriterだけを抽出する。`0x00148724` signature-compatible候補は引き続き別経路として保持する。
