# Round 96 — guarded-table routine entry and R13 preservation audit

## Confirmed routine boundaries

The three Round94 +72 accesses are inside these routine bodies in listing chunk `0x040000–0x043FFF`:

- Routine entry `0x040F6C`:
  - saves PR at `0x040F6C`;
  - calls validator `0x0419E4` at `0x040F6E–0x040F72`, passing R4 in R1;
  - after success, loads the +72 pointer through incoming R13 at `0x040F82–0x040F84`;
  - uses `(R4-1)*4` as the longword index.
- Routine entry `0x041174`:
  - saves PR at `0x041174`;
  - calls validator `0x0419E4` at `0x041176–0x04117A`, passing R4 in R1;
  - after success, loads +68 and +72 pointers through incoming R13 at `0x04118A–0x0411A0`;
  - indexes +68 as a word and +72 as a longword using R4-1.
- Routine entry `0x04173C`:
  - saves PR at `0x04173C`;
  - calls selector validator `0x0419C4` and then count validator `0x0419E4` at `0x04173E–0x04174C`, passing R5 in R1 to the latter;
  - after success, loads +68 and +72 pointers through incoming R13 at `0x04177C–0x041794`;
  - indexes both tables using R5-1.

## R13 handling

- None of these three routine prologues loads `0x00040770` into R13.
- The validator `0x0419E4` also does not establish a base; it reads `word@(10,R13)` directly.
- The three routines save PR but do not save/restore or overwrite R13 in their visible prologues/bodies around these accesses. They therefore depend on the caller-provided R13 value.
- A literal-text search within this `0x040000–0x043FFF` chunk found no direct call-target references to the three routine entry addresses. This is only a chunk-local text search; indirect dispatch, computed calls, references in other chunks, or differently represented literals are not excluded.

## Consequence for Round94

The statement “the guarded +72 paths are unreachable because +10 is zero” remains conditional on the incoming R13 being `0x00040770`. Round96 strengthens the provenance requirement: R13 is passed through from the caller into each routine and into `0x0419E4`; the callee does not independently prove that it is the system-table base.

No evidence in this pass identifies a runtime writer to system-table+10 or proves a nonzero count configuration. The paired +68/+72 structures remain a guarded word/longword table pair with unknown semantics.

## Next steps

1. Find every direct and indirect caller of `0x040F6C`, `0x041174`, and `0x04173C`, and trace R13 immediately before each call.
2. Check whether callers establish R13 as `0x00040770` or pass another descriptor base.
3. Continue the computed/aliased writer audit for system-table+10 (`0x0004077A`).
4. Do not label `0xFFFFF240` as the active selector bitmap or assign bit meanings without further evidence.

Only documentation was changed; firmware bytes were not modified.
