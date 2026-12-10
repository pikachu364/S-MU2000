# counter readerとnode/meter reset path — 現行要約

## 位置づけ

D6／D7 reader、node cleanup、reset sequenceを整理する。詳細なcall sequence・field参照・訂正は [15-counter-readers-and-reset-paths-history.md](15-counter-readers-and-reset-paths-history.md)。

## 1. 確認済みのreader／cleanup経路

- `0x0012F0EE` は64件recordをindex 63から0へ逆走査し、各recordの `+0xD7` と `+0xD6` を読む。
- 比較条件に合うrecordについて `0x0012EFB8` を呼び、caller `0x0012EECC` から `0x0012EEEA` のnode traversal／cleanupへ接続する。
- cleanup sequenceの一つは `0x0012ED88` であり、node flagsに対応するD6／D7 decrementとunlinkへ進む。
- reset path `0x0013207E–0x0013214C` 付近はnode flagsとglobal word `0x0042DBC4` をzero化した後、`0x001292D4` で64件recordの `+0x131` をclearする。
- `0x00132950` も64件record／128 slot node poolを初期化し、global wordをzero化する。
- `0x0012D210`／`0x0012D274` のD6参照はfield copy／transfer系のため、counter readerと即断しない。

## 2. 重要な留保

`0x00132150` のpartial cleanupは `0x0012F5FC` を通る一方、`0x0012F61C` を通らない経路がある。すべてのcleanupが必ずD7をdecrementするとは断定しない。また、確認したinitializer／reset命令列ではrecord D6／D7への明示的zero storeを確認できていない。

## 3. 現在の未解決事項

1. `0x0012F0EE`／`0x0012EFB8` の選択条件と戻り値の製品上の意味。
2. reset pathの上位callerとstate transition条件。
3. record D6／D7を初期化する間接処理の有無。
4. global counterの全writer／readerと実行時整合性。
5. 実演奏中のcounter reader／writerと `+0x131` の時系列。

## 4. 詳細履歴

各reset／cleanup pathの命令列、caller一覧、当時の未解決事項は [15-counter-readers-and-reset-paths-history.md](15-counter-readers-and-reset-paths-history.md) を参照。
