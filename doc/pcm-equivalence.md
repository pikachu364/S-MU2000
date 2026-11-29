# PCM equivalence checks

This document records two separate PCM equivalence checks:

1. Main branch vs. development branch using 64-bit renderers — completed test.
2. 32-bit vs. 64-bit Windows builds — reference procedure, not performed.

These checks have different purposes. Their results must not be conflated.

---

## 1. Main branch vs. development branch (64-bit)

### Purpose

This test compares the offline PCM output of the main branch and the development branch using their respective 64-bit renderer executables.

It checks whether both source revisions produce identical PCM samples from the same emulated MU2000 input.

### Test conditions

Both renders used the same conditions:

- ROM directory: `R:\ROMs`
- MIDI file: `R:\test.mid`
- Output format: 32-bit IEEE float
- Sample rate: 44,100 Hz
- Rendering option: `--single`
- Default emulated sound path
- No `--native-engine` or `--native-fx`
- No gain, normalization, or resampling options

### Render commands

Main branch:

```powershell
Set-Location R:\S-MU2000_main

& .\build\render.exe `
    "R:\ROMs" `
    "R:\test.mid" `
    "64bit.wav" `
    --float --single
```

Development branch:

```powershell
Set-Location R:\S-MU2000_test

& .\build-x64\bin\x64\render.exe `
    "R:\ROMs" `
    "R:\test.mid" `
    "64bit.wav" `
    --float --single
```

### PCM comparison command

Run from the development repository:

```powershell
Set-Location R:\S-MU2000_test

python .\tools\compare_pcm.py `
    R:\S-MU2000_main\64bit.wav `
    R:\S-MU2000_test\64bit.wav
```

### Recorded result

**Test date:** 2026-11-29

Both render logs reported the same key values:

| Item | Result |
|---|---:|
| MIDI events | 12,453 |
| MIDI last event | 90.65 s |
| Boot time | 7.958571 s |
| MIDI queue drained | 90.652 s |
| Pending events | 0 |
| Dropped events | 0 |
| CPU cycles | 2,845,085,714 |
| Samples | 4,481,010 |
| Loop turns | 17,669,524 |
| WAV duration | 101.6 s |

PCM comparison:

| Item | Main | Development |
|---|---|---|
| Format tag | 3 (IEEE Float) | 3 (IEEE Float) |
| Channels | 2 | 2 |
| Sample rate | 44,100 Hz | 44,100 Hz |
| Bit depth | 32-bit | 32-bit |
| Frames | 4,481,010 | 4,481,010 |
| SHA-256 | `1e460ad3064e265cb57e4612b89d06508ecebdc346cfd351ade729dd559cface` | `1e460ad3064e265cb57e4612b89d06508ecebdc346cfd351ade729dd559cface` |

**Result: PASS — BIT-EXACT MATCH**

The main branch and development branch produced identical PCM samples for this specific ROM, MIDI file, rendering configuration, and pair of executables.

### Build environment notes

The development branch build environment was confirmed as:

- MSYS2 UCRT64
- Ninja
- Release configuration
- C++ compiler: `C:/tool/msys64/ucrt64/bin/c++.exe`

The main branch executable was built from source downloaded through a browser, using `make -j12`. Its exact compiler and build configuration were not retained.

Therefore, identical build environments cannot be confirmed. This does not invalidate the observed PCM comparison; it limits conclusions about build-environment parity.

---

## 2. 32-bit vs. 64-bit Windows build comparison

**Status: Reference procedure — not performed.**

This section is retained for future reference. It is separate from the completed branch-to-branch test above. No 32-bit build or 32-bit comparison is implied by the recorded result.

### Purpose

This procedure is intended to verify whether a 32-bit Windows build and a 64-bit Windows build produce identical PCM samples from the same emulated MU2000 input.

It compares internal offline renderer output, not audio played through a Windows audio device.

### Build both architectures with the same compiler

The original reference procedure uses the Visual Studio generator and a Visual Studio Developer PowerShell:

```powershell
cmake -S . -B build-x64 -A x64
cmake --build build-x64 --config Release --parallel

cmake -S . -B build-win32 -A Win32
cmake --build build-win32 --config Release --parallel
```

Expected executables for that build layout:

- `build-x64\bin\x64\Release\render.exe`
- `build-win32\bin\Win32\Release\render.exe`

Both builds must come from the same commit and use the same Release configuration and compiler toolset.

**Toolchain note:** This is a Visual Studio-specific reference procedure. It has not been validated with the current MSYS2 UCRT64/Ninja setup and should not be treated as a ready-to-run command sequence for that toolchain.

### Render the same input

Use the same ROM directory, MIDI file, optional card image, and optional audio input for both commands.

Do not enable `--native-engine` or `--native-fx`; this comparison is for the default emulated sound path. Do not use gain, normalization, or resampling options.

```powershell
.\build-win32\bin\Win32\Release\render.exe "C:\path\to\rom" "C:\path\to\song.mid" "32bit.wav" --float --single

.\build-x64\bin\x64\Release\render.exe "C:\path\to\rom" "C:\path\to\song.mid" "64bit.wav" --float --single
```

- `--float` writes the renderer's 44.1 kHz DAC samples as 32-bit IEEE float.
- `--single` disables the separate slave-chip worker thread so both runs use the same single-threaded scheduling path.
- Leave automatic boot detection enabled; do not use `--bootcache`.
- If the performance uses a SmartMedia card or external audio input, pass the same `--card` or `--adc-in` arguments to both render commands.

### Compare

```powershell
py tools\compare_pcm.py 32bit.wav 64bit.wav
```

A pass requires:

- Matching WAV encoding, channel count, sample rate, and bit depth
- Matching frame counts
- `PCM: BIT-EXACT MATCH` and identical PCM SHA-256 hashes

Any mismatch is a failure for a bit-exact equivalence requirement. Keep both WAV files and the full render commands/output for investigation. Do not treat a small numerical difference as harmless or modify emulator arithmetic merely to make the comparison pass.

---

## 3. Scope and limitations

The completed test in section 1 establishes bit-exact PCM equivalence only for the specific ROM, MIDI file, rendering options, and pair of executables recorded above.

It does not establish equivalence for every MIDI file, ROM, optional input device, platform, or rendering configuration.

The procedure in section 2 is a separate architecture comparison and has not been executed as part of the recorded test.

Neither procedure establishes that output from different Windows audio devices or drivers is identical.
