# Round 88 — pending bitmap producers and selector-domain discrepancy

Date: 2026-12-13

## Scope and source

Trace the bitset at 0xFFFFF17C, its set/clear producers, and the scanner that feeds context+6. Compare the resulting index domain with the initialized selector-map count.

Source: private-data repository, branch data/split-rom-dump-0x4000, file ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt, blob SHA-1 7c5a4f43c8a279cf7466f9462821438d64b96034.

## 1. Bitmap base and initialization

System-table+56 points to 0xFFFFF17C.
Initializer 0x041EAE–0x041EC0 clears eight longwords:
- [0xFFFFF17C+0] through [0xFFFFF17C+28], stride 4.
Thus the allocated/initialized bitmap span is 32 bytes (256 bits).

## 2. Set producer — helper 0x042010

At 0x042014–0x042022, helper reads node index from byte[R2+11] into R4, then calculates:
- byte offset = R4 >> 3;
- bit selector = R4 & 7;
- bitmap byte address = 0xFFFFF17C + byte offset.

At 0x042032–0x04203E, it selects a mask byte from the inline table at 0x04208A. The eight bytes are 80, 40, 20, 10, 08, 04, 02, 01 (MSB-first bit numbering), ORs the mask into the bitmap byte, and stores it.

This path is taken when selector-map entry word+2 is zero. It then clears node longword+0 and writes R1 into selector-map entry word+0 (0x042042–0x042046). Other path writes the selector into entry word+2.

## 3. Clear producer — helper 0x041BD0

At 0x041BD4–0x041BE2, helper also reads node index from byte[R2+11] and computes byte offset R4>>3 and bit selector R4&7.

At 0x041C26–0x041C3C it selects a mask byte from the inline table at 0x041C58. The bytes are 7F, BF, DF, EF, F7, FB, FD, FE, which are the bitwise complements of the set masks. It ANDs the current bitmap byte with this mask and writes it back, clearing the selected bit.

This clear path is gated by selector-map entry word+0 being zero at 0x041C20–0x041C24.

## 4. Bitmap scanner — 0x041DCE–0x041E2A

The scanner loads bitmap base from system-table+56 at 0x041DC6. It sets an upper bound 0xE0 (224) at 0x041DC8–0x041DCA and initializes R10=0 in the branch delay slot at 0x041DCE.

Loop:
- 0x041DD0 increments R10 by 32.
- 0x041DD2 compares the 224 bound against R10; the loop exits when R10 exceeds the bound.
- 0x041DD6 reads the next bitmap longword and 0x041DD8 tests for zero.
- On a nonzero longword, 0x041DDC–0x041E1C performs a bit-position search, adding 16/8/4/2/1 offsets to R10 as selected by the bit tests.
- 0x041E2A stores the computed R10 into context+6.
- If context+8 is already 1, the path avoids overwriting the selector and branches to reset/alternate handling.

With the 32-step loop and 224 bound, longwords at bitmap offsets 0,4,8,12,16,20,24 can be read (seven longwords); the eighth initialized longword at +28 is not reached by this loop as currently decoded.

## 5. Critical selector-domain discrepancy

The same chunk provides two apparently incompatible facts:

1. The dispatcher at 0x041D32 treats context+6 as a one-based index into system-table+60 (0xFFFFF19C), subtracts one, multiplies by four, and reads entry word+0.
2. Static system-table word+6 at 0x00040776 is 0x0006. Initializer 0x041EC4–0x041EDA uses this count to clear six 4-byte entries at 0xFFFFF19C.
3. The bitmap scanner's R10 computation appears to produce a much larger range than 1..6 (the loop's base advances in steps of 32, with up to five additional binary-search offsets), then stores that value directly in context+6.

Do not silently reconcile these facts. Potential explanations to investigate include:
- runtime modification of the count or selector-map pointer by code outside this scanned chunk;
- a different runtime value/base for R13 in the scanner/initializer/dispatcher;
- an unrecognized conversion or a misread of the scan bounds/bit-index arithmetic;
- the selector-map count at +6 being a separate concept from the bitmap index, despite the direct use of context+6 by dispatcher.

A direct-store scan in the current 0x040000–0x043FFF chunk did not find an obvious write to system-table+6 or system-table+60 pointer slot using R13-relative stores. This does not rule out indirect writes or other regions.

## 6. Confirmed versus unknown

Confirmed:
- 0xFFFFF17C is initialized as eight longwords.
- 0x042010 sets one bit based on node byte+11; 0x041BD0 clears the corresponding bit.
- The scanner reads the bitmap and stores its computed R10 in context+6.
- Dispatcher uses context+6 to index the +60 table, then maps to a record in +64.
- Static system-table+6 is 6, and the initializer clears six +60 entries.

Unknown:
- Exact mapping between node index, bitmap bit position, computed R10, and selector-map index.
- Whether system-table+6 or +60 pointer is modified at runtime outside the current chunk.
- Why the scanner loop bound is 224 while the initialized map count is 6.
- Whether the scanner's last initialized bitmap longword is intentionally unused.

## Next

1. Search all chunks for writes to the system table count field at 0x40776 and pointer slot at 0x407AC, including computed/indirect forms.
2. Verify R13 provenance at scanner, initializer, and dispatcher entry points.
3. Reconstruct the exact binary-search mapping for every set bit and compare with node byte+11 values at all helper callers.
4. Trace the six initialized selector-map entries and determine if the count is dynamically expanded.


## Round 88 follow-up — cross-chunk literal/store scan

- Re-scanned all 16 private listing chunks covering 0x040000–0x07FFFF for literals 0x00040770, 0x00040776, 0x000407AC, and 0xFFFFF19C. Matches occur only in 0x040000–0x043FFF, at the already mapped context/system-table load sites; no additional literal-based references were found in the other 15 chunks.
- Searched all 16 chunks for direct SH-2 stores matching MOV.W Rn,@(6,R13) or MOV.L Rn,@(60,R13). No matches were found.
- This weakens the possibility of a simple direct R13-relative update elsewhere in the scanned address range, but does not rule out writes through another base register, computed address, indirect callback, RAM initialization outside the scanned range, or a different runtime R13 value.
