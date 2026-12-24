# 2026-12-24 — RCP2 Yamaha D0..D3 SysEx command mismatch

## Summary

`src/rcp.cpp` currently interprets RCP2 commands D0, D2, and D3 as MIDI channel events rather than the Yamaha SysEx state/parameter commands defined by the RCP2 command reference. D1 is not included in the same event dispatch and is rejected by the generic unsupported-command path. This is a source-level compatibility discrepancy; reproduction with actual RCP2 files has not yet been performed.

## Evidence

### Format definition

The ValleyBell `RCPFormat.txt` at commit `6886ec17b9586d477d86737a77ad133add967dad` (blob `6c3e7c356f20bf9ed1fdb893d72e2b055bac3d6e`) defines:

- D0: Yamaha Base Address (p1 high address, p2 mid address)
- D1: Yamaha Device Data (p1 device ID, p2 model ID)
- D2: Yamaha Address / Parameter (p1 low address, p2 parameter)
- D3: Yamaha XG Address / Parameter

The reference converter stores these values and emits Yamaha SysEx. The initial public rcm2smf source also contains corresponding D0..D3 handling.

### S-MU implementation

In `src/rcp.cpp` (blob `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`):

- `decode_midi_channel_event` maps D0 to pitch bend, D2 to control change, and D3 to program change.
- The timeline dispatch list includes D0/D2/D3 but not D1.
- No D0..D3 Yamaha state/SysEx handler was found in the inspected timeline expansion path.

## Assessment

This is a clear discrepancy between the documented RCP2 command semantics and the current source mapping. Actual impact on user files remains unverified because no RCP2 fixture exercising D0..D3 was run in this investigation.

This is a functional-format issue, not evidence of GPL code copying. Keep it separate from the license investigation.

## Next steps

1. Locate or construct a minimal RCP2 fixture using D0, D1, D2, D3 in sequence.
2. Verify expected Yamaha SysEx bytes against the format description and reference converters.
3. Decide whether the current D0/D2/D3 aliases are intentional compatibility behavior for another format/version.
4. Only then propose a source fix and regression tests.

No source code or root `LICENSE` was changed during this investigation.
