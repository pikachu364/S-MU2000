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


### Round 89 addendum 2 — byte+11 initialization, guarded clear, and shared helper lifecycle

- Constructor loop 0x041A5C–0x041AE4 walks the source table pointed to by system-table+28, using the count at system-table+8. For each source entry it allocates/initializes a 20-byte node object and copies source entry word+2 at 0x041AE0 into both object byte+10 and byte+11 at 0x041AE2/0x041AE4. The source value's own writer and domain are still not established.
- The common initializer 0x041E94 clears node byte+11 to zero at 0x041EAC and clears each 20-byte node record's byte+10/+11 at 0x041EF6/0x041EF8. These are confirmed zero-initialization paths, not evidence that zero is a valid selector.
- Additional writers in this chunk include 0x040D20 (stores R4 into context/node +11 when the selected slot path is taken), 0x040E96 (stores zero), and the two 0x040F paths (stores the selected R5 at +11). Therefore +11 is not exclusively populated by the constructor's source word+2.
- The 0x040F update order is significant: if object status word+8 has bit 0x0010, it calls clear helper 0x041BD0 at 0x040F28 while the old +11 is still present; it then stores the new R5 at 0x040F2E and calls set helper 0x042010 at 0x040F34. If bit 0x0010 is clear, it only stores +11 at 0x040F3E and does not update the bitmap/map in that branch.
- The six 0x041BD0 callsites in this chunk are 0x040E06, 0x040F24, 0x041518, 0x0417DE, 0x04186A, and 0x0418EC. Each caller tests node status word+8 bit 0x0010 before calling the helper. The helper itself has no initial zero/range guard: it reads byte[R2+11], subtracts one for the map entry address, and uses the index for bitmap clearing. Thus the caller-side status gate is material to the zero-index question.
- The six 0x042010 callsites remain 0x040F30, 0x0410C2, 0x041222, 0x0412B0, 0x041358, and 0x04167A. In the latter five update paths, the status bit 0x0010 is ORed into object word+8 immediately before the helper call; those call paths also check a separate status mask (usually 0x8040, one path 0x8000). This suggests the bit marks participation in the shared map/bitmap lifecycle, but does not by itself prove the index is in 1..6.
- Helper 0x042010 also has no explicit initial range check for byte+11. It computes map address 4*(index-1), then either updates the bitmap and map entry or takes the alternate map/record transfer path. Consequently, the invariant required for safe use is stronger than the validator's inclusive 0..count range: every call that reaches either helper must have a valid nonzero map index.

### Current interpretation and unresolved points

- Confirmed: byte+11 is initialized to zero in several object/setup paths; the shared clear helper is gated by status bit 0x0010 at all six observed callsites; the 0x040F replacement path clears using the old index before writing and setting the new one.
- Not yet proven: whether the status-bit invariant guarantees byte+11 is nonzero and within 1..6 whenever either shared helper is called; whether source table word+2 is constrained; whether every object teardown clears the bitmap bit before the object becomes unreachable; and whether bitmap bits outside the six map entries can be produced.
- Next trace: identify writers/population of the source table at system-table+28, audit the exact flag-0x0010 set/clear lifecycle for each node state, and follow object removal/destruction paths through all 0x041BD0 callers.


### Round 89 addendum 3 — constructor source table resolved

- The system-table base is 0x00040770 in the analyzed paths. Its +8 halfword at 0x00040778 is 7; its +28 longword at 0x0004078C is 0x0004061C.
- Constructor 0x041AB0–0x041AE4 reads that count and source pointer, iterating seven 8-byte source entries at 0x0004061C + 8*n. For each entry, word+0 selects the target object/record, while word+2 is copied into the new object's byte+10 and byte+11.
- The seven source entries have word+0 values 1,2,3,4,5,6,7 and word+2 values **4,2,3,5,4,4,6**. Every copied byte+11 value is therefore in the selector-map's 1..6 range. This closes the constructor-source uncertainty for this static table.
- This does not close the complete runtime invariant: 0x040D20 and 0x040F2E/0x040F3E are separate writers. The 0x040F path validates R5 against system-table+6 (allowing 0..6), then substitutes object byte+10 when R5==0; for nodes produced by the constructor above, that fallback is one of 2,3,4,5,6. Need verify that all objects reaching this path originate from the same constructor/source table and that byte+10 is not independently changed to zero/out-of-range.
- The table is static data in the current ROM listing; no writer to 0x0004061C has been identified in this chunk. Treat its listed values as ROM-initialized data, not as runtime-observed state.


### Round 89 addendum 4 — distinguish context+11 from node+11

- **Correction to addendum 2 wording:** stores at 0x040D20 and 0x040E96 are R12+11 writes on the context/setup path, not evidence of writes to the 20-byte node object's byte+11. They must not be included in the node-index writer inventory. The context structure is separately initialized at 0x041EAC (context+11=0).
- Confirmed node-object byte+11 writers in this chunk are: constructor copy at 0x041AE4; per-node initialization at 0x041EF8; and update stores at 0x040F2E/0x040F3E. The 0x040F paths target the selected node object in R8. Constructor values are from the static source table at 0x4061C and are all 1..6.
- The context+11 field and node-object+11 field are distinct even though the same displacement is used. Do not use context+11 initialization or writes to infer node-index values.


### Round 89 addendum 5 — close the node +10 fallback domain; clarify helper cleanup semantics

- The system-table +52 longword is the context base 0xFFFFF170 (not the selector map); +56 is bitmap base 0xFFFFF17C; +60 is selector-map base 0xFFFFF19C. At 0x040C64, R12 is loaded from +52, so stores 0x040D20 and 0x040E96 to @(11,R12) are **context+11** writes. The earlier distinction is now grounded by the actual pointer values.
- In the node-object array, the only byte+10 writes found in this 0x4000-byte listing are constructor copy 0x041AE2 and zero initialization 0x041EF6. The latter is initialization before the constructor populates the node. No normal runtime update writer to node byte+10 was found.
- Node-object byte+11 writes found are constructor copy 0x041AE4, zero initialization 0x041EF8, and 0x040F2E/0x040F3E. The two 0x040F stores target node pointer R8. Thus, after construction, the only identified runtime writer to node byte+11 is the 0x040F update path.
- 0x040F validates R5 through 0x041944 against system-table+6 (upper bound 6, inclusive lower bound 0). If R5 is nonzero, the validated value is 1..6. If R5 is zero, it substitutes node byte+10 at 0x040F1A/0x040F1C. Constructor node byte+10 values are 4,2,3,5,4,4,6; all are 1..6. Therefore, for the seven constructor-created nodes, both branches feeding node byte+11 preserve the 1..6 domain.
- Combined with the writer inventory, the node byte+11 domain is now strongly supported as 1..6 for the seven-node pool, assuming all helper callsites operate on that pool (their surrounding code indexes the same record array at system-table+64 (`0xFFFFF1B4`) with 20-byte stride). No independent dynamic allocator or alternate node pool was found in this chunk.
- Clear helper 0x041BD0 is not a simple unconditional bit clear. It first updates associated record/map words and clears node word+0; it clears the bitmap bit only when selector-map entry word+0 is zero (test at 0x041C20–0x041C24). Thus bitmap membership is retained while the selector-map entry still has a nonzero primary record. Set helper 0x042010 similarly sets the bitmap bit only in its map-entry word+2==0 branch; otherwise it links/updates the associated record slots.
- All six observed 0x041BD0 callsites remain gated by node word+8 bit 0x0010: 0x040E06, 0x040F24, 0x041518, 0x0417DE, 0x04186A, 0x0418EC. In the 0x040F replacement path, the clear is explicitly performed using the old byte+11 before the new byte+11 is stored and passed to 0x042010.
- **Revised conclusion:** the 1..6 index invariant is supported for the static seven-node pool and the identified 0x040F update path. It is no longer an open question for those paths. Remaining lifecycle question is not whether the clear helper is called unconditionally, but whether every selector-record unlink/teardown path invokes the helper when needed and whether a nonzero map primary record correctly keeps the shared bitmap bit alive until the last reference is removed.


### Round 89 addendum 6 — selector map is a doubly linked list; bitmap marks non-empty selectors

- The word pair at selector-map entry `4*(selector-1)` is the list head/tail pair. This follows directly from the paired set/unlink algorithms, not merely from naming assumptions.
- Set helper 0x042010:
  - Reads selector-map entry word+2 as the current tail.
  - If tail is zero, sets the selector's bitmap bit, clears node link pair (+0/+2), and writes the new record index R1 to both map entry word+0 and word+2 (single-element list).
  - If tail is nonzero, stores the old tail in node word+2 (previous link), writes the new record index to map entry word+2 (new tail), writes the new index into old-tail record word+0 (next link), and clears node word+0.
  - Thus node word+0 is the next link and node word+2 is the previous link; selector-map word+0 is head and word+2 is tail.
- Clear helper 0x041BD0:
  - Uses node word+2 to locate the previous record, or the map entry itself when previous is zero (head removal).
  - Uses node word+0 to locate the next record when nonzero (tail/interior removal).
  - Writes node word+0 into previous.next/map.head and node word+2 into next.prev/map.tail, then clears the node's link pair.
  - Tests map entry word+0 after unlink; only if head is now zero does it clear the corresponding bitmap bit. Therefore bitmap bit means **the selector's linked list is non-empty**, not simply that a node once used the selector.
- This explains the conditional bitmap operations: 0x042010 sets the bit only when map tail word+2 is zero (first insertion); 0x041BD0 clears it only when map head word+0 is zero (last removal). Intermediate insertions/removals preserve the bit.
- The selector-map array is initialized to zero in 0x041ECA–0x041ED8 (system-table+6 entries, four bytes each). Node link pairs are initialized to zero in 0x041EEC–0x041EF8. These initial states match empty lists and unlinked nodes.
- All six observed calls to 0x041BD0 are guarded by node word+8 bit 0x0010, while the known 0x042010 paths set that bit before insertion. This is consistent with bit 0x0010 marking that the node is currently linked into the selector list.
- **Revised lifecycle conclusion:** the helpers implement insertion/removal on per-selector doubly linked lists and maintain a bitmap of non-empty lists. Stale bitmap bits should not persist after the last node is unlinked, provided all list removals use 0x041BD0. Remaining audit is to verify each node lifecycle path sets/clears the 0x0010 membership flag in lockstep and does not bypass unlink on destruction/reinitialization.


### Round 89 addendum 7 — membership-flag sequencing and second list header

- Refine the insertion/flag sequencing: set-helper callsites are 0x040F30, 0x0410C2, 0x041222, 0x0412B0, 0x041358, and 0x04167A. In 0x0410C2, 0x041222, 0x0412B0, and 0x04167A, node word+8 bit 0x0010 is written before the helper call. In 0x041358, the bit is ORed into local R9 before the call but the updated status word is stored to node+8 at 0x041362 after the call. This path is inside the SR-protected region established at 0x04130E and restored at 0x041366, so the helper and status store occur in one protected transition.
- The 0x040F30 replacement path differs: the node is already marked as a member (bit 0x0010 set); it unlinks from the old selector using 0x041BD0, writes the new byte+11, and immediately reinserts using 0x042010 without dropping the membership flag. This is a selector-to-selector move while remaining a member.
- Clear-helper callsites (0x040E06, 0x040F24, 0x041518, 0x0417DE, 0x04186A, 0x0418EC) all test bit 0x0010 first. In the non-replacement removal paths, the caller clears bit 0x0010 after 0x041BD0 (e.g. mask FFEF at 0x041520, 0x0417E8, 0x041874, and 0x0418FA/04191C paths). This is consistent with the bit being a list-membership flag.
- Additional structure: helper 0x041C64, called at 0x04165E, manipulates the same node link pair (+0/+2) and the same 20-byte record array at system-table+64 (`0xFFFFF1B4`), but uses the separate list/header pointer at system-table+88 (0xFFFFF27C), rather than the selector-map pointer at +60 (0xFFFFF19C). The caller then conditionally sets bit 0x0010 and calls selector insertion helper 0x042010 at 0x04167A. This looks like a transition between a separate queue/list and a selector list, but the exact semantic role of the +88 list is not yet established.
- Because the same node link pair is used with both header contexts, do not assume a node can simultaneously belong to both lists. Trace 0x041C64 and the +88 list lifecycle before concluding whether this is queue migration, reference-list transfer, or another state transition.


### Round 89 addendum 8 — identify the +88 list header as a queue descriptor

- System-table +88 (0x000407C8 longword) points to 0xFFFFF27C in the analyzed table image. This is a descriptor/header distinct from selector map +60 = 0xFFFFF19C.
- The +88 header's fields are used as follows in this chunk: +0 is the head link (0x041C72, 0x041C80/0x041C96); +2 is the tail link (0x041C9C/0x041CBA); +4 is a longword counter incremented at 0x0415C0–0x0415C4; +8 is a status/accumulator word read and updated at 0x0415CA–0x0415D2. This strongly identifies it as a queue/list descriptor, not a selector-map entry.
- 0x041C64 unlinks a record from this +88 list using node +0/+2 as next/previous links and updates the neighboring record/header links. In the branch where node+16 is nonzero and there is a next record, it adds the removed node's +16 value to the next record's +16 at 0x041CB2–0x041CB8 before unlinking. A second unlink path at 0x041CCC–0x041D08 performs link repair without that transfer. The precise semantics of +16 remain to be named.
- Caller 0x04165E invokes 0x041C64 only after decrementing node+16 at 0x041652–0x04165A and observing it reach zero. After unlinking, it clears status bits using mask FDDF; if bit 0x8040 remains set, it sets bit 0x0010 and calls selector-list insertion 0x042010 at 0x041674–0x041680. This is strong evidence for a lifecycle transition from the +88 queue to a selector-specific list when the record's +16 count reaches zero and the 0x8040 condition is satisfied.
- The same node link pair (+0 next, +2 previous) is reused for the +88 queue and selector-specific lists. A node therefore appears to move between list contexts rather than participate in both simultaneously. Treat this as a high-confidence structural inference; exact high-level meaning of the +88 queue and +16 count remains open.
- Initialization of the +88 header itself is not found in the 0x040000–0x043FFF chunk. The descriptor pointer is present in the system table, and the header is actively read/updated here, but its creator/initialization path may be outside this chunk.

## Round 93 correction — system-table +64 / +72 pointer distinction

A review against the actual system-table words at `0x040770–0x0407CA` confirms:

- system-table+64 (`0x000407B0`) -> `0xFFFFF1B4`, the 20-byte record array.
- system-table+72 (`0x000407B8`) -> `0xFFFFF240`, a distinct initialization-managed target. Do not call `0xFFFFF240` the +64 record base.
- The record constructor at `0x041AB0` and common initializer at `0x041E94` use +64 for 20-byte records. `0x041C64`, `0x042010`, and related record operations likewise resolve through that record base.

Round89's previous phrase that described `0xFFFFF240` as the node-record array at +64 was an offset-mapping error. The record pool remains `0xFFFFF1B4`; `0xFFFFF240` is a separate +72 target whose detailed semantics remain to be established.