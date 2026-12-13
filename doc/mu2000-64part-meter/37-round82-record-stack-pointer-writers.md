# Round 82 — VBR record+12 saved stack-pointer writers

Date: 2026-12-13

## Scope and source

Trace runtime writers for record+12 in the 20-byte record table at 0xFFFFF1B4, then compare them with the readback in the common return dispatcher.

Source listing: private-data repository, branch data/split-rom-dump-0x4000, file ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt, blob SHA-1 7c5a4f43c8a279cf7466f9462821438d64b96034.

## 1. Writer at 0x040AE8

At 0x040AA6, R13 is loaded with system-table base 0x00040770. At 0x040AA8, R12 is loaded from system-table+52, which points to context 0xFFFFF170.

On the branch where context+9 is zero, code does:

```asm
040AE6  50C0  MOV.L   @(0,R12),R0
040AE8  10F3  MOV.L   R15,@(12,R0)
040AEA  E001  MOV     #1,R0
040AEC  80C9  MOV.B   R0,@(9,R12)
```

Therefore R0 is the selected record pointer from long[context+0], and R15 is saved to record+12. The path then loads system-table+48 into R15 and jumps to 0x041D24.

## 2. Writer at 0x040B66

The second entry path loads the same context pointer from system-table+52. When its context+9 check passes, it performs:

```asm
040B64  50C0  MOV.L   @(0,R12),R0
040B66  10F3  MOV.L   R15,@(12,R0)
040B68  E001  MOV     #1,R0
040B6A  80C9  MOV.B   R0,@(9,R12)
040B6C  5FDC  MOV.L   @(48,R13),R15
```

This is the same record+12 save pattern and then transfers to the common return dispatcher at 0x041D24.

## 3. Writer at 0x0414C4

At 0x0414B4–0x0414B6, R13 is loaded with system-table base and R12 with context 0xFFFFF170. After the context+9/+8 checks and a nonzero context+4 test, the routine saves registers and then:

```asm
0414BC  85C2  MOV.W   @(4,R12),R0
0414BE  8800  CMP/EQ  #0,R0
0414C0  8901  BT      0414C6
0414C2  50C0  MOV.L   @(0,R12),R0
0414C4  10F3  MOV.L   R15,@(12,R0)
0414C6  5FDC  MOV.L   @(48,R13),R15
```

Here too, the destination record pointer is long[context+0], and R15 is stored at record+12 before the routine enters 0x041D24.

## 4. Dispatcher readback

At 0x041D24, the dispatcher selects a record through the system-table+64 pointer (0xFFFFF1B4), calculates its address with a 20-byte stride, and stores that pointer in context+0. It then executes:

```asm
041D56  1C90  MOV.L   R9,@(0,R12)
041D5C  5F93  MOV.L   @(12,R9),R15
```

Thus the same field written by the three paths is read into R15 by the common dispatcher before register restoration or alternate continuation handling.

## 5. Confirmed versus unresolved

Confirmed:
- Three record+12 writers in the current 0x040000–0x043FFF chunk: 0x040AE8, 0x040B66, 0x0414C4.
- Each writer stores R15 through the record pointer held in long[context+0].
- Each path sets context+9=1 and proceeds to dispatcher 0x041D24.
- Dispatcher 0x041D5C reads record+12 into R15.

Unresolved:
- Exact external event/exception conditions selecting each writer path.
- Whether any other ROM region contains additional record+12 writers.
- Runtime values and stack-depth behavior; static listing alone does not establish their frequency.

## Next

1. Compare the three writer entry paths and identify their upstream vector/event sources.
2. Correlate context+4/+6 and record selector fields with each selected record.
3. Continue tracing record+0/+2/+16 producers and the optional system-table+92 array.