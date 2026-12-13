# Round 79 — alternate return callback slot and initialization path

Date: 2026-12-13

## Scope

Follow-up to Round 78. Trace the alternate return path's callback lookup and the setup routine that sets `0xFFFFF17A`.

Source: private listing branch `data/split-rom-dump-0x4000`, chunk `0x040000-0x043FFF.txt`. Static disassembly only.

## Callback lookup

The return dispatcher at `0x041D24` takes the alternate path when `byte[0xFFFFF17A] == 1`:

- `0x041D8E–0x041DA0` inspects a byte in the saved frame at `R15+80`, clears its high bit when set, and chooses `R1=2` or `R1=3`.
- `0x041DA2` loads offset 100 into R0.
- `0x041DA4` loads the callback pointer from `[R13+100]`.
- `0x041DA6` calls that pointer.
- `0x041DAA` returns to the saved-register restoration/dispatcher loop.

With the observed system-table base `R13=0x00040770`, the static slot is `0x000407D4`. The listing stores `0xFFFFFFFF` at that location. The same lookup pattern occurs at:
- `0x040AF8–0x040AFE` (sets `R1=1`)
- `0x040BEA–0x040BF0` (sets `R1=1`)
- `0x041E3C–0x041E42` (sets `R1=4`)
- `0x0421F8–0x0421FE` (sets `R1=2`)

These paths share the same offset-100 callback slot but pass different operation selectors in R1. The callback is therefore a common service entry with multiple operation codes, rather than a dedicated callback pointer per branch.

## Static writer scan result

A scan of the full available `0x040000–0x043FFF` listing found:
- references loading offset 100 from R13 and calling the result;
- no direct instruction of the form `MOV.L Rn,@(100,R13)`;
- static data at `0x407D4` remains `0xFFFFFFFF`.

This does not prove that the slot is never written. It may be populated by another ROM region, RAM initialization, relocation/patching, or an external host/runtime layer. The current chunk alone cannot distinguish these cases.

## Setup routine that sets context+10

At `0x041E50`, the routine:
1. reads the system-table pointer at offset 108 (`[R13+108]`);
2. if valid, reads the pointer at offset 104 (`[R13+104]`);
3. links the new object into the head/list rooted at that structure;
4. allocates/initializes a 36-byte object using helper `0x041FC8`;
5. writes several links/fields, including a zero at object offset 12;
6. sets `byte[0xFFFFF17A]=1` at `0x041E88`.

The caller at `0x040C9C` invokes `0x041E50` after other initialization helpers, then later sets context+9 to 1 and jumps to `0x041D24`. This supports the interpretation that context+10 is enabled as part of a setup/continuation structure being installed.

## Conclusions

**Confirmed**
- Offset 100 of the system table is the shared callback/service pointer used by several alternate return/service paths.
- The VBR dispatcher passes operation selector values in R1 (1, 2, 3, or 4) to that common entry.
- Static value at `0x407D4` is `0xFFFFFFFF`; no direct writer to `[R13+100]` was found in this 16 KiB listing chunk.
- The context+10 set is performed after the linked object is assembled.

**Not established**
- Where the callback pointer is installed at runtime.
- Whether the callback is supplied by firmware outside this chunk, by initialization/relocation, or by another execution environment.
- Exact semantic name of the object linked by `0x041E50` and the operation codes passed in R1.

## Next work

1. Search other ROM chunks for writes to the system-table slot at `0x407D4` or equivalent copied/relocated table entries.
2. Trace the producers of system-table offsets 104 and 108.
3. Follow the object linked at `0x041E50` into the list/state structures, especially `0xFFFFF1B4` and `0xFFFFF27C`.
4. Keep runtime hypotheses separate until a RAM trace or initialized memory image is available.
