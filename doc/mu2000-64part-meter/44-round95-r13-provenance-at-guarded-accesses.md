# Round 95 — R13 provenance at guarded +72 access sites

## Scope

This pass checked whether the three Round94 access sites establish the system-table base in R13 locally, and compared them with nearby routines that explicitly load the known base.

## Confirmed instruction-level observations

- The guarded +72 accesses remain at:
  - `0x040F82`: system-table+72 pointer load followed by `(index-1)*4` longword addressing.
  - `0x041198`: same +72 pointer/index pattern, paired with the +68 word-table access.
  - `0x04178C`: same +72 pointer/index pattern, paired with the +68 word-table access.
- The validator `0x0419E4` reads `word@(10,R13)`; it does not independently load or derive the system-table base.
- In the local instruction sequences leading into these guarded accesses, R13 is not reloaded from the `0x00040770` literal. The access routines therefore consume the incoming R13 value.
- Several other routines in this same `0x040000–0x043FFF` chunk explicitly load `0x00040770` into R13, including `0x040AA6`, `0x040B4E`, `0x040BB4`, `0x040C5C`, `0x040CAE`, `0x0414B4`, `0x0415B2`, `0x04161C`, `0x042204`, and `0x042224`. These are evidence that the system-table base is explicitly established in multiple routines, but they do not by themselves prove the caller-side R13 value at every guarded access.
- The visible store at `0x040E36` is `MOV.L R0,@(48,R13)`, i.e. a write to system-table+48 when R13 is the system-table base. It is not a write to +10. A second +48 store is visible at `0x04123E`.
- The prior direct-store scan found no direct write to system-table+10 in the available `0x040000–0x07FFFF` listing. Computed/aliased writes and initialization outside that scan remain open.

## Revised interpretation

Round94's current-state conclusion must be stated conditionally: if the guarded routines are entered with R13=`0x00040770`, then the validator sees the current image value `word[0x0004077A] = 0`, so no positive index can pass. This pass confirms that the guarded routines rely on incoming R13 rather than setting it locally; it does not yet establish the incoming R13 value for every caller.

No evidence in this pass shows that system-table+10 changes at runtime. Equally, the local R13 audit is not enough to prove that it never changes or that every invocation uses the same base.

## Next steps

1. Enumerate direct and indirect callers of the guarded routines and trace R13 at each call boundary, including any dispatch or exception paths.
2. Continue the system-table+10 writer search, distinguishing writes through R13=`0x00040770` from writes through stack-local or other structure bases.
3. If any valid caller supplies a nonzero +10 count, trace the paired +68 word table and +72 longword mask table under that configuration.
4. Keep the +72 target classified as a guarded per-index mask table; do not assign bit meanings or equate it with the selector bitmap.

Only documentation was changed; firmware bytes were not modified.
