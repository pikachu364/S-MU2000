# Round 85 — producers of context+8 pending-work gate

Date: 2026-12-13

## Scope and source

Trace the two confirmed writers that set context+8 (0xFFFFF178) and identify the conditions under which they also update context+6.

Source: private-data repository, branch data/split-rom-dump-0x4000, file ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt, blob SHA-1 7c5a4f43c8a279cf7466f9462821438d64b96034.

## 1. Producer A — helper 0x041BD0, writer 0x041C46

Entry inputs observed at 0x041BD4–0x041BE2:
- R2 points to the node/state object; helper reads byte[R2+11] as an index (R4).
- R3 is loaded from system-table+60 and advanced by (index-1)*4, selecting a descriptor entry.
- The helper uses node-object selector words at +0/+2 to select related record/descriptor destinations; it also clears the longword at node+0.

At 0x041C3E–0x041C46:

```asm
041C3E  85C3  MOV.W   @(6,R12),R0
041C40  3406  CMP/HI  R0,R4
041C42  8906  BT      041C52
041C44  E001  MOV     #1,R0
041C46  80C8  MOV.B   R0,@(8,R12)
```

The helper sets context+8=1 when index R4 is not above the word at context+6 (unsigned comparison; if R4 is above the limit, it skips the set).

After setting +8, it reads word at descriptor entry R3+0. If that word is zero, it writes 0xFFFF to context+6 at 0x041C4E–0x041C50. Thus the same path can set the pending-work gate and set the associated selector/index field to the -1 sentinel.

## 2. Producer B — helper 0x042010, writer 0x04207E

Entry inputs observed at 0x042014–0x042022:
- R2 is a node/state object; byte[R2+11] is read as index R4.
- R3 is loaded from system-table+60 and advanced by (index-1)*4.
- R1 is used as a selector value written into the selected descriptor/record fields.

At 0x04206A–0x042082:

```asm
04206A  85C3  MOV.W   @(6,R12),R0
04206C  3402  CMP/HS  R0,R4
04206E  8909  BT      042084
042070  84C8  MOV.B   @(8,R12),R0
042072  8801  CMP/EQ  #1,R0
042074  8B02  BF      04207C
042076  85C3  MOV.W   @(6,R12),R0
042078  88FF  CMP/EQ  #-1,R0
04207A  8903  BT      042084
04207C  E001  MOV     #1,R0
04207E  80C8  MOV.B   R0,@(8,R12)
042080  6043  MOV     R4,R0
042082  81C3  MOV.W   R0,@(6,R12)
```

The helper sets +8=1 and stores current node index R4 into context+6 when R4 is below the current context+6 limit. If +8 is already 1, it suppresses another update unless context+6 is -1. If R4 is at/above the limit, it exits without setting the gate.

## 3. Meaning supported by the code

Confirmed:
- context+8 is not merely a passive boolean: its producers are tied to node-index processing and context+6.
- Both producer paths can set +8=1; one path may set context+6 to -1, while the other writes the current node index into context+6.
- The common dispatcher 0x041D28 consumes +8 by clearing it before continuing its dispatch work.
- A separate routine at 0x04221E polls +8 until nonzero, then continues to 0x041D24.

Not yet confirmed:
- Whether context+6 is always a one-based node index, a maximum eligible index, or a mixed sentinel/index field across all call paths.
- Whether +8 should be named pending-node, pending-interrupt, or pending-dispatch flag. Use “pending-work gate” until producer/caller graph is complete.
- Whether every +8 set is followed by the same dispatcher route; helper callsites need full caller-context comparison.

## 4. Next

1. Trace all callers of 0x041BD0 and 0x042010, recording their R1/R2/R4 values and caller-specific node status updates.
2. Trace the origin and updates of context+6, including initialization to -1 and its relation to record selector/index fields.
3. Compare the +8 polling loop at 0x04221E with the set paths and identify the producer that wakes it.
4. Revisit the default handler 0x0418A0: its R4 argument is a gating value, so determine how its caller's R4 relates to context+6 and node index R4.
