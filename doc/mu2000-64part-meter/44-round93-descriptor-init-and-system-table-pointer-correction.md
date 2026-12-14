# Round 93 — +88 descriptor initialization and system-table pointer correction

## Confirmed startup path

- Lower-ROM routine `0x00000C1C` loads `0x00040100` and calls it indirectly through R3. This establishes a concrete caller for the initialization routine in this startup path.
- `0x040100` calls `0x040192` at `0x04010C` before continuing with other initialization.
- `0x040192` sets R5=0, R4=`0xF000`, R6=`0xF3FF`, then stores a longword zero at `@R4`, increments R4 by 4, and repeats while R4 < R6. The covered longword start addresses are `0xF000` through `0xF3FC` inclusive (1 KiB region). `0xFFFFF27C` is inside this region, so the descriptor's surrounding RAM is cleared during this startup path.
- `0x040100` also calls `0x040150`, which clears the separate `0x01000000`–`0x0107FFFC` range. That large clear is not the reason `0xFFFFF27C` is zeroed; the relevant range is `0xF000`–`0xF3FC` from `0x040192`.

## Dedicated common-initializer path — correction to Round 90

- `0x040C84` calls common initializer `0x041E94` with R12 pointing to context `0xFFFFF170`.
- The initializer continues beyond `0x041F30`. At `0x041F8A–0x041FA0`, it loads system-table+88 from R13. The static pointer is `0xFFFFF27C`; the `-1` sentinel check at `0x041F8E–0x041F92` therefore does not skip initialization.
- It explicitly clears descriptor fields: word+0 at `0x041F96`, word+2 at `0x041F98`, word+8 at `0x041F9C`, longword+4 at `0x041F9E`, and word+10 at `0x041FA0`.
- Thus the earlier Round 90 statement that `0x041E94` does not initialize the +88 descriptor is incorrect. The common initializer does initialize at least the first 12 bytes of the descriptor. Startup-wide RAM clear is an additional earlier zeroing path, not the only initialization evidence.
- The observed +88 descriptor layout should now include +10 as an initialized word field whose runtime meaning remains unknown. The existing +0=head, +2=tail, +4=longword counter-like field, and +8=word accumulator-like field remain supported by their readers/writers.

## System-table pointer correction

- The static system table at `0x00040770` has +64 pointer `0xFFFFF1B4`, +68 pointer `0xFFFFF288`, +72 pointer `0xFFFFF240`, +76 pointer `0xFFFFF258`, +84 pointer `0xFFFFF26C`, and +88 pointer `0xFFFFF27C`.
- Constructor `0x041AB0` reads system-table+64 at `0x041AC2–0x041AC6`, calculates 20-byte records, and initializes node/record fields at `0x041AD4–0x041AFA`.
- Common initializer `0x041E94` likewise loads system-table+64 at `0x041EE0–0x041EE4` and clears each 20-byte record at `0x041EEA–0x041EFC`.
- Therefore the 20-byte record/node array base is `0xFFFFF1B4` (system-table+64), not `0xFFFFF240`. `0xFFFFF240` is the distinct system-table+72 target. Earlier Round 90 wording that called `0xFFFFF240` the +64 record array was a pointer-offset error and is superseded.
- This pointer correction agrees with the existing Round 80/89 notes and CURRENT-FINDINGS entries that identify `0xFFFFF1B4` as the record array.

## Remaining unknowns

- The meaning of descriptor word+10 remains unknown.
- The semantic role of the separate system-table+72 target `0xFFFFF240` is not established by this audit.
- The exact descriptor +4 counter unit and +8 accumulator unit remain unknown.
- The `0x040100` caller is confirmed in the observed startup path, but other possible entry paths to `0x040100` have not been exhaustively ruled out.

## Round 93 follow-up — system-table +72 target is skipped by the dedicated init loop

- At `0x041F10`, R2 receives the halfword count from system-table+10. R3 receives the +68 pointer (`0xFFFFF288`) and R4 receives the +72 pointer (`0xFFFFF240`).
- The loop at `0x041F1C–0x041F2E` would clear a word at each +68 entry and a longword at each +72 entry, with strides 2 and 4. But the static +10 count at `0x0004077A` is zero, so the loop is skipped immediately.
- Consequently, `0xFFFFF240` is not initialized by that dedicated +68/+72 loop in this ROM image. It is nevertheless inside the broad `0xF000–0xF3FC` clear performed by `0x040192`.
- The next loop, `0x041F30–0x041F4A`, uses count system-table+12 (static value 1) and pointer +76 (`0xFFFFF258`). Do not attribute this +12 count to +72.
- The +80 pointer slot (`0x000407C0`) and +92 slot (`0x000407CC`) are statically `0xFFFFFFFF` sentinels in the table image.
## Round 94 — +72 target is a guarded per-index mask table, not an active selector table in the current descriptor

Code references to system-table+72 (`0xFFFFF240`) occur at `0x040F82`, `0x041198`, and `0x04178C` in this chunk. Each computes `(index-1)*4` and accesses a longword:

- `0x040F82`: `AND R5` with the selected longword and writes it back (mask-clear/update operation).
- `0x041198`: `OR R5` into the selected longword and writes it back (mask-set/update operation).
- `0x04178C`: reads the selected longword and tests it against R6 (mask test).

The same functions also index system-table+68 (`0xFFFFF288`) using `(index-1)*2` and access a word, suggesting a paired per-index word table and longword mask table. Exact semantics of the +68 word remain unknown.

Crucially, these accesses are behind validator `0x0419E4`. That helper accepts only `1 <= R1 <= word[R13+10]`; it returns error value `0xF7CC` for zero/negative input or an input greater than the +10 count. The current system-table image at `0x0004077A` has +10 = 0. Thus, when R13 is the established system-table base `0x00040770`, no positive index can pass this validator, and these +68/+72 access blocks are unreachable through the observed callers in the current configuration.

The paired initialization loop at `0x041F10–0x041F2E` uses the same +10 count and is likewise skipped when +10=0. The broad RAM clear `0x040192` still covers `0xFFFFF240` and `0xFFFFF288`.

Across the available `0x040000–0x07FFFF` listing chunks, the only direct `MOV.W R0,@(10,R13)` match outside this block is `0x072A7A`; there R13 is set to a stack-local pointer (`R15+20`) at `0x072A3E`, not the known system-table base. No direct write to system-table+10 was identified in this scan. Computed/aliased writes remain possible.

Interpretation: +72 is a code-referenced per-index longword mask table whose access is disabled by the current +10 count, unless some unlocated runtime path changes the descriptor count or supplies a different R13 base. Do not describe it as an active selector bitmap or assign its bit meanings yet.