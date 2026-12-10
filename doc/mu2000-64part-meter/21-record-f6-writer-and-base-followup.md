# record +0xF6 writer / dispatch base follow-up

最終更新: 2026-12-10  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`  
調査状態: **静的writer候補を1経路確認。dispatch対象recordとの同一性・上位callerは未確定。**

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
