# Round 86 — context+6 dispatch selector/index

Date: 2026-12-13

## Scope and source

Trace all direct context+6 accesses in the 0x040000–0x043FFF chunk and determine how the common dispatcher uses the field.

Source: private-data repository, branch data/split-rom-dump-0x4000, file ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt, blob SHA-1 7c5a4f43c8a279cf7466f9462821438d64b96034.

## 1. Dispatcher consumer — 0x041D32–0x041D56

The common dispatcher reads word[context+6] at 0x041D32:
- If the value is 0xFFFF (-1), it branches to 0x041DBC and follows no-selector/reset handling.
- Otherwise it treats the value as a one-based index into the table pointed to by system-table+60 (0xFFFFF19C):
  - subtract one and multiply by 4 at 0x041D3C–0x041D40;
  - read the selected word at 0x041D42;
  - store that mapped value into context+4 at 0x041D46.
- It then treats the mapped word as a one-based record index into the 20-byte record array pointed to by system-table+64 (0xFFFFF1B4):
  - calculate 20-byte stride at 0x041D48–0x041D54;
  - install selected record pointer in context+0 at 0x041D56;
  - load record+12 into R15 at 0x041D5C.

This is direct evidence that context+6 participates in selecting a dispatch-table entry, which maps to a record index.

## 2. Writers and reset paths

Direct context+6 accesses found in the chunk:

| Address | Operation | Evidence/role |
|---:|---|---|
| 0x041C3E | read | helper 0x041BD0 compares node index R4 with context+6 |
| 0x041C50 | write 0xFFFF | helper 0x041BD0 sets sentinel when selected descriptor word+0 is zero |
| 0x041D32 | read | dispatcher selector input |
| 0x041DC2 | write 0xFFFF | reset after no-selector/dispatch handling |
| 0x041E2A | write R10 | stores computed pending-vector bit index |
| 0x041E9E | write 0xFFFF | initialization in 0x041E94 |
| 0x04206A | read | helper 0x042010 compares node index against current selector/limit |
| 0x042076 | read | helper checks whether current selector is -1 |
| 0x042082 | write R4 | helper 0x042010 stores current node index |
| 0x042216 | write 0xFFFF | reset routine at 0x042204 |

## 3. Computed index source — 0x041DCE–0x041E2A

The routine scans a sequence of longwords loaded from system-table+56 (0xFFFFF17C) at 0x041DC6 onward. It searches for a nonzero bit and progressively narrows its position, accumulating a bit index in R10. The computed index is written to context+6 at 0x041E2A.

If context+8 is already 1 at 0x041E22–0x041E26, it branches to the reset/alternate path rather than overwriting the selector. Otherwise it writes R10 to context+6. If the resulting value is -1, it follows the no-selector route; otherwise it continues into the dispatcher table lookup at 0x041D3A.

This links context+6 to a bit-position derived from the pending-vector bitmap at 0xFFFFF17C.

## 4. Interpretation

Confirmed:
- context+6 is consumed as an index into system-table+60, not directly as a record index.
- system-table+60 maps that selector to a record index, which is then used with the 20-byte record array at system-table+64.
- -1 is a no-selector sentinel.
- one producer derives the selector from a bit position in the 0xFFFFF17C bitmap.
- another producer (0x042010) can store a node index from byte[R2+11] into context+6.

Best current label: **dispatch selector/index with -1 sentinel**.

Still unknown:
- Whether the pending-vector bit index and node index are always in the same domain.
- Exact meaning of system-table+60 entries and whether they are one-based in every call path.
- Full set of writers outside the scanned 0x040000–0x043FFF chunk.

## 5. Next

1. Trace initialization and producers of the bitmap at 0xFFFFF17C (system-table+56).
2. Determine how system-table+60 entries are populated and what their values represent.
3. Compare context+6 values written by 0x041E2A and 0x042082.
4. Correlate the mapped record index with the default handler's R4 input and node status conditions.
