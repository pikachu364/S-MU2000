# Round 77 — node status bit 0x0010 writer候補の追跡

調査日: 2026-12-13
対象: node/record objectのword[object+8] bit 0x0010
private-data branch: data/split-rom-dump-0x4000
source listing: ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt
blob SHA-1: 7c5a4f43c8a279cf7466f9462821438d64b96034

## 1. 調査範囲と結論

0x040000–0x043FFF listing chunk内で、word[object+8]へbit 0x0010をORする5箇所を確認した。これらはすべて0x42010をcallする直前にstatus bitをsetする。

現時点で確認したwriter候補:
- 0x410BC–0x410C2
- 0x4121C–0x41222
- 0x412AA–0x412B0
- 0x41354–0x41358
- 0x41674–0x4167A

この一覧は当該0x4000-byte listing chunkの範囲に限る。ROM全域での完全網羅とは言わない。

## 2. 各writerの条件と動作

### 2.1 0x410BC
- 0x410B4でword[R9+8]を読む。
- 0x410B6でmask 0x8040をTST。
- 0x410BAでbit mask 0x8040が非zeroなら0x410CAへ進み、bit 0x10を追加しない。
- mask 0x8040がzeroなら0x410BCでmask 0x0010を読み、0x410BEでOR、0x410C0でword[R9+8]へstore。
- 0x410C2で0x42010をcall。R1=R6、R2=R9。

### 2.2 0x4121C
- 0x41214でword[R10+8]を読む。
- 0x41216でmask 0x8040をTST。
- 0x4121Aでmaskがnonzeroなら0x4122Aへ進み、setをskip。
- maskがzeroなら0x4121Cで0x0010をOR、0x41220でword[R10+8]へstore。
- 0x41222で0x42010をcall。R1=R6、R2=R10。

### 2.3 0x412AA
- 0x412A2でword[R9+8]を読む。
- 0x412A4–0x412A8でmask 0x8040をTSTし、該当bitがある場合は0x412B8へskip。
- ない場合は0x412AAで0x0010をOR、0x412AEでword[R9+8]へstore。
- 0x412B0で0x42010をcall。R1=R6、R2=R9。

### 2.4 0x41354
- 0x4134Eでword statusのmask 0x8000をTST。
- 0x41352でmaskがnonzeroなら0x41360へ進み、0x0010を追加しない。
- zeroなら0x41354で0x0010をORし、0x41358で0x42010をcall。R1=R4、R2=R8。
- 最後に0x41360–0x41362でR9をword[R8+8]へstoreする。この経路はbit 0x10の追加だけでなく、前段で構築したstatus word全体を反映する。

### 2.5 0x41674
- 0x41666でword[R8+8]を読む。
- 0x41668でmask 0xFDDFをANDし、0x4166Cでword[R8+8]へstoreする。
- 0x4166Eでmask 0x8040をTST。
- maskがzeroの場合、0x41674で0x0010をORし、0x41678でword[R8+8]へstore。
- 0x4167Aで0x42010をcall。R1=R9、R2=R8。

## 3. 既知の0x41BD0 consumersとの関係

Round 76で確認した0x41BD0のcaller（0x40E06、0x40F24、0x41518、0x417DE、0x4186A、0x418EC）は、node status bit 0x10をTSTしてからhelperをcallする。helper後に0xFFEF maskでbit 0x10をclearするcallerが複数ある。

今回の5 writer候補は0x42010をcallする。従って少なくともこのROM chunk内には:
- bit 0x10をsetして0x42010へ渡す経路
- bit 0x10を検査して0x41BD0へ渡す経路
の双方がある。

ただし、同一objectがset経路から後続の0x41BD0経路へ流れるか、また両helperが同じsemantic stateを処理するかは、object identityと上位callerのdataflowが未追跡のため断定しない。

## 4. 現時点のstate transition仮説

- node status wordのbit 0x10は、0x42010側へ処理を渡す前にcallerがセットする。
- 0x41BD0側ではbit 0x10がセットされていることを条件にhelperが呼ばれ、helper後にcallerがbit 0x10をclearする。
- 0x42010はrecord/list stateを更新し、context byte[0xFFFFF178]を条件付きでsetする。
- そのためbit 0x10は「処理対象／更新要求」の一時的なstatusである可能性があるが、正式な意味は未確定。

## 5. 確認済み／未解決

### 確認済み
- このlisting chunk内にbit 0x10をORするwriter候補が5箇所ある。
- 5箇所すべてで0x42010へのcallが続く。
- 0x410BC、0x4121C、0x412AA、0x41674はmask 0x8040の検査を伴う。
- 0x41354はmask 0x8000の検査を伴う。
- 0x41BD0側は別の複数callerからbit 0x10を検査してcallされる。

### 未解決
- ROM全域におけるbit 0x10 writerの完全な一覧。
- writerの上位callerとobject lifecycle。
- bit 0x10がsetされた同一objectがどのタイミングで0x41BD0へ到達するか。
- mask 0x8040／0x8000の製品上の意味。
- runtimeでのstatus wordとcontext+8 gateの時系列。

## 6. 次の作業
1. 残りROM listing chunkでword object+8への0x0010 OR/store patternを追跡し、全域候補一覧を作る。
2. 0x42010の6 callerについてR2/R1/R4のprovenanceとobject identityを追う。
3. 0x41BD0の6 callerとwriter側のobject familyを比較する。
4. bit 0x10 set→0x42010→clear／set→0x41BD0→clearのruntime sequenceを検証する。
5. 0xFFFFF178のclear pathと合わせてcontext gateのproducer-consumer chainを作る。

## 7. 変更範囲
- docs branchのみ更新。firmware/source code、feature branch、PR、mergeは変更なし。
- dump本体は公開文書へ複製せず、private-data pathとblob SHAで参照。
