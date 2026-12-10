# record +0xF6 writer / dispatch base follow-up

最終更新: 2026-12-10  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`  
調査状態: **+0xF6..近傍を更新する静的writer／payload updaterを少なくとも5系統確認。+0xF6 byte自体を直接更新する4系統に加え、+0xF7..+0xFAを更新する追加経路を確認。全網羅性、dispatch対象recordとの同一性・上位callerは未確定。**

## 1. 調査対象

`0x0012CFB8` はR4のrecord pointerを使い、record `+0xF6` のbyteをR4へ読み込んで `0x000D0C40` へtail dispatchする。今回の目的は、次の3点を分離して追跡すること。

1. `0x0012CFB8` のR4が指すrecord baseの生成元。
2. そのrecordの `+0xF6` を書く全writerと更新条件。
3. writer／record base生成元がPART+／PART- callback経路へ接続するか。

## 2. 新たに確認した静的writer候補

### 2.1 `0x001396B4` — record +0xF6領域へのbyte writer

private-data listing:

- File: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x138000-0x13BFFF.txt`
- Git blob SHA-1: `cc02e9cb799c2251a643e485b1b779f3974789ca`
- 対象範囲: `0x1396B4-0x139720`

確認できる命令の流れ:

1. R4をrecord-like base pointerとして受け取る。
2. `byte[R4+0xDB]`を読み、`0x0106AC00`を基点とするword tableのindex計算に使う。
3. tableからwordを16回読み出す。
4. 各wordを7-bit単位に分け、R4基点の `+0xF6` から連続する32 byteへ書き込む。
   - `+0xF7 + 2*i`: wordの下位7-bit側。
   - `+0xF6 + 2*i`: wordの上位側（shift後の7-bit値）。
   - `i=0..15`。
5. よって、このroutineは単独の `+0xF6` byteだけではなく、`+0xF6..+0x115` の32-byte領域を更新する。

特に `0x1396D4-0x139718` のstore列は次の形である。

- `MOV.B R0,@(1,R3)`、`MOV.B R7,@R3`
- `R3 = R4 + 0xF6 + R5`
- loopごとに `R5` を2ずつ進める。

**判定:** `0x001396B4` は `R4+0xF6` を含む領域へのwriterであることを静的に確認。これが `0x0012CFB8` のdispatchで使われるrecord baseに対するwriterかどうかは、まだ未確定。

### 2.2 writer callsite `0x0013A3C0` とliteral pool

同じlistingの `0x13A32A` 付近に、次のcall sequenceがある。

- `0x13A3AC`: `R2 = 0xF6`
- `0x13A3B2`: `R2 += R4`（R2 = R4 + 0xF6）
- `0x13A3B4`: `R0 = 0xDD`
- `0x13A3BE`: `R0 -= 0x1D`（R0 = 0xC0）
- `0x13A3C0`: `JSR @R3`（R3 = `0x001396B4`）
- delay slot `0x13A3C2`: `MOV.L R2,@(R0,R4)`（`[R4+0xC0] = R4+0xF6`）

したがって、callerは `R4+0xF6` のpointerをrecord-like baseの `+0xC0` に保存したうえで、同じR4を引数として `0x001396B4` を呼ぶ。

このcaller周辺では、同じR4基点に対して `+0xD8`、`+0xDA`、`+0xDB`、`+0xDD`、`+0xB8`、`+0xC0`、`+0xF0` などのfieldを参照・更新している。64件record資料に現れるfield layoutとの整合性はあるが、R4が `0x00428D64 + index*0x134` のいずれかであることはまだ証明していない。

### 2.3 `0x0013A0BE` などの類似routine

`0x0013A0BE`、`0x0013A166`、`0x0013A194` などにも、`R4+0xF6` を計算して `R4+0xC0` へpointerを保存する類似sequenceがある。これらは `+0xF6` 領域を参照するpointer setupとして確認できるが、当該箇所自体は `+0xF6` へのbyte storeではない。writerとreader／pointer setupを混同しない。

## 3. dispatch readerとの関係

`0x0012CFB8` のlistingは次の通り。

- `0x12CFB8`: `MOV.W`でoffset `0x00F6`を取得。
- `0x12CFBA`: `0x000D0C40`を取得。
- `0x12CFBC`: `JMP @R3`。
- delay slot `0x12CFBE`: `MOV.B @(R0,R4),R4`（R4 = byte[record+0xF6]）。

これはreaderの静的動作を確認するものであり、`0x13A3C0 → 0x1396B4` writerが同じrecord pointerに対して実行されることまでは示さない。

## 4. 現在の確度

| 項目 | 状態 | 根拠 |
|---|---|---|
| `0x0012CFB8` が `record+0xF6` を読む | 確認済み | `0x12C000-0x12FFFF.txt` |
| `0x001396B4` が `R4+0xF6..+0x115` を書く | 確認済み | `0x138000-0x13BFFF.txt` |
| `0x0013A372` 内の `0x0013A3C0` が `0x001396B4` を呼び、`R4+0xC0` に `R4+0xF6` を保存 | 確認済み | 同上 |
| `0x0013A372` のR4が64件record arrayのbaseである | 未確認 | 上位caller／pointer生成元が未追跡 |
| `0x0012CFB8` と `0x001396B4` が同一recordを扱う | 未確認 | 実行時接続・caller chain未確認 |
| `0x001396B4` がPART+／PART-で実行される | 未確認 | snapshot相関だけでは判定不可 |
| `0x0106AC00` tableの実データと値の意味 | 未確認 | ROM listingの外部RAM pointer。table内容・生成元の追跡が必要 |

## 5. 次の調査

1. `0x0013A372` を呼ぶ上位callerまたはcallback tableを特定し、R4の設定箇所まで遡る。
2. `0x001396B4` の全callerをROM全域で監査する。現時点で直接callsiteとして確認したのは `0x0013A3BC` のみで、全域網羅は未完了。
3. `0x0106AC00` のtableがRAM上でどのように生成・初期化されるかを調べ、先頭wordのupper 7-bit値がどの条件で変化するか確認する。
4. `0x0012CFB8` の上位callerとR4 record base生成元を独立に追う。AA8 handler／`0x00428D64`配列と安易に同一視しない。
5. writer実行前後のRAM差分または実行traceを得られれば、PART+／PART-との接続を検証する。

## 6. 注意

- この資料は新たな静的writer候補を記録したもので、PART selectorの動的入力元を確定したものではない。
- `+0xF6` が16個のword由来データの先頭byteとして書かれることは確認したが、製品上の意味・値のbit fieldは未確定。
- private dumpの内容は公開docsへ複製しない。上記のpath・address range・Git blob SHA-1で参照する。


## 2.4 writer呼び出し元 `0x0013A372` の条件とrecord field更新

追加確認したlisting範囲:

- File: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x138000-0x13BFFF.txt`
- Git blob SHA-1: `cc02e9cb799c2251a643e485b1b779f3974789ca`
- 対象範囲: `0x0013A372-0x0013A3C6`

`0x0013A372` は `STS.L PR,@-R15` で始まり、`0x0013A3C6` でPRを復元してreturnするroutineとして読める。writer callは `0x0013A3BC` のliteral loadではなく、実際には `0x0013A3C0` の `JSR @R3`。直前の `0x0013A3BC` がR3へ `0x001396B4` をロードする。

call直前の条件・更新 sequence:

1. `0x0013A374` でmask `0x00F0` をR5へロードし、`R4+0xD8` のbyteとANDする。
2. `(byte[R4+0xD8] & 0xF0) != 0` の場合、`0x0013A39C` 側へ進む。
3. その側で `byte[R4+0xD8] & 0xF0` と `0x20` を比較し、一致しない場合はwriterを呼ばずreturnする。
4. 一致した場合、`R5 = [R4+0xB8]`、`byte[R5+0x10]` を取得し、`byte[R4+0xDD]` から減算して `[R4+0xDD]` へbyte storeする。
5. `R2 = R4+0xF6` を作り、`0x0013A3C0` で `0x001396B4` をcallする。delay slot `0x0013A3C2` は `[R4+0xC0] = R4+0xF6`。

したがって、このwriter callは `(byte[R4+0xD8] & 0xF0) == 0x20` のstate branch内にある。call前に `+0xDD` が更新され、call delay slotで `+0xC0` pointerが保存される。

**注意:** これは `0x0013A372` 内部の条件と更新順序の静的解析である。routine `0x0013A372` の上位caller、R4の生成元、PART+／PART-との接続は依然未確定。したがって `0x20` を製品UI上のPART番号・selector値と解釈しない。

## 2.5 ROM listing全域のabsolute literal xref監査

private-data repositoryのmanifestに記載されたlisting coverage `[0x000000, 0x1F6000)` を16KB chunk単位で走査し、32-bit absolute addressがword pair `0013` + `A372`／`96B4` として格納された箇所を検索した。

- `0x001396B4` へのabsolute literalは `0x13A47C-0x13A47E` の1箇所のみ。これは同じchunk内の `0x0013A3BC` が参照するliteral pool entryで、writerの直接callsite `0x0013A3C0` に対応する。
- `0x0013A372` へのabsolute literal xrefはlisting全域で見つからなかった。
- したがって、`0x0013A372` の上位callerはROM内の単純なabsolute function-pointer literalとしては見つかっていない。RAM上callback table、相対branch、index/table dispatch等の可能性を残す。
- この走査は指定した32-bit absolute literal表現の検索であり、間接tableの内容・runtime登録、relative call targetの網羅解析を証明するものではない。

## 6. 注意

- この資料は新たな静的writer候補とwriter call gateを記録したもので、PART selectorの動的入力元を確定したものではない。
- `+0xF6` が16個のword由来データの先頭byteとして書かれることは確認したが、製品上の意味・値のbit fieldは未確定。
- private dumpの内容は公開docsへ複製しない。上記のpath・address range・Git blob SHA-1で参照する。

## 2.6 `0x0013A32A` のアドレス解釈訂正

前節までの記述で「`0x0013A32A`付近」を関数境界のように扱える表現があったため訂正する。listing上の `0x0013A32A` は命令ではなく、直前のroutineが参照するword constant `0x00D8` である。writerを呼ぶroutineのentryは `0x0013A372`、実際のcall instructionは `0x0013A3C0`、その直前のliteral loadは `0x0013A3BC`。以後、caller chainの追跡対象は `0x0013A372` とする。

## 2.7 `0x0106AC00` tableの初期化・slotアクセス候補

同じ `0x134000-0x137FFF.txt` および `0x138000-0x13BFFF.txt` で、writerが読む `0x0106AC00` に対する別routineを確認した。

### 初期化候補 `0x001359BA`

- `0x001359BA` でR6=0、R4=`0x0106AC00`、R7=`0x0400`、R5=`0x0FFF` を設定する。
- loopではword `0x0FFF` をR4が指す位置へstoreし、R4を2 byte進める。
- R6を2ずつ進め、`R6 >= 0x0400` でloopを終了する。
- よって、`0x0106AC00` から `0x0106B1FF` までの `0x400` word（合計 `0x800` byte）を `0x0FFF` で初期化する処理と読める。
- `0x001359A2` から `0x001359BA` がBSRで呼ばれ、周辺の初期化routine chain内にある。ただし起動時の最上位callerまでは未追跡。

### word slotの検索・登録候補 `0x0013AA0E`

- routine entryは `0x0013AA0E`（`MOV #0,R5`）。`0x0013AA14` はroutine内で `0x0106AC00` をR6へロードする命令。
- R5を0から始め、`word[R6 + 2*R5]` を読み、`0x0FFF` と比較する。
- 一致したentryへR4をword storeし、そのindexをR0に返す。一致するentryがなければ `0xFFFFFFFF` を返す。
- 検索上限は `0x0400` entry。
- したがって、このtableは少なくとも `0x0FFF` を空き値として扱うword-entry pool／lookup tableとして初期化・検索・登録される。ただし登録値R4の意味、entryの所有者、解放処理、`+0xDB`との対応は未確定。

### writer `0x001396B4` との整合性と未解決点

- `0x001396B4` は `byte[R4+0xDB]` をindex materialにし、`0x0106AC00 + (index << 5)` を起点として16 word（32 byte）を読む。
- `0x001359BA` は同領域を `0x400` word（0x800 byte）初期化し、`0x0013AA0E` は同領域をword entryとして最大0x400件検索する。
- これらは同一RAM領域を共有することを示すが、tableの論理構造（16-word単位のrecord群か、word単位のfree-entry poolか）、`+0xDB`の有効範囲、登録・解放の対応はまだ確定しない。現段階で「64 slot」等の構造名を確定しない。
- `0x001359BA`／`0x0013AA0E` が `0x001396B4` の入力データを直接生成するとは限らない。writerが読む値の供給元・更新routineの特定が必要。

## 2.7 caller xref scanの補足

今回、directory `chunks-0x4000-0x00100000-0x00180000/` の `0x100000-0x17FFFF` 全32 chunkを取得し、`0x001396B4`、`0x0013A372`、`0x0013A3BC` の文字列xrefを検索した。取得できた全chunkで、`0x001396B4`への直接literal referenceは `0x0013A3BC` のみで、`0x0013A372`への文字列xrefも見つからなかった。これは既存のabsolute literal xref監査とは別形式の文字列検索であり、間接table、計算branch target、runtime登録の網羅を意味しない。

## 2.6 `0x0106AC00` tableの初期化・slot allocator・reader

今回、writerが参照する `0x0106AC00` は単なる未解析table pointerではなく、初期化routineとslot allocatorを持つRAM tableであることを確認した。

### 初期化 `0x001359BA`

- listing: `0x134000-0x137FFF.txt`、Git blob SHA-1 `abd346a2bee6a57ab3b48b98b17df316d67df2cd`
- `0x00135994` の初期化routineから `0x001359A2` の `BSR 0x001359BA` で呼ばれる。
- `0x001359BC` でbase `0x0106AC00` をR4へ、count `0x0400` をR7へ、sentinel `0x0FFF` をR5へ設定。
- loopはR6を2ずつ進め、各iterationで現在wordと次wordへ `0x0FFF` をstoreし、R4を合計4 byte進める。R6が `0x0400` に達するまで512 iterationを行う。
- 結果として `0x0106AC00` から始まる **0x400 halfword（1024 word、0x800 byte）** を `0x0FFF` で初期化する。

### free slot allocator `0x0013AA14`

- listing: `0x138000-0x13BFFF.txt`、Git blob SHA-1 `cc02e9cb799c2251a643e485b1b779f3974789ca`
- R6に `0x0106AC00`、R1に `0x0400`、R7に `0x0FFF` を設定。
- R5を0から `0x0400` 未満まで走査し、`word[0x0106AC00 + 2*R5] == 0x0FFF` の最初のslotを探す。
- 見つけると `R4` をそのslotへword storeし、R5（slot index）を返す。見つからなければ `0xFFFFFFFF` を返す。
- したがって、初期化routineとallocatorは同じ1024-word領域を共有し、`0x0FFF` をfree sentinelとして扱う。

### `0x001396B4` writerとの構造的関係

- writerは `byte[R4+0xDB]` を読み、`index << 5`（index × 32 byte）を `0x0106AC00` に加え、そこから16 halfword（32 byte）を連続して読む。
- table全体がallocator管理領域 `0x800 byte` であることから、writerの読み出し単位は **16-word × 64-group** と整合する。
- ただし `byte[R4+0xDB]` が実際に0～63へ制限されることはまだ確認していない。writer自体にbounds checkは見えず、0～63はtable内に収まるための必要条件として導いた値である。
- この64-group構造を、`0x00428D64` 基点の64-entry record arrayと同一視してはならない。前者は `0x0106AC00` の16-word group構成、後者は別のrecord arrayであり、pointer間の対応は未確認。

### 別reader／更新経路

- `0x000B84D4` routine内の `0x000B8520` は `0x0106AC00` を読み、word indexを使ってslot valueを取得する。直前のindex生成・上限条件がallocatorの0x400-word範囲と完全に一致するかは未確認。
- `0x00134C4E` は同tableからwordを読み、別の16-byte record群を探索する。
- `0x00136EFC` も同tableからwordを取得し、別tableの値と照合する。
- `0x0013ACA8` は同tableのslotを読み、条件成立時にwordを更新する。

**判定:** `0x0106AC00` は0x400-wordのsentinel付きslot tableとして初期化・割当されることを確認。`0x001396B4` はそのtableを16-word単位のgroupとして読み出してrecord `+0xF6..+0x115` へ展開する。製品上の用途、group index `+0xDB` の生成元・有効範囲、PART操作との接続は未確定。


## 2.8 2026-12-10 継続調査セッションの照合記録

### 今回読み直した現行資料

- `AI-START-HERE.md` — 固定前提、docs branchとsource baselineの区別、private dumpを公開文書へ複製しない規則を確認。
- `ACTIVE-TASK.md` — 現在の優先作業がPART selector `0x0042158F` の動的入力元確定であり、writer上位caller／R4生成元、dispatch record base、操作差分が未完了であることを確認。
- `CURRENT-FINDINGS.md` — `0x00428D64` 基点の64件recordと `0x0106AC00` tableを別領域として扱う既存結論、およびselector経路の未確定範囲を照合。
- `08-dispatch-stub-registration-followup.md` — `0x0012CFB8` のentry以降は静的に確認済みだが、PART操作からcallbackへの接続、record pointer生成元、writerは未確認という境界を照合。

### 今回の確認結果

既存資料間に、今回の調査対象について新たな矛盾は見つからなかった。特に次の区別を維持する。

1. `0x0012CFB8` はcaller supplied record pointerの `+0xF6` を読み、byte値を `0x000D0C40` へ渡すreader。
2. `0x001396B4` は別のR4を基点として `+0xF6..+0x115` を更新する静的writer候補。
3. writer caller `0x0013A372` のR4とdispatch reader `0x0012CFB8` のR4が同じrecord系・同一個体である証拠は、現行資料ではまだない。
4. `0x0106AC00` は0x400-wordのsentinel付き領域であり、writerは `+0xDB` を使って32-byte単位で読む。これを `0x00428D64` 基点の64件record arrayと同一視しない。
5. PART+ snapshotの `0x0042158F` 値は観測事実だが、writer／dispatch実行の因果関係を示すtraceではない。

### private-data listingの再取得可否

今回、接続済みGitHub経由でprivate-data repositoryの次の既知pathを再取得しようとしたが、いずれもGitHub Contents APIの404となった。

- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x138000-0x13BFFF.txt`
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x134000-0x137FFF.txt`
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x12C000-0x12FFFF.txt`
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x160000-0x163FFF.txt`

これはpath誤り・repository権限・接続対象の違い等を切り分けられていないため、dumpが存在しないという意味ではない。既存docsに記録済みのblob SHAと解析内容は保持し、今回の404を理由に過去の確認結果を撤回しない。実命令列の追加監査はprivate-dataの取得経路が回復してから行う。

### このセッションでの結論

**新しいwriter caller、record base生成元、PART操作との動的接続は追加確定できていない。** 今回は現行資料間の整合性を再確認した段階であり、未解決事項を解決済みへ変更しない。

### 次回の具体的な再開点

1. private-data repositoryのContents取得可能な正確なpath／接続権限を確認し、上記4 listingを再取得する。
2. listing coverage全体を使い、`0x0013A372` へのrelative call、computed branch、RAM callback registration、table entry writerを追う。absolute literal xref不在だけでcaller不存在とはしない。
3. `0x0012CFB8` の上位callerとR4生成を、`0x0013A372` のcaller調査とは独立に進める。
4. `0x0106AC00` のslot writer／release／readerを相互照合し、`+0xDB` の値がどこで設定されるか追う。
5. 実行traceまたはPART+／PART-前後のRAM差分が得られた場合のみ、動的接続の確定根拠として採用する。


## 2.9 別系統の +0xF6/+0xF7 writer 0x00139800 とcaller 0x0013A3D2

### listing根拠

- File: ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x138000-0x13BFFF.txt
- Git blob SHA-1: cc02e9cb799c2251a643e485b1b779f3974789ca
- caller範囲: 0x0013A3D2-0x0013A462
- writer範囲: 0x00139800-0x0013985C
- helper範囲: 0x001385B6-0x001385E6

### caller 0x0013A3D2 のindex計算とgate

0x0013A3D2 は前routineのreturn／NOPの後に始まり、PRをstackへ保存する独立routineとして読める。次の計算を行う。

1. byte[R4+0xDA] & 0x0F を取得し、6 bit左shiftする。
2. byte[R4+0xDB] を取得し、上記値とORする。
   - 中間index: ((byte[R4+0xDA] & 0x0F) << 6) | byte[R4+0xDB]
3. byte[R4+0xDD] のbit 6を調べ、indexを2倍したうえでbit状態に応じて0または1を加える。
4. 計算indexが 0x1000 以上ならwriter callを行わずreturnする。
5. byte[R4+0xD8] & 0xF0 が0以外の場合、さらに 0x20 と比較する。一致しなければreturnする。
6. 0x20 branchでは [R4+0xDD] を [R4+0xB8]+0x10 のbyte値で減算更新し、0x0013A454 で 0x00139800 をJSRする（直前の0x0013A450はwriter addressのliteral load）。
7. JSR delay slot 0x0013A456 で [R4+0xC0] = R4+0xF6 をstoreする。

したがって、0x0013A3D2 は +0xDA/+0xDB/+0xDD からindexを作り、+0xD8 の上位nibbleが 0x20 のbranchで別writerを呼ぶ。ここでのR4が 0x0013A372 のR4、または 0x0012CFB8 のdispatch record pointerと同一であることは未確認。

### writer 0x00139800 のstore範囲とsource

- 0x00139800 はR4をrecord-like baseとしてR14に保持する。
- +0xDA、+0xDB、+0xDD からindexを組み立て、0x1000 未満を確認する。
- 0x0013983A-0x0013983C でhelper 0x001385B6 を呼び、戻り値R0を受け取る。
- 戻り値の下位7 bitを record+0xF7、bit 7以降をshiftした下位7 bitとして record+0xF6 にbyte storeする。
- 実際のstoreは 0x0013984C（+0xF7）と 0x00139858（+0xF6）。
- したがって、このroutineは +0xF6..+0xF7 の2 byteを更新する。先に確認した 0x001396B4 の +0xF6..+0x115 32-byte展開writerとは書き込み範囲・sourceが異なる。

helper 0x001385B6 はliteral 0x01070884 をbaseとするword tableを参照し、0x0000FFFF sentinelと 0x00008000 bitを使ってlookup／indirectionをたどる処理を含む。現段階ではtable entryの製品上の意味や、helper戻り値がPART selector値へどう対応するかは未確定。少なくとも、このwriterは 0x001396B4 が読む 0x0106AC00 tableをsourceとしていない。

### 既存writerとの関係・確度

| 項目 | 状態 | 根拠 |
|---|---|---|
| 0x00139800 が +0xF6/+0xF7 をbyte storeする | 確認済み | 0x0013984C、0x00139858 |
| 0x0013A3D2 が 0x00139800 を呼ぶ | 確認済み | 0x0013A454 JSR、0x0013A450はliteral load、literal pool 0x0013A480 |
| callerが +0xDA/+0xDB/+0xDD 由来のindexと +0xD8 state gateを使う | 確認済み | 0x0013A3D2-0x0013A456 |
| 0x00139800 が 0x001396B4 と同じrecordを更新する | 未確認 | runtime pointer identity未確認 |
| 0x00139800 が 0x0012CFB8 のdispatch入力recordを更新する | 未確認 | dispatchとのcaller chain未確認 |
| 0x00139800 がPART+／PART-で実行される | 未確認 | 実行trace／操作差分なし |
| 0x00139800 の全caller監査 | 未完了 | 直接callsiteは 0x0013A454。対象32 chunkのabsolute literal xrefは既知caller内の1箇所のみ。indirect／computed／callback経路は未監査 |

**更新された結論:** record+0xF6 byte自体を直接更新するwriter候補は少なくとも4系統（0x001396B4／0x00139800／0x00139570／0x0013932A）。さらに0x001390BCはrecord+0xF6を基点として+0xF7..+0xFAの4 byte payloadを更新する別経路である。各経路のsource・処理幅は異なるため単一writer・単一sourceとして扱わない。R4が同じ実行時record baseか、dispatch readerと接続するかは依然未確定。


## 2.10 private-data listing取得エラーの原因訂正

2.8ではprivate-data listingのContents取得が404となったことを記録したが、その後、原因を切り分けた。既知のファイルpath自体は正しく、fetch時にdata branch refを指定していなかったことが原因だった。

- Repository: pikachu364/S-MU2000-private-data
- Branch/ref: data/split-rom-dump-0x4000
- Path: ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x138000-0x13BFFF.txt
- 再取得結果のGit blob SHA-1: cc02e9cb799c2251a643e485b1b779f3974789ca
- 同じref指定で 0x134000-0x137FFF.txt（SHA-1 abd346a2bee6a57ab3b48b98b17df316d67df2cd）および 0x12C000-0x12FFFF.txt（SHA-1 12a0f92143a025d22c5ceae5f0bbbebe332a106e）も取得できた。

したがって、2.8の「再取得できなかった」という記録は初回取得時点の事実として残すが、現在の取得状態は**ref明示により成功**へ更新する。private-data repositoryの不存在や権限不足を示す404ではなかった。これにより、今回の追加writer解析は上記listingの実命令列を根拠としている。


## 2.11 writer 0x00139570 — indexed source table 0x0106BE04 からのmulti-byte writer

### listing根拠

- File: ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x138000-0x13BFFF.txt
- Git blob SHA-1: cc02e9cb799c2251a643e485b1b779f3974789ca
- writer範囲: 0x00139570-0x00139638
- caller範囲: 0x0013A246-0x0013A302

### writerの動作

- 0x00139570 はR4をrecord-like baseとしてR14に保持する。
- +0xDAの下位4 bitと +0xDB byteからindex materialを作る。コード上の中間値は ((byte[R4+0xDA] & 0x0F) << 6) | byte[R4+0xDB]。
- indexを36-byte entry strideへ変換し、base 0x0106BE04 に加えてsource entryを参照する。
- source entryのbyteをrecord +0xF6、+0xF7、+0xF8へstoreする。さらに条件付きhelper callを含む後段で +0xF9、+0xFAも更新する。
- したがって、このroutineは少なくともrecord +0xF6..+0xFAの5 byteを更新する。
- これは 0x001396B4 の 0x0106AC00／16-word group source、0x00139800 の 0x001385B6／0x01070884 lookup sourceとは別のsource経路である。

### caller 0x0013A246

- 0x0013A248-0x0013A254 で +0xD8上位nibble（mask 0xF0）を確認する。
- +0xD8上位nibbleが0でない場合、0x0013A270側で &0xF0 == 0x20 を確認する。
- 一致した場合、+0xB8 objectのoffset +0x10 byteを使って +0xDDを減算更新する。
- 0x0013A290 でwriter address 0x00139570をロードし、0x0013A294 でJSRする。
- JSR delay slot 0x0013A296 は [R4+0xC0] = R4+0xF6 をstoreする。

**判定:** 0x00139570 と直接caller 0x0013A246／0x0013A294の静的接続を確認した。PART操作との実行時接続、R4が他writer／dispatch readerと同一recordを指すかは未確認。

## 2.12 writer 0x0013932A — record +0xF6..+0xFC の初期化・更新

### listing根拠

- File: ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x138000-0x13BFFF.txt
- Git blob SHA-1: cc02e9cb799c2251a643e485b1b779f3974789ca
- writer範囲: 0x0013932A-0x00139438
- caller範囲: 0x0013A6A2-0x0013A6D2

### writerの動作

- 0x0013932A はR4をrecord-like baseとして受け取り、offset 0xF6をR4へ加えてR14を作る。
- そのR14を基点に +0xF6、+0xF7、+0xF8、+0xF9、および +0xFA..+0xFCに対応するbyte storeを行う。
- 分岐によって、+0xF6へ0x00、0x7F、またはhelperから得た値を加工したbyteをstoreする。周辺byteもbranchに応じてzero／取得値で更新する。
- source側には 0x01051A28 table、0x0106BE06等のliteral、helper 0x001360DAへのcallが現れる。これらのentryの製品上の意味は未確定。
- よって、このroutineは単純な単一byte writerではなく、record +0xF6..+0xFCの初期化・更新処理を含む。

### caller 0x0013A6A2

- callerは +0xB8 objectのoffset +0x10 byteを使って +0xDDを減算更新し、[R4+0xC0]へR4+0xF6 pointerを保存する。
- 続いて +0xD8 byteとR5のmaskをANDし、結果が0x20の場合に 0x0013A6C8でwriter address 0x0013932Aをロード、0x0013A6CAでJSRする。
- したがって、0x0013932Aへのcallは +0xD8 state条件にgateされる。ただしこのcallerでR5に設定されるmaskの生成元・上位callerは今回の範囲では未確定。

**判定:** 0x0013932A がrecord +0xF6..+0xFCへstoreすること、およびcaller 0x0013A6A2内の0x0013A6CAから呼ばれることを静的に確認した。PART操作との実行時接続、他writer／dispatch readerと同じrecord baseを使うかは未確認。

## 2.13 writer候補の現時点一覧と調査範囲

| writer | 書き込み範囲 | source／helper経路 | 今回確認した直接caller |
|---|---|---|---|
| 0x001396B4 | +0xF6..+0x115（32 byte） | 0x0106AC00、16-word group | 0x0013A372内の0x0013A3C0 |
| 0x00139800 | +0xF6/+0xF7（2 byte） | helper 0x001385B6、table 0x01070884 | 0x0013A3D2内の0x0013A454（JSR）。0x0013A450はliteral load |
| 0x00139570 | +0xF6..+0xFA（5 byte） | table 0x0106BE04、36-byte entry stride | 0x0013A246内の0x0013A294 |
| 0x0013932A | +0xF6..+0xFC（7 byte） | table 0x01051A28等、helper 0x001360DA | 0x0013A6A2内の0x0013A6CA |
| 0x001390BC → 0x00139C00 | +0xF7..+0xFA（4 byte。R5=record+0xF6を基点） | global pointer `[0x01070604]`から得た32-bit sourceを7-bit単位に分割 | 0x0013A0EC内の0x0013A13A。0x0013A138でliteral load |

上記4系統はrecord+0xF6 byte自体を更新するwriterであり、追加の0x001390BC経路は隣接payload +0xF7..+0xFAを更新する。これらは同一chunk内で静的に確認した経路であり、ROM全域の全writer／全callerを網羅したという意味ではない。各routineのR4が同一record baseを指すこと、または 0x0012CFB8 が読むrecordと一致することは未確認。PART+／PART-との動的接続も未確認であり、snapshotの一致だけで補完しない。


## 2.14 同一chunk内の近接候補の除外 — reader 0x0013963A

listing範囲 0x0013963A-0x0013968A にはrecord +0xF6を使う処理があるが、writerではなくreader側として分類した。

- R5に record base +0xF6 を設定し、+0xF6／+0xF7の2 byteを読み込む。
- 2 byteをwordへpackし、R6が指す 0x0106AC00 tableへword storeする。
- したがってデータ方向は record +0xF6/+0xF7 → 0x0106AC00 tableであり、record +0xF6へのstoreではない。
- これは 0x001396B4 が逆方向に 0x0106AC00 tableからwordを読み、record +0xF6..+0x115へ展開する処理と対になる可能性はあるが、同じslot／recordの対応関係は未確認。

この区別により、+0xF6を参照する命令をすべてwriterとして数えない。今回の4候補一覧は、record +0xF6以降を実際に更新するstoreを確認したroutineに限定している。


## 2.15 4 writerのabsolute literal xref監査 — ROM listing 0x100000..0x17FFFF

### 対象と方法

- Repository: pikachu364/S-MU2000-private-data
- Ref: data/split-rom-dump-0x4000
- Directory: ram-dumps/chunks-0x4000-0x00100000-0x00180000/
- 対象範囲: 0x100000..0x17FFFF、0x4000-byte単位の32 listing files
- 各listingのテキスト全体を取得し、writer entry addressの完全な16進表記を検索した。
- 0x138000-0x13BFFF.txt blob SHA-1: cc02e9cb799c2251a643e485b1b779f3974789ca
- それ以外の31 chunkもdata refを明示して取得。全chunkで対象4 addressのliteral表記を確認した。

### 結果

4 addressとも、今回のROM範囲でabsolute literalとして現れるのは0x138000-0x13BFFF.txt内の1箇所だけだった。

| writer entry | 唯一検出したliteral pool load | literal pool address | callsite |
|---|---|---|---|
| 0x001396B4 | 0x0013A3BC MOV.L @(188,PC),R3 | 0x0013A47C | 0x0013A3C0 JSR @R3 |
| 0x00139800 | 0x0013A450 MOV.L @(44,PC),R3 | 0x0013A480 | 0x0013A454 JSR @R3 |
| 0x00139570 | 0x0013A290 MOV.L @(172,PC),R3 | 0x0013A340 | 0x0013A294 JSR @R3 |
| 0x0013932A | 0x0013A6C8 MOV.L @(152,PC),R2 | 0x0013A764 | 0x0013A6CA JSR @R2 |

### 結論と限界

**確認できたこと:** ROM listing 0x100000..0x17FFFFにおける、上記4 writer addressのabsolute literal表記は各1箇所であり、いずれも0x138000-0x13BFFF chunk内の既知callerに対応する。

**確認できていないこと:** この検索はwriter addressを値として格納するabsolute literal／表示上の完全なaddress表記を対象とする。次は網羅していない。

- relative branch/callや、別addressからの共通dispatcher経由call
- writer addressを演算で生成するcomputed branch
- RAM上のcallback table／descriptorへのruntime登録
- function pointerのコピー・間接参照
- ROM範囲外のcode／別bankからの参照

従って「ROM全域でcallerが各1件だけ」とは結論しない。正確には「この32 listing内のabsolute literal xrefは各1件」。次の調査は各caller routineの上位caller、callback registration、R4の由来を追うこと。


## 2.16 writer 0x00139800 のcallsite表記訂正（2026-12-11）

§2.9および§2.13の一部で、writer 0x00139800の直接callsiteを0x0013A450と記載していたが、これは誤りだったため訂正する。

- 0x0013A450: `MOV.L @(44,PC),R3`。literal poolからwriter address 0x00139800をR3へロードする命令。
- 0x0013A454: `JSR @R3`。writer 0x00139800への実際のcall instruction。
- 0x0013A456: JSR delay slot。[`R4+0xC0`]へR4+0xF6 pointerを保存するstore。

したがって、直接callsiteは**0x0013A454**、literal loadは**0x0013A450**として区別する。§2.15のxref表はこの区別を既に正しく記録していた。既存の誤表記を訂正し、命令列とxref表の整合を取った。writerの動作・caller gate・record base同一性に関する結論は変更しない。


## 2.17 既知caller routineへのrelative BSR xref監査（2026-12-11）

### 対象と方法

private-data repositoryのref `data/split-rom-dump-0x4000` にあるROM listing directory `ram-dumps/chunks-0x4000-0x00100000-0x00180000/` の32 chunk（範囲 `[0x100000, 0x180000)`）を対象に、各命令行のSH BSR opcodeを抽出した。各BSRの12-bit signed displacementから `target = instruction_address + 4 + sign_extend(disp12) * 2` を計算し、次のentry addressへの直接targetを検索した。

- `0x0013A372`
- `0x0013A3D2`
- `0x0013A246`
- `0x0013A6A2`
- 比較対象 `0x0012CFB8`

### 結果

**対象32 chunk内で、上記5 addressを直接targetとするBSR命令は検出されなかった。**

これは既知caller routineがROM listing内から通常の相対BSRで直接呼ばれる形を確認できなかったという限定的な結果である。routineが未使用、到達不能、またはPART操作と無関係であることを意味しない。

### 限界と次の調査

今回の走査はBSR opcodeによる直接相対callだけを対象とする。次は未監査である。

- `JSR @Rn`／`JMP @Rn` によるregister indirect call／jump
- `BSRF Rn`／`BRAF Rn` のregister-relative transfer
- `BRA`／条件branchで共通trampolineへ進み、その先でindirect dispatchする経路
- ROM/RAM上のfunction pointer table、callback descriptor、runtime registration
- 今回のlisting範囲外にあるcode／bankからの参照

したがって、現段階では4 callerの上位callerは未特定のまま。次はcaller entry addressを格納するliteral/table dataと、indirect call／callback registrationのreader・writerを追う。R4は各routineのentry時点で引数として受け取られているように見えるが、その設定元はこのBSR監査からは分からない。


## 2.18 追加payload updater 0x001390BC — record +0xF6基点の+0xF7..+0xFA更新

### caller 0x0013A0EC／callsite 0x0013A13A

private listing `0x138000-0x13BFFF.txt` で、次の命令列を確認した。

- `0x0013A0EC` がrecord-like baseをR4で受け取る。
- `0x0013A116`以降で `byte[R4+0xD8] & 0xF0 == 0x20` を判定する。
- branch内で `byte[R4+0xB8]` が指すobjectの `+0x10` byteを取得し、`byte[R4+0xDD]` を減算更新する。
- `0x0013A138` でliteral pool `0x0013A204` から `0x001390BC` をR3へload。
- `0x0013A13A` で `JSR @R3`。
- delay slot `0x0013A13C` で `[R4+0xC0] = R4+0xF6` をstore。

### callee 0x001390BCとtail helper 0x00139C00

`0x001390BC` は、stackへ保存した元のR4（record base）をR5へ戻し、R5に `0x00F6` を加える。R4はglobal pointer `[0x01070604]` の値に `0xFF000000` を加えたsource wordへ置き換えられ、`0x00139C00` へtail branchする。

`0x00139C00` はsource wordの7-bit単位を抽出し、R5基点のoffset +1、+2、+3、+4へbyte storeする。したがって、この経路がrecord上で直接更新する範囲は **+0xF7..+0xFAの4 byte** であり、+0xF6 byteそのものへのstoreはこのcallee内では確認できない。R5はrecord+0xF6を指すため、+0xF6を基点とする隣接payload updaterとして分類する。

### 判定と限界

この経路は、既知4 writerと同様に `+0xD8` 上位nibbleが `0x20` のbranch内で動き、`+0xC0` に `record+0xF6` pointerを保存する。ただし、既知4 writerと同じrecord baseか、dispatch reader `0x0012CFB8` が読むrecordか、PART+／PART-から動的に呼ばれるかは未確認。追加callee `0x001390BC` 自体についても、同じROM listing `[0x100000,0x180000)` の32 chunkでabsolute literal表記を検索したところ、`0x0013A138` のliteral load（pool `0x0013A204`）1箇所のみ検出した。これは既知callerのcallsite `0x0013A13A` に対応する。relative/computed/indirect/callback経路は未監査のため、全callerを網羅したとは言えない。


### 2.18.1 writer/payload updater 0x001390BC のabsolute literal xref

ROM listing `[0x100000,0x180000)` の32 chunkすべてで `001390BC` のabsolute literal表記を検索した。検出は1箇所のみ。

- `0x0013A138 MOV.L @(200,PC),R3` — literal pool `0x0013A204` の値が `0x001390BC`。
- 実際のcall instructionは次の `0x0013A13A JSR @R3`。
- それ以外の31 chunkおよび同chunk内の他箇所にabsolute literal表記は検出されなかった。

この結果は対象listing範囲内のabsolute literal xrefに限る。relative branch、register-indirect transfer、computed dispatch、RAM callback／function pointer registrationを網羅していないため、callerが1件だけと確定したわけではない。


### 2.18.2 payload source global pointer `0x01070604` のstore側

同一listing chunkで `0x01070604` の参照を追い、少なくとも次のstoreを確認した。

- `0x00138C86 MOV.L @(184,PC),R3` がliteral pool `0x00138D40` の `0x01070604` をR3へload。
- `0x00138C88 MOV.L R12,@R3` により、R12の値をglobal `[0x01070604]` へstoreする。
- このstoreはroutine `0x00138C34` 内にあり、直前の `0x00138C44` から `0x00138C9C` をBSRする。callee `0x00138C9C` はR12をstackへ退避・復元するため、caller側のR12値を維持する。
- 追加payload updater `0x001390BC` は `[0x01070604]` を読み、その値に `0xFF000000` を加えた32-bit wordをsourceとして `0x00139C00` へ渡す。

したがって、`0x01070604` はpayload updaterのsource pointerを保持するglobalであり、少なくとも `0x00138C88` がその値のstore siteである。**R12がどこで生成・設定されて `0x00138C34` に入るか、`0x00138C34` の上位caller、global pointerが更新されるタイミングは未確定。** 今回のBSR direct-target走査では `0x00138C34` へのcallerは同chunk内で検出されず、indirect／callback経路は未調査。


### 2.18.3 global pointer setup routine 0x00138C34 のcaller

`0x00138C34` への直接BSRは同chunk内で検出されなかったが、ROM listingの別chunk `0x110000-0x113FFF` に間接call siteを確認した。

- `0x001132DE` routineの `0x001132E0` がliteral pool `0x00113374` から `0x00138C34` をR3へload。
- `0x001132E2` が `JSR @R3` を実行する。
- このcallの直前にR12を変更する命令はなく、`0x001132DE` から `0x00138C34` へR12はそのまま引き継がれる。
- `0x00138C34` は `0x00138C44` で `0x00138C9C` をBSRした後、`0x00138C86`／`0x00138C88` でR12をglobal `[0x01070604]` へstoreする。

このため、`0x00138C34` の直近callerは `0x001132DE` と確認できた。一方、`0x001132DE` 自体の上位caller、R12が `0x001132DE` に入る前の設定元、global pointerの初期化タイミングは未確定。したがって `[0x01070604]` の値がPART操作時にどのsource bufferを指すかもまだ断定しない。


### 2.18.4 routine 0x001132DE のabsolute literal xrefと後続処理

ROM listing `[0x100000,0x180000)` の32 chunkすべてで、routine entry address `0x001132DE` のabsolute literal表記を検索した。検出された `1132DE` はchunk `0x110000-0x113FFF.txt` 内のroutine entry行自身のみで、他chunkを含め、entry addressを値として持つabsolute literal xrefは検出されなかった。

該当routineの命令列では、

- `0x001132DE`: PRをstackへ保存。
- `0x001132E0`: literal pool `0x00113374` から `0x00138C34` をR3へload。
- `0x001132E2`: `JSR @R3`。
- `0x001132E4`: delay slotはNOP。
- その後 `0x0043E23A` のbyteを読み、値がdecimal 84（`0x54`）かを判定。match branchでは `0x0042155E`／`0x0042155F` を参照し、R5=0x28の条件値を使うloop処理へ進む。

このroutineは `0x00138C34` にR12を渡すだけの短いwrapperではなく、global setup call後にも条件付き処理を続ける。少なくとも `0x001132DE` 内ではcall直前にR12を変更する命令がないため、R12はroutine entry時の値をそのまま `0x00138C34` へ渡す。

**今回確認できた範囲:** 対象32 chunkに `0x001132DE` のabsolute literal xrefは見つからなかった。これは上位callerが存在しないことを意味しない。relative／register-indirect call、dispatch table、callback descriptor、computed addressは未監査である。R12のentry値の生成元も依然未確定。次はroutine entryへ到達するindirect dispatch／callback tableと、R12を引数として設定する直前の経路を調べる。


### 2.18.5 routine 0x001132DE へのrelative BSR direct-target監査

ROM listing `[0x100000,0x180000)` の32 chunkを対象に、SH `BSR` opcodeの12-bit signed displacementを符号拡張し、`target = instruction_address + 4 + sign_extend(disp12) * 2` で直接targetを算出した。

**結果:** `0x001132DE` を直接targetとするBSRは32 chunk内で検出されなかった。

§2.18.4のabsolute literal xrefなしという結果と合わせても、`0x001132DE` の上位callerが存在しないとは言えない。今回の走査で除外できるのは、対象範囲内のabsolute literal参照とrelative BSR direct-callだけである。JSR/JMP register-indirect、BSRF/BRAF、BRA経由trampoline、RAM callback／function pointer table、ROM範囲外codeは未解決。

**更新した判定:** `0x001132DE` のR12はentry時点で設定済みであることまでは分かったが、そのentryへ到達する経路とR12設定元は依然不明。次はindirect dispatch／callback tableのreader・registration側へ調査対象を移す。


### 2.18.6 split 16-bit word pairとしてのfunction pointer候補検索

absolute literalの完全表記だけでなく、ROM listing 32 chunkの隣接halfwordも走査し、連続する `0x0011` → `0x32DE`（big-endian 32-bit値 `0x001132DE` に相当）を検索した。

**結果:** 対象32 chunk内に、連続するhalfword `0x0011`／`0x32DE` のpairは検出されなかった。

この結果は、対象listing内にそのまま格納された32-bit absolute function pointer候補が見つからなかったという限定的なもの。relative-offset table、encoded pointer、RAM runtime registration、別bank／範囲外tableは未監査である。よってcallback経路を除外する根拠にはならない。


### 2.18.7 global [0x01070604] の追加xrefと複数store path

ROM listing `[0x100000,0x180000)` の32 chunkで `0x01070604` のabsolute literal参照を検索した。該当はchunk `0x134000-0x137FFF` と `0x138000-0x13BFFF` のみで、次の追加経路を確認した。

#### 初期化・range管理（chunk 0x134000-0x137FFF）

- `0x0013688C` はliteral `0x01000000` をloadし、`0x00136892` でglobal `[0x01070604]` へstoreする。
- 同じroutineで `0x00136894`／`0x00136896` は `[0x01070608]` へ `0x01100000` をstoreする。
- `0x001368E2`／`0x001368F2` は `[0x01070604]` と `[0x01070608]` の値を読み、差分を計算する。
- `0x00136900` は両globalを読み、current側にsizeを加えた値をend側と比較し、範囲内なら `[0x01070604]` を更新する。
- `0x001377D6` routineでは `0x0106BE04 + index*36 + 0x10` のwordを読み、`0x001377EE` で `[0x01070604]` にstoreする。その後 `0x001368A0` をcallする。

この範囲では `0x01070604`／`0x01070608` がbase/endまたはcurrent/endのように扱われるrange管理経路を確認できる。ただし、globalの全利用時に同一の意味を持つかは別途確認が必要。

#### record +0xF6 payloadのpack path（chunk 0x138000-0x13BFFF）

- `0x001390A0` はR4 record baseを受け、`0x001390A6` で `0x00139C40` をBSRする。
- delay slot `0x001390A8` でR4へ `0xF6` を加える。helper `0x00139C40` はrecord +0xF6..+0xFAのbyte群を読み、4-bit + 7-bit×4の32-bit値としてR0へpackする。
- `0x001390AA` でR0をR4へ移し、`0x001390AC`／`0x001390AE` で `0x01000000` を加える。
- `0x001390B0` でglobal address `0x01070604` をloadし、`0x001390B2` で上記値をstoreする。
- 反対向きの `0x001390BC` は `[0x01070604]` をreadし、`0xFF000000` を加えてtag/base分を戻し、`0x00139C00` でpayload byteへunpackする。

したがって、`[0x01070604]` は少なくともこのrecord payload pathでは、record +0xF6..+0xFAをpackした32-bit値に `0x01000000` を加えた表現を保持する。一方、前項のrange管理pathでは `[0x01070608]` と組み合わせたcurrent/end風の演算にも使われる。両pathの状態・排他条件・同時利用関係は未確定であり、globalを単一用途のsource pointerと断定しない。

#### 追加のmanager側参照（chunk 0x138000-0x13BFFF）

`0x0013B0F8`、`0x0013B186`、`0x0013B280`、`0x0013B2E8`、`0x0013B328` なども `[0x01070604]` と `[0x01070608]` を読み、差分・range関連の処理に使う。これらはbuffer/range manager系の処理に見えるが、製品上の役割とpayload pathとの共有条件は未確定。

**更新した結論:** `0x00138C88` は `[0x01070604]` のstore siteの一つに過ぎない。少なくとも `0x00136892`、`0x001377EE`、`0x001390B2` にもstoreがある。したがってR12の生成元だけを追ってもglobalの全ライフサイクルは説明できない。各store pathのcaller・実行条件と、`0x001132DE`からの接続を分けて追う。


### 2.18.8 xref監査範囲のROM全listing拡張（0x000000–0x1F5FFF）

前節までのxref監査は `[0x100000,0x180000)` の32 chunkに限定していた。private-data repositoryの他directoryも確認できたため、次の全listingへ対象を拡張した。

- `ram-dumps/chunks-0x4000-0x00000000-0x00080000/`: 32 chunk
- `ram-dumps/chunks-0x4000-0x00080000-0x00100000/`: 32 chunk
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/`: 32 chunk
- `ram-dumps/chunks-0x4000-0x00180000-0x00200000/`: 30 chunk（最後は `0x1F4000-0x1F5FFF`）

合計126 listing chunk、address range `[0x000000,0x1F6000)` を対象に、次を検索した。

1. absolute literal表記 `001132DE`。
2. SH BSR opcodeの12-bit signed displacementを復号して得る直接target。

**結果:** absolute literal表記はroutine entry `0x001132DE` 自身のlisting行以外に検出なし。BSR direct targetも126 chunk内で検出なし。

これは以前の32 chunk限定結果を、ROM listing coverage `[0x000000,0x1F6000)` へ拡張したもの。register-indirect JSR/JMP、BSRF/BRAF、computed address、relative-offset table、RAM callback registration、listing範囲外のcodeは引き続き未監査であり、上位caller不存在とは結論しない。
