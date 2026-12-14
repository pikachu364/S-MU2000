# Round 90 — secondary queue ownership, node +16 quantity, and queue transitions

Date: 2026-12-14

Source: `pikachu364/S-MU2000-private-data`, branch `data/split-rom-dump-0x4000`, listing `ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt`, blob SHA `7c5a4f43c8a279cf7466f9462821438d64b96034`.

## Confirmed

### System-table +88 descriptor address and initialization boundary

- System-table base is `0x00040770`; the longword at `0x000407C8` (+88) is represented by ROM words `FFFF F27C`, yielding pointer `0xFFFFF27C`. This is a statically supplied system-table pointer, not a runtime pointer assignment observed in this chunk.
- The common initializer `0x041E94` is called from `0x040C84`. Its R12 argument is loaded from system-table+52 = `0xFFFFF170`; it initializes that context, clears bitmap `0xFFFFF17C`, selector map `0xFFFFF19C`, and the record array `0xFFFFF240`.
- The `0x041E94` instruction range `0x041E94–0x041F30` does not clear or otherwise write the separate descriptor at `0xFFFFF27C`. In particular, the observed initializer clears node link fields and node+16, but not the +88 descriptor's head/tail.
- Therefore, the descriptor pointer's owner is identified as the static system table, but the initialization/zeroing owner of the descriptor's runtime header remains unresolved. Do not infer that its header is initialized by `0x041E94`.

### +88 descriptor layout and observed fields

- `0x041C64`, `0x0420B8`, and the associated insertion code load the descriptor through system-table+88.
- Descriptor word+0 is the head record index; word+2 is the tail record index. The insertion helper `0x042124` uses these header fields when its predecessor/successor is zero and otherwise resolves the neighboring record through system-table+64 (record base `0xFFFFF240`).
- Descriptor longword+4 is incremented at `0x0415C0–0x0415C4`.
- Descriptor word+8 is read, added to R9, masked with `0x7FFF`, and stored at `0x0415CA–0x0415D2`. The exact high-level meaning of these two aggregate fields is not yet established; record them as counter-like +4 and 15-bit accumulator-like +8, not as named application counters.
- The list uses the same record link pair node+0/node+2 as the selector lists. This is consistent with exclusive list membership / migration, not simultaneous membership.

### Node +16 is a quantity field, not a demonstrated reference count

- Constructor/common initialization clears node+16 at `0x041EFA`.
- A node setup path stores an incoming R5 quantity into node+16 at `0x040E1C`; other update paths also write this field (including `0x0417F4`, `0x041880`, and `0x0420D6`). The exact value source differs by caller.
- The strongest semantic evidence is the ordered-insertion routine `0x0420B8`:
  - Its R3 input is copied to R7 at `0x0420C4`.
  - If the +88 queue is empty, it inserts the supplied node through `0x042124`; the BSR delay slot at `0x0420D6` stores the supplied amount R7 into node+16.
  - If the queue is nonempty, it walks records from the head, comparing each node+16 against the remaining R7. When a node's +16 is smaller, it subtracts that interval from R7 and advances the insertion predecessor without modifying that node. When a node's +16 is sufficient, it subtracts R7 from that node+16, then inserts the new node with the remaining R7 value (`0x0420F6–0x042102`, followed by `0x0420D4–0x042100`).
  - Thus the routine positions a new record by traversing cumulative node+16 intervals and splitting the interval at the insertion point. This is characteristic of a delta-encoded ordered queue.
- Caller `0x041904` invokes `0x0420B8` with R1=record index, R2=node pointer, and R3=R4 (the caller's amount argument).
- Together with the head-node decrement at `0x041652–0x04165A`, this is strong evidence that node+16 is a countdown/interval quantity rather than a reference count. A timer/scheduler interpretation is plausible, but the exact unit and full queue insertion semantics remain unknown.
- `0x041652–0x04165A` decrements node+16 by one and tests for zero. On the observed zero path, `0x04165E` calls `0x041C64` to unlink the record; after unlink, the caller may insert the node into the selector list if status mask `0x8040` remains set.
- `0x041C64` contains a conditional branch that can add a nonzero node+16 value to the next record's +16 before unlinking (`0x041CB2–0x041CB8`). However, the only direct callsite found in this chunk invokes it after the caller has observed node+16 == 0. Thus the transfer branch is present in the helper but is not exercised by the known callsite's zero-triggered path; its intended alternate entry/use remains unresolved.

## Strong inference

- The +88 structure is likely a countdown/interval queue. Its +0/+2 words anchor the record list; node+16 is decremented on the queue-head processing path and participates in interval subtraction/insertion. A delta-encoded timer queue is a plausible model, but full multi-node delta insertion is not yet proven because `0x0420B8` does not visibly advance through next links in the examined loop.
- The +88 queue and selector lists share node link fields. A record that leaves the +88 queue can subsequently enter a selector list, supporting a move-between-list-contexts model.
- Since `0x041E94` does not initialize +88, the queue header must be initialized by another path (for example broader RAM startup clearing or another setup routine), or be guaranteed zero by an external initialization contract. Neither possibility is proven by this chunk.

## Unresolved

1. Find the actual initialization/zeroing path for `0xFFFFF27C` head/tail and determine whether it is global RAM clearing or a dedicated queue initializer.
2. Audit all writers/callers of node+16 across the full ROM, especially the `0x0417F4` / `0x041880` update paths and the input interval source passed through `0x041904`.
3. Determine the semantic unit of the countdown interval (timer ticks, elapsed-time quanta, or another scheduling unit) from upstream callers and the routine that decrements it.
4. Resolve why `0x041C64` includes a nonzero-quantity transfer branch although the only direct callsite observed here calls it after zero.
5. Audit every insertion/removal path for +88 and selector lists to confirm link and bitmap invariants under all states.

## Corrections / cautions

- The +88 pointer is statically supplied by system-table+88; do not say its runtime header is initialized by the same common initializer that clears the selector map.
- Node+16 should be called a countdown/interval quantity, consistent with a delta queue, not a reference count. Keep the exact unit unconfirmed.
- The helper's conditional +16 transfer code must be distinguished from the currently observed callsite condition (node+16 already zero).
- Descriptor +4/+8 high-level meanings remain unnamed pending upstream dataflow.



## Round 91 correction — insertion traversal is not yet proven

A subsequent control-flow audit of `0x0420B8` found that the previous wording "walks records from the head" / "advances the insertion predecessor" overstated what is directly visible. On the branch where head+16 is smaller than the requested interval, the routine subtracts the head value from R7 and sets R3/R4 to the head index/pointer, then checks status bit `0x0200`. Its retry targets reload the descriptor head; no explicit load of the current node's next link occurs in this loop. The delta-queue model remains plausible from the head decrement and interval arithmetic, but standard multi-node delta-list insertion is unproven. See [44-round91-delta-insertion-control-flow-audit.md](44-round91-delta-insertion-control-flow-audit.md).
