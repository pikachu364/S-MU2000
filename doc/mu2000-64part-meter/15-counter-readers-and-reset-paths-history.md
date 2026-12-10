# 15-counter-readers-and-reset-paths.md — 詳細調査履歴

> このファイルは旧文書の本文・根拠・調査経緯を保存する履歴資料です。本文中の「現時点の結論」「未解決事項」「次の調査」は記録当時の状態であり、現在の結論を示すものではありません。現行のテーマ別整理は [15-counter-readers-and-reset-paths.md](./15-counter-readers-and-reset-paths.md)、調査全体の現行結論は [CURRENT-FINDINGS.md](./CURRENT-FINDINGS.md)、現在の作業は [ACTIVE-TASK.md](./ACTIVE-TASK.md) を参照してください。

---

# counter readerとnode/meter reset path

調査日: 2026-12-10  
ROM/RAM資料branch: `data/split-rom-dump-0x4000`  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`（変更なし）  
製品ソース変更: **なし**

## 結論

`+0xD6/+0xD7` はregistration/de-registration以外にもFirmware内のreaderから参照される。

- `0x0012F0EE` はrecord index 63から0へ、stride `0x134`で64件を逆走査し、各recordの`+0xD7`と`+0xD6`を読む。両値の比較条件を満たすrecordについて`0x0012EFB8`を呼ぶ。
- caller `0x0012EECC` は `0x0012F0EE` の戻り値がnonnegativeなら `0x0012EEEA` に渡す。`0x0012EEEA` は選択されたrecordのnode listを走査し、node cleanup routine `0x0012ED88` などを呼ぶ。従ってcounter readerはnode cleanup／selection系統に接続されている。ただし選択条件の製品上の意味は未確定。
- `0x0013207E–0x0013214C `付近のreset pathはnode flagsをzeroにし、global word `0x0042DBC4`をzero storeした後、`0x001292D4`へtail-callする。`0x001292D4`は64 recordすべての`+0x131`をclearする。
- 別のinitializer `0x00132950`も64 record／128 node poolを初期化し、global wordをzeroにする。
- `0x0012D210`／`0x0012D274`にもrecord `+0xD6`参照があるが、field copy／transfer系のコード内であり、counterの意味を独立に証明するreaderとはまだ分類しない。

## 1. counter scan: 0x0012F0EE

対象listing: `ram-dumps/chunks-0x4000/0x12C000-0x12FFFF.txt`  
Git blob SHA-1: `12a0f92143a025d22c5ceae5f0bbbebe332a106e`

- loop開始時のrecord pointerは `0x0042D930`。これは `0x00428D64 + 63*0x134`、すなわちrecord index 63のbaseと一致する。
- R14は63から0へ減り、record pointerは各iterationで`0x134`ずつ戻る。
- `byte[record+0xD7]`を読み、続いて`byte[record+0xD6]`を読む。
- `+0xD7`と`+0xD6`の比較で条件成立した場合、`0x0012EFB8`をrecord indexで呼び、戻り値を返す経路へ進む。
- 64件走査で候補が見つからない場合は別helper `0x0012F038`を呼ぶfallback pathがある。

命令列から確定できるのは64件逆走査とcounter read／comparison、helper dispatchまで。比較条件がどの製品状態を表すかは未確定。

## 2. caller: 0x0012EECC → node cleanup

`0x0012EECC`は`0x0012F0EE`を呼び、戻り値をsignedとして検査する。nonnegativeならその値をR14に保持し、`0x0012EEEA`を呼ぶ。negativeなら0を返して終了する。

`0x0012EEEA`は選択されたpart recordに対応するnode pool entryを計算し、node listを走査する。nodeごとに`0x0012F452`や`0x0012ED88`を呼び、後者は`0x0012F5FC`／`0x0012F61C`でcounterをdecrementしてからunlink処理へ進む。

この接続から、`0x0012F0EE`はcounter値を使ってnode cleanup対象を選ぶ処理系に属すると判断できる。ただし「どの条件でどのpartをcleanupするか」の製品上の意味は未確定。

## 3. reset path: node flags／global counter／meter source

対象listing: `ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt`  
Git blob SHA-1: `573aa057fa790cb2969a2e49d59309809ef535b1`

`0x0013207E–0x0013214C `付近の初期化処理では、次のsequenceを確認した。

1. node poolの複数entryを走査し、node `+0x06`／`+0x07`などをzeroにする。
2. 64 recordをstride `0x134`で走査し、record fieldを初期化する。
3. `0x0013213A`でglobal word `0x0042DBC4`のaddressを取得。
4. `0x0013213E`のdelay slotでzero wordを`0x0042DBC4`へstore。
5. `0x0013214C`で`0x001292D4`へtail-jumpし、64 recordの`+0x131`をclearする。

このsequenceは、node flag／aggregate counter／meter sourceをまとめて初期状態へ戻す経路である。routine全体の上位callerと起動条件は未確定。

## 4. second initializer: 0x00132950

`0x00132950`は別の初期化routineであり、次を行う。

- record base `0x00428D64)、stride`0x134`で64件を走査し、`0x001319EC`を呼ぶ。
- node base `0x00424364)、stride`0x94`で128件を走査し、`0x001329BA`でnode fieldsを初期化。node `+0x06/+0x07`はzero。
- `0x0042DBC4`へzeroをstoreする。

このroutineの直接callerは`0x00131792`と`0x0013180E`を確認。これらは上位state transition処理の一部である。record initializer`0x001319EC`が`+0xD6/+0xD7`を直接storeするかは、現時点の確認範囲では未確定。

## 5. record +0xD6 copy／transfer references

`0x0012D210`および`0x0012D274`はrecord `+0xD6`をoffsetとして参照する。ただしこのroutine群は複数record fieldを別のbuffer／structureへコピーする処理の一部に見える。counterの値を条件判定するreaderとしては分類せず、field転送経路の可能性として保留する。


## 6. per-record cleanup: 0x00132150とlist head clear

`0x00132150`はrecord pointerをR4で受け、record `+0xF0`からnode listを取得する。nodeは`+0x24` linkで辿る。各nodeについて`node+0x06`を確認し、nonzeroの場合に`0x0012F5FC`を呼んでから`0x0012F452`を呼ぶ。その後、record側の`+0xEA)等をclearする。

重要な注意:

- このroutineの見えている命令列は`0x0012F5FC`（node`+0x07`／record`+0xD6)／global count側）を呼ぶが、`0x0012F61C`（node`+0x06`／record`+0xD7)を直接呼んでいない。
- 従ってこのcleanup pathだけでは`+0xD7` counterのdecrementは証明できない。別cleanup path`0x0012ED88`は両方のde-registration routineを呼ぶ。
- direct callersとして`0x0012CF3A`（64 record loop）、`0x00130678`、`0x00130694`、`0x001321D8)、`0x00134420`、`0x001344B8)、`0x001344D0`を確認。これらのcaller contextはpart stateの更新／cleanupを含むが、各callsiteの上位状態条件は未解決。

`0x0012F594`はrecord`+0xF0`と`+0xF4`のlongwordをzeroにするlist-head clear helperである。命令列上、`+0xD6/+0xD7`はclearしない。


## 8. D7 decrementを含むcommon node cleanup caller

ROM listing xref scan（`0x00120000-0x00147FFF`内の該当chunks）で、`0x0012ED88`へのdirect callerを4箇所確認した。

| caller site | caller routine | 命令列上の接続 |
|---|---|---|
| `0x0012EF2A` | `0x0012EEEA` | part recordのnode listを走査し、nodeごとに`0x0012ED88`を呼ぶ |
| `0x001325DA` | `0x00132590` | node listを走査し、条件一致したnodeで`0x0012F564`の後に`0x0012ED88`を呼ぶ |
| `0x00133D24` | `0x00133CDE` | node listを走査し、条件一致したnodeで`0x0012F564`の後に`0x0012ED88`を呼ぶ |
| `0x00133DCA` | `0x00133D7C` | node cleanup処理の終端で`0x0012ED88`へtail-jumpする |

`0x0012ED88`本体は順に`0x0012F5FC`（node`+0x07`→record`+0xD6`／global count）と`0x0012F61C`（node`+0x06`→record`+0xD7`）を呼び、その後list unlinkへ進む。従ってこのcommon cleanup pathでは両counterのdecrementが対になっている。

一方、`0x00132150`はvisible sequenceで`0x0012F5FC`と`0x0012F452`を呼ぶ別pathであり、`0x0012ED88`を通らない。従ってすべてのcleanup pathが必ずD7をdecrementするとはまだ断定しない。node flagがどの条件で残るか、特殊cleanup pathの意図を追う必要がある。

## 7. counter explicit clearの監査状況

今回確認した`0x0012F594`、`0x00132150)、`0x001319EC)、`0x00132950)の命令列では、record`+0xD6/+0xD7`への明示的zero storeを確認できていない。`0x00132950`とreset sequenceはglobal`0x0042DBC4`をzero化するが、record counterのzero化とは別である。

現行snapshotでは全64 recordの`+0xD6/+0xD7`がzeroであるため、保存状態は整合している。ただし、初期RAM clear、間接処理、または別reset pathのいずれがcounterをzeroにするかは未解決。global aggregateとper-record`+0xD6`の実行時整合性もtraceで確認する必要がある。

## 6. 次の調査

1. `0x0012F0EE`が呼ぶ`0x0012EFB8`とfallback`0x0012F038`の戻り値意味、`0x0012EECC`の上位callerを追う。
2. `0x0013213A`を含むreset pathの上位callerとstate transition条件を特定する。
3. `0x001319EC`および間接helperがrecord`+0xD6/+0xD7`を初期化するか確認する。
4. global word `0x0042DBC4`のwriter／readerをROM全域でさらに監査する。
5. 実演奏中traceでcounter reader／writerと`+0x131`の時系列を照合する。

製品ソースは変更しない。
