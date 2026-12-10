# 16-mode LCD lookup tables — 現行要約

## 位置づけ

`0x000D136A` が参照する2組の17×17 byte lookup tableと表示buffer更新を整理する。詳細なtable bytes・出典・reader命令列は [20-16mode-lcd-lookup-tables-history.md](20-16mode-lcd-lookup-tables-history.md)。

## 1. 確認済みのtable構造

- 上段table base: `0x001D2860`
- 下段table base: `0x001D2981`
- base差: `0x121`（289 byte = 17×17）
- 各tableは17行×17列の289 byte。
- `0x000D136A` 内のreaderは両tableを同じ `selector*17 + slot` indexで参照する。
- first tableのbyteを上段buffer位置の期待値、second tableのbyteを下段buffer位置の期待値として扱い、既存bufferと異なる場合にsource bufferへ書き込む。

## 2. mapping tableとの関係

処理は別々のlookup層に分かれる。

1. `0x001F528C`: 64件record indexを並び替え、`+0x131` sourceをlocal bufferへ集める。
2. `0x0042158F`: 16-mode pathで64-entry local bufferから16-entry bank offsetを選ぶ。
3. `0x001D2860`／`0x001D2981`: selector／slotを上段・下段LCD buffer byteへ変換する。

64件record permutationと17×17 LCD lookupを混同しない。

## 3. 現在の未解決事項

- 2つの17×17 tableにおけるselector／slotの製品UI上の意味。
- 4つの16-entry bankとA/B/C/Dラベルの全modeでの対応。
- `0x80～0xCF` byteが表すCGRAM glyphの形状・表示上の意味。
- 17行目／17列目が必要な理由と境界entryを使うcall path。
- `0x0042158F` の上位writer／操作経路。

## 4. 詳細履歴

2 tableの全byte列、big-endian listingからの再構成方法、readerの命令列、関連資料は [20-16mode-lcd-lookup-tables-history.md](20-16mode-lcd-lookup-tables-history.md) を参照。
