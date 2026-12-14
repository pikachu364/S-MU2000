# Round 94 — guarded +72 mask-table analysis

## Confirmed pointer and access pattern

- System-table+72 (`0x000407B8`) points to `0xFFFFF240`.
- System-table+68 (`0x000407B4`) points to `0xFFFFF288`.
- `0x040F82`, `0x041198`, and `0x04178C` access +72 using `(index-1)*4`, indicating longword entries.
- `0x040F82` applies `AND R5` to the selected longword and writes it back.
- `0x041198` applies `OR R5` to the selected longword and writes it back.
- `0x04178C` reads the selected longword and tests it against R6.
- The same routines index +68 using `(index-1)*2`, accessing a paired word table. Its exact semantic role remains unknown.

## Mandatory guard and current configuration

These operations are reached only after validator `0x0419E4` succeeds. The validator:

1. rejects input values that are zero or negative;
2. reads the halfword at system-table+10;
3. rejects values greater than that count;
4. returns zero only for `1 <= input <= count`; otherwise it returns error value `0xF7CC`.

The current system-table image at `0x0004077A` (base `0x00040770` +10) is zero. Therefore no positive input can pass the validator when R13 is the established system-table base. The observed +68/+72 operations are present in the code but unreachable through these guarded callers under the current descriptor value.

The paired initialization loop `0x041F10–0x041F2E` uses the same +10 count and is also skipped when it is zero. The broad RAM clear at `0x040192` nevertheless covers `0xFFFFF240` and `0xFFFFF288`.

## Writer scan for system-table+10

A scan of the available `0x040000–0x07FFFF` listing chunks found no direct store to the known system-table+10 field. The only other `MOV.W R0,@(10,R13)` match is `0x072A7A`, where R13 was set to a stack-local pointer (`R15+20`) at `0x072A3E`; it is not the system table. This does not exclude computed or aliased writes, nor initialization outside the scanned listing.

## Interpretation and limits

- `0xFFFFF240` is best described as a **guarded per-index longword mask table** based on the addressing and bitwise operations.
- It is not proven to be the active selector bitmap, and no bit meanings are established.
- The adjacent `0xFFFFF288` word table likely participates in the same indexed feature, but its meaning is unresolved.
- The current +10=0 value disables the observed guarded access paths unless the descriptor count changes or a different R13 base is supplied.

## Next steps

1. Search for computed/aliased writers to system-table+10 and identify the system-table initialization source.
2. Verify whether all callers preserve R13=`0x00040770` when entering the guarded routines.
3. If a nonzero count is found, trace +68 and +72 table entries and identify the bit masks and word values.

Only documentation was changed; firmware bytes were not modified.