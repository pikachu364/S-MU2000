# 32-bit / 64-bit PCM equivalence check

This check verifies that the existing 32-bit Windows build and the 64-bit
Windows build produce identical samples from the same emulated MU2000 input.
It compares the internal offline renderer output, not audio played through a
Windows audio device.

## Build both architectures with the same compiler

Run from the repository root in a Visual Studio Developer PowerShell:

```powershell
cmake -S . -B build-x64 -A x64
cmake --build build-x64 --config Release --parallel

cmake -S . -B build-win32 -A Win32
cmake --build build-win32 --config Release --parallel
```

The expected executables are:

- `build-x64\bin\x64\Release\render.exe`
- `build-win32\bin\Win32\Release\render.exe`

Both builds must come from the same commit and use the same Release
configuration.

## Render the same input

Use the same ROM directory, MIDI file, optional card image, and optional audio
input for both commands. Do not enable `--native-engine` or `--native-fx`:
this comparison is for the default emulated sound path. Do not use gain,
normalization, or resampling options.

```powershell
.\build-win32\bin\Win32\Release\render.exe "C:\path\to\rom" "C:\path\to\song.mid" "32bit.wav" --float --single
.\build-x64\bin\x64\Release\render.exe "C:\path\to\rom" "C:\path\to\song.mid" "64bit.wav" --float --single
```

`--float` writes the renderer's 44.1 kHz DAC samples as 32-bit IEEE float.
`--single` disables the separate slave-chip worker thread so both runs use
the same deterministic single-threaded scheduling path. Leave automatic boot
detection enabled; do not use `--bootcache`.

If the performance uses a SmartMedia card or external audio input, pass the
same `--card` or `--adc-in` arguments to both render commands.

## Compare

```powershell
py tools\compare_pcm.py 32bit.wav 64bit.wav
```

A pass requires:

- matching WAV encoding, channel count, sample rate, and bit depth;
- matching frame counts;
- `PCM: BIT-EXACT MATCH` and identical PCM SHA-256 hashes.

Any mismatch is a failure for this requirement. Keep both WAV files and the
full render command/output for investigation. Do not accept a small numerical
difference as harmless and do not modify the emulator arithmetic merely to
make the comparison pass.

This procedure is an offline, internal PCM comparison. It does not establish
that output from different Windows audio devices or drivers is identical.
