# 20-16mode-lcd-lookup-tables.md — 詳細調査履歴

> このファイルは旧文書の本文・根拠・調査経緯を保存する履歴資料です。本文中の「現時点の結論」「未解決事項」「次の調査」は記録当時の状態であり、現在の結論を示すものではありません。現行のテーマ別整理は [20-16mode-lcd-lookup-tables.md](./20-16mode-lcd-lookup-tables.md)、調査全体の現行結論は [CURRENT-FINDINGS.md](./CURRENT-FINDINGS.md)、現在の作業は [ACTIVE-TASK.md](./ACTIVE-TASK.md) を参照してください。

---

# 16-mode LCD lookup tables — 0x001D2860 / 0x001D2981

調査日: 2026-12-10  
対象: `0x000D136A`が参照する2組の17×17 byte lookup table  
製品ソース変更: **なし**。固定ソース基準は `4032712f56184d795e8d739036dd6b4915d524ab`。

## 1. 結論

今回のprivate-data archive拡張で、以前未収録だった2つのROM tableを取得した。

- first table: `0x001D2860`
- second table: `0x001D2981`
- base difference: `0x121 = 289 = 17*17`
- each table: 289 bytes = 17 rows × 17 columns
- reader: `0x000D15DC–0x000D1614` in `0x000D136A`

`0x000D136A`は両tableを同じ`selector*17 + slot` indexで参照する。first table byteを上段buffer位置の期待値、second table byteを下段buffer位置の期待値として使い、既存bufferと比較して異なる場合にsource bufferへ書き込む構造を確認した。

## 2. 出典

- repository: `pikachu364/S-MU2000-private-data`
- branch: `data/split-rom-dump-0x4000`
- branch HEAD: `7d1e3bc60932f1561ec95574482cf9695b7c826f`
- file: `ram-dumps/chunks-0x4000-0x00180000-0x00200000/0x1D0000-0x1D3FFF.txt`
- chunk interval: `[0x1D0000, 0x1D4000)`
- Git blob SHA-1: `680a39170c2272bafed676c441f4829f70168f5d`

The bytes are reconstructed from the big-endian byte order of each 16-bit word in the address-bearing listing. Table 2 starts at odd address `0x001D2981`, the second byte of the word at `0x001D2980`.

## 3. Table 1 — base 0x001D2860

17 rows × 17 columns; each row below is 17 bytes in increasing column order.

```text
20 20 20 20 20 20 20 20 80 81 82 83 84 85 86 87 20
20 20 20 20 20 20 20 20 80 81 82 83 84 85 86 87 20
20 20 20 20 20 20 20 20 80 81 82 83 84 85 86 87 20
20 20 20 20 20 20 20 20 80 81 82 83 84 85 86 87 20
20 20 20 20 20 20 20 20 80 81 82 83 84 85 86 87 20
20 20 20 20 20 20 20 20 80 81 82 83 84 85 86 87 20
20 20 20 20 20 20 20 20 80 81 82 83 84 85 86 87 20
20 20 20 20 20 20 20 20 80 81 82 83 84 85 86 87 20
88 88 88 88 88 88 88 88 89 8A 8B 8C 8D 8E 8F 90 88
91 91 91 91 91 91 91 91 92 93 94 95 96 97 98 99 91
9A 9A 9A 9A 9A 9A 9A 9A 9B 9C 9D 9E 9F A0 A1 A2 9A
A3 A3 A3 A3 A3 A3 A3 A3 A4 A5 A6 A7 A8 A9 AA AB A3
AC AC AC AC AC AC AC AC AD AE AF B0 B1 B2 B3 B4 AC
B5 B5 B5 B5 B5 B5 B5 B5 B6 B7 B8 B9 BA BB BC BD B5
BE BE BE BE BE BE BE BE BF C0 C1 C2 C3 C4 C5 C6 BE
C7 C7 C7 C7 C7 C7 C7 C7 C8 C9 CA CB CC CD CE CF C7
20 20 20 20 20 20 20 20 80 81 82 83 84 85 86 87 20
```

## 4. Table 2 — base 0x001D2981

17 rows × 17 columns; values are shown as unsigned bytes.

```text
89 8A 8B 8C 8D 8E 8F 90 90 90 90 90 90 90 90 90 88
92 93 94 95 96 97 98 99 99 99 99 99 99 99 99 99 91
9B 9C 9D 9E 9F A0 A1 A2 A2 A2 A2 A2 A2 A2 A2 A2 9A
A4 A5 A6 A7 A8 A9 AA AB AB AB AB AB AB AB AB AB A3
AD AE AF B0 B1 B2 B3 B4 B4 B4 B4 B4 B4 B4 B4 B4 AC
B6 B7 B8 B9 BA BB BC BD BD BD BD BD BD BD BD BD B5
BF C0 C1 C2 C3 C4 C5 C6 C6 C6 C6 C6 C6 C6 C6 C6 BE
C8 C9 CA CB CC CD CE CF CF CF CF CF CF CF CF CF C7
C8 C9 CA CB CC CD CE CF CF CF CF CF CF CF CF CF C7
C8 C9 CA CB CC CD CE CF CF CF CF CF CF CF CF CF C7
C8 C9 CA CB CC CD CE CF CF CF CF CF CF CF CF CF C7
C8 C9 CA CB CC CD CE CF CF CF CF CF CF CF CF CF C7
C8 C9 CA CB CC CD CE CF CF CF CF CF CF CF CF CF C7
C8 C9 CA CB CC CD CE CF CF CF CF CF CF CF CF CF C7
C8 C9 CA CB CC CD CE CF CF CF CF CF CF CF CF CF C7
C8 C9 CA CB CC CD CE CF CF CF CF CF CF CF CF CF C7
80 81 82 83 84 85 86 87 87 87 87 87 87 87 87 87 20
```

## 5. Reader and display-buffer behavior

Observed instruction sequence:

1. `0x000D15DC` loads table 1 base `0x001D2860`.
2. `0x000D15F0` loads table 2 base `0x001D2981`.
3. `0x000D15E6–0x000D15F6` calculates `selector*17 + slot` and adds it to each base.
4. `0x000D15F8` reads table 1 byte into R4.
5. `0x000D160A` zero-extends table 1 byte from R4 into R3. The table 2 pointer remains in R5; the byte is loaded at `0x000D1614` in the branch delay slot of `0x000D1612`.
6. `0x000D160C–0x000D1612` compares table 1 byte with the current upper-row buffer byte at `0x0043DC99 + floor((R11+1)/2)`.
7. If different, `0x000D1632–0x000D1636` writes the table 1 byte to the same position in both source buffers `0x0043DC99` and `0x0043DCE9`.
8. `0x000D1638–0x000D1650` compares table 2 byte with the lower-row buffer byte at `0x0043DC99 + floor((R11+1)/2) + 17`.
9. If different, `0x000D1670–0x000D1676` writes the table 2 byte to the same lower-row position in both source buffers.

This is conditional update logic, not an unconditional write to both rows on every iteration. The two 40-byte source buffers are kept synchronized at the affected positions.

The table bytes are values such as `0x20` and `0x80–0xCF`. Their exact rendered glyph appearance depends on the LCD/CGRAM mapping; this document records the lookup bytes and data flow, not a visual interpretation of each glyph.

## 6. Relationship to the 0x001F528C record permutation

These are separate mapping layers:

1. `0x001F528C`: maps logical 64-entry index to record index, allowing `0x001291BE` to collect each record's `+0x131` source byte in logical order.
2. `0x0042158F` in the 16-mode path: selects a 16-entry bank offset (0, 16, 32, or 48) from that 64-entry local buffer.
3. `0x001D2860` / `0x001D2981`: maps selector/slot to upper/lower LCD buffer bytes, which are compared and conditionally written.

Do not conflate the 64-entry record permutation with the 17×17 LCD character/position lookup tables.

## 7. Remaining questions

- Exact product/UI meaning of selector and slot in the two 17×17 tables.
- Whether the four 16-entry bank offsets are named A/B/C/D in all relevant UI contexts.
- CGRAM glyph shapes and the user-visible meaning of each `0x80–0xCF` byte.
- Why the 17th row and column are present and which call paths use those boundary entries.
- The complete upstream writer/selection logic for `0x0042158F`.

## 8. References

- [private-data chunk: 0x1D0000–0x1D3FFF](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/chunks-0x4000-0x00180000-0x00200000/0x1D0000-0x1D3FFF.txt)
- [private-data directory README](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/chunks-0x4000-0x00180000-0x00200000/README.md)
- [mapping table 0x001F528C](19-mapping-table-1f528c-data-and-readers.md)
- [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.68–§21.24.69
