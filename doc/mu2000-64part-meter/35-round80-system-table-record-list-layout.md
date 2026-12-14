# Round 80 — system-table pointer map for record table and list/state RAM

Date: 2026-12-13

## Scope and source

This round resolves the system-table pointer mapping used by the VBR dispatcher and initialization routine, with focus on the original targets `0xFFFFF1B4` and `0xFFFFF27C`.

Source: private split listing `data/split-rom-dump-0x4000`, chunk `0x040000-0x043FFF.txt`. Findings are static code/data interpretation.

## System-table pointer entries

The system-table base is `R13=0x00040770`. The halfword pairs in the static image encode 32-bit pointers in SH-2 big-endian order. Relevant longword slots:

| System table offset | Slot address | Static pointer value | Observed use |
|---:|---:|---:|---|
| +48 | `0x000407A0` | `0xFFFFF170` | VBR context base |
| +52 | `0x000407A4` | `0xFFFFF170` | Same context base in service entry paths |
| +56 | `0x000407A8` | `0xFFFFF17C` | Scratch/state block cleared during init |
| +60 | `0x000407AC` | `0xFFFFF19C` | Active record index/selector table |
| +64 | `0x000407B0` | `0xFFFFF1B4` | Record table used by return dispatcher |
| +68 | `0x000407B4` | `0xFFFFF288` | Initialization-managed table |
| +72 | `0x000407B8` | `0xFFFFF240` | Initialization-managed table |
| +76 | `0x000407BC` | `0xFFFFF258` | Initialization-managed table |
| +84 | `0x000407C4` | `0xFFFFF26C` | Initialization-managed table |
| +88 | `0x000407C8` | `0xFFFFF27C` | List/state table |

The slot at +80 is statically `0xFFFFFFFF`; do not treat it as a valid pointer without runtime evidence.

## 0xFFFFF1B4 — record table

The return dispatcher at `0x041D24` uses the pointer at system-table +64:

1. `0x041D3A` loads the pointer at +60 (`0xFFFFF19C`).
2. `0x041D3C–0x041D44` converts the selected record index into a one-based table index and reads a word selector.
3. `0x041D4A` loads the record-table base from +64, which resolves to `0xFFFFF1B4`.
4. `0x041D4C–0x041D56` calculates the record address using a 20-byte stride and stores the selected record pointer into context+0.
5. `0x041D5C` reads the longword at record+12 into R15, using it as the saved stack/frame pointer for subsequent restoration/callback processing.

This establishes a 20-byte record structure at `0xFFFFF1B4` with at least:
- offset +0..+? fields not fully typed yet;
- offset +12: saved stack/frame pointer consumed by the dispatcher.

The table is not merely a passive array: the dispatcher selects one record and installs its address into the VBR context.

## 0xFFFFF27C — list/state table

Initialization routine `0x041E94` loads the pointer at system-table +88 (`0xFFFFF27C`) at `0x041FA8`. It also loads the entry count from system-table+18 at `0x041FA4`.

For each entry, loop `0x041FAC–0x041FBC`:
- writes 0 to entry+0;
- writes 0 to entry+4;
- advances the pointer by 8 bytes.

Thus the initialization code treats `0xFFFFF27C` as an array of 8-byte entries, with the number of entries supplied by the system-table halfword at +18. Exact field semantics remain open.

## Related initialization blocks

The same `0x041E94` routine initializes several RAM regions via system-table pointers:
- +56 -> `0xFFFFF17C`: clears eight longwords (0x20 bytes).
- +64 -> `0xFFFFF1B4`: initializes an array of 20-byte records; the count comes from system-table+6.
- +68 -> `0xFFFFF288`: word-entry initialization loop paired with +72; count from +10.
- +72 -> `0xFFFFF240`: longword-entry initialization loop paired with +68; count from +10. In the static table, +10 is zero, so this loop performs no writes to either target.
- +76 -> `0xFFFFF258`: initializes paired word entries; count from +12.
- +80: sentinel `0xFFFFFFFF`, skipped when invalid.
- +84 -> `0xFFFFF26C`: initialized as a structure when pointer is valid.
- +88 -> `0xFFFFF27C`: initializes 8-byte entries; count from +18.

The count and pointer pairs show this is a RAM-layout descriptor table, not just unrelated hard-coded addresses.

## Conclusions

**Confirmed from static listing**
- `0xFFFFF1B4` is the record-table base selected through system-table+64; records have 20-byte stride and dispatcher reads saved frame pointer from record+12.
- `0xFFFFF27C` is selected through system-table+88; initialization treats it as an array of 8-byte entries and clears the first and second longwords of each entry.
- `0x041E94` is a central initializer for these RAM regions and uses count fields from the system table.

**Still unknown**
- Semantic names and meanings of the other fields in each record/entry.
- Which runtime code populates the 20-byte records and 8-byte list entries after initialization.
- How these structures relate to the node objects used by `0x41BD0`/`0x42010`; do not assume they are the same object family.

## Next work

1. Trace writers/readers of `0xFFFFF1B4` record fields, especially record+12 and record selector fields.
2. Trace writers/readers of each `0xFFFFF27C` 8-byte entry field.
3. Map system-table count fields +6 and +18 back to their initialization source.
4. Compare list/state entries with node status objects only after pointer provenance proves the relationship.

## ROM-wide literal-reference cross-check (available split range)

A literal scan of all 16 available listing chunks covering `0x040000–0x07FFFF` found the exact halfword values `F1B4` and `F27C` only in the system-table data at `0x407B2` and `0x407CA`. Other text matches in later chunks are instruction addresses (for example, code at `0x04F1B4` / `0x04F27C`), not references to the RAM locations `0xFFFFF1B4` / `0xFFFFF27C`.

This supports the conclusion that code in the scanned range reaches these RAM structures indirectly through the system-table pointer slots. It does not prove that no other access exists outside the available split range or through computed pointers.

## Round 81 correction — +88 is a state structure (at least 20 bytes accessed; total size unknown), +92 is the separate 8-byte array pointer

A re-read of the complete initialization block 0x041F8A–0x041FBE corrects the earlier interpretation:

- System-table +88 (0x000407C8) points to 0xFFFFF27C, initialized once as a state structure (at least 20 bytes accessed; total size unknown): word +0, word +2, longword +4, word +8, and word +10 are cleared at 0x041F96, 0x041F98, 0x041F9E, 0x041F9C, and 0x041FA0 respectively.
- System-table +92 (0x000407CC) is a different pointer slot, statically 0xFFFFFFFF. If valid at runtime, it points to an array of 8-byte entries. The count comes from system-table+18; 0x041FAC–0x041FBC clears each entry's longwords at +0/+4 and advances by 8.
- Runtime code 0x0415B8–0x0415D2 and 0x041632–0x04163C accesses the +88 target as a single state object. Code 0x0415E0–0x041612 indexes the +92 target with an 8-byte stride.
- Therefore, 0xFFFFF27C is not an 8-byte-entry array. The separate +92 target base and runtime installer remain unknown.

## Round 81 — record+16 writer and record/state transfer

- 0x041642–0x041650 selects a 20-byte record from the system-table+64 base (0xFFFFF1B4). 0x041652–0x041656 decrements the selected record's longword +16.
- When record+16 reaches zero, 0x041662 calls 0x041C64 with R1=record index and R2=record pointer. The caller then updates record+8 status and conditionally calls 0x42010 (0x041666–0x041680).
- 0x041C64 uses source record+0/+2 as selectors. A zero selector chooses the +88 state object (0xFFFFF27C); a nonzero selector computes a destination in the +64 record array using 20-byte stride.
- 0x041CB2–0x041CB8 adds source record+16 to destination +16. 0x041CBA–0x041CC0 copies selector words +0/+2 to destination fields, then 0x041CC2–0x041CC4 clears the longword at source record+0 (both selector words +0/+2).
- This proves a structural relationship between the record array and the +88 state object. Product-level meanings of selectors/counter remain unknown.

- Detail: [36-round81-vbr-record-counter-and-state-object.md](36-round81-vbr-record-counter-and-state-object.md).

## Round 81 refinement — state structure extent and selector clear width

The phrase “12-byte state object” is too strong. The initializer at 0x041F96–0x041FA0 clears fields +0/+2/+4/+8/+10 (the initialized span is 12 bytes), but helper 0x041C64 also reads/writes a longword at +16 when the +88 target is selected as a destination. The correct description is therefore a state structure based at 0xFFFFF27C with at least a +16 field access; its total size and the roles of +12/+14 are unknown.

Also, 0x041CC4 uses MOV.L R0,@(0,R2), clearing the full longword at source record+0, which covers both selector halfwords +0 and +2. It is not merely a word store to +0.

A scan of the current 0x040000–0x043FFF chunk found no direct MOV.L store to @(92,R13) or @(R0,R13) targeting the +92 slot. This is not proof that no computed/indirect writer exists elsewhere.

## Round 93 addendum — explicit +88 state initialization and pointer-map correction

The common initializer `0x041E94` continues past its record and table loops. At `0x041F8A–0x041FA0`, it loads the pointer at system-table+88 (`0x000407C8`), compares it against `0xFFFFFFFF`, and, when non-sentinel, initializes the pointed-to state object:

- word +0 = 0 (`0x041F96`)
- word +2 = 0 (`0x041F98`)
- longword +4 = 0 (`0x041F9E`)
- word +8 = 0 (`0x041F9C`)
- word +10 = 0 (`0x041FA0`)

The static system-table pointer is `0xFFFFF27C`, not the `-1` sentinel, so this initialization path applies. The object is therefore known to occupy at least 12 bytes; its total size and the semantic meaning of +10 remain unknown. This dedicated initialization is additional to the broad RAM clear performed by `0x040192`.

Startup chain evidence: `0x000C1C` calls `0x00040100`; `0x04010C` calls `0x040192`. The latter clears longwords from `0xF000` through `0xF3FC` inclusive (256 longword stores, 1024 bytes), covering `0xFFFFF27C`.

Pointer-map reminder: +64 -> `0xFFFFF1B4` (20-byte record pool); +72 -> `0xFFFFF240` (separate target). Earlier references that conflate the two are superseded.
## Round 93 refinement — +68/+72 initializer count is zero

At `0x041F10–0x041F2E`, the initializer loads the halfword count from system-table+10, the +68 pointer into R3, and the +72 pointer into R4. The loop would clear a word at each +68 entry and a longword at each +72 entry, advancing by 2 and 4 bytes respectively. However, the static system-table halfword at +10 (`0x0004077A`) is `0`, so the `CMP/HS` at `0x041F1C` branches directly to `0x041F30`; neither target is written by this loop in the current image.

Therefore +72 -> `0xFFFFF240` is a valid pointer slot but is not an active initialized array in this static configuration. It is still covered by the separate broad RAM clear `0x040192` (`0xF000–0xF3FC`). The +76 loop at `0x041F30` instead uses the count at system-table+12 and pointer +76; that count is 1 in the static table.

Correction: the earlier bullet that assigned the +72 target a count at +12 was wrong. +68 and +72 share the +10 count; +76 uses +12.
## Round 94 — +72 target is a guarded per-index mask table, not an active selector table in the current descriptor

Code references to system-table+72 (`0xFFFFF240`) occur at `0x040F82`, `0x041198`, and `0x04178C` in this chunk. Each computes `(index-1)*4` and accesses a longword:

- `0x040F82`: `AND R5` with the selected longword and writes it back (mask-clear/update operation).
- `0x041198`: `OR R5` into the selected longword and writes it back (mask-set/update operation).
- `0x04178C`: reads the selected longword and tests it against R6 (mask test).

The same functions also index system-table+68 (`0xFFFFF288`) using `(index-1)*2` and access a word, suggesting a paired per-index word table and longword mask table. Exact semantics of the +68 word remain unknown.

Crucially, these accesses are behind validator `0x0419E4`. That helper accepts only `1 <= R1 <= word[R13+10]`; it returns error value `0xF7CC` for zero/negative input or an input greater than the +10 count. The current system-table image at `0x0004077A` has +10 = 0. Thus, when R13 is the established system-table base `0x00040770`, no positive index can pass this validator, and these +68/+72 access blocks are unreachable through the observed callers in the current configuration.

The paired initialization loop at `0x041F10–0x041F2E` uses the same +10 count and is likewise skipped when +10=0. The broad RAM clear `0x040192` still covers `0xFFFFF240` and `0xFFFFF288`.

Across the available `0x040000–0x07FFFF` listing chunks, the only direct `MOV.W R0,@(10,R13)` match outside this block is `0x072A7A`; there R13 is set to a stack-local pointer (`R15+20`) at `0x072A3E`, not the known system-table base. No direct write to system-table+10 was identified in this scan. Computed/aliased writes remain possible.

Interpretation: +72 is a code-referenced per-index longword mask table whose access is disabled by the current +10 count, unless some unlocated runtime path changes the descriptor count or supplies a different R13 base. Do not describe it as an active selector bitmap or assign its bit meanings yet.