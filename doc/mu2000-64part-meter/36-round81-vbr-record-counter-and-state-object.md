# Round 81 — VBR record counter, state object, and transfer helper

Date: 2026-12-13

## Scope

Continue tracing runtime writers/readers for system-table pointer targets 0xFFFFF1B4 and 0xFFFFF27C. This round corrects the prior interpretation of the +88 target and identifies a runtime writer to record+16.

Source: private-data repository, branch data/split-rom-dump-0x4000, file ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt, blob SHA-1 7c5a4f43c8a279cf7466f9462821438d64b96034.

## 1. Corrected system-table +88/+92 interpretation

System table base is R13=0x00040770.

| Offset | Slot | Static pointer | Structure established here |
|---:|---:|---:|---|
| +64 | 0x407B0 | 0xFFFFF1B4 | 20-byte record array |
| +88 | 0x407C8 | 0xFFFFF27C | single state structure (at least 20 bytes accessed; total size unknown) |
| +92 | 0x407CC | 0xFFFFFFFF | separate optional pointer to 8-byte-entry array; runtime target unknown |

Initialization at 0x041F8A–0x041FA0 loads +88 and clears fields in the one object:
- word +0 at 0x041F96;
- word +2 at 0x041F98;
- longword +4 at 0x041F9E;
- word +8 at 0x041F9C;
- word +10 at 0x041FA0.

Separately, 0x041FA8 loads system-table+92. Loop 0x041FAC–0x041FBC uses count from system-table+18 and clears each entry's longwords at +0/+4, advancing by 8 bytes. Thus the 8-byte array belongs to +92, not 0xFFFFF27C.

Runtime corroboration:
- 0x0415B8–0x0415D2 loads the +88 target, increments its longword +4, then reads/updates its word +8.
- 0x041632–0x04163C loads the +88 target and reads word +0.
- 0x0415E0–0x041612 loads the +92 target, calculates an 8-byte-stride element, updates entry+0, checks entry+4, and may call a function pointer in an associated table.

The +92 slot's static value is 0xFFFFFFFF; its runtime installation path is not found. Do not assume the 8-byte entries are active merely because code has a processing path.

## 2. Record+16 runtime decrement

At 0x041642–0x041650, code loads the record-table pointer from system-table+64, calculates a one-based index with 20-byte stride, and places the selected record pointer in R8.

At 0x041652–0x041656:

```asm
041652  5084  MOV.L   @(16,R8),R0
041654  70FF  ADD     #-1,R0
041656  1804  MOV.L   R0,@(16,R8)
```

The longword at record+16 is therefore a runtime-decremented counter. When it reaches zero, 0x041662 calls 0x041C64 with R1=record index and R2=selected record pointer.

After the helper, caller 0x041666–0x041680 updates the record status word at +8: it clears mask 0x0220, tests mask 0x8040, conditionally ORs 0x0010, and calls 0x42010 with R1=record index and R2=record pointer. The path then writes a constant to the longword addressed by record+12 at 0x041682–0x041686; that is separate from the decrement at +16.

## 3. Helper 0x041C64 connects record table and state object

The helper is called with R1 as record index and R2 as selected record pointer:
- 0x041C64–0x041C6E tests source record+16 and source record+0 for nonzero.
- 0x041C70–0x041C78, when both are nonzero, loads system-table+88 (0xFFFFF27C), reads word+0, and compares it with R1.
- 0x041C80–0x041C94: source record+2 nonzero computes a destination in the +64 record table using 20-byte stride; zero selects the +88 state object.
- 0x041C96–0x041CB0 independently selects another destination from source record+0, again using the record table for nonzero selector and state object for zero selector.
- 0x041CB2–0x041CB8 adds source record+16 to the selected destination's longword+16.
- 0x041CBA–0x041CC0 copies source selector words +0/+2 into selected destination word fields.
- 0x041CC2–0x041CC4 clears the longword at source record+0 (both selector words +0/+2).

This is direct evidence that the record array and +88 state object participate in one transfer/update mechanism. It does not establish product-level meaning of selector values.

## 4. Data-structure status

### 0xFFFFF1B4 records

| Offset | Confirmed access | Status |
|---:|---|---|
| +0 | selector read/copied/cleared by 0x041C64 | meaning unknown |
| +2 | second selector read/copied by 0x041C64 | meaning unknown |
| +8 | status word updated by 0x0415D6 path | bit semantics partly mapped |
| +12 | loaded into R15 by 0x041D5C; caller also stores constant through pointer | saved stack/frame pointer in dispatcher |
| +16 | decremented at 0x041652–0x041656; aggregated by 0x041CB2–0x041CB8 | counter/accumulator role confirmed; exact unit unknown |
| stride | 20 bytes | confirmed |

### 0xFFFFF27C state object

| Offset | Confirmed access | Status |
|---:|---|---|
| +0 | initialized; read by 0x041C70; receives selector word | selector/state field |
| +2 | initialized; receives selector word | selector/state field |
| +4 | initialized; incremented at 0x0415C0–0x0415C4 | counter-like longword |
| +8 | initialized; read/updated at 0x0415CA–0x0415D2 | word field; meaning unknown |
| +10 | initialized | meaning unknown |
| initialized fields through +10; +16 is also accessed | total size unknown |

### System-table +92 target

- Static pointer slot 0x000407CC is 0xFFFFFFFF.
- Initialization clears count(+18)-many 8-byte entries only if pointer is not sentinel.
- Runtime processing code exists, but RAM base and runtime writer are unknown.

## 5. Conclusions and next work

Confirmed:
- Round 80's statement that 0xFFFFF27C is an 8-byte-entry array was incorrect. It is a state structure (at least 20 bytes accessed; total size unknown).
- The separate +92 slot is the pointer for the optional 8-byte-entry array.
- Record+16 is decremented in the VBR processing path and accumulated into selected record/state destinations by 0x041C64.
- 0x041C64 links 0xFFFFF1B4 records and 0xFFFFF27C state object through selector fields at record+0/+2.

Unknown:
- Runtime writer/installer for system-table+92.
- Meaning and valid range of selector fields record+0/+2.
- Meaning/unit of record+16 and state-object +4/+8.
- Source of system-table count +18 and exact lifecycle of +92 entries.

Next:
1. Find writes to system-table+92 and determine its RAM target when valid.
2. Trace producers of record+0/+2 and record+16.
3. Trace source of system-table+18 and determine how +92 entries are populated.
4. Re-evaluate VBR handler execution with these record/state transitions in view.

## Round 81 refinement — exact structure extent and clear width

The +88 target at 0xFFFFF27C must not be described as a 12-byte structure of known total size. Initializer 0x041F96–0x041FA0 clears fields +0/+2/+4/+8/+10, but helper 0x041C64 accesses destination longword +16. The initialized span is 12 bytes; total structure size is unknown (at least +16 is accessed). Fields +12/+14 are not typed.

At 0x041CC4, opcode MOV.L stores a longword zero at source record+0, clearing both selector halfwords +0 and +2. It is not a halfword-only clear.

No direct store to system-table+92 was found in the current 0x040000–0x043FFF chunk using direct R13-relative or indexed R13 store forms; computed/indirect writers and other ROM regions remain unexamined.
