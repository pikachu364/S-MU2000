# Round 91 — delta-queue insertion control-flow audit and node+16 writer inventory

Date: 2026-12-14

Source listing: `pikachu364/S-MU2000-private-data`, branch `data/split-rom-dump-0x4000`, `ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt`, blob SHA `7c5a4f43c8a279cf7466f9462821438d64b96034`.

## Main correction: do not overstate standard delta-list traversal

The structure and arithmetic are consistent with a countdown/interval queue and resemble a delta queue. However, the examined `0x0420B8` loop does not yet prove the canonical multi-node insertion algorithm.

### Exact visible control flow in 0x0420B8

- Entry R3 is saved and copied to R7 at `0x0420C4`; R3 is then cleared. R1 is the new record index and R2 its record pointer.
- It loads descriptor pointer system-table+88 and descriptor head word+0 (`0x0420C8–0x0420CE`).
- Empty-head path: calls `0x042124` with predecessor index R3=0; delay-slot `0x0420D6` stores the requested R7 value to new node+16.
- Nonempty path: R5 receives the head index; R6 is formed as the corresponding record pointer; current head node+16 is read at `0x0420F6`.
- If head+16 >= R7, it subtracts R7 from the head's +16 (`0x0420FC`), calls `0x042124` with R3 still zero to insert the new node at the head, and stores R7 to the new node+16 in the BSR delay slot (`0x042100), `0x0420D4–0x0420D6`).
- If head+16 < R7, it subtracts the head's +16 from R7 (`0x042102`) and sets R3=head index / R4=head record pointer (`0x042104–0x042106`). It then checks status bit `0x0200` in the new node and the current head node (`0x04210E–0x04211E`).
- The retry branch at `0x04211E` returns to `0x0420CC`, which reloads the descriptor's head word. The other retry at `0x04211C` returns to `0x0420C4`, restoring the original requested R3 value from the stack. In the examined loop, there is no explicit load of the current record's node+0 next-link field to advance to a successor.
- The insertion helper `0x042124` links a new record after the predecessor index passed in R3 (or at head when R3=0). It repairs predecessor/next links and descriptor head/tail, but does not itself adjust node+16 values.

### Consequence

- The following are directly supported: head+16 is compared with an input interval; the head field may be reduced by that interval; the new record receives the interval; the queue head countdown is decremented elsewhere and a zero-valued head is removed.
- A conventional delta queue would subtract each preceding node's interval while following next links, then split the interval at the insertion point. That exact traversal is not visible in the examined `0x0420B8` loop.
- Therefore call the structure a **countdown/interval queue with delta-queue-like arithmetic** for now. Do not assert a fully proven multi-node delta list until the `0x0200` status behavior, retry loop, and any external queue advancement mechanism are understood.

For comparison only, canonical delta-list references describe subtracting successive relative delays while walking the list and adjusting the successor's delta at insertion: Xinu/Operating System Design, section 13.8 ([PDF](https://willendless.github.io/assets/os_arm_doc/Operating%20System%20Design%20The%20Xinu%20Approach.pdf#page=264)); concise add/tick pseudocode ([lecture notes](https://sercankulcu.github.io/files/os/notes/Chapter_11_Input_Output_Lecture_Notes.html)). These are algorithmic references, not evidence about this firmware.

## node+16 writer/read inventory in this chunk

### Confirmed executable writes

- `0x040E1C`: word store from R5 to node candidate R10+16.
- `0x0417F4`: word store from R5 to node R10+16.
- `0x041880`: word store from R4 to node R10+16.
- `0x041656`: longword decrement of node R8+16 by one.
- `0x0420D6`: longword store of requested interval R7 to new node R2+16 (BSR delay slot).
- `0x042100`: longword store of adjusted head interval R0 to current head node R6+16 (BRA delay slot).
- `0x041CB8`: longword store of node R2+16 plus the next node R11+16 into next node+16, in one unlink branch.
- Zeroing/initialization paths include `0x0410AA`, `0x0411FE`, `0x04129C`, `0x041AFA`, `0x041EFA`, and `0x041CCA`.

### False positives excluded

Several text matches such as `0x040DAE`, `0x040DB2`, `0x04104A`, `0x04104E`, `0x040FB6`, and `0x040FD6` are PC-relative literal-pool words, not executable stores. Do not count them as additional writers.

### Width caution

Some setup paths write only a word at +16, while queue operations use longword accesses. The record initialization clears the full longword. The upper-half behavior and value range on the word-store paths should be verified before treating every writer as a full-width interval assignment.

This is a chunk-local inventory only; it does not establish that no additional writers exist elsewhere in ROM.

## Descriptor +4/+8 refinement

- The routine at `0x0415B8` loads the +88 descriptor. If the descriptor pointer is not `-1`, it increments descriptor longword+4 by one (`0x0415C0–0x0415C4`).
- It adds incoming R9 to descriptor word+8, masks the result with `0x7FFF`, and stores it (`0x0415CA–0x0415D2`).
- Thus +4 is an invocation/update counter-like field and +8 is an R9-accumulating 15-bit field. Their application-level meaning and R9's unit are unknown.
- The same routine then processes another table at system-table+92; do not conflate that table with the +88 descriptor.

## Next checks

1. Determine what node status bit `0x0200` means at `0x04210E–0x04211E`, and why the insertion routine retries from the descriptor head without a visible next-link traversal.
2. Trace all callers and writers of node+16 outside this 0x4000 chunk; correlate the word-store paths at `0x040E1C`, `0x0417F4`, and `0x041880` with their node/list states.
3. Identify the exact caller input R4 passed as R3 to `0x0420B8` at `0x041904`; establish its unit.
4. Find the initialization path for descriptor `0xFFFFF27C` head/tail. `0x041E94` and the context reset at `0x042204` do not initialize this separate descriptor in the examined code.
5. Establish the role of descriptor +4/+8 and the origin/unit of incoming R9 at `0x0415CA`.



## Round 91 addendum — bit 0x0200 at the only direct caller

- The only direct callsite to `0x0420B8` found in this chunk is `0x041904`. Immediately before the call, `0x0418FE–0x041902` ORs constant `0x0220` into node word+8 and stores it. Thus bit `0x0200` is set on the new node at this callsite.
- In `0x0420B8`, when head+16 < input R7, the routine reaches `0x04210E–0x042114` and tests new node word+8 against `0x0200`. With the status value prepared by the known caller, the branch to `0x0420D8` is expected to be taken, returning without the insertion helper. This means the known callsite's path does not demonstrate traversal past the head; it appears to accept only the empty-queue or input-interval-not-greater-than-head-interval cases.
- The following test of current-head word+8 bit `0x0200` at `0x042116–0x04211C` is reached only if the new-node test did not branch. Its meaning and possible alternate callers remain open.
- The only literal `0x0200` references in this chunk are the two tests at `0x042110`/`0x042118` and the constant at `0x042122`; no independent setter/clearer for that bit was found by this literal scan. The known caller's `0x0220` OR is the direct evidence that it is set on the new node before `0x0420B8`.
- This strengthens the caution: do not label `0x0420B8` a general-purpose multi-node delta insertion routine. It may be a conditional/head-only insertion path for this caller, with other cases handled elsewhere or by another mechanism.


## Lower-ROM literal-reference scan for +88 descriptor provenance

- Fetched all 16 listing chunks covering `0x000000–0x03FFFF` from private-data branch `data/split-rom-dump-0x4000` and searched for literal text forms `FFFFF27C`, `000407C8`, `000420B8`, and `00041C64`.
- No matches were found in those 16 chunks. This means no direct literal xref to the descriptor address, system-table+88 field address, or the two queue helpers was found in the scanned lower-ROM range.
- This is only a literal-text scan. It does not exclude register-relative addressing, computed pointers, encoded constants, data tables, indirect calls, RAM-resident code, or a broad RAM-zeroing routine whose range happens to include `0xFFFFF27C`.
- The descriptor header's initialization owner therefore remains unresolved. Do not interpret this negative scan as proof that no initialization occurs outside the examined code.

## Round 92 — word-store pointer identity and caller argument

- The three executable word stores to node+16 (`0x040E1C`, `0x0417F4`, `0x041880`) all use R10 as the current node pointer loaded from context+0; R9 is loaded from context+4 in the same setup blocks. Their values come from incoming R5, R5, and R4 respectively.
- The enclosing routines also use those parameters in indexed lookups through system-table+84, +68/+72, and +76. This makes it unsafe to label all three values as timer intervals without resolving the tables and upstream callers.
- These are word stores, while the +88 queue countdown/insertion accesses node+16 as a longword. The high-half invariant remains unresolved.
- At `0x0418A0`, helper `0x041A44` is called before the R4-dependent branches, but its argument mapping is unclear; R4==0 and R4==-1 then take distinct branches. Otherwise it is copied unchanged to R3 for `0x0420B8`. Its origin/unit is not yet known.
- Known `0x0420B8` caller sets node+8 mask `0x0220` first, so bit `0x0200` is set on this path. No semantic interpretation of that bit is established.