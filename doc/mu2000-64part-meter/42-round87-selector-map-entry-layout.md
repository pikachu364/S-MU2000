# Round 87 — selector map at 0xFFFFF19C

Date: 2026-12-13

## Scope and source

Trace initialization and runtime access to the selector map referenced by system-table+60.

Source: private-data repository, branch data/split-rom-dump-0x4000, file ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt, blob SHA-1 7c5a4f43c8a279cf7466f9462821438d64b96034.

## 1. Pointer and entry count

System table base: R13=0x00040770.
- system-table+60 at 0x000407AC points to 0xFFFFF19C.
- system-table+6 is the entry count used by the initializer for this table.
- The selector table is therefore distinct from the record array at system-table+64 (0xFFFFF1B4).

Initialization at 0x041EC8–0x041EDA:
- R3 loads system-table+60.
- R2 receives word[system-table+6].
- Loop clears word[R3+0] and word[R3+2].
- R3 advances by 4 for each entry.

Thus the table has 4-byte entries consisting of two halfwords.

## 2. Runtime reader — dispatcher 0x041D3A–0x041D56

The common dispatcher:
1. Reads context+6 (0xFFFFF176) into R10.
2. Treats it as a one-based selector index, subtracts one, multiplies by four, and adds the result to the system-table+60 base.
3. Reads word[entry+0] at 0x041D42.
4. Treats that value as a one-based record index into system-table+64 (0xFFFFF1B4), using 20-byte stride.
5. Stores the selected record pointer at context+0.

Therefore selector-map word+0 is the direct mapping used by the common dispatcher to choose a record.

## 3. Runtime helper access — 0x041BD0 and 0x042010

Both helpers calculate the selector-map entry from byte[node+11] (one-based index) using a 4-byte stride.

Helper 0x041BD0:
- Reads word[entry+2] at 0x041BE4.
- Reads word[entry+0] at 0x041BFE and again at 0x041C14.
- Copies node selector values into selected record/descriptor fields and clears the node object's longword+0.
- Tests word[entry+0] at 0x041C20; if zero, it updates a bitmap-related byte field.
- May set context+8=1 and context+6=-1 depending on index/descriptor conditions.

Helper 0x042010:
- Reads word[entry+2] at 0x042022.
- If word+2 is zero, it sets a bitmap bit, clears node longword+0, and writes R1 into word[entry+0] at 0x042046.
- If word+2 is nonzero, it resolves the referenced record and copies selector state, then writes R1 into word[entry+2] at 0x042062.
- It may set context+8=1 and store node index R4 into context+6 at 0x04207E–0x042082.

These accesses establish that both halfwords are active runtime fields. Only word+0's dispatcher mapping role is directly established; the exact semantic names for word+2 and the state transitions require more caller analysis.

## 4. Important address/count distinction

Do not conflate:
- context+6 at 0xFFFFF176: selector index consumed by dispatcher;
- system-table+6 at 0x00040776: count of selector-map entries;
- system-table+60 at 0x000407AC: pointer to selector map at 0xFFFFF19C.

## 5. Confirmed versus unknown

Confirmed:
- 0xFFFFF19C is a 4-byte-entry selector map.
- Each entry has two halfwords at +0 and +2.
- Entry count comes from system-table+6.
- Dispatcher uses entry+0 to obtain a record index into 0xFFFFF1B4.
- Both helper 0x041BD0 and helper 0x042010 read/write the two halfwords.

Unknown:
- Product-level meaning of entry+2.
- Whether every entry's +0 always stores a valid one-based record index or can be zero/sentinel.
- Full sequence and conditions that populate the map after initialization.
- Whether all map indices and node indices share one domain.

## Next

1. Trace all callers of 0x041BD0 and 0x042010 to infer the state transitions of entry+0/+2.
2. Trace writers of the bitmap at 0xFFFFF17C and map their bit positions to selector indices.
3. Verify count system-table+6 and the map's maximum valid selector at runtime.
4. Correlate selector-map entries with the VBR default handler's R4 and node status checks.
