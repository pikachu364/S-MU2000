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
- +68 -> `0xFFFFF288`: initializes word entries; count from +10.
- +72 -> `0xFFFFF240`: initializes longword entries; count from +12.
- +76 -> `0xFFFFF258`: initializes paired word entries; count from +14.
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
