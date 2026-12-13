# Round 70 継続再開監査 — 既存callback解析の重複確認

調査日: 2026-12-12
対象docs branch: `docs/ai-readable-meter-docs`
ソース解析基準コミット: `4032712f56184d795e8d739036dd6b4915d524ab`
対象private-data branch: `data/split-rom-dump-0x4000`

## 1. 今回の確認目的

Round 70の依頼内容を、既存資料と照合し、未完了項目を再実施せずに切り分ける。対象は次の4群。

- setter `0x0015251C`、trampoline `0x00153AEA`、store site `0x001540BA/0x001540BE`
- slot clear／reader／invoker `0x00152848`、`0x001540F0)、`0x00154108`
- 代替object callback `0x001486EC)、`0x00148724`
- C4B0 `0x0010C4B0` への実行経路

## 2. 既存記録の再照合結果

以下の資料を読み直した。

- `AI-START-HERE.md`
- `ACTIVE-TASK.md`
- `CURRENT-FINDINGS.md`
- `23-round69-10c4b0-caller-recheck.md`
- `24-round69-120000-127fff-indirect-callback-audit.md`
- `25-round70-callback-registration-and-object-path.md`
- `TECHNICAL-INDEX.md`

### 2.1 setter chain

既存記録の命令列は次のとおりで、今回の再照合でも変更すべき根拠は見つからなかった。

```
0x0015251C -> JMP @R3 -> 0x00153AEA
0x00153AEA -> JMP @R3 -> 0x001540BA
0x001540BA: R2 = 0x01079CF0
0x001540BE: MOV.L R4,@R2
```

従ってslotに保存される値はsetter entry時のR4そのもの。setter callerとentry R4の生成元・実値は未確定であり、C4B0が登録されるという結論は出せない。

既存Round 69/70資料にはROM listing全126 chunkを対象としたabsolute literal／隣接halfword pair／direct branch監査が記録されている。今回、同じ全域検索を重ねて実施したとは扱わない。未発見という結果は、computed target、register-indirect dispatch、RAM-resident code、external entryを否定しない。

### 2.2 slot lifecycle

既存記録で確認済みの順序要素:

- clear writer: `0x00152848` がzeroを `0x01079CF0` にstore
- register writer: `0x001540BE` がentry R4をstore
- reader/null check: `0x001540F0` 付近
- indirect callback call: `0x00154108`

clear pathの上位chain `0x0014F414 -> 0x001514B4 -> 0x001526D0 -> 0x00152836` は確認済み。ただしclearとsetterの実行順序、setterが呼ばれる条件、clear以外のde-registration writerは未確認。

既存RAM snapshotのcapture windowは `0x00420000–0x0045FFFF` で、slot `0x01079CF0` は含まれない。既存snapshotからslot実値を推定しない。

### 2.3 callback input byteと登録targetの分離

`0x0015405A` はcallbackへ渡すbyte bufferのappend/reset側であり、setter R4を作る処理ではない。既存資料ではappend候補byte 0–6、record table `0x010787FE`、46-byte stride、`word[record+0x2C] == 3` によるbyte選択が整理済み。

このinput-byte経路をcallback function pointerの登録値と混同しない。

### 2.4 代替object path

`0x001486EC` はR6をobject baseとして扱い、`0x00148724` はobject+0x0Cのpointerを間接call targetとして読む。R4はinput byte、R5はobject+4由来pointer。

+4/+8の局所writerは確認済みだが、+0x0C writerとR6 object creatorは未確認。既知の `0x0043E604` descriptor familyはlayout/type mismatchとして除外済みであり、再調査しない。

### 2.5 C4B0接続

C4B0のR4 byte処理、gate、`0x0043E1D0` Store、および `0x00113244` readerへの静的data dependencyは既存資料にある。一方、slotまたはobjectにC4B0が登録される証拠、同一実行pathでのcaller、E195 selectorとの実行順序はない。

VBR+0xFC経路についても、標準reset後のVBR=0、vector #63 target `0x00040B18`、wrapperがR0を `0xFFFFFEF1` に置換する点、table[14]から `0x000418A0` に進む点まで既存Round 70資料に記録済み。5つのR4=20 callsiteをC4B0 callerと扱わない。

## 3. 今回の再開監査で新たに確定したこと

**新しいfirmware caller、callback登録値、RAM slot値は今回の資料照合だけでは追加確定していない。**

今回の成果は、ユーザー指定の調査対象が既存Round 70資料に既に詳細記録されていること、また既存資料内で次の未解決事項が明確に残っていることを再確認した点である。

1. `0x0015251C` のcallerとsetter entry R4の生成元。
2. `0x01079CF0` の非zero runtime値、登録条件、clearとの実行順序。
3. `0x001486EC` に渡るR6 objectの生成元と、同layoutの+0x0C writer。
4. callback targetがC4B0と判明した場合のR4生成・gate・E1D0 Store・13244 reader・E195 selectorの同一path実証。

## 4. 次の調査手順（重複回避）

1. setter callerについては、既存の全ROM literal/direct-branch監査を再実行しない。次は `0x0015251C` が登録される可能性のあるRAM-resident code、external/API境界、またはcomputed dispatchを示す一次資料を探す。根拠がないAPI名は付けない。
2. runtime captureが可能な場合は `0x01079CF0` を含むmemory windowを取得し、clear後・setter後・invoker直前を比較する。現存snapshotは対象外。
3. 代替object pathは `0x001486EC` のR6 reaching definitionを優先し、object creatorが見つかった場合に限って+0x0C writerを追う。既知descriptor familyは対象外。
4. callback targetがC4B0と確定するまでは、C4B0側のgateやE195とのruntime orderingを新たな確定事項として記載しない。
5. 各negative resultには検索したaddress range、命令形式、未対象のtransfer形式を必ず併記する。

## 5. 変更範囲

- firmware source code: 変更なし
- feature branch: 変更なし
- PR／merge: 実施なし
- この記録はdocs branch内の調査継続メモとして追加する。


## 6. 代替object callbackの実行条件を命令列から再確認

調査追記日: 2026-12-12

参照:
- private-data: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x148000-0x14BFFF.txt`
- blob SHA-1: `033624fd082949b345d76682c6e707db75da4270`
- 確認範囲: `0x001486EC–0x00148740`

### 6.1 分岐条件と2つの処理経路

`0x001486EC` entryで `R14=R6`（object base）、`R11=R4`（input pointer）、`R13=R5`（length／loop limit）を保持する。

- `0x001486FA–0x001486FE`: `long[object+0]` を読み、値が1なら `0x00148702` 側へ進む。値が1以外なら `0x0014871A` へ分岐する。
- state=1側: `0x00148704–0x00148718` でhelper `0x00145AEC` を呼び、object+4とobject+8をentry R5分だけ加算更新した後、callback loopへ入らずreturn pathへ進む。
- state!=1側: `0x0014871A–0x0014871C` でR13をsigned-positive判定する。R13が0以下ならcallback loopを実行せずreturnする。正の場合のみ `0x00148720` 以降へ進む。

したがって、**この関数のcallback dispatch条件は少なくとも state!=1 かつ entry R5>0**。state=1はcallback実行ではなくhelper／offset更新経路を選ぶ。

### 6.2 callback loopの引数・継続条件

state!=1かつR5>0の経路では、各iterationで次を実行する。

- `0x00148720`: `R0=long[object+0x0C]`（callback target）。
- `0x00148722`: `R5=long[object+4]`（context pointer）。
- `0x00148724`: `JSR @R0`。
- delay slot `0x00148726`: `R4=byte[ R11 ]` をloadし、R11を1 byte進める。
- `0x00148728–0x0014872A`: callback return R0が `0xFFFFFFFF`（-1）ならloopを終了。
- それ以外は `0x0014872E–0x00148736` でloop counter R12と `object+8` を1ずつ進め、残りlengthと比較して継続する。

object+0x0Cはiterationごとに再loadされる。従って静的には「一度だけtargetをcacheして呼ぶ」形ではなく、各iteration時点のfield値をcall targetに使う。ただし、通常の単一thread実行でcallback自身がfieldを書き換えるか、割込み等が介在するかは別途runtime証拠が必要。

### 6.3 既存結論との整合・未解決

- この確認は既存§3のobject layoutを具体化するもので、+0x0C writerやR6 creatorを新たに発見したものではない。
- object+0x0Cはこの関数内ではread-only。+4/+8の更新はstate=1 branchに限定され、callback branch内の+8更新はprogress counter。
- C4B0はR4 byte引数とのsignature compatibilityを持つ候補のまま。object+0x0Cの実値がC4B0である証拠はない。
- `0x0043E604` descriptor familyは既存の型不一致判定を維持し、再調査していない。

**更新判定:** alternative object callbackのdispatch gateは静的に明確化できた（state!=1かつpositive length）。一方、object生成元、+0x0C writer、callback target実値、C4B0接続は未解決のまま。

## 7. 今回の作業範囲と変更

- 新規に読み直したROM範囲: `0x148000–0x14BFFF` の該当routine。
- 既存の全ROM xref監査は再実行していない。
- firmware source code: 変更なし。
- docs branchのみ更新。


## 8. state=1 branchのhelper 0x00145AECを確認

調査追記日: 2026-12-12

参照:
- private-data: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x144000-0x147FFF.txt`
- 確認範囲: `0x00145AEC–0x00145B2C`

### 命令列の判定

`0x00145AEC` はR4=destination、R5=source、R6=byte lengthとして動作する。

- dest==sourceならcopyせずreturn。
- dest>=sourceならsourceからdestinationへ前方向にbyte copy。
- dest<sourceならend addressから逆方向にbyte copy。
- この方向選択により、source/destination領域がoverlapする場合にもデータを壊しにくいmemmove型のcopy処理となる。

`0x001486EC` のstate=1 branchは、entry R4をobject+4、entry R5をsource、entry R6をentry R5(length)としてこのhelperへ渡す。呼出後にobject+4とobject+8へlengthを加算する。

### 更新された解釈

state=1 branchはcallback invocationではなく、**object+4をdestinationとするlength byteのoverlap-safe copyと、object内offsetの進行更新**を行う経路と判断できる。これは前節のstate!=1かつpositive lengthというcallback dispatch gateの解釈を補強する。

このhelper自体はobject+0x0Cを書かず、callback target登録元の証拠にもならない。R6 object creator、+0x0C writer、実callback targetは引き続き未確認。


## 9. 0x001486ECの直接callerを追跡 — 10 callsiteは同一caller routine内

調査追記日: 2026-12-12

参照:
- private-data: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x144000-0x147FFF.txt`
- blob SHA-1: `d99a09a92fe94e3c946ca4e1509cfb687c3a66a7`
- caller routine: `0x00147694`（prologue `0x00147694`、epilogue `0x00147DEE`）
- caller-of-caller: `0x001470A0`（`0x001470CA JSR @R3`、R3 target=`0x00147694`）

### 9.1 direct callsite一覧

`0x001486EC` へのdirect BSRを `0x100000–0x17FFFF` のROM listing 32 chunkで照合した結果、検出した10 callsiteはすべて同一routine `0x00147694` 内に集中する。

- `0x00147CB4`
- `0x00147CDA`
- `0x00147CF0`
- `0x00147D0A`
- `0x00147D2C`
- `0x00147D3A`
- `0x00147D52`
- `0x00147D60`
- `0x00147D86`
- `0x00147DB8`

各callsite直前の `MOV R9,R6` により、`0x001486EC` のentry R6は常にR9 local object base。従って、この10 callsiteのobject生成／初期化はcaller routine `0x00147694` 内で追跡できる。

### 9.2 objectのstack allocationとfield初期化

`0x00147694` prologue内:

- `0x001476AC`: immediate `0x00C8` をR9へload。
- `0x001476B2`: R9 += R15。従ってR9はstack frame内のlocal objectを指す。
- `0x001476B8`: `long[object+0]` = R10 = 0。
- `0x001476BC`: `long[object+4]` = 0。
- `0x001476BE`: `long[object+8]` = 0。
- `0x00147710`: `long[object+0x0C]` = entry R5。
- `0x00147716`: `long[object+0]` = entry R4。
- `0x00147718`: `long[object+4]` = entry R6。
- `0x0014771A`: `long[object+8]` = 0。

caller-of-caller `0x001470A0` からの唯一確認できるdirect setup:

- `0x001470C2`: R5=0。
- `0x001470C6`: R7=stack argument。
- `0x001470C8`: R6=stack argument。
- `0x001470CA`: `JSR @R3`（R3=`0x00147694`）。
- delay slot `0x001470CC`: R4=1。

この呼出し形では、`0x00147694` のlocal objectは少なくとも次の値で初期化される:

```
object+0x00 = 1
object+0x04 = incoming R6
object+0x08 = 0
object+0x0C = incoming R5 = 0
```

### 9.3 10 callsiteがcallback invocationではない理由

`0x001486EC` のdispatch gateは前節の通り、`object+0 == 1` の場合はcallback loopではなくhelper `0x00145AEC` のcopy branchへ進む。

今回追跡したcaller `0x00147694` はobject+0へentry R4を格納し、そのentry R4はcaller-of-caller `0x001470CA` のdelay slotで1に設定される。10箇所すべてのcallsiteでR6=R9であるため、このobjectに対する10回の `0x001486EC` 呼び出しはstate=1 copy branchを実行する。object+0x0Cは0であり、callback targetとしてdereferenceされない。

**重要な区別:** `0x00147694` は `0x001486EC` の直接callerであることを確認したが、この実呼出し群はcallback dispatchの実例ではない。従ってこの結果をC4B0 callerの証拠や、nonzero callback pointer writerの証拠として扱わない。

### 9.4 更新判定と残課題

確認済み:
- `0x001486EC` のROM direct callerは、今回の `0x100000–0x17FFFF` listing検索では `0x00147694` 内の10箇所。
- `0x00147694` はR9をstack local objectとして生成し、+0/+4/+8/+0x0Cを初期化する。
- `0x001470A0` からの呼び出しではR4=1、R5=0が渡り、callback field +0x0Cは0。したがってこの呼び出し群はcopy mode。

未確認:
- `0x00147694` の他のentry／computed callerが存在するか（direct literal/branch検索外）。
- `0x001486EC` のstate!=1 callback branchを実際に通る別caller／runtime object。
- +0x0Cへnonzero function pointerを格納する別initializer、またはruntime writer。
- C4B0がこのobject callback pathへ登録されるか。

検索範囲の限界: 直接BSR target文字列を対象としたROM listing検索であり、register-indirect call、computed dispatch、RAM code、runtime patchは除外できない。

## 10. 0x00147694 のローカルオブジェクトを再検証 — 10 callsite の分岐条件は入口引数で固定

前節の10 callsiteについて、呼び出し位置ごとの R4/R5 の値だけでなく、callee 入口からローカルオブジェクトへの格納と、その後の再書き込み有無を確認した。

### 入口引数からの格納

ROM listing chunk `0x144000-0x147FFF.txt`（data branch `data/split-rom-dump-0x4000`、blob SHA `f53ab27f7256b4b34ef28a12901d81136ba3fa14`）の `0x00147694` 付近：

- `0x001476AC`：`R9` に `0x00C8` をロード
- `0x001476B2`：`R9 += R15`。以降 R9 はスタック上のローカルオブジェクト基底
- `0x001476B8` / `0x001476BC` / `0x001476BE`：`+0x00/+0x04/+0x08` を一旦 0 初期化
- `0x00147710`：入口 R5 を `[R9+0x0C]` に格納
- `0x00147716`：入口 R4 を `[R9+0x00]` に格納
- `0x00147718`：入口 R6 を `[R9+0x04]` に格納
- `0x0014771A`：0 を `[R9+0x08]` に格納

### 入口引数の確定

`0x00147694` の直接 caller として確認済みの `0x001470A0` では：

- `0x001470C2`：`R5=0`
- `0x001470C6`：`R7` にスタック引数をロード
- `0x001470C8`：`R6` にスタック引数をロード
- `0x001470CA`：`0x00147694` を呼び出す
- delay slot `0x001470CC`：`R4=1`

よって、この caller からの実行ではローカルオブジェクトは次の値になる：

```
object+0x00 = 1
object+0x04 = incoming R6
object+0x08 = 0
object+0x0C = 0
```

### 10 callsite までの再書き込み監査

`0x00147694` の本体範囲 `0x00147694-0x00147DDC` を調べたところ、R9 基底の `+0x00` と `+0x0C` への書き込みは上記初期化箇所だけだった。後半の `0x001486EC` への10 callsite（`0x00147CB4`, `0x00147CDA`, `0x00147CF0`, `0x00147D0A`, `0x00147D2C`, `0x00147D3A`, `0x00147D52`, `0x00147D60`, `0x00147D86`, `0x00147DB8`）の直前にある R4/R5 の設定は、callee が参照するローカルオブジェクトの `+0x00/+0x0C` を変更しない。

したがって、この直接 caller から入った実行に限れば、10 callsite すべてで object+0x00=1、object+0x0C=0 が維持される。既知の `0x001486EC` 分岐条件に照らすと、すべてコピー側に入り、`object+0x0C` の関数ポインタを呼ぶコールバック側には入らない。

### 意味づけと未解決点

- 10 callsite が同一ローカルオブジェクトを共有し、同じ caller invocation 内では入口引数由来の状態値が固定されることを確認した。
- 各 callsite の直前で設定される R4/R5 は、`0x001486EC` の別引数であり、object+0x00/object+0x0C の値ではない。両者を混同しない。
- これは `0x001470A0 -> 0x00147694` の直接呼び出し経路についての結論。別の入口経路や別のローカルオブジェクトについて、callback branch が存在しないことを意味しない。
- object+0x0C が非ゼロとなる callback-branch 用オブジェクトの生成元、実際に非ゼロ target を渡す caller、および C4B0 との接続は依然として未確認。

## 11. object+0x0C の類似書き込みを確認 — 24-byte record copy は callback object と未接続

`0x001486EC` の callback target field `[object+0x0C]` の生成元を探す過程で、ROM listing `0x14C000-0x14FFFF` の `0x0014FC24-0x0014FF7C` に、offset `+0x0C` を含む複数の構造体コピーを確認した。

### 確認できた処理

- `0x0014FC24-0x0014FC3C`：`R12` を source、`R11` を destination として、offset `+0x00,+0x04,+0x08,+0x0C,+0x10,+0x14` の6 longword（24 bytes）をコピー。
- `0x0014FC5C-0x0014FC72`：別 source `R8` から同じ24-byte領域を `R11` へコピー。
- `0x0014FCC0-0x0014FCD8`：`R13` から `R12` へ同じ6 longwordをコピー。
- `0x0014FCDA-0x0014FCF2`：global template `0x01074CC8` から `R12` へ同じ6 longwordをコピー。
- `0x0014FD74-0x0014FD8A` および `0x0014FE88-0x0014FE9E`、`0x0014FF66-0x0014FF7C` にも同種の24-byte copyがある。

### callback object と同一視できない理由

- この周辺では、コピー対象の `+0x0C` を含む24-byte recordを転送していることまでは確認できる。
- しかし、これらのrecord baseが `0x001486EC` に渡される証拠は見つかっていない。
- 当該routine内では、recordの `+0x0C` を読み出して `JSR @R0` する処理も確認できない。したがって、offset `+0x0C` が関数ポインタであるとは言えない。
- 近傍の `0x0014FB8C` はglobal領域 `0x01074CB0` を24-byte単位で扱い、source候補として `0x01074CC8` を参照する。これは別のrecord/table処理として保留し、callback object の生成元候補にはまだ採用しない。

### 現時点の判断

これは「offset +0x0C を持つ別の24-byte record family」の確認であり、`0x001486EC` のcallback target fieldとの関連は未証明。単に同じoffsetへlongwordを書いているという理由だけで、callback登録経路に結び付けない。

次に関連を判定するには、`0x01074CB0/0x01074CC8` のrecordが `0x001486EC` の呼び出し元へ渡るxref、または当該recordの `+0x0C` を間接call targetとして使う実行箇所が必要。



## 12. 0x001500CC を追跡 — 24-byte record は文字列／拡張子検査を含む

調査追記日: 2026-12-13

参照:
- private-data: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x14C000-0x14FFFF.txt`
- private-data: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x150000-0x153FFF.txt`
- 文字列検索helper: `0x0014718C`（listing `0x144000-0x147FFF`）

### 12.1 record検査helperの引数

呼出元 `0x0014FC18`、`0x0014FD26`、`0x0014FE74`、`0x0014FF54` は、いずれもrecord baseをR4、record+0x10のlongwordをR5として `0x001500CC` を呼ぶ。

helper entry:
- `0x001500DC`: R4（record base）をstackに保存。
- `0x001500DE`: R5（record+0x10）をstackに保存。
- `0x001500E0`: R5を46（ASCII '.'）に設定。
- `0x001500E2`: `0x0014718C` を呼び、delay slotで保存済みrecord baseをR4へ戻す。
- `0x001500E6`: helper戻り値をR10に保持。

`0x0014718C` はR4が指すbyte列を走査し、R5で指定されたbyte（ここでは46、'.'）を探す処理として読める。NUL終端に達した場合は見つからない経路へ進む。したがって `0x001500CC` はrecord先頭をNUL終端文字列として扱い、まずピリオド位置を探している。

### 12.2 +0x10 fieldの使用とsuffix処理

保存したrecord+0x10の値は `0x001500EC` でR0へ戻され、`TST #32,R0` によりbit 5が検査される。このflagに応じて、後続のmode/status処理を通るか、suffix処理へ進むかが分岐する。

suffix処理側では:
- `0x0015012E-0x0015013C`（routine内の該当命令列）で、見つかった'.'位置の後ろから最大3 byteをlocal bufferへコピーする。
- `0x00150144-0x00150160` で3 byteを走査し、ASCII 'a'–'z' の範囲なら各byteから0x20を引いて大文字化する。
- `0x00150168` でbuffer末尾にNULを置く。
- `0x00150164-0x00150176` で `0x0015E878` を基点とするlookup領域を参照し、`0x00145610` を呼び出して照合結果を得る。

この命令列は、record先頭の文字列から拡張子らしき'.'以降の3文字を抽出・大文字化し、lookupする処理と整合する。ただし、lookup table `0x0015E878` の各entryの意味までは今回確定していないため、特定のファイル形式や機能名は付けない。

### 12.3 24-byte record familyとの関係

`0x0014FC18` 等の呼出元はrecord+0x10を検査helperへ渡し、戻り値が1の場合にrecord全体（+0x00〜+0x14の6 longword）をコピーする。

よって、前節で見つけた24-byte record群は、少なくともこの処理経路では「先頭文字列」と「+0x10のflag」を使った検査・選別対象である。+0x0Cも6 longwordの一部としてコピーされるが、`0x001500CC` が+0x0Cをcallback targetとして呼ぶわけではない。

### 12.4 判定と限界

確認できたこと:
- `0x001500CC` はrecord baseとrecord+0x10を受け取り、record baseの文字列中から'.'を検索する。
- record+0x10のbit 5を分岐条件として参照する。
- suffixらしき最大3文字を大文字化し、`0x0015E878` lookup領域と照合する処理がある。
- 24-byte recordの+0x0Cはこの経路ではrecord copyの一要素であり、関数ポインタとして間接callされていない。

未確認:
- `0x0015E878` lookup tableの全entryの意味と、`0x00145610` の正確な比較仕様。
- このrecord familyの上位機能名、および別のroutineで+0x0Cが別用途に使われる可能性。
- このrecord familyと `0x001486EC` object callback pathの接続。

**更新判定:** 24-byte record familyは文字列／拡張子検査を含む選別処理で使われている。したがって、offset +0x0Cが一致するだけではcallback objectと結び付けられないという前節の結論を維持する。C4B0との接続も確認されていない。

## 13. 今回の追加調査範囲

- `0x0014FB8C` 周辺のrecord検査helper呼出しとrecord copy。
- `0x001500CC` の命令列および `0x0014718C` の文字列検索動作。
- firmware source code: 変更なし。
- docs branchのみ更新。


## 14. 0x0015E878 lookup tableを復号 — 11種類の3文字suffixを照合

調査追記日: 2026-12-13

参照:
- `0x150000-0x153FFF.txt`（`0x001500CC` のsuffix照合ループ）
- `0x15C000-0x15FFFF.txt`（`0x0015E878` のデータ領域）
- `0x144000-0x147FFF.txt`（文字列比較helper `0x00145610`）

### 14.1 lookup tableの内容

`0x001500CC` 内の `0x00150164-0x00150176`:
- R7 = `0x0015E878`（lookup table base）
- R5 = 11（entry数）
- R4 = suffix index（0から開始）
- `SHLL2 R0` により indexを4倍し、R0 = table base + index*4
- R1 = suffix buffer（delay slotの `MOV R6,R1`）
- `JSR @R3` で `0x00145610` を呼び、R0の比較結果が0なら一致

ROM listingのbyte列を4-byte entryとして読むと、tableの先頭11 entryは以下:

| index | address | 文字列 |
|---:|---:|---|
| 0 | `0x0015E878` | `M2A` |
| 1 | `0x0015E87C` | `M2B` |
| 2 | `0x0015E880` | `M2V` |
| 3 | `0x0015E884` | `M2K` |
| 4 | `0x0015E888` | `M2I` |
| 5 | `0x0015E88C` | `WAV` |
| 6 | `0x0015E890` | `AIF` |
| 7 | `0x0015E894` | `DLS` |
| 8 | `0x0015E898` | `MP3` |
| 9 | `0x0015E89C` | `MID` |
| 10 | `0x0015E8A0` | `M2C` |

各entryは3文字とNUL終端を含む4 bytes。index 10までの11件を走査するため、`0x0015E8A4` 以降のデータはこのloopの対象外。

### 14.2 比較helperの動作

`0x00145610` はR0とR1を指すbyte列を比較する。両方のalignmentが合う場合はbyte単位で比較し、NULまたは不一致byteに達した時点で差分をR0へ返す。比較対象が一致すれば差分0となる。alignment条件が合わない場合は `0x001475B8` へjumpして別経路で比較する。

したがって `0x001500CC` のsuffix照合は、拡張子bufferと上記11件のNUL終端文字列を順に比較する処理として確定できる。

### 14.3 一致後の処理と解釈の限界

比較結果が0でない場合、`0x00150198-0x0015019E` でindexを増やし、11件の範囲で次entryへ進む。一致した場合は `0x0015017E-0x0015018A` で `0x01074B10 + 70 + index` に相当するbyteを参照し、0でなければ `0x01074B10+83` にindex、`+84` にR12を格納して成功経路へ進む。該当byteが0なら不一致扱いの戻り値0へ進む。

この追加条件の意味（entryごとの有効化／属性mask等）は、該当RAM領域の初期化元と照合しない限り断定しない。なおR12は `0x001500F0` のBT/S delay slot `0x001500F2` で1に設定されるため、このroutineの一致成功時に `+84` へ書かれる値は1。offset 70、83、84はいずれもSH命令の10進immediateであり、それぞれ0x46、0x53、0x54に相当する。また、拡張子文字列が示す各形式のMU2000内部での機能上の意味も、現時点では名前以上のことを付け加えない。

### 14.4 更新判定

- `0x0015E878` は機械語ではなく、suffix照合用の4-byte文字列entryが並ぶデータ領域。
- 照合対象は `M2A, M2B, M2V, M2K, M2I, WAV, AIF, DLS, MP3, MID, M2C` の11種類。
- `0x001500CC` がrecord先頭文字列から'.'以降を最大3文字抽出し、大文字化して、このtableと照合するという前節の解析を具体的に裏付けた。
- このrecord familyは文字列／拡張子とflagを使う選別処理であり、`0x001486EC` のcallback objectやC4B0登録経路との接続は依然として未確認。

未解決の次の焦点は、`0x01074B10+70` のentry別byteを初期化する箇所、および `0x01074B10+83/+84` の結果fieldを後段がどう使うかである。


## 15. 0x01074B10 管理構造のfield利用を追跡 — entry別enable byteと結果field

調査追記日: 2026-12-13

参照ROM listing:
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x150000-0x153FFF.txt`

### 15.1 管理構造baseと主要field

`0x001500CC` を中心に `0x01074B10` の参照を確認した。今回の範囲で意味を命令列から追えたfield:

| offset | 実際の参照 | 現時点の解釈 |
|---:|---|---|
| +0x40 (64) | longword read/write、カウンタ／状態値として増減・比較 | 呼出し経路の進捗値。詳細用途は別途追跡 |
| +0x44 (68) | word read/write | 文字列長または位置を管理するword。複数routineが+0x69 bufferと組み合わせて使用 |
| +0x46 (70) | `0x001500CC` が `base+70+index` のbyteを読む | 11候補それぞれのenable/valid byteとして機能 |
| +0x52 (82) | byte read | mode/state値。値1、2で分岐 |
| +0x53 (83) | byte write | suffix一致時にindex、別modeでは12を書き込む結果field |
| +0x54 (84) | byte write | suffix一致時に1、別modeでは0を書き込む結果field |
| +0x69 (105) | byte string buffer read/write | path/name文字列を保持するbuffer |

上記offsetはSH命令のimmediate値（10進）に基づく。特に+70/+83/+84はbyteアクセスであり、+68はword、+64はlongwordアクセス。

### 15.2 +70 + index はentry別enable byte

`0x001500CC` のsuffix照合ループ（`0x00150164-0x0015019E`）は11件のtable entryを順に比較する。一致した場合:
- `0x0015017E-0x00150186`: indexを使って `0x01074B10 + 70 + index` のbyteを読む。
- `0x00150188-0x0015018A`: そのbyteが0なら一致候補を採用せず、戻り値0へ進む。
- byteが0以外なら `0x0015018C-0x00150192` で `base+83` にindex、`base+84` にR12を書き込む。
- R12は `0x001500F0-0x001500F2` のbranch delay slotで1に設定されているため、このsuffix一致経路で `+84=1`。

従って `+70..+80` の11 bytesは、11種類のsuffix候補それぞれの有効状態を保持する配列として機能している。これは命令列上の用途であり、初期値や各byteを設定する上位機能の意味はまだ未確認。

### 15.3 +83/+84の別mode経路

suffix照合へ進まない経路（`0x001500EE-0x00150128`）では、入力flag bit 5や `base+82` の値により分岐する。
- bit 5がclearの場合、まず `base+83=12` を書き込む。
- `base+82` が1なら成功終了側へ進む。
- `base+82` が2なら `0x0015E8B4` の文字列と入力文字列を `0x00145610` で比較し、`base+84=0` を設定する。
- 上記以外のstate値では `base+84=0` を設定して終了する。

よって+83/+84は単純な「拡張子index」だけではなく、modeによって異なる意味を持つ結果byte pairである。+83に12が入る経路と、suffix index 0..10が入る経路を混同しない。

### 15.4 +0x69 string bufferを使う周辺routine

同じlisting内の以下routineも `0x01074B10+105` を文字列bufferとして使用する:
- `0x001503AC`: 入力byteとbuffer内容を使い、separator '\\' の位置を調べながら文字列を加工する。
- `0x00150494`: buffer中の'\\'位置を走査し、別領域への文字列コピー／区切り処理を行う。
- `0x001501FC` 付近: 入力文字列を+105 bufferへコピーし、+68 wordと+64 longwordを更新する。
- `0x00150AC0` 付近: +105 bufferを別の作業領域と比較し、関連するstate/record情報を更新する。

これらは+105がファイル名またはpath形式の文字列bufferであることを支持する。ただし、このbufferを使うroutine群全体の上位API名や用途名はまだ特定していない。

### 15.5 未確認事項と次の焦点

- `+70..+80` の11 enable byteを初期化／更新する箇所は、今回確認した `0x150000-0x153FFF` listing内では特定できていない。
- RAM snapshotの既知取得範囲は `0x00420000-0x0045FFFF` であり、`0x01074B10` の実行時値はそこから推定しない。
- +64/+68の厳密な意味、+82のstate値を設定する全経路、+83/+84を読む後段routineは未解決。
- 24-byte record family `0x01074CC8` とこの管理構造 `0x01074B10` の連携は同一listing中に隣接処理が見えるが、record familyのcallback object化やC4B0登録との関係は未証明。

**更新判定:** `0x01074B10` は文字列bufferと候補状態を保持する管理構造であり、+70..+80は11候補の個別enable byte、+83/+84はmode依存の照合結果fieldと判断できる。初期化元の特定は継続課題。



## 16. +70..+80 の初期化元候補を発見 — 0x00110500 が13 byteをzero-clear後、mode別に選択byteをset

調査追記日: 2026-12-13

参照:
- private-data: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x110000-0x113FFF.txt`
- blob SHA-1: `fbdc1669f2ce65818f2d3ce54d135fe24935e00f`
- routine entry候補: `0x00110500`
- 管理構造base: `0x01074B10`

### 16.1 +70..+82 のzero-clear loop

`0x00110520` でR6に `0x01074B10`、R7に13を設定し、次のloopを実行する。

- `0x00110526`: R5 = R13（index）
- `0x0011052A-0x0011052E`: R2 = base + 70 + index
- `0x00110530`: byte[base+70+index] = R13（index初期値は0）
- `0x00110532`: indexを1増加
- `0x00110536-0x00110538`: indexが13未満ならloop

このため、この経路では `0x01074B10+70` から `+82` までの13 byteをすべて0にする。suffix候補のenable配列 `+70..+80` だけでなく、state byte `+82` もこのloopでzero-clearされる。+81もclear対象だが、現時点で用途は未特定。

### 16.2 mode byteに応じた再設定

zero-clear後、`0x0011053C` で `byte[0x0043E194]` を読み、値に応じて分岐する。

- mode=0: `0x00110542` から `0x001105B0` の経路。+70..+82のzero-clear後、R5=1を使って `0x0043E194` 側のbitを検査・更新する。
- mode=1: `0x00110548` から `0x0011055A`。+82=1に加え、+79、+75、+76、+70、+71、+72、+73、+74、+77を1にする。なお+70は `0x00110570` の `MOV.B R5,@R3`（R3=base+70）で書かれる。
- mode=2: `0x0011054A-0x00110558`。+80=1を設定した後、mode=1と共通の設定へ進み、+82、+79、+75、+76、+70、+71、+72、+73、+74、+77を1にする。
- mode=3: `0x0011054E` から `0x00110598`。+82=1を設定し、mode=0と同系統のbit検査・更新へ進む。
- その他: `0x00110552` から `0x001105F8` へ進み、ここで確認した+70..+82の個別set処理は通らない。

従って、+70..+80の11 byteは単に一括clearされるだけではなく、mode=1/2で一部indexが1に設定される。今回確認できたset対象は、mode=1でindex 0,1,2,3,4,5,6,7,9、mode=2ではそれにindex 10を加えたもの（address offsetで+70,+71,+72,+73,+74,+75,+76,+77,+79、さらに+80）。index 8（+78）はこのroutineのmode=1/2設定では0のまま。

### 16.3 このroutineから確定できる範囲

確認できたこと:
- `0x00110500` 付近に `0x01074B10+70..+82` のzero-clear writerがある。
- 同じ処理経路で、mode byte（`0x0043E194`）に応じて+70..+80の一部を1にするwriterがある。
- したがって、前節の「+70..+80の初期化／更新元は未特定」という記述は更新が必要。少なくともこのROM routineがそのwriterの一つである。
- +70..+80が11候補のenable byteであるという既存解釈と、mode別に一部だけを有効化する命令列は整合する。

未確認:
- `0x00110500` の上位caller／呼出条件、およびmode値0..3の上位機能上の意味。
- このroutine以外に+70..+80を書き換えるwriterがあるか。
- mode=1/2で設定された各indexが、どの利用環境・ファイル形式・機能に対応するか。
- RAM snapshotの既知範囲は `0x00420000-0x0045FFFF` であり、`0x01074B10` のruntime値を示すものではない。

### 16.4 検索範囲と限界

今回は `0x108000-0x113FFF` のlistingを追加確認し、`0x00110500` の具体的なwriterを発見した。ROM全域の全writerを確定したという意味ではない。register-indirect store、computed base、RAM code等による別writerの可能性は残る。firmware sourceは変更していない。


## 17. +83結果byteの後段参照を確認 — suffix table pointerの選択に使われる

調査追記日: 2026-12-13

参照:
- private-data: `0x110000-0x113FFF.txt`（blob SHA `fbdc1669f2ce65818f2d3ce54d135fe24935e00f`）
- routine: `0x00112B86-0x00112C16`

`0x00112B86` のroutineでは、`0x01074B10+83` を読み、そのbyteを4倍して `0x0015E878` に加算する。

- `0x00112BC6`: R0=83
- `0x00112BCA`: R5 = byte[`0x01074B10+83`]
- `0x00112BCE`: R5を2 bit左shift（4倍）
- `0x00112BD0`: table base `0x0015E878` を加算
- `0x00112BD2`: `0x0014716C` を呼び出し、R4にはpath/name由来のlocal string pointerを渡す

このroutineは+83の値を、`0x0015E878` を基点とする4-byte strideの文字列entry選択に利用している。これは+83が後段処理から読まれること、およびsuffix tableとの関係を裏付ける。ただし、このroutine単独では+83=12の特殊経路で何が選択されるか、table末尾のentryの意味、呼出し全体の機能名までは確定しない。既存のsuffix照合loopが走査するindex 0..10と、後段consumerが受け取る+83の値域は区別して扱う。

**更新判定:** +70..+80のwriterを少なくとも一つ特定し、+83の後段readerも一つ確認した。上位caller・modeの意味・全writer集合・+83=12の扱いは継続課題。



## 18. 0x00110500 の初期化は command value 16 の分岐 — mode sourceは0x0043E194

調査追記日: 2026-12-13

参照:
- private-data: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x110000-0x113FFF.txt`
- blob SHA-1: `fbdc1669f2ce65818f2d3ce54d135fe24935e00f`

### 18.1 routine入口のcommand dispatch

`0x00110500` はentry R4の下位byteをR0へ取り込み、次の値を比較する。

- `0x00110506`: command 10なら `0x001105D6` へ分岐。
- `0x00110514`: command 11なら `0x001105E8` へ分岐。
- `0x00110518`: command 16以外は `0x001105F8` へ進む。
- command 16だけが `0x0011051C` 以降の初期化・mode判定処理へ進む。

command 10/11の分岐は、`0x00421C55` のbyte値を増減し、境界条件に応じて `0x0043DDD4` が指すbyteへ値を出力する処理である。少なくとも、これらの分岐は+70..+82のzero-clear loopには入らない。

従って、前節で確認した13-byte zero-clearとmode別enable byte設定は、`0x00110500` が呼ばれるたびに無条件で実行されるのではなく、R4のcommand valueが16の場合に限定される。

### 18.2 mode source

command 16の経路では、`0x0011053C` が `0x0043E194` を読み、そのbyte値を0,1,2,3と比較して分岐する。従って、前節のmode 0..3は `0x01074B10` 内の状態byteから読み出したものではなく、別RAM byte `0x0043E194` を直接参照している。

RAM snapshotの既知カバー範囲 `0x00420000-0x0045FFFF` には `0x0043E194` が含まれる。ただし、ここで参照できるlistingだけから実機時の値や、どの上位処理がこのbyteを設定したかは確定しない。

### 18.3 残る課題

- `0x00110500` の呼出元、またはcommand dispatch tableの登録箇所。
- command value 16を発行する上位機能。
- `0x0043E194` の全writerと、そのmode値の意味。
- command 10/11の呼出目的と `0x00421C55` の意味。

この節はcommand分岐条件を明確化したもので、mode値の機能名やcallback経路との関係を確定するものではない。


## 19. 0x0043E194 は複数routineからbit 0をOR更新される — 単純なmode enumと断定しない

調査追記日: 2026-12-13

参照:
- private-data: `0x108000-0x10BFFF.txt`（blob SHA `27f5e1c4d6831164e37951dc8a3345b167ce2344`）
- private-data: `0x10C000-0x10FFFF.txt`（blob SHA `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d`）
- 既存のcommand-16 reader: `0x0011053C-0x00110550`

### 19.1 別routine群によるbit 0のread-modify-write

`0x0043E194` をPC-relative literalから取得し、byteを読み、`OR #1` 後に同じaddressへ書き戻す命令列を複数確認した。

代表例:
- `0x00108950-0x00108956`: `0x0043E194` を読み、bit 0をORして同じaddressへ書く。直前に `0x001072BE` を呼び出している。
- `0x0010919C-0x001091AC`: 同addressを読み、R13とのbit testを通過した場合にbit 0をORして書き戻す。直前に `0x00110B98` を呼び出している。
- `0x0010A46C-0x0010A474` および `0x0010A4BC-0x0010A4C6`: 同addressのbit 0をORして書き戻す。
- `0x0010AF1C-0x0010AF2C`: R13とのbit testを通過した場合にbit 0をORして書き戻す。
- `0x0010BD5E-0x0010BD64`: 同addressのbit 0をORして書き戻す。
- `0x0010E596-0x0010E5AA` および `0x0010E984-0x0010E994`: 条件成立時に同addressのbit 0をORして書き戻す。

これらは別routine内のread-modify-writeであり、少なくとも `0x0043E194` のbit 0が複数処理からsetされることを示す。各routineの上位機能名や、bit 0をsetする操作の意味はまだ特定していない。

### 19.2 command 16 readerとの整合性・未解決点

一方、`0x0011053C-0x00110550` は同じbyte全体を読み、値を0,1,2,3と比較してmode分岐する。これは単純な矛盾とは限らない。例えばbit 0以外のbitが別経路で管理される可能性や、値0..3が複数bitの組合せを表す可能性がある。ただし、現時点ではそのいずれも確定していない。

今回の範囲で確認できたのはbit 0をsetするread-modify-writeであり、`0x0043E194` の全writer、bit clear処理、初期化処理、値0..3の生成条件ではない。従って、このbyteを「mode enum専用」と断定せず、現段階では複数routineが共有するstate/flag byteとして扱う。command 16側がその全byte値をmode selectorとして読むことは別の観測事実として保持する。

### 19.3 caller追跡の進捗と限界

ROM listingの `0x100000-0x123FFF` の各chunkについて、文字列 `00110500` のliteral出現を検索したが、該当する参照は見つからなかった。これは直接callerが存在しないことの証明ではない。register-indirect call、relative/encoded dispatch table、別chunk内の参照、runtimeで組み立てられるtarget等は、この単純なliteral検索では捕捉できない。

`0x00110500` の末尾は `0x000FA1C4` へのtail jumpで共通処理へ移る構造を示すが、今回の観測だけではそのdispatchの逆方向（誰が `0x00110500` を選択するか）は特定できていない。

### 19.4 更新判定

- `0x0043E194` は少なくとも複数routineからbit 0をOR更新される。
- `0x00110500` は同byte全体を0..3と比較する。したがって「mode enum専用」とする解釈は保留し、共有state/flag byteとして扱う。
- `0x00110500` の直接literal callerは今回の `0x100000-0x123FFF` 検索では見つからなかったが、indirect dispatch経由の可能性は残る。
- callback slot `0x01079CF0`、object callback field `object+0x0C`、C4B0との接続は依然として未証明。今回の `0x0043E194` のbit更新をcallback登録の証拠として扱わない。


## 20. +70..+82 に触れる別command-16処理経路も存在 — 0x00110500だけをwriterとみなさない

調査追記日: 2026-12-13

参照:
- private-data: `0x108000-0x10BFFF.txt`（blob SHA `27f5e1c4d6831164e37951dc8a3345b167ce2344`）

### 20.1 routine 0x00108A48内の別command-16処理経路

function entryは `0x00108A48`。その内部の `0x00108B8A-0x00108BAC` ではstack localのcommand値（`R0=[R15]`）を9,10,11,16と比較し、16の場合に `0x00108BAC` から次の処理へ入る。

- `0x00108BB0`: R6 = `0x01074B10`
- `0x00108BB2`: R8 = 13
- `0x00108BB8-0x00108BC8`: R6+70+indexのbyteへR13を書き込みながら、index 0..12を走査
- `0x00108BCA`: R7 = `0x0043E194`
- `0x00108BD2-0x00108BE6`: command/state byteを0,1,2,3と比較して分岐

この経路も+70..+82の13 byteへ書き込む別writerである。R13はroutine先頭で一旦 `-128` に設定されるが、`0x00108A74` の `BT/S` のdelay slot `0x00108A76` で `MOV #0,R13` が実行される。その後のcommand-16分岐は `0x00108B84` を経てloopへ到達するため、この経路でもR13=0が確定し、+70..+82をzero-clearする。また、`0x00108BCA`以降のmode別処理は `0x00110500` と似た分岐値を持つが、同一routineの複製・共通実装・同一の上位機能とまでは確認できていない。

### 20.2 0x00109794付近の別処理経路

`0x00109794-0x001097B0` でも、別のcommand-16経路が同じ管理構造を更新する。

- `0x00109794`: `0x0043DFFB` をR3へロード
- `0x00109798`: R10 = `0x01074B10`
- `0x0010979A`: R5 = 13
- `0x001097A0-0x001097B0`: `base+70+index` にR13を書き込み、index 0..12を走査
- `0x001097B2`: R14 = `0x0043E194`
- `0x001097B4-0x001097D8`: `byte[0x0043E194]` を0,1,2,3,4,5と比較する分岐

この処理経路のmode比較値は0..5であり、`0x00110500` の0..3とは異なる。従って、`0x0043E194` をROM全体で共通の単一enumとして解釈するのは危険であり、command／処理経路ごとに値域と条件を分けて調べる必要がある。

### 20.3 更新判定

- `0x01074B10+70..+82` へのwriterは、少なくとも `0x00110500`、`0x00108BAC`付近、`0x00109794`付近の複数経路で確認できる。
- これらは同じ13-byte領域と `0x0043E194` を参照するが、store sourceやmode比較値に差がある。各経路のR13/R11/R14等の値の由来を追うまでは、同一の初期化処理・同じmode意味とは断定しない。
- 前節の「少なくとも一つwriterを確認」という結論を、「複数の独立したwriter候補を確認」に更新する。
- +70..+80の全writer集合、各経路でのR13の実値、mode 0..5の上位機能上の意味は未解決。
- これらのwriterはcallback slot `0x01079CF0` またはobject callback field `object+0x0C` の登録証拠ではない。


## 21. 0x00109794経路のR13はroutine内で0に初期化される — 13-byte zero-clearを確認

調査追記日: 2026-12-13

参照:
- private-data: `0x108000-0x10BFFF.txt`（blob SHA `27f5e1c4d6831164e37951dc8a3345b167ce2344`）

### 21.1 routine entryとR13初期化

`0x001096EA` から始まるroutine prologueを確認した。

- `0x001096EC`: R13をstackへ保存
- `0x001096EE`: `MOV #0,R13`
- `0x00109702`: entry R4をstack localへ保存
- `0x0010972E`: command値16を判定
- `0x00109736-0x00109744`: helper `0x00111164` 呼び出し後、戻り値がzeroなら `0x00109794` へ分岐

`0x00109794-0x001097B0` の13-byte loopでは、R13をR4へ移し、その下位byteを `0x01074B10+70+index` に書く。R13はこのroutine内で明示的に0初期化されており、loopまでに非zero値へ変更される命令は確認できない。従って、この経路は `+70..+82` の13 byteをzero-clearするwriterと判断できる。

### 21.2 mode分岐

zero-clear後、`0x001097B2` で `0x0043E194` を参照し、0,1,2,3,4,5を比較する。これは `0x00110500` の0..3分岐より広い値域である。

したがって、このroutineは「同じ13-byte arrayをzero-clearするが、その後のmode分岐は別の値域を持つ」別処理経路である。command 16という値が共通するだけで、上位機能やmodeの意味が同一とは断定しない。

### 21.3 §20の解釈更新

- `0x00109794` 経路はR13=0がroutine内で確定するため、+70..+82を0で初期化する処理。
- `0x00108A48` routine内の別経路も、delay slotでR13=0となるためzero-clearする。
- よって、今回確認した `0x00110500`、`0x00108A48`、`0x001096EA` の各command-16経路はいずれも+70..+82をzero-clearする。
- `0x00109794` が `0x00110500` と同じ上位command dispatchやcallback登録処理に属する証拠はない。


## 22. 3つのcommand-16経路すべてで+70..+82のzero-clearを確認

調査追記日: 2026-12-13

参照:
- private-data: `0x108000-0x10BFFF.txt`（blob SHA `27f5e1c4d6831164e37951dc8a3345b167ce2344`）

### 22.1 0x00108A48経路のR13確定

§20.1のcommand-16 loopは `0x0010891C` ではなく、routine entry `0x00108A48` に属する。prologue直前の `0x00108A46` でR13=-128となるが、`0x00108A74` の `BT/S` delay slotである `0x00108A76` は分岐の成否にかかわらず実行され、R13=0を設定する。その後command 16は `0x00108AA2-0x00108AA6` で `0x00108D0C` へ分岐し、別の分岐を経て `0x00108B84` からcommand dispatchへ戻り、`0x00108BAC` の13-byte loopへ到達する。従ってこのwriterもzero-clearである。

### 22.2 0x001096EA経路のR13確定

§21のroutine `0x001096EA` は `0x001096EE` でR13=0に初期化される。command 16の分岐は `0x0010972E-0x00109744` を経て `0x00109794` の13-byte loopへ到達し、R13の下位byteを+70..+82へ書く。loopまでにR13を変更する命令は確認できないため、ここもzero-clearである。

### 22.3 現時点の確定範囲

- `0x00110500`：command 16で+70..+82をclear。
- `0x00108A48`：command 16で+70..+82をclear。
- `0x001096EA`：command 16で+70..+82をclear。

3経路が同じ管理領域をzero-clearする事実は確認できた。一方、これらが同一の上位API、同一のdispatch table、同一のcallback registration lifecycleに属するかは未確認。各routineのcaller/dispatch登録元は引き続き別途追跡する。

また、`0x0010891C` は別routineであり、command 16の処理で `0x0043E194` のbit 0をOR更新する経路。ここを+70..+82のzero-clear loopを持つroutineと混同しない。



## 23. command-16 zero-clear経路の入口条件は異なる — caller追跡とdispatch調査の現状

調査追記日: 2026-12-13

参照:
- private-data: `0x108000-0x10BFFF.txt`（blob SHA `27f5e1c4d6831164e37951dc8a3345b167ce2344`）
- private-data: `0x124000-0x127FFF.txt`（blob SHA `2f73da78ffbce8b5f27c35e7b145422f8960be9c`）
- private-data: `0x128000-0x12BFFF.txt`（blob SHA `209f785aa6fe64c91ae5ccff1924d43594358e2f`）
- private-data: `0x12C000-0x12FFFF.txt`（blob SHA `12a0f92143a025d22c5ceae5f0bbbebe332a106e`）
- private-data: `0x130000-0x133FFF.txt`（blob SHA `436c6e5362f8f020417e1376afea522169ad33d3`）
- private-data: `0x134000-0x137FFF.txt`（blob SHA `abd346a2bee6a57ab3b48b98b17df316d67df2cd`）
- private-data: `0x138000-0x13BFFF.txt`（blob SHA `cc02e9cb799c2251a643e485b1b779f3974789ca`）
- private-data: `0x148000-0x14BFFF.txt`（blob SHA `033624fd082949b345d76682c6e707db75da4270`）
- private-data: `0x158000-0x15BFFF.txt`（blob SHA `6a031e9cb34e4046e332846c6bb618d7541d1b36`）
- private-data: `0x15C000-0x15FFFF.txt`（blob SHA `0c239d9b362682df87e42e4f9aca1731c956b06c`）

### 23.1 0x00108A48経路の正確な入口条件（§20.1/§22.1の補足訂正）

`0x00108A48` の冒頭では、entry R4をstack localへ保存し、`0x00421C52` のbyteを読み出してR6へ置く。

- `0x00108A66`: `byte[0x00421C52]` をR6へロード
- `0x00108A72`: R6 == 4 を比較
- `0x00108A74`: `BT/S 0x00108A7C`
- delay slot `0x00108A76`: `MOV #0,R13`（分岐成立・不成立どちらでも実行）
- R6 == 4の場合は `0x00108A7C` 以降のcommand分岐へ進み、command 16は `0x00108AA6` から `0x00108D0C` のreturn経路へ移る。
- R6 != 4の場合は `0x00108A78` のBRAで `0x00108B84` へ進み、そこでcommand 9/10/11/16をdispatchする。command 16は `0x00108BAC` からの13-byte clear loopへ入る。

従って、このroutineの+70..+82 zero-clear経路の入口条件は、少なくとも観測した制御フロー上では **`byte[0x00421C52] != 4` かつ command == 16** である。前節までの記述で「値4の側がclear loopへ入る」と読める表現があれば訂正する。値4の側は別のcommand処理群を通り、command 16ではclear loopへ入らずreturnする。

### 23.2 0x001096EA経路の入口条件

`0x001096EA` では、`0x00109704` で `byte[0x0043E0E6]` を読み、TSTの結果がnonzeroなら `0x00109748` 側の終了処理へ分岐する。zeroの場合のみ続行する。

続いてentry R4を保存したcommand値を判定し、command 16で `0x00111164` を呼ぶ。helper戻り値がzeroなら `0x00109794` のzero-clear loopへ入る。従って、今回確認できた入口条件は次の組み合わせである。

- `byte[0x0043E0E6] == 0`
- command == 16
- helper `0x00111164` の戻り値 == 0

この条件は `0x00108A48` の `0x00421C52` 判定とは異なる。両者が同じ上位APIや同じ初期化要求に属する証拠はまだない。

### 23.3 0x0010891Cはclear routineではなく別のstate updater

`0x0010891C` は別entryで、command 16の処理中に `0x0043E194` を読み、bit 0をORして書き戻す経路を持つ（`0x00108950-0x00108956`）。このroutineは+70..+82の13-byte zero-clear loopを実行しない。従って、`0x00108A48` のclear経路と混同しない。

### 23.4 caller/dispatch xrefの検索結果と限界

今回取得したROM listingの `0x100000-0x17FFFF` chunk群について、`8A48` および `96EA` のword表記を含む行を検索し、命令アドレス欄と無関係な同値を除外して確認したが、`0x00108A48` または `0x001096EA` を明確な直接call/branch targetとして示す参照は見つからなかった。検索対象の範囲では、単純な直接参照からcallerを確定できていない。

ただし、この検索は完全なdispatch table解析ではない。16-bit値の組み合わせ、相対table、register-indirect call、runtime生成target等の可能性は残る。また `0x001096EA` のentry R4がどこで設定されるか、`0x00108A48` のentry R4と呼び出し元の関係も未確定である。従って「callerなし」とは結論しない。

### 23.5 更新判定

- 3経路のzero-clear動作そのものは維持する。
- `0x00108A48` のclear pathは `byte[0x00421C52] != 4` 側にある。値4側のcommand 16は別経路でreturnする。
- `0x001096EA` は `byte[0x0043E0E6] == 0`、command 16、helper return 0を条件とする。
- `0x0010891C` は `0x0043E194` bit 0のOR updaterであり、zero-clear routineではない。
- 各入口のcaller、command dispatch登録元、`0x00421C52` と `0x0043E0E6` のwriter/semantic、3経路の上位機能上の関係は未解決。
- callback slot `0x01079CF0`、object callback field `object+0x0C`、C4B0との接続は依然として未証明。
