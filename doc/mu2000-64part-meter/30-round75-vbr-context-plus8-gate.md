# Round 75 — VBR handler context+8 gateとrecord/list state連動

調査日: 2026-12-13  
対象: VBR default handler `0x000418A0`、context `0xFFFFF170`、record table `0xFFFFF1B4`、list/state `0xFFFFF27C`  
private-data branch: `data/split-rom-dump-0x4000`  
source listing: `ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt`  
blob SHA-1: `7c5a4f43c8a279cf7466f9462821438d64b96034`

## 1. Round 74からの継続点

Round 74で `byte[0xFFFFF17A]` の極性は `==1` がcallback pathと確定した。今回はその前段にある `byte[context+8]`、すなわち `0xFFFFF178` の条件を追跡した。重要な点として、`word[context+8]` と `byte[context+8]`／`byte[context+9]` は同じ領域を異なる幅で参照する。SH-2はbig-endianなので、wordの上位byteが+8、下位byteが+9である。

## 2. context offsetの役割（命令上の観測）

| context offset | absolute address | 観測された使われ方 | 確度 |
|---|---:|---|---|
| +0 | FFFFF170 | pointer/long field。handlerから参照され、helperでclear/storeされる | confirmed access |
| +4 | FFFFF174 | word field。return dispatcherのrecord selectionに使用 | confirmed access |
| +6 | FFFFF176 | word index。record/list selection、`0xFFFF` sentinel | confirmed access |
| +8 | FFFFF178 | byte gate。0/1を検査し、handler return前にclearする | confirmed access |
| +9 | FFFFF179 | byte。startupで1。word+8の下位byteとしてstatus bit/nibble検査に含まれる | confirmed access |
| +10 | FFFFF17A | byte return callback enable。1でcallback path | Round 74 confirmed |
| +11 | FFFFF17B | byte。startupで0に初期化されるが、今回追跡した `0x41BD0` はこのcontext byteを読まない | confirmed initialization; role unknown |

注意: `0x000418CC` は `word[context+8]` を読み `TST #15` する。これはword下位byte（+9）のlow nibble検査であり、`byte[context+8]` のgate判定ではない。`0x00041D28` と `0x00041E22` はbyte+8を個別に読む。

## 3. byte[context+8] = 0xFFFFF178 のwriterとgate

### 3.1 startup initialization

`0x00041E94` initialization sequence:
- `0x41EA2`: byte[context+8] = 0
- `0x41EA4`: byte[context+10] = 0
- `0x41EA8`: byte[context+9] = 1
- `0x41EAC`: byte[context+11] = 0

### 3.2 writer: helper 0x00041BD0

VBR handler `0x000418A0` は、word[context+8]のlow nibbleが0で、R4が0でなく、かつbit `0x0010` がsetの場合に `0x00041BD0` をcallする。default vector pathの既知R4は20である。

`0x41BD0` は以下を行う:
1. handler `0x418C4–0x418C6` が `long[context+0]` をR8へloadし、call時にR2=R8を渡す。従って `0x41BD0` のR2はcontext baseではなく、context+0が指すnode/state object pointerである。\n2. R2+11、すなわち byte[`long[context+0]`+11] をR4へ読む。これは `byte[context+11]` ではない。
3. descriptor `R13+60` のtableをindex `R4-1` で参照する。
4. context+6のword（call時R1=word[context+4]）と、descriptor `R13+64` のrecord array（20-byte stride）を使い、record fieldsを転送／更新する。
5. 必要に応じてdescriptor `R13+56` のbitmapに、index modulo 8に対応するbit maskを適用する。
6. unsigned compare `R4 > word[context+6]` がfalse、すなわち `R4 <= word[context+6]` の場合に `byte[context+8]=1` をstoreする（0x41C44–0x41C46）。
7. その条件成立後、対象list entryのwordが0なら `word[context+6]=0xFFFF` にする（0x41C48–0x41C50）。

したがって、`0xFFFFF178` は単純なstartup flagではなく、handler内のrecord/list処理結果によって1に設定されるstate gateである。helper callに入る前提条件（status bit 0x10等）と、helper内部のindex比較の両方が成立する必要がある。

### 3.3 reader: return dispatcher 0x00041D24

- `0x41D28`: byte[context+8]を読む。
- zeroなら `0x41DAE` へ分岐し、+8 nonzero時のrecord/context restore preparationをskipする。
- nonzeroなら `0x41D30` でbyte+8を0にclearし、word+6とdescriptor tableからrecordを選択する。record+12由来のstack pointerをR15へ設定する。
- 続いて `0x41D5E` でbyte[context+10]を検査する。flag==1ならcallback path、1以外ならregister context restore/RTE側（Round 74）。

つまり+8 gateは+10 callback gateより前に評価される。+8=0では+10判定を通らない経路が存在する。

### 3.4 second reader 0x00041E22

`0x41E22` はbyte[context+8]を1と比較する。1なら `0x41DB8` へbranchし、dispatcherのrecord/context handlingへ戻る。1でなければword+6の更新と後続処理を続ける。これはhandler processing loop内のstate transitionであり、+8の値が1である間、record selection処理を再訪する経路がある。

## 4. record table 0xFFFFF1B4と20-byte stride

default descriptor `R13=0x00040770` の `R13+64` longwordは `0xFFFFF1B4`。handler/helperではこのbaseを使い、record indexを1-basedで扱う計算（index-1）と20-byte stride（index*20相当）でentryへアクセスする。

観測例:
- `0x41AB0–0x41B04`: descriptor `R13+8` のcount、`R13+28` のsource pointer、`R13+64` のrecord baseを使ってrecord fieldを初期化。
- `0x41BD0–0x41C1E`: context indexとrecord tableを使いword fieldsを転送し、source context longをclear。
- `0x420B8–0x42102`: R4-derived index、record base、record+16 valueを使った比較・減算・更新。
- `0x42124–0x4219A`: record/link fieldsを更新する複数の分岐。

recordの20-byte strideと参照方法は命令列から確認できる。一方、各fieldの製品上の意味（meter値、part番号、event等）はこの範囲だけでは断定しない。

## 5. list/state 0xFFFFF27Cとの関係

default descriptor `R13+88` は `0xFFFFF27C`。helper `0x41A44` はこのlong pointerを`0xFFFFFFFF`と比較し、defaultでは一致しないため0を返す。したがってhandler `0x418A0` はこのguardで早期returnしない。

別helper `0x41AB0` はdescriptor `R13+28` のlist/source entriesを走査し、descriptor `R13+64` のrecord arrayへentryを作る。`0x41B0C` はdescriptor `R13+18`、`R13+40`、`R13+92` を使って別のpair listを初期化する。これらはlist/state familyの処理であるが、個々のpointerの型・製品上の意味は追加追跡が必要。

## 6. handler 0x000418A0の実行条件（現時点の整理）

VBR=0 default pathでR4=20が渡る場合、次の条件を分けて扱う。

1. `0x41A44`: `long[R13+88]` がFFFFFFFFか。defaultは `0xFFFFF27C` なのでnot-sentinel、R0=0。
2. `0x418AE`: R4=20は-1より大きく、handler main pathへ進む。
3. `0x418CC`: `word[context+8] & 0x000F` を検査。nonzeroならwordを1減算してR0=0でreturnし、下流record processingへ進まない。
4. low nibble zeroの場合、R4=0ならF2AB return path。R4=20ではこの分岐を通らない。
5. status word bit 0x10がsetなら `0x41BD0` をcallし、record/list処理と条件付き+8 gate updateを行う。
6. R4 != -1ならstatus wordのbitを更新し `0x420B8` をcall。R4=20はR3として渡る。
7. helper後、context status bit 0x20を検査し、setならcontext+12 pointer先のlongをloadして返す。これはloadでありindirect callではない。

従って、handler entryに到達しただけで常にrecord updateが起きるわけではない。特にword[context+8] low nibble、bit 0x10、R4、record/list indexの状態が処理経路を決める。

## 7. 確認済み／推定／未解決

### 確認済み
- byte[0xFFFFF178]はstartupで0に初期化され、helper `0x41BD0` の条件付きpathで1にstoreされる。helperのR2はcontext+0が指すnode/state objectであり、R2+11をcontext+11と取り違えない。
- return dispatcher `0x41D24` は+8を先に判定し、nonzero時にclearしてrecord/context handlingを進める。
- `0x41E22` は+8==1でdispatcher内のrecord/context handlingへbranchする。
- byte[0xFFFFF17A]は別flagで、==1がcallback側（Round 74）。
- `0xFFFFF1B4` はdefault descriptorのrecord baseで、関連処理は20-byte stride。
- `0xFFFFF27C` はdefault descriptor `R13+88` のpointerであり、`0x41A44` のsentinel checkを通過する。

### 推定
- +8はrecord/list処理で発生したpending stateをreturn dispatcherへ伝えるgateと考えられる。ただし製品上の正式名称は不明。
- +9はword status low byteに含まれるstate byteであり、startup値1とhandler側のword bit manipulationが連動する可能性がある。byte単独の意味は未確定。

### 未解決
- 実機runtimeでの `0xFFFFF178–0xFFFFF17B` の同時値と遷移。
- status word `word[0xFFFFF178]` のbit/nibbleごとの意味。
- descriptor `R13+28/+40/+56/+60/+64/+84/+88/+92` が指す各配列の完全な構造とwriter。
- `0xFFFFF27C` list/stateの実データ、node/linkの意味、上位writer。
- record table `0xFFFFF1B4` の実機entryと各fieldの製品上の意味。

## 8. 次の作業

1. `0x41BD0` の全callerを局所確認し、R2/R4の由来とstatus bit 0x10成立条件を整理する。
2. descriptor offsets +28/+40/+56/+60/+64/+84/+88/+92の初期化元・writerを追跡し、配列間の関係を確定する。
3. `0x41D24` の+8=0/nonzero各pathを、context+4/+6およびlist head値と組み合わせてstate transition表にする。
4. 実機captureが得られた場合、context bytes +8..+11、word+8、record table先頭数entry、list/state先頭を同時取得する。

## 9. 変更範囲

- docs branchのみ更新。
- firmware/source code、feature branch、PR、mergeは変更なし。
- dump本体は公開文書へ複製せず、private-data pathとblob SHAで参照。


## 10. Round 76訂正 — node status wordとcontext gateの分離

Round 75本文中の「word[context+8]」および「word+8のlow byteがcontext+9」という記述は誤り。VBR handler 0x418A0はR8=long[context+0]を作り、0x418CCでword[R8+8]を読む。正しくはword[long[context+0]+8]である。

これはcontext byte[context+8]（0xFFFFF178）とは別のnode/state object内status wordである。またstartupが初期化するcontext byte[context+9]（0xFFFFF179）は、このnode status wordのlow byteではない。

Round 75 §2、§3.2、§6、§7にある「word[context+8]」は、node status wordを指す箇所ではすべて「word[long[context+0]+8]」に読み替える。context+8のbyte gateを指す箇所は従来どおり0xFFFFF178である。

追加訂正: 0xFFFFF178は0x41BD0だけでなく0x42010からも条件付きで1に設定される。詳細は[31-round76-node-status-and-shared-record-helpers.md](31-round76-node-status-and-shared-record-helpers.md)。
