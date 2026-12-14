# Round 92 — node+16 writers and secondary-queue argument

## Round 92 addendum — node+16 word stores and known caller argument

A focused re-read of the three executable word stores to node+16 established a common pointer pattern:

- `0x040E1C` stores R5 to `@(16,R10)`. Immediately beforehand, R10 is loaded from context+0 and R9 from context+4 (`0x040DF6–0x040DFC`). The surrounding routine validates its R4 and R5 inputs before this path and uses R5 in a system-table+84 indexed lookup. The value written is therefore an incoming function parameter, but its application-level meaning is not established.
- `0x0417F4` likewise stores R5 to `@(16,R10)`. R10 is loaded from context+0 and R9 from context+4 (`0x0417CE–0x0417D4`). Its enclosing routine validates R4 and R5, and R5 is also used to index tables at system-table+68 and +72. Do not assume this R5 is a timer interval without tracing the higher-level caller and table semantics.
- `0x041880` stores R4 to `@(16,R10)`. R10/R9 are again loaded from context+0/context+4 (`0x04185A–0x041860`). R4 is also used in the surrounding routine's indexed lookup through system-table+76.

This confirms that all three writes target the context's current node pointer, not three unrelated pointer bases. However, the stored values are word-sized, while the +88 queue countdown paths use longword loads/stores. The upper 16 bits are not written by these stores. Their safety therefore depends on the node lifecycle/value range and whether the upper half is already zero; that is not yet proven for every path.

### `0x041904` argument refinement

- The `0x0418A0` routine calls `0x041A44` before the R4 branches; the helper's argument mapping is not established from this callsite. The routine then distinguishes R4==0 (`0x0418E0–0x0418E4`) and R4==-1 (`0x0418F4–0x0418F8`). For the remaining case it passes R4 directly as R3 to `0x0420B8` (`0x04190A–0x04190C`).
- Thus R4 is a caller-supplied quantity/selector-like argument with at least two special values, zero and -1. Its source and unit are still unresolved. Calling it a time interval is plausible from the callee's arithmetic, but not yet proven by this caller's upstream dataflow.
- The known call path sets node+8 mask `0x0220` immediately before the call. The `0x0200` test at `0x042110–0x042114` therefore sees that bit set for this caller. The only executable setter of this bit found by the current chunk-local literal/status audit remains this `0x0220` OR at `0x0418FE–0x041902`; the bit's semantic name and any dynamic clearing path remain unresolved.

### Updated interpretation

- Keep node+16 described as a **countdown/interval candidate** for the +88 queue because of the longword decrement-to-zero path and interval arithmetic.
- Do not yet claim that every node+16 writer supplies the same kind of interval. The three word stores are parameter-derived and participate in surrounding table-indexed paths; their precise field semantics and upper-half invariants need further proof.
- Do not claim the `0x0420B8` input R4 has a known unit. The confirmed fact is only its argument flow and the zero / -1 special cases.


## Round 93 correction — descriptor initialization

Common initializer `0x041E94` continues beyond `0x041F30`. At `0x041F8A–0x041FA0`, it loads system-table+88 and clears descriptor fields +0, +2, +4, +8, and +10. The static pointer is `0xFFFFF27C`, so the `-1` sentinel branch is not taken. The prior claim that this descriptor was not initialized by the common initializer is superseded. Full audit: [44-round93-descriptor-init-and-system-table-pointer-correction.md](44-round93-descriptor-init-and-system-table-pointer-correction.md).
