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

## Intent evidence from initial tests (2026-12-24 follow-up)

The initial parser commit `8ac4292698338f29a6629f4d4c9a8e1480eaf56f` (2026-10-27) adds `src/rcp.cpp`, `src/verify.cpp`, and `tests/verify.txt` together. The initial `src/verify.cpp` contains this explicit test comment:

> D0/D2/D3 are documented legacy aliases for Pitch Bend, Control Change, and Program Change. Keep the existing standard MIDI event path.

It then has independent decoder assertions for:
- D0 → Pitch Bend (p1/p2 as the two 7-bit bend bytes)
- D2 → Control Change (p1 controller, p2 value)
- D3 → Program Change (p1 program)

It also tests timeline expansion for all three aliases and verifies the expected event order/ticks. The initial `tests/verify.txt` records this as `RCP2 D0/D2/D3 MIDI alias: decode OK / timeline OK`.

This is stronger evidence of deliberate behavior than the implementation branch alone: the initial author explicitly called the three mappings "documented legacy aliases" and wrote tests to preserve them. However, the repository materials inspected so far do not identify the document or legacy dialect that defines those aliases. The phrase "documented" is therefore an assertion in the test comment, not independently verified external documentation.

### Collision with the ValleyBell RCP2 command table

The fixed ValleyBell `RCPFormat.txt` at commit `6886ec17b9586d477d86737a77ad133add967dad` defines the same byte values D0..D3 as Yamaha SysEx state/data commands:
- D0: Yamaha base address
- D1: Yamaha device/model data
- D2: Yamaha address/parameter
- D3: Yamaha XG address/parameter

Thus the observed conflict is best described as an **unresolved dialect/legacy-alias collision**, rather than simply an accidental dispatch omission. S-MU explicitly preserves D0/D2/D3 aliases but does not dispatch D1; ValleyBell and rcm2smf interpret D0..D3 as Yamaha commands. No discriminator based on file signature, version, header flags, or track state has been identified in the inspected S-MU path.

### Revised assessment

- **Confirmed:** D0/D2/D3 aliases were deliberate and regression-tested in the initial public parser commit.
- **Confirmed:** the test comment calls them "documented legacy aliases", but the underlying legacy specification/source has not been identified.
- **Confirmed:** those byte values collide with the Yamaha D0..D3 semantics in the inspected RCPFormat and reference converters.
- **Not established:** whether the legacy aliases belong to an earlier RCP dialect, another producer's extension, or an application-specific compatibility convention.
- **Not established:** whether S-MU should prioritize Yamaha RCP2 semantics, preserve the legacy aliases, or distinguish the dialects by another reliable signal.
- **Impact:** the previous "likely simple accidental mapping" hypothesis is withdrawn. The interoperability ambiguity remains real, but the correct compatibility behavior cannot be selected from current evidence alone.

No source code or root `LICENSE` was changed. No real RCP2 fixture containing D0..D3 was run.


## External-source search and MIDI status-byte distinction (2026-12-24 follow-up)

### Search results

The initial `src/verify.cpp` comment is the only source located so far that explicitly calls the S-MU mappings “documented legacy aliases.” Searches for the exact D0/D2/D3 alias phrase and for RCP2 documentation defining those mappings did not locate an independent specification or another converter implementing the same three aliases.

This is a negative search result, not proof that no such document exists. The original Recomposer manuals, older dialect documentation, and software-specific notes may not be indexed or publicly accessible.

### Important distinction: RCP command IDs are not MIDI status bytes

The alias names must not be interpreted as ordinary MIDI status-byte meanings. MIDI 1.0 defines status family Dn as Channel Pressure and En as Pitch Bend; Control Change is Bn and Program Change is Cn. The MIDI Association's summary documents these standard meanings: https://midi.org/summary-of-midi-1-0-messages

However, the S-MU tests pass `0xd0`, `0xd2`, and `0xd3` as **RCP record command IDs** to an RCP decoder, which then maps them to MIDI event kinds. They are not being emitted as raw MIDI status bytes. The MIDI standard therefore clarifies the output event vocabulary but does not validate or invalidate the RCP legacy command mapping.

### Fixed reference comparison

ValleyBell's fixed RCPFormat revision defines D0..D3 as Yamaha-specific state/data commands (base address, device/model, address/parameter, XG address/parameter), rather than the S-MU alias meanings. The fixed reference source is the ValleyBell commit `6886ec17b9586d477d86737a77ad133add967dad`: https://github.com/ValleyBell/MidiConverters/commit/6886ec17b9586d477d86737a77ad133add967dad

The same command table is implemented by ValleyBell's converter. This remains a documented collision between the inspected RCP2 dialect definition and the S-MU legacy alias behavior; it does not establish which interpretation the original producer intended for every file.

### Updated assessment

- **Confirmed:** the alias comment and decoder/timeline assertions are present in the initial S-MU parser commit.
- **Confirmed:** no independently identifiable source for the claimed legacy alias documentation was found in this search.
- **Confirmed:** MIDI status family Dn means Channel Pressure, but this is not the same namespace as the RCP record command byte being decoded.
- **Confirmed:** the inspected ValleyBell RCPFormat defines D0..D3 as Yamaha commands.
- **Unresolved:** origin and scope of the legacy alias convention; whether it corresponds to an older Recomposer dialect, a third-party extension, or an application-specific compatibility rule; and whether a file-level discriminator exists.
- **Next evidence needed:** an original legacy format manual or producer/player source, plus representative files known to use the aliases. Until then, do not change the decoder mapping.

No source code or root `LICENSE` was changed. A prior LOG entry records static byte-level scanning of 13 real RCP2 samples (zero D0..D3 records); no S-MU parser/player runtime fixture was run.


## Additional independent reader and header-variant check (2026-12-24 follow-up)

### TiMidity++ independent implementation

Debian Sources exposes TiMidity++ 2.10.4-2.2 `timidity/rcp.c`. Its command-name table calls D0 YamahaBase, D1 YamahaPara, D2 YamahaDevice, and D3 XGPara; the track switch stores Yamaha base/device state and emits Yamaha parameter SysEx for D1/D3. This is independent corroboration that the D0..D3 range is treated as Yamaha-related RCP commands by another converter, not merely a ValleyBell-specific interpretation.

Important qualification: TiMidity++ 2.10.4 and 2.14.0 reverse the D1/D2 roles compared with the inspected ValleyBell RCPFormat/rcp2mid implementation. Thus the broader Yamaha-family interpretation is corroborated, but the exact D1/D2 subcommand semantics are not uniform across these implementations. Neither TiMidity++ version uses the S-MU D0/D2/D3 MIDI aliases.

Sources:
- TiMidity++ 2.10.4-2.2 source: https://sources.debian.org/src/timidity/2.10.4-2.2/timidity/rcp.c/
- TiMidity++ 2.14.0-8 source: https://sources.debian.org/src/timidity/2.14.0-8/timidity/rcp.c/
- In the inspected 2.10.4 source, command names are in `rcp_cmd_name()`; D0/D1/D2/D3 state and SysEx handling is in the RCP track command switch.

### Header and RCP/R36 discrimination

The TiMidity++ reader identifies `RCM-PC98V2.0(C)COME ON MUSIC` as “RCP or R36”, and distinguishes the file type using the extension; the RCP branch reads the track count from the header and accepts 18 or 36. Both RCP and R36 then use the same RCP command reader (`gfmt = 0`). This indicates that the RCP-vs-R36 distinction is not, by itself, a separate D0..D3 command dialect in this implementation.

The RCP3 signature is handled separately (`COME ON MUSIC RECOMPOSER RCP3.0`) and selects a different format branch. No evidence was found that the S-MU D0/D2/D3 aliases are intended for this RCP3 branch; the aliases are tested in the RCP2 decoder path.

This does not rule out a different historical RCP dialect or producer-specific extension. It only means that the known RCP/R36 distinction does not provide a demonstrated header switch for these aliases.

### Existing real-sample scan clarified

The existing `rcpdoc/license/LOG.md` contains a prior static scan of 13 real `.RCP` files from the private `RCP_DATA` corpus. The recorded scan found zero D0, D1, D2, or D3 command records in all 13 files. The LOG also records four `.R36` files sharing the same RCP-PC98 V2.0 signature and record layout.

This is evidence about that limited sample set only. It is not evidence that the aliases do not exist, nor that the parser has been runtime-tested. The earlier phrase “no real RCP2 fixture was run” should be read as “no S-MU parser/player runtime fixture was run”; real files had been statically scanned in the earlier corpus work.

### Updated assessment

- **Confirmed:** ValleyBell and TiMidity++ independently classify D0..D3 as Yamaha-related RCP commands, although TiMidity++ and ValleyBell disagree on D1/D2 roles.
- **Confirmed:** TiMidity++ uses the RCP-PC98 V2.0 signature for both RCP and R36; its RCP/R36 branch shares command handling, so extension/track-count distinction does not demonstrate a legacy-alias discriminator.
- **Confirmed:** the previously recorded 13-file RCP sample scan found no D0..D3 records; this is a limited static corpus observation, not a runtime test.
- **Unresolved:** the source and scope of the S-MU “documented legacy aliases”; whether any older producer-specific dialect exists; whether a reliable discriminator exists outside the RCP/R36 distinction.
- **Next evidence needed:** a legacy manual/source that explicitly maps the aliases, or an authentic file known to contain them with expected behavior from its originating player.

No source code or root `LICENSE` was changed. No S-MU parser/player runtime fixture was run.


## Earliest available TiMidity++ mirror snapshot (2026-12-24 follow-up)

The inspected geofft/timidity GitHub mirror exposes timidity/rcp.c from its root commit 49a79b4f06003ae385d8880e37701e5fee748782, dated 2002-10-09 (“Initial revision”). The raw file at that exact commit already contains D0=YamahaBase, D1=YamahaPara, D2=YamahaDevice, D3=XGPara and the corresponding D0..D3 state/SysEx handling. Its header carries a 1999-2002 copyright range.

This is an earlier available public snapshot than ValleyBell's 2020 implementation and confirms that the Yamaha-family interpretation was already present in the TiMidity++ mirror by 2002-10-09. It does not prove that the individual handlers were first written in 1999 or 2002: the GitHub commit is a root import, not necessarily the upstream project's first commit, and the copyright range does not date individual lines.

The same initial snapshot already has the D1/D2 role order that differs from ValleyBell: TiMidity++ D1=parameter and D2=device, while the inspected ValleyBell RCPFormat/rcp2mid mapping is D1=device and D2=address/parameter. This strengthens the conclusion that D1/D2 semantics are not consistent across these implementations; it does not identify which mapping is authoritative.

Source: https://github.com/geofft/timidity/commit/49a79b4f06003ae385d8880e37701e5fee748782

Updated assessment: Yamaha-family interpretation is corroborated by an old independent implementation snapshot, but the S-MU “documented legacy aliases” source remains unidentified. The dialect collision remains unresolved. No S-MU parser/player runtime fixture was run; no source code or root LICENSE was changed. This functional discrepancy is not GPL provenance evidence.


## MDPlayer initial RCP implementation (2026-12-24 follow-up)

A further pre-ValleyBell public implementation was located in `kuma4649/MDPlayer`. Its initial RCP driver commit is `7a0c6d39db966ff90f662098ddc17baa45bb555e`, dated 2017-08-11. The commit adds `MDPlayer/MDPlayer/Driver/RCP.cs`; the initial file already registers and handles:

- D0: YAMAHA Base
- D1: YAMAHA Device
- D2: YAMAHA Address/Parameter
- D3: YAMAHA XG Address/Parameter

The initial source has `SpecialEventFunc[0xd0]` through `[0xd3]` mapped to the corresponding handlers, and its parser preserves these command records as special events. Its later playback handlers store D0 base address, D1 device/model, and use D2/D3 to emit Yamaha SysEx. This D1=Device / D2=Address-Parameter order matches the inspected ValleyBell RCPFormat/rcp2mid mapping, and differs from TiMidity++ 2.10.4/2.14.0.

The 2017 date predates ValleyBell's 2020 public implementation, so this command interpretation was not unique to ValleyBell's later public release. It still does not establish the original Recomposer specification: MDPlayer's README lists several reference/ported codebases but the inspected list does not identify a specific source for its RCP parser. The repository's root `LICENSE.txt` is GPLv2, but that project-level license and semantic similarity do not prove that S-MU copied code from MDPlayer or that the handlers are derived from it. No code-expression comparison or copying determination was made.

Sources: https://github.com/kuma4649/MDPlayer/commit/7a0c6d39db966ff90f662098ddc17baa45bb555e ; https://raw.githubusercontent.com/kuma4649/MDPlayer/7a0c6d39db966ff90f662098ddc17baa45bb555e/MDPlayer/MDPlayer/Driver/RCP.cs ; https://github.com/kuma4649/MDPlayer/blob/master/LICENSE.txt ; https://github.com/kuma4649/MDPlayer/blob/master/README.md

Updated assessment: the Yamaha-family interpretation with D1=Device / D2=Address-Parameter is now corroborated by a 2017 RCP implementation in addition to the later ValleyBell reference. TiMidity++ remains the outlier in D1/D2 ordering among the inspected implementations. This strengthens the Yamaha interpretation but does not identify an authoritative primary specification or the S-MU legacy-alias source. No S-MU parser/player runtime fixture was run; no S-MU source code or root LICENSE was changed.
