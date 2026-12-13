# Round 78 — context+10 (0xFFFFF17A) return-mode flag

Date: 2026-12-13

## Scope

This round returns to the original target byte `0xFFFFF17A`. The address is `context + 0x0A` when the VBR context base is `0xFFFFF170`. It is distinct from both `0xFFFFF178` (`context+8`) and `0xFFFFF179` (`context+9`).

Source: private split listing branch `data/split-rom-dump-0x4000`, chunk `0x040000-0x043FFF.txt`. The findings below are static disassembly findings, not runtime trace observations.

## Confirmed accesses

| Address | Operation | Meaning established from control flow |
|---|---|---|
| `0x040AAA` | read byte `[R12+10]`, compare with 1 | An interrupt/service entry checks whether this mode is active; value 1 branches to the alternate service path at `0x040AF8`. |
| `0x040B52` | read byte `[R12+10]`, compare with 1 | A second service entry checks the same mode; value 1 branches to `0x040BEA`. |
| `0x041D5E` | read byte `[R12+10]`, compare with 1 | The return dispatcher selects an alternate path when set. |
| `0x041E30` | read byte `[R12+10]`, compare with 1 | A continuation/setup path chooses the alternate callback route when set. |
| `0x0421C8` | read byte `[R12+10]`, compare with 1 | Another dispatcher path selects callback processing when set. |
| `0x041E88` | write byte 1 to `[R12+10]` | Sets the mode after constructing/linking the associated stack/context structure. |
| `0x041EA4` | write byte 0 to `[R12+10]` | Clears the mode during context initialization/reset. |

In these routines, `R12` is loaded from the literal `0xFFFFF170`; therefore `[R12+10]` is exactly `0xFFFFF17A`.

## Return-dispatcher behavior at 0x041D24

The critical sequence is:

- `0x041D28`: read `context+8` (`0xFFFFF178`) and test it.
- If zero, branch to the no-pending-work path.
- If nonzero, clear `context+8`, consume `context+6`, resolve the associated record/node pointer into `context+0`, and clear `context+9` (`0xFFFFF179`).
- `0x041D5E`: test `context+10` (`0xFFFFF17A`).
- If it is zero, restore saved registers and execute `RTE` at `0x041D8A`.
- If it is one, do not take that direct restore/`RTE` path. Instead, branch to `0x041D8E`, inspect/update the saved-frame byte, invoke the callback selected through the routine table, and loop back through the dispatcher work.

This establishes two independent controls in the same dispatcher:
- `context+8` is the pending-work/dispatch gate.
- `context+10` selects direct interrupt return versus alternate callback/continuation handling.

The exact high-level semantic label of the alternate mode (for example, nested-interrupt policy versus continuation ownership) remains unproven. The control-flow effect above is directly visible.

## Initialization and setting

At `0x041E88`, after a linked stack/context object is assembled and its fields are written, the code stores 1 into `context+10`. The setup routine around `0x041E94–0x041EAC` separately resets:
- `context+0` to `0xFFFFFFFF`
- `context+4` to 0
- `context+6` to `0xFFFF`
- `context+8` to 0
- `context+10` to 0
- `context+9` to 1
- `context+11` to 0

Do not confuse the later `context+9=0` store at `0x041D5A` with the `context+10` flag.

## Relationship to the previously tracked bytes

| Address | Offset | Confirmed role |
|---|---:|---|
| `0xFFFFF178` | +8 | Pending-work/return-dispatch gate, checked at `0x041D28`; cleared when consumed. |
| `0xFFFFF179` | +9 | Separate byte cleared at `0x041D5A`; set to 1 during initialization. Its complete semantics remain under investigation. |
| `0xFFFFF17A` | +10 | Return-mode/alternate-continuation selector; 1 bypasses the direct `RTE` path in the dispatcher. |

## Confidence and remaining work

- Confirmed statically: exact address mapping, readers, writer at `0x041E88`, reset at `0x041EA4`, and branch behavior in `0x041D24`.
- Not established: real-time ordering of these accesses, whether the mode is specifically a nested interrupt guard or a broader continuation-state flag, and which runtime event causes the set path.
- Next: trace callers into the setup routine containing `0x041E88`, identify the service table entry at offset 100 used by the alternate paths, and compare both service-entry checks (`0x040AAA`, `0x040B52`) with the VBR handler's entry conditions.


## Caller chain added after the initial pass

The `0x041E50` routine is called directly from `0x040C9C` (`JSR @R11`, with the literal target at `0x040CE0`). In the caller, `R12` is loaded from the system table at `0x040C64` and is the `0xFFFFF170` context pointer; `R13` is the system table base. The call occurs after initialization/helper calls to `0x041E94`, `0x041AAC`, `0x041A5C`, and `0x041B0C`. After `0x041E50` returns, the caller continues setup and eventually writes `context+9=1` at `0x040CBC`, then jumps to `0x041D24` at `0x040CC0`.

This makes the set at `0x041E88` part of a larger setup/initialization path, not an isolated runtime store. It still does not by itself prove what external event enters `0x040C5C` or the exact intended abstract name of the mode.

## Alternate-path callback pointer: unresolved static slot

The alternate path at `0x041DA2` reads a function pointer from `[R13+100]` and calls it; `R1` is set to 2 or 3 in the adjacent path. With the system-table base observed as `0x00040770`, this corresponds to slot `0x000407D4`. The static listing currently shows `0xFFFFFFFF` at `0x407D4`, so the callable value may be supplied or patched by runtime initialization, or the base may be redirected in a runtime configuration not represented by the static image. A scan of this listing chunk found no direct `MOV.L Rn,@(100,Rn)` store to such a slot. Do not assign a semantic name to this callback until its runtime value or initialization path is found.
