#!/usr/bin/env python3
"""Compare the audio payloads of two RIFF/WAVE files bit for bit.

Usage:
    python tools/compare_pcm.py 32bit.wav 64bit.wav

The WAV headers are checked for matching format, channel count, sample rate,
and bit depth. Only the data chunks are compared; metadata/header differences
do not affect the result.
"""

from __future__ import annotations

import argparse
import hashlib
import struct
import sys
from pathlib import Path


def read_wave(path: Path) -> tuple[tuple[int, int, int, int, int], bytes]:
    with path.open("rb") as stream:
        header = stream.read(12)
        if len(header) != 12:
            raise ValueError(f"{path}: file is too short to be a RIFF/WAVE file")

        riff_id, riff_size, wave_id = struct.unpack("<4sI4s", header)
        if riff_id != b"RIFF" or wave_id != b"WAVE":
            raise ValueError(f"{path}: expected a little-endian RIFF/WAVE file")

        file_size = path.stat().st_size
        riff_end = riff_size + 8
        if riff_end > file_size or riff_end < 12:
            raise ValueError(f"{path}: invalid or truncated RIFF size")

        fmt = None
        data_chunks = []
        offset = 12
        while offset + 8 <= riff_end:
            stream.seek(offset)
            chunk_header = stream.read(8)
            if len(chunk_header) != 8:
                raise ValueError(f"{path}: truncated chunk header")
            chunk_id, chunk_size = struct.unpack("<4sI", chunk_header)
            body = offset + 8
            next_offset = body + chunk_size + (chunk_size & 1)
            if next_offset > riff_end:
                raise ValueError(f"{path}: chunk {chunk_id!r} exceeds RIFF bounds")

            if chunk_id == b"fmt ":
                if chunk_size < 16:
                    raise ValueError(f"{path}: fmt chunk is shorter than 16 bytes")
                stream.seek(body)
                raw_fmt = stream.read(16)
                if len(raw_fmt) != 16:
                    raise ValueError(f"{path}: truncated fmt chunk")
                fmt = struct.unpack("<HHIIHH", raw_fmt)
            elif chunk_id == b"data":
                stream.seek(body)
                payload = stream.read(chunk_size)
                if len(payload) != chunk_size:
                    raise ValueError(f"{path}: truncated data chunk")
                data_chunks.append(payload)

            offset = next_offset

        if fmt is None:
            raise ValueError(f"{path}: missing fmt chunk")
        if not data_chunks:
            raise ValueError(f"{path}: missing data chunk")

        format_tag, channels, sample_rate, _byte_rate, block_align, bits = fmt
        if format_tag not in (1, 3):
            raise ValueError(
                f"{path}: unsupported WAV format tag ({format_tag}); expected PCM (1) or IEEE float (3)"
            )
        if channels < 1 or sample_rate < 1 or bits not in (8, 16, 24, 32):
            raise ValueError(
                f"{path}: unsupported channel count ({channels}), sample rate ({sample_rate}), "
                f"or bit depth ({bits})"
            )
        if format_tag == 3 and bits != 32:
            raise ValueError(
                f"{path}: IEEE float comparison currently requires 32-bit samples, got {bits}"
            )
        bytes_per_sample = (bits + 7) // 8
        if block_align != channels * bytes_per_sample:
            raise ValueError(f"{path}: inconsistent block alignment")
        pcm = b"".join(data_chunks)
        if len(pcm) % block_align:
            raise ValueError(f"{path}: data size is not a whole number of frames")

        # The fields that define how each PCM payload byte is interpreted.
        return (format_tag, channels, sample_rate, bits, block_align), pcm


def sample_description(pcm: bytes, sample_index: int, bits: int, format_tag: int) -> str:
    width = (bits + 7) // 8
    raw = pcm[sample_index * width : (sample_index + 1) * width]
    if format_tag == 3 and bits == 32:
        value = struct.unpack("<f", raw)[0]
        return f"{raw.hex()} ({value!r})"
    if format_tag == 1:
        value = int.from_bytes(raw, "little", signed=(bits != 8))
        if bits == 8:
            value -= 128
        return f"{raw.hex()} ({value})"
    return raw.hex()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path, help="32-bit build WAV")
    parser.add_argument("candidate", type=Path, help="64-bit build WAV")
    args = parser.parse_args()

    try:
        ref_format, ref_pcm = read_wave(args.reference)
        new_format, new_pcm = read_wave(args.candidate)
    except (OSError, ValueError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 2

    names = ("format tag", "channels", "sample rate", "bits/sample", "block align")
    if ref_format != new_format:
        print("WAV format mismatch:")
        for name, left, right in zip(names, ref_format, new_format):
            if left != right:
                print(f"  {name}: {left} != {right}")
        return 2

    fmt, channels, rate, bits, block_align = ref_format
    ref_hash = hashlib.sha256(ref_pcm).hexdigest()
    new_hash = hashlib.sha256(new_pcm).hexdigest()
    ref_frames = len(ref_pcm) // block_align
    new_frames = len(new_pcm) // block_align

    print(f"Format tag: {fmt}; channels: {channels}; rate: {rate} Hz; depth: {bits}-bit")
    print(f"Frames: reference={ref_frames}, candidate={new_frames}")
    print(f"SHA-256 reference: {ref_hash}")
    print(f"SHA-256 candidate: {new_hash}")

    if ref_pcm == new_pcm:
        print(f"PCM: BIT-EXACT MATCH ({ref_frames} frames)")
        return 0

    common = min(len(ref_pcm), len(new_pcm))
    first = next((i for i, (a, b) in enumerate(zip(ref_pcm, new_pcm)) if a != b), common)
    if first < common:
        bytes_per_sample = (bits + 7) // 8
        sample_index = first // bytes_per_sample
        frame = sample_index // channels
        channel = sample_index % channels
        channel_name = ("L", "R")[channel] if channels == 2 else str(channel)
        print(
            f"PCM: MISMATCH at frame {frame}, channel {channel_name}\n"
            f"  reference: {sample_description(ref_pcm, sample_index, bits, fmt)}\n"
            f"  candidate: {sample_description(new_pcm, sample_index, bits, fmt)}"
        )
    else:
        print(f"PCM: MISMATCH; common prefix is {common} bytes")

    if ref_frames != new_frames:
        print(f"Frame-count mismatch: {ref_frames} != {new_frames}")
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
