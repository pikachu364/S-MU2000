# Round 101 — E00C clear path and mapped-buffer helper

調査日: 2026-12-15  
対象: private-data ROM disassembly listing `data/split-rom-dump-0x4000`  
対象chunk: `0x0CC000–0x0CFFFF`、`0x0D0000–0x0D3FFF)、`0x124000–0x127FFF)  
固定source commit: `4032712f56184d795e8d739036dd6b4915d524ab`  
製品ソース／ROM／RAM snapshotの変更: **なし**

## 1. 目的

Round 100で64-mode meter loopが`0x0043E00C[index]`をgateとして読むことを確認した。Round 101では、E00Cのclear pathと、同じgeneric helperに存在する64-entry record-map output pathを追跡する。E00Cのnonzero writerを確定したかどうかは区別する。

## 2. E00C direct reference in 0x0C0000–0x0FFFFF

この16-chunk subrangeで`0x0043E00C`の完全なliteral referenceを再検索した。

- `0x0CDD14`: `0x0043E00C`をR4へload。
- `0x0D0000–0x0D3FFF`: 14箇所でE00C baseをloadし、index付きbyte read／gate compareに使う。
- 同subrangeの他chunkには、E00C完全literal表記は見つからなかった。

0D側のmeter routinesはE00Cをgateとして読む。今回のdirect-reference scanで0D側にE00Cへのbyte store命令は見つけていない。

## 3. 0x0CDD14 — E00C clear caller

`0x0CDD10–0x0CDD18`:

- `0x0CDD10`: R5 = `0x0008000B`
- `0x0CDD12`: R0 = R8
- `0x0CDD14`: R4 = `0x0043E00C`
- `0x0CDD16`: `0x0012558C`をcall

`0x0012558C`はR5を上位／下位fieldに分解してdispatchする。`0x0008000B`では上位fieldが8、下位fieldが11となり、`0x125630`経由で`0x125D96`へ分岐する。

`0x125D96–0x125DB0`はR4 destinationの先頭64 bytesをzero fillする。続く`0x125DB4–0x125DD0`はdestination+64から2 bytesをzero fillする。従ってこのcallerはE00C baseから66 bytesをzero clearする経路を持つ。

callerはその後`0x000CF916`をcallする。`0x0CF916`の確認範囲では別領域`0x0043E0F4`をbaseに処理しており、E00Cのnonzero refillをこのroutineから確認したわけではない。

## 4. 0x0012558Cの別dispatch branch — mapped record field output candidate

同じgeneric dispatcherには、R5上位fieldが8ではなく、下位fieldが11となる場合に`0x1258D0`へ分岐する別branchがある。

`0x1258D0–0x125946`では:

1. destination pointer R4を使用。
2. mapping table `0x001F528C`を64 entry走査。
3. 各mapping valueが64未満なら、record base `0x00428D64` + mapping value × `0x0134` + `0x0B`からbyteを読む。
4. mapping valueが64以上ならzeroを出力。
5. 64-byte output後、`0x00421F7C`をstride `0x54`で走査し、record field +`0x0B`から2 bytesをdestination+64／+65へ出力する。

従って`0x1258D0`は「64-entry mapping tableに従いrecord field +0x0Bをdestinationへ出力し、追加2 bytesを付加する」generic pathとして読める。出力長は66 bytes。

**ただし、既知のE00C caller `0x0CDD14` はR5=`0x0008000B`を渡すため、この`0x1258D0` branchではなくclear branch `0x125D96`を選ぶ。** 現時点では、`0x1258D0`のdestination R4がE00Cであることを示すcallerは確認していない。従ってこれをE00Cのnonzero writerと確定しない。

## 5. 64-mode meter loopとの関係

Round 100で確認した`0x0D1F04`はE00C[index]をreadし、gate条件に応じてE240[index]をstep updateする。Round 101ではE00Cを66 bytes zero clearするcallerを確認したが、E00Cのnonzero値を生成する実際のcaller／writerはまだ特定していない。

RAM snapshotではE00C領域の値がsnapshot seriesにより異なるが、採取条件が揃っていないため、clear routineとsnapshot値の因果関係は断定しない。

## 6. 現時点の結論

- `0x0CDD14`はE00C baseをgeneric dispatcher `0x0012558C`へ渡し、引数`0x0008000B`により66-byte zero clear branchを選ぶ。
- 64-mode meter routinesはE00C[index]をgateとして読む。
- `0x1258D0`には64-entry mapping tableとrecord field +0x0Bを使う66-byte output branchが存在するが、既知E00C callerはそのbranchを選ばない。
- E00Cのnonzero writer、`0x1258D0`の実際のdestination caller、clear／fillの実行順は未確定。
- E00Cを`METER_SRC=0x2DD8`やmeter sourceそのものと同一視しない。

## 7. 次の作業

1. `0x0012558C`への全callerを追い、R4 destinationとR5 dispatch argumentをcallerごとに記録する。
2. `0x1258D0` branchへ到達するcallerを特定し、そのR4がE00Cまたは別bufferのどちらか確認する。
3. E00Cのnonzero writer／clear／fillの呼出順を確定する。
4. `0x00402DD8`へのbase+offset／indirect access追跡を続ける。
5. RAM captureでE00C、E240、E282を同時観測する。

## 8. 参照

- [Round 100 — 64-mode E240/E282 loop](47-round100-64mode-e240-e282-64index-loop.md)
- [Round 99 — E240 index bound and E282 clear](46-round99-e240-index-bound-and-e282-clear.md)
- [Round 98 — full-ROM literal xref audit](45-round98-00402dd8-full-rom-literal-xref-audit.md)
- [Current findings](CURRENT-FINDINGS.md)
- [Technical index](TECHNICAL-INDEX.md)
