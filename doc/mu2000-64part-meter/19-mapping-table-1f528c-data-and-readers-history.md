# 19-mapping-table-1f528c-data-and-readers.md — 詳細調査履歴

> このファイルは旧文書の本文・根拠・調査経緯を保存する履歴資料です。本文中の「現時点の結論」「未解決事項」「次の調査」は記録当時の状態であり、現在の結論を示すものではありません。現行のテーマ別整理は [19-mapping-table-1f528c-data-and-readers.md](./19-mapping-table-1f528c-data-and-readers.md)、調査全体の現行結論は [CURRENT-FINDINGS.md](./CURRENT-FINDINGS.md)、現在の作業は [ACTIVE-TASK.md](./ACTIVE-TASK.md) を参照してください。

---

# mapping table 0x001F528C —実データとreader解析

調査日: 2026-12-10  
対象: Firmware 64-record meter source mapping  
製品ソース変更: **なし**。固定ソース基準は `4032712f56184d795e8d739036dd6b4915d524ab`。

## 1. 結論

**今回追加されたlistingから、`0x001F528C`の64-byte mapping内容を復元できた。** 前回Round 56の「raw data未収録」という結論は、今回のprivate-data branch更新により解消した。

`0x001F528C`からの先頭64 byteは、0～63を各1回含むpermutationである。16件ごとに、値0x10／0x20／0x30の各bank先頭値が、そのbankの末尾側（9番目の後）へ移動する並びになっている。これはbyte列としての事実であり、製品UI上の表示名やA/B/C/Dの意味は別途照合が必要。

## 2. ダンプの出典・範囲

- repository: `pikachu364/S-MU2000-private-data`
- branch: `data/split-rom-dump-0x4000`
- branch HEAD: `7d1e3bc60932f1561ec95574482cf9695b7c826f`
- source file: `ram-dumps/0x160000-0x96000.txt`
- source interval: `[0x160000, 0x1F6000)`
- source line count: 307,200
- manifest: `ram-dumps/chunks-0x4000-0x160000-0x1F6000-manifest.json`
- relevant chunk: `ram-dumps/chunks-0x4000-0x00180000-0x00200000/0x1F4000-0x1F5FFF.txt`
- chunk address interval: `[0x1F4000, 0x1F6000)`
- chunk line count: 4,096
- chunk Git blob SHA-1: `88800c884aeded6da1f009313fcc4911a667ab8e`

Manifest reports 307,200/307,200 source lines classified, with zero unclassified and zero out-of-range lines. The final chunk is partial and ends at `0x1F5FFF`. The Git blob SHA-1 is a Git object identifier, not a SHA-256 checksum.

## 3. Table byte sequence

The 64 bytes used by the 64-iteration reader are at `[0x001F528C, 0x001F52CC)`. The exact byte values, grouped by 16 logical indices:

| Logical index | Mapping byte values (hex) |
|---|---|
| 0x00–0x0F | `01 02 03 04 05 06 07 08 09 00 0A 0B 0C 0D 0E 0F` |
| 0x10–0x1F | `11 12 13 14 15 16 17 18 19 10 1A 1B 1C 1D 1E 1F` |
| 0x20–0x2F | `21 22 23 24 25 26 27 28 29 20 2A 2B 2C 2D 2E 2F` |
| 0x30–0x3F | `31 32 33 34 35 36 37 38 39 30 3A 3B 3C 3D 3E 3F` |

Verification:
- 64 bytes read as big-endian byte order within each displayed 16-bit word.
- unique value count: 64.
- minimum: `0x00`; maximum: `0x3F`.
- sorted values are exactly `0x00–0x3F`; no duplicate or missing record index.
- each 16-value block follows `1,2,...,9,0,A,...,F` order relative to its 16-value bank.

The following bytes immediately after this 64-byte permutation are `0x40, 0x41`, followed by `0x7F` repeated 62 times through `0x001F530B`. This forms a 128-byte observed lookup-data block at `0x001F528C–0x001F530B`. Values `0x40`, `0x41`, and `0x7F` are all rejected by the reader-side `< 64` check. The exact semantic distinction between these invalid/sentinel values is not established.

## 4. Reader `0x001291BE`

At `0x001291BE–0x00129246`:

1. initializes R6=0, R7=`0x001F528C`, R5=64.
2. for each R6 from 0 through 63, loads one byte `table[R6]`.
3. checks the mapped value against 64.
4. if mapped value is below 64, computes `0x00428D64 + mapped_value * 0x0134`.
5. reads the byte at record offset `+0x131`.
6. stores that byte into the output buffer at index R6.
7. increments R6 and repeats for 64 entries.

Thus the output buffer order is the logical-index order 0–63, while its source record order is the permutation in §3. Because the 64 table values are a permutation, this reader visits every record index 0–63 exactly once. The bounds branch remains in the code even though all 64 entries used by this loop are valid.

Relevant instruction addresses:
- table base load: `0x001291C0`
- table byte read: `0x001291C8`
- 64-boundary check: `0x001291CC–0x001291D0`
- record stride multiply: `0x001291D2–0x001291D8`
- record source byte read: `0x001291DC`
- output buffer write: `0x0012921C` and `0x0012923C`

## 5. Other readers in the `0x00122900` family

The listing also confirms several routines load the same base `0x001F528C`, index it using a byte read from record offset `+0xDB`, then reject mapped values `>= 64` before calculating a record pointer. Examples include:

- `0x00122900`: table base at `0x00122900`, indexed byte read at `0x00122904`, mapped-value check at `0x00122906–0x0012290A`.
- `0x00122940`: table base at `0x00122950`, indexed byte read at `0x00122952`, mapped-value check at `0x00122954–0x00122958`.
- `0x001229D0`: table base at `0x001229D8`, indexed byte read at `0x001229DC`, mapped-value check at `0x001229DE–0x001229E2`.
- `0x00122A26`: table base at `0x00122A30`, indexed byte read at `0x00122A34`, mapped-value check at `0x00122A36–0x00122A38`.
- `0x00122A7C`: table base at `0x00122A84`, indexed byte read at `0x00122A88`, mapped-value check at `0x00122A8A–0x00122A8E`.

The observed 128-byte block gives valid mappings for indices 0–63, then invalid values for indices 64–127. The reader code shown does not perform a separate upper-bound check on the original `+0xDB` byte before indexing the table. Therefore, do not assume inputs above 127 are safe; their upstream range constraint or any additional guard remains to be found.

## 6. record `+0xDB` field writers — initial trace

The expanded listing also reveals several visible writers of record `+0xDB`. In these sequences, a byte at offset zero of a source object is copied into the record's `+0xDB`:

| Writer address | Source byte | Destination record byte |
|---|---|---|
| `0x0013247E–0x00132482` | `MOV.B @R14,R3` | `record[R13]+0xDB` |
| `0x00132D3C–0x00132D42` | `MOV.B @R13,R3` | `record[R14]+0xDB` |
| `0x0013333C–0x00133348` | `MOV.B @R13,R3` | `record[R12]+0xDB` |
| `0x00133AE4–0x00133AF4` | `MOV.B @R14,R3` | `record[R13]+0xDB` |

A related reader at `0x00133130–0x00133148` loads record `+0xDB` and compares it with the byte at the source pointer `R13`. These are direct instruction observations; they show that `+0xDB` is copied from a source object's first byte in several record-population paths.

The exact semantic identity of that source byte is not yet established. In particular, do not label it as a MIDI channel, panel part number, or A/B/C/D selector without tracing the source-object construction and its upstream writers. The lookup table's role is established at the data-flow level: it converts this stored byte (or the 0–63 logical loop index in `0x001291BE`) to the record index used by the meter reader paths.

## 7. 16-mode consumer: selector-to-bank offset

The newly available `0x0D0000-0x0D3FFF` listing connects the 64-entry permutation to the 16-part display path:

- In the 16-mode branch, `0x000D1282` sets R5=8 and calls `0x000D136A` at `0x000D1284`; the delay slot sets R4=16.
- At `0x000D138E–0x000D1396`, the routine reads selector byte `0x0042158F`. If it is below 64, it calls division helper `0x0014523C` with divisor 16 and the selector, then multiplies the quotient by R4 (16) to produce R12.
- Therefore, for selector values 0x00–0x3F, the bank base is `floor(selector / 16) * 16`: 0x00–0x0F → 0, 0x10–0x1F → 16, 0x20–0x2F → 32, 0x30–0x3F → 48. The low nibble does not affect this bank base.
- If selector is 64 or greater, the branch sets R12=0.
- The routine then calls `0x001291BE` at `0x000D13A8` to fill a 64-byte local buffer using the `0x001F528C` permutation.
- Its 16-iteration loop uses R14=0–15 and, on the local-buffer fallback path at `0x000D151C–0x000D1528`, reads local buffer index `R14 + R12`. Thus the chosen 16-entry bank is selected from the reordered 64-entry buffer.
- The first 16 indices also pass through `0x000C0BDA` for a separate three-slot candidate path; when that lookup does not return 1, the local 64-entry buffer supplies the source byte.

This establishes the data-flow relationship between selector high nibble, 16-entry bank offset, the 64-entry mapping table, and the 16-mode meter source. It does **not** establish that bank 0/1/2/3 are officially named GUI inputs A/B/C/D. That label mapping is consistent with the four 16-part GUI input ranges but still requires a direct UI/firmware label cross-reference.

The two separate 17×17 ROM lookup tables used later for LCD buffer comparison have now been recovered from `0x1D0000-0x1D3FFF.txt`. See [20-16mode-lcd-lookup-tables.md](20-16mode-lcd-lookup-tables.md) for all 578 bytes and the reader sequence. They are a later LCD-byte mapping layer, not the `0x001F528C` record-index permutation.

## 8. What this proves — and what it does not

**Confirmed from bytes and instructions**
- `0x001F528C` is a byte lookup table used by the meter-related reader paths described above.
- The first 64 entries are a bijection over record indices 0–63.
- `0x001291BE` reads every record's `+0x131` byte exactly once and places it in a reordered 64-entry output buffer.
- The order is grouped in four 16-value banks, with each bank's zero entry moved after values 1–9.

**Not yet established**
- Whether the 16-value ordering is specifically the MU2000 panel's 1–16 part numbering, MIDI channel numbering, or another internal selector convention.
- Which bank corresponds to GUI A/B/C/D labels in every mode.
- Exact product/UI meaning of the four bank labels, selector/slot values used by the 17×17 LCD tables, and the CGRAM glyph represented by each `0x80–0xCF` byte.
- The product meaning and units of record `+0x131`.
- The intended handling of original `+0xDB` values above 127.

Do not rename the table as a confirmed A/B/C/D display map until these relationships are traced.

## 9. Source references

- [private-data chunk: 0x1F4000–0x1F5FFF](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/chunks-0x4000-0x00180000-0x00200000/0x1F4000-0x1F5FFF.txt)
- [private-data range manifest](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/chunks-0x4000-0x160000-0x1F6000-manifest.json)
- [private-data range README](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/chunks-0x4000-0x00180000-0x00200000/README.md)
- [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §1.5.10
- [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md) §6
