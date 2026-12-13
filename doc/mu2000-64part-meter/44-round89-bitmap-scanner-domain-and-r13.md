# Round 89 — bitmap scanner domain and R13 provenance


## Round 89 — bitmap scanner domain and R13 provenance (2026-12-13)

Source: `pikachu364/S-MU2000-private-data`, branch `data/split-rom-dump-0x4000`, listing `ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt`, blob SHA `7c5a4f43c8a279cf7466f9462821438d64b96034`.

### Confirmed
- **Round 88 correction:** the scanner reads all eight initialized bitmap longwords. At 0x041DCC it branches to 0x041DD6 with the delay-slot initialization R10=0; the first read is bitmap+0. After a zero longword, 0x041DDA branches to 0x041DD0, increments R10 by 32, and 0x041DD2 tests 0xE0 >= R10. Equality is accepted, so reads occur for R10=0,32,64,96,128,160,192,224 (bitmap offsets 0,4,...,28). It exits only after R10 becomes 256.
- The 0x041DDC–0x041E1C decision tree maps the most-significant set bit of each longword to an MSB-first bit index: 0x80000000 -> 0, 0x40000000 -> 1, ..., 0x00000001 -> 31. Combined with the 32-step longword base, scanner output spans 0..255 and corresponds to the same bit numbering used by the producer mask table.
- **R13 provenance is confirmed at the relevant setup paths:** 0x040C5C loads R13 from literal 0x00040770 before calling initializer 0x041E94 at 0x040C84. The same setup reloads R13=0x00040770 at 0x040CAE before dispatch to 0x041D24. Other observed dispatcher entry paths also load 0x00040770 into R13 (including 0x040AA6, 0x040B4E/0x040BB4, 0x0414B4, 0x0415B2/0x04161C, and 0x042204/0x042224).
- The scanner output is not an independently invented selector encoding: producers 0x041BD0 and 0x042010 read node byte+11 as R4, use R4>>3 and R4&7 to set/clear the bitmap, and address selector-map entries with 4*(R4-1). Thus byte+11 is used both as the bitmap's one-based bit number and as the selector-map's one-based entry number.
- Dispatcher 0x041D32 then uses context+6 as one-based selector-map index (subtracts one, multiplies by four), confirming the intended domain is shared across producer, bitmap scanner, and dispatcher.

### Correction to prior conclusion
- Round 88's claim that only seven longwords are reachable was incorrect; the CMP/HS equality case allows the eighth longword at +28. The corrected scan covers 256 bits.
- The earlier claim that scanner's arithmetic itself necessarily conflicts with the six-entry map was too strong. The scanner has a theoretical output range 0..255, but the set producers only set bits corresponding to values actually present in node byte+11. If those values are constrained to 1..6, the six-entry map is consistent. That input-domain constraint is not yet proven.

### Still unresolved
- Prove the runtime domain of node byte+11 (especially the writer at 0x040F2E, which stores R5 to object+11, and the other object constructors/updates). Need establish whether valid values are exactly 1..6 and whether 0 or values above 6 can reach the shared helpers.
- Check whether the bitmap can retain stale bits outside the six valid selector indices, and whether the clear paths guarantee cleanup before dispatch.
- Do not infer that the six-entry count is a bitmap bound: it is specifically the selector-map entry count at system-table+6.

### Next
1. Trace all writers and constructors of node byte+11, starting with 0x040F2E and its R5 source, then all 0x042010 callsites.
2. Establish caller-side bounds for values passed to 0x041BD0/0x042010 and check the -1/0 sentinel cases.
3. Compare bitmap set/clear lifecycle against dispatcher scan timing to rule out stale out-of-domain bits.


### Round 89 addendum — node byte+11 validation path

- 0x040EC8–0x040EDE validates R4 via 0x041984 and R5 via 0x041944 before resolving the node record. 0x041944 rejects negative R1 and values greater than system-table+6; it accepts the inclusive range 0..count. Thus it does **not** by itself prove a 1..6 domain.
- In 0x040F14–0x040F1C, R5=0 is replaced with byte[object+10]. At 0x040F2E (or the no-helper branch 0x040F3E), R5 is stored to object+11. The helper call 0x042010 at 0x040F34 is only taken when object status word+8 has bit 0x0010 set; otherwise the field is written without this bitmap/map update.
- Constructor/clone loop 0x041AB8–0x041AE4 copies source entry word+2 into both object byte+10 and byte+11. This is another concrete producer of the node index field and must be traced back to its source entry population.
- The six observed 0x042010 callsites are 0x040F30, 0x0410C2, 0x041222, 0x0412B0, 0x041358, and 0x04167A. They all pass the node object in R2; the helper itself uses byte[R2+11] as the index.
- Therefore the domain mismatch is narrowed: scanner arithmetic and helper arithmetic are consistent, but static bounds validation allows zero and the copied word+2 source is not yet proven to be 1..6. The remaining question is whether only nonzero 1..6 values can reach set/clear helpers, and whether stale bits can survive object lifecycle transitions.
