# Round 84 — context byte +8/+9/+10 access inventory

Date: 2026-12-13

## Scope and scan limits

Inventory direct accesses to context offsets +8/+9/+10 in the 0x040000–0x043FFF listing, and distinguish the three bytes by their observed call-flow roles. A broader scan of all 16 chunks from 0x040000–0x07FFFF found similar R12-relative +8/+10 instructions in other regions, but no literal 0xFFFFF170 reference outside the 0x040000–0x043FFF chunk. Those other R12 accesses are not attributed to this VBR context without pointer provenance.

Source: private-data repository, branch data/split-rom-dump-0x4000, file ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt, blob SHA-1 7c5a4f43c8a279cf7466f9462821438d64b96034.

## 1. Context+10 = 0xFFFFF17A

Direct reads in the chunk:
- 0x040AAA and 0x040B52: entry paths A/B test whether +10 equals 1; if so, they call the shared callback at system-table+100 with R1=1.
- 0x041D5E: common return dispatcher tests +10; zero takes direct register restore/RTE, one takes the callback/continuation path.
- 0x041E30: initialization/continuation path tests +10; if one, calls the shared callback at system-table+100 with R1=4.
- 0x0421C8: another return path tests +10; if one, calls the same callback slot with R1=2.

Direct writes:
- 0x041E88 writes 1 to +10 after the 36-byte object allocation/link setup in 0x041E50–0x041E88.
- 0x041EA4 clears +10 to 0 in the initialization/reset routine 0x041E94.

Established role: +10 is a mode/state byte that selects callback/continuation behavior in multiple return paths. The exact semantic name and full lifecycle of the allocated object are not established.

## 2. Context+9 = 0xFFFFF179

Direct reads:
- 0x040ADC and 0x040B5E: entry paths A/B test +9 before saving R15 to record+12.
- 0x041452: exception/entry path checks +9 and returns directly if nonzero.

Direct writes in this chunk:
- Set to 1: 0x040AEC, 0x040B6A, 0x040CBC, 0x040E9A, 0x0414BA, and initialization at 0x041EA8.
- Clear to 0: 0x041D5A (common dispatcher), 0x040D24, and 0x042210.

Observed pattern: several entry paths set +9 before entering 0x041D24, and the dispatcher clears it at 0x041D5A. The entry paths A/B use +9 as a gate to avoid repeating the same record+12 save sequence when it is already nonzero. However, other routines also set/clear it, so calling it solely an interrupt-reentry flag would exceed current evidence. Keep the neutral label “context+9 entry/dispatch state byte” pending a complete call graph.

## 3. Context+8 = 0xFFFFF178

Direct reads:
- 0x041462: entry path C checks +8 and returns if nonzero.
- 0x041D28: dispatcher checks +8; nonzero means pending work is consumed and the byte is cleared at 0x041D30.
- 0x041E22: continuation path checks +8; value 1 branches to the reset/alternate path at 0x041DB8.
- 0x042070: helper checks +8 before deciding whether to set/update it.
- 0x04221E: wait loop polls +8 until it becomes nonzero.

Direct writes:
- Set to 1: 0x041C46 and 0x04207E.
- Clear to 0: 0x041D30, 0x041DBA, 0x041EA2, and 0x04220E.

Established role: +8 is a pending-work/dispatch gate in the common dispatcher and related helper paths. Its exact payload semantics and all producers remain under investigation.

## 4. Keep the bytes distinct

| Context offset | Absolute address | Evidence-based label |
|---:|---:|---|
| +8 | 0xFFFFF178 | pending-work/dispatch gate |
| +9 | 0xFFFFF179 | entry/dispatch state byte; exact semantics unresolved |
| +10 | 0xFFFFF17A | callback/continuation mode selector |

These are separate byte accesses with distinct writers and readers. Do not merge them into one generic interrupt flag.

## 5. Wider scan caveat

The 16-chunk scan over 0x040000–0x07FFFF found R12-relative +8/+10 accesses in chunks 0x054000–0x057FFF, 0x058000–0x05BFFF, 0x05C000–0x05FFFF, 0x064000–0x067FFF, 0x068000–0x06BFFF, 0x06C000–0x06FFFF, 0x074000–0x077FFF, 0x078000–0x07BFFF, and 0x07C000–0x07FFFF. These may be other stack/context structures. The scan found no literal 0xFFFFF170 reference in those chunks, so they are not treated as accesses to this specific context.

## Next

1. Trace all call paths into 0x041D24 and identify which routines set context+9 before dispatch.
2. Trace the producers of context+8 at 0x041C46 and 0x04207E, including the callers and conditions.
3. Identify the object allocated by 0x041E50 and determine why its successful setup sets context+10.
4. Correlate context+8 pending work with the default handler's status-word and R4 conditions at 0x0418A0.