# Round 69 — VBR+0xFC vector target follow-up

調査日: 2026-12-12  
参照:
- ROM listing branch: `data/split-rom-dump-0x4000`
- `0x040000-0x043FFF.txt` blob SHA: `fbdc1669f2ce65818f2d3ce54d135fe24935e00f`
- `0x000000-0x003FFF.txt` contains the low vector table.

> **Round 72 correction (2026-12-13):** The table longword at `0x0004069C` is `0x000418A0`, not `0x000414F0`. Entry 13 begins at `0x00040698` and points to `0x000414F0`; entry 14 begins at `0x0004069C` and points to `0x000418A0`. Therefore Sections 3, 4, 6 and 8 below contain a superseded entry-index interpretation. The VBR=0 default path is `0x00040B18 → 0x000418A0`; use [28-round72-vbr-default-vector-path.md](28-round72-vbr-default-vector-path.md) as the corrected analysis. The `0x000414F0` / `0x00041BD0` routine notes remain observations about that separate entry-13 routine, not the vector default target.

## 1. Vector offset calculation correction

The vector wrapper at `0x000423E8` executes:

```asm
000423EA  MOV     #-4,R0
000423EE  EXTU.B  R0,R0
000423F2  STC     VBR,R1
000423F4  ADD     R0,R1
000423F6  MOV.L   @R1,R1
000423FA  JMP     @R1
```

Because `EXTU.B` zero-extends the low byte of `0xFFFFFFFC`, R0 becomes `0x000000FC`. Thus the vector pointer source is `long[VBR+0xFC]`, not VBR-4.

Likewise, wrappers that execute `MOV #-8,R0` followed by `EXTU.B R0,R0` read `long[VBR+0xF8]`, not VBR-8.

This corrects the earlier interpretation in the VBR helper history.

## 2. Low vector table candidate when VBR=0

The ROM listing at address `0x000000` contains a vector-like table of longword entries. At address `0x000000FC`, the two big-endian words are:

- `0x0004`
- `0x0B18`

Together they form pointer `0x00040B18`.

Therefore, **if VBR is zero**, `long[VBR+0xFC]` resolves to `0x00040B18`. The ROM table supports this candidate, but the VBR register value at the relevant runtime instant is not yet directly captured. Do not treat VBR=0 as proven solely from the table.

## 3. Handler 0x00040B18 and secondary table

At `0x00040B18`, the handler:
- saves the incoming register context;
- restores the wrapper-supplied word `0xFEF1` into R0 and copies it to R8;
- loads the saved incoming R4 into R14 (for the `0x000423E8` path, incoming R4 is 20);
- obtains table base `0x00040664`;
- calculates the table index from R8 and selects entry index 14;
- computes byte offset `0x38`, so the selected entry begins at `0x0004069C`; the corrected longword value is `0x000418A0` (Round 72).
- calls it through R11 at `0x00040B8C`.

The index calculation is:
- R8 = sign-extended `0xFEF1` = -271;
- `NEG R8,R8` gives 271;
- R0 from `MOV.W` literal `0xFEFF` is -257;
- addition gives 14;
- `SHLL2` scales the index to 56 bytes;
- table address = `0x00040664 + 56 = 0x0004069C`.

At `0x0004069C`, the big-endian longword is `0x000418A0`. The value `0x000414F0` is the previous table entry at `0x00040698` (index 13).

## 4. Separate routine 0x000414F0 (table entry 13; not the default target)

The routine at `0x000414F0`:
- reads its state through R12/R13-based structures;
- may call fixed helper `0x00041BD0` at `0x0004151C`;
- the inspected path does not call `0x0010C4B0` directly.

The `0x000414F0` body does not use R4 as a C4B0-style byte index. It is not the selected handler for the `0x000423E8` VBR=0 path; the selected target is `0x000418A0`.

## 5. VBR initialization scope

The original Round 69 scan covered only `0x000000–0x07FFFF`. This was superseded by the Round 70 full-ROM audit: the correct SH-2 VBR write opcodes `4n2E/4n27` were checked across all 126 chunks. No candidate was confirmed as an executable VBR write; data/table-like candidates remain unclassified. Runtime VBR is still not captured, so VBR=0 remains conditional.

## 6. Current conclusion

- Confirmed: `0x000423E8` reads `long[VBR+0xFC]`.
- Confirmed: low ROM table entry at `0x000000FC` is `0x00040B18`.
- Conditional: if VBR=0, the vector handler is `0x00040B18`.
- Conditional follow-on (corrected in Round 72): handler `0x00040B18` computes secondary index 14 and selects `0x000418A0`.
- No direct C4B0 call was found in the inspected `0x000414F0` path.
- Unresolved: runtime VBR value, any VBR writes in the remaining ROM, and whether a nonzero VBR selects a different vector target.

## 7. Next

1. Full-ROM VBR-write opcode audit is recorded in Round 70 and should not be repeated without new evidence.
2. Capture runtime VBR and `long[VBR+0xFC]` to establish the active vector target.
3. If VBR=0, use the corrected Round 72 path `0x40B18 -> table[14] -> 0x418A0`.
4. If VBR differs from zero, inspect that runtime target before evaluating C4B0 connectivity.


## 8. Separate entry-13 routine 0x000414F0 → 0x00041BD0 follow-up (not VBR default path)

The separate table-entry-13 routine `0x000414F0` loads R11=`0x00041BD0` at `0x00041518`, then calls it at `0x0004151C` with R1=R10 and delay-slot R2=R8. It is not the selected handler for the `0x000423E8` VBR=0 path (entry 14 is `0x000418A0`).

The routine `0x00041BD0` uses R2/R13-based state and descriptor arrays. It overwrites R4 at `0x00041BD6` from `byte[R2+11]`, then computes and updates entries through the R13-based tables. The inspected body does not call `0x0010C4B0` and contains no register-indirect callback call in the examined range through its return at `0x00041C54`.

Thus, the inspected `0x000414F0` → `0x00041BD0` path is a separate entry-13 routine. It is not part of the VBR=0 default path selected by `0x000423E8`; Round 72 identifies that target as `0x000418A0`. The observations about `0x000414F0` do not establish anything about the `0x000418A0` handler.
