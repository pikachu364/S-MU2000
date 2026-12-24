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

## Call path and implementation history (2026-12-24 follow-up)

### Call path

The D0/D2/D3 aliases are not confined to an otherwise-unused helper:

1. `expand_intermediate_timeline` builds each track's timeline through `expand_note_key_signature_tempo_timeline`.
2. That RCP2 timeline expander explicitly includes `0xd0`, `0xd2`, and `0xd3` in its MIDI-channel dispatch condition.
3. The selected `decode_midi_channel_event` maps them to Pitch Bend, Control Change, and Program Change respectively.
4. The same function's final unsupported-command path rejects D1. No Yamaha D0..D3 state accumulator or Yamaha SysEx emitter appears in this RCP2 expansion path.

The helper and its caller are in namespace `rcp`; RCP3 uses a separate `rcp3` namespace and currently has only structural parsing. The aliases therefore do not appear to be a shared RCP2/RCP3 decoder. This narrows the earlier hypothesis that the mapping might be inherited from a shared parser for another RCP version: no such shared call path was found in the inspected source.

### Header/API documentation

`src/rcp.h` describes `decode_midi_channel_event` as an experimental decoder for EA/EB/EC/ED/EE commands. That description does not mention D0/D2/D3 aliases, while the implementation and the timeline dispatch do. This is an additional documentation inconsistency; it does not establish why the aliases were added.

### Git history

The GitHub path history identifies `8ac4292698338f29a6629f4d4c9a8e1480eaf56f` (2026-10-27, “Add initial RCP2 parser and player integration”) as the commit that introduced `src/rcp.cpp). Its added-file diff already contains:
- D2 as Control Change,
- D3 as Program Change,
- D0 as Pitch Bend,
- the matching D0/D2/D3 timeline dispatch.

Thus, these aliases were present in the first public version of this RCP2 implementation; they were not introduced by the later 2026-10-30 RCP2 parser/player fixes. This establishes when they entered the public repository history, not the author's intent or any earlier private development history.

### Updated assessment

- **Confirmed:** RCP2-specific timeline code explicitly dispatches D0/D2/D3 as MIDI channel events; D1 is not dispatched.
- **Confirmed:** the aliases are already present in the initial public RCP2 parser commit dated 2026-10-27.
- **Not found:** a separate RCP2/RCP3 shared decoder or a comment explaining these aliases as compatibility behavior for another format.
- **Still unknown:** whether any supported RCP2 dialect/player uses these byte values with alternate meanings, and whether real user files exercise them.
- **Impact:** source-level semantic mismatch remains strong, but actual playback impact is not established without representative RCP2 files and a reference output comparison.

No source code or root `LICENSE` was changed. No real RCP2 fixture was run in this follow-up.
