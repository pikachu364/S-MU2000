# PLG PartAssign関連イベント値のROM追跡 — 現行要約

## 位置づけ

05のFirmware表示値経路を補足するROM追跡メモ。元の調査メモと追加照合は [07-plugin-board-volume-rom-followup-history.md](07-plugin-board-volume-rom-followup-history.md) に保持する。

## 1. 確認済み事項

- private-dataのROM listingはbranch `data/split-rom-dump-0x4000` を指定して参照する。main等の別branchと混同しない。
- 固定長chunkは関数境界ではなく、アドレス範囲による分割である。
- `0x000C0B96` はR5のbyte値を2倍にし、PartAssignとslot statusが一致するslot recordの `+0x0C` wordへ書き込む。
- note/event側のslot writer到達にはdescriptor `+0x132` のnonzero判定がある。
- CC 84 callerとして確認された `0x0012F8D0` はCC dispatch側の具体例であり、note/event入口と同じ経路として扱わない。
- R5／R6の意味は入口ごとに追跡する。CC callerのR6を根拠にnote側R6をvelocityと確定しない。

## 2. 現行資料との整合

- PLG PartAssignから本体表示配列への経路の現行要約は [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) と [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §1.7を参照。
- `0x001F528C` のmapping table実データは後続のarchive拡張で取得済み。現在の値とreaderは [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md) を参照。
- 古い調査時点のarchive収録範囲・未取得記録は本書のhistory側に残す。

## 3. 現在の未解決事項

1. note/event側の上位callerとR5／R6の厳密な引数契約。
2. descriptor `+0x132` の全writerと設定条件。
3. `0x000C0B96` へ到達する各event handlerの対象イベントと分岐条件。
4. slot `+0x0C` の値と本体表示値の製品上の意味。
5. イベント由来の表示値とPLG音声波形ピークとの関係。

## 4. 詳細履歴

dump所在、各chunkのblob SHA、caller・descriptor・slot writerの命令列、当時の未解決事項は [07-plugin-board-volume-rom-followup-history.md](07-plugin-board-volume-rom-followup-history.md) を参照。
