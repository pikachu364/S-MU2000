# Round 69 — VBR+0xFC vector target follow-up

調査日: 2026-12-12  
参照:
- ROM listing branch: `data/split-rom-dump-0x4000`
- `0x040000-0x043FFF.txt` blob SHA: `fbdc1669f2ce65818f2d3ce54d135fe24935e00f`
- `0x000000-0x003FFF.txt` contains the low vector table.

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
- loads the longword at `0x0004069C`, which is `0x000414F0`;
- calls it through R11 at `0x00040B8C`.

The index calculation is:
- R8 = sign-extended `0xFEF1` = -271;
- `NEG R8,R8` gives 271;
- R0 from `MOV.W` literal `0xFEFF` is -257;
- addition gives 14;
- `SHLL2` scales the index to 56 bytes;
- table address = `0x00040664 + 56 = 0x0004069C`.

At `0x0004069C`, the big-endian longword is `0x000414F0`.

## 4. Target 0x000414F0

The routine at `0x000414F0`:
- reads its state through R12/R13-based structures;
- may call fixed helper `0x00041BD0` at `0x0004151C`;
- the inspected path does not call `0x0010C4B0` directly.

For the `0x000423E8` caller path, R4=20 remains the incoming value through the vector handler and into the call to `0x000414F0`; the inspected `0x000414F0` body does not use R4 as a C4B0-style byte index.

## 5. VBR initialization scope

A listing scan found no `LDC Rn,VBR` / `LDC.L ... VBR` instruction in:
- `0x000000–0x03FFFF`
- `0x040000–0x07FFFF`

The scan did not cover the remainder of ROM because the broader scan was not completed. Thus VBR=0 remains a conditional hypothesis. A VBR write in a higher chunk, bootloader, or external startup context is not ruled out.

## 6. Current conclusion

- Confirmed: `0x000423E8` reads `long[VBR+0xFC]`.
- Confirmed: low ROM table entry at `0x000000FC` is `0x00040B18`.
- Conditional: if VBR=0, the vector handler is `0x00040B18`.
- Conditional follow-on: handler `0x00040B18` computes secondary index 14 and selects `0x000414F0`.
- No direct C4B0 call was found in the inspected `0x000414F0` path.
- Unresolved: runtime VBR value, any VBR writes in the remaining ROM, and whether a nonzero VBR selects a different vector target.

## 7. Next

1. Continue VBR-write search in remaining ROM chunks.
2. If no VBR write exists, validate whether the reset/startup environment leaves VBR=0.
3. If VBR=0 is established, classify the `0x000423E8` route as `0x40B18 -> 0x414F0`, not C4B0.
4. Otherwise resolve the runtime `long[VBR+0xFC]` value before excluding or accepting the candidate.


## 8. 0x000414F0 → 0x00041BD0 follow-up

The selected routine `0x000414F0` loads R11=`0x00041BD0` at `0x00041518`, then calls it at `0x0004151C` with R1=R10 and delay-slot R2=R8. R4 remains the incoming value 20 on this path.

The routine `0x00041BD0` uses R2/R13-based state and descriptor arrays. It overwrites R4 at `0x00041BD6` from `byte[R2+11]`, then computes and updates entries through the R13-based tables. The inspected body does not call `0x0010C4B0` and contains no register-indirect callback call in the examined range through its return at `0x00041C54`.

Thus, **conditional on VBR=0**, the specific path from `0x000423E8` through vector slot `0xFC` resolves as `0x00040B18` → table index 14 → `0x000414F0` → `0x00041BD0`, with no C4B0 call found in these routines. This does not resolve the VBR register globally or exclude a different VBR value.
