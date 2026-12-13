# Round 83 — compare the three record+12 save paths

Date: 2026-12-13

## Scope and source

Compare the entry conditions around the three confirmed writers to record+12 and separate shared behavior from path-specific behavior.

Source: private-data repository, branch data/split-rom-dump-0x4000, file ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt, blob SHA-1 7c5a4f43c8a279cf7466f9462821438d64b96034.

## 1. Shared context and record relationship

All three paths use context base 0xFFFFF170 (R12):
- system-table+52 at 0x407A4 supplies the context pointer in the 0x040A/0x040B paths;
- 0x0414B6 loads literal 0xFFFFF170 into R12.

The selected record pointer is read from long[context+0] immediately before saving. The store at record+12 is therefore through the active record pointer, not through a fixed absolute address.

All three paths converge on the common dispatcher 0x041D24 after saving, and the dispatcher later selects/installs the record pointer in context+0 and reads record+12 into R15 at 0x041D5C.

## 2. Path A — 0x040A70 entry, writer 0x040AE8

Relevant checks:
- 0x040AAA reads context+10. If it equals 1, control calls the common callback at system-table+100 with R1=1, then resumes the path at 0x040AB0. This is not the record+12 save branch.
- Otherwise, 0x040AB0–0x040AB4 tests the saved status value in R14 against mask 0xF0. If those bits are clear, it checks context+9 at 0x040ADC–0x040AE0.
- If context+9 is zero, 0x040AE6 loads long[context+0] and 0x040AE8 stores R15 at record+12. Then 0x040AEC sets context+9=1 and 0x040AF4 jumps to 0x041D24.
- If context+9 is nonzero, the path branches to 0x040AB6 instead of this save sequence.

## 3. Path B — 0x040B24 entry, writer 0x040B66

Relevant checks:
- 0x040B52 reads context+10. If it equals 1, it calls the same callback slot at system-table+100 with R1=1, then resumes at 0x040B58.
- 0x040B58–0x040B5C tests saved status R14 against mask 0xF0. If any masked bit is set, it branches to the alternate handling path at 0x040BC2.
- When the mask is clear, 0x040B5E–0x040B62 checks context+9. If nonzero, it branches to 0x040BC2; if zero, 0x040B64–0x040B66 saves R15 to selected record+12.
- 0x040B68 sets context+9=1 and 0x040B6C restores the saved system stack pointer before subsequent processing.

Difference from Path A: both use context+10 callback handling and the same mask/context+9 gates, but their non-save branches differ. Path B has additional status/vector dispatch logic after the save point; do not assume the two entry routines represent identical vectors.

## 4. Path C — 0x041430 entry, writer 0x0414C4

This path first examines saved status values and the context gate bytes:
- 0x041434–0x041438 tests the saved status mask 0xF0; the zero-mask branch goes to a separate -3 handling path at 0x0414D2.
- 0x04143C–0x041448 tests another saved status word; when its 0xF0 bits are clear, it restores the frame and executes RTE.
- 0x041450–0x041456 checks context+9; nonzero returns via RTE.
- 0x041460–0x041466 checks context+8; nonzero returns via RTE.
- 0x041470–0x041478 checks context+4. A zero value branches to 0x0414B4; nonzero follows the alternate return path.
- In the 0x0414B4 routine, context+9 is set to 1 at 0x0414BA. It then checks context+4 again; if nonzero, it loads long[context+0] and saves R15 to record+12 at 0x0414C4. It then transfers to 0x041D24.

Important: context+8 and context+9 are distinct bytes. The gate at 0x041462 is context+8 (0xFFFFF178), while the writer setup at 0x0414BA sets context+9 (0xFFFFF179). Neither is context+10 (0xFFFFF17A).

## 5. Comparison

| Path | Entry/writer | Shared context tests | Save condition established in this chunk |
|---|---|---|---|
| A | 0x040A70 / 0x040AE8 | context+10 callback; saved SR mask 0xF0; context+9 | callback mode not taken, mask clear, context+9 zero |
| B | 0x040B24 / 0x040B66 | context+10 callback; saved SR mask 0xF0; context+9 | callback mode not taken, mask clear, context+9 zero |
| C | 0x041430 / 0x0414C4 | saved-status checks; context+9; context+8; context+4 | passes earlier status gates; context+4 nonzero at writer |

## 6. Confirmed versus unresolved

Confirmed:
- The three writer sites save R15 through the record pointer held in long[context+0].
- Paths A and B explicitly gate the save with saved-status mask 0xF0 clear and context+9 zero, unless context+10 selects callback processing.
- Path C has a different gate sequence involving saved-status checks, context+9, context+8, and context+4.
- The common dispatcher reads the saved value from record+12 into R15.
- context+8 (0xFFFFF178), context+9 (0xFFFFF179), and context+10 (0xFFFFF17A) must remain distinct.

Unresolved:
- Exact hardware vector/event identities for the three entry routines.
- Why paths A/B have different alternate dispatch logic despite sharing the first gates.
- Whether additional record+12 writers exist outside 0x040000–0x043FFF.
- Runtime values of context+4/+8/+9/+10 and record index during actual events.

## Next

1. Map the branch destinations 0x040AB6, 0x040BC2, and 0x0414D2 to their upstream event/vector meanings.
2. Trace who sets and clears context+9 and context+10, preserving their distinct roles.
3. Correlate the selected record index (context+6/dispatcher selector) with each entry path.
4. Return to the default handler at 0x0418A0 and determine which entry paths can lead to its status/record conditions.