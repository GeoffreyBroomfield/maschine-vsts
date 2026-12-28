#!/usr/bin/env python3
"""Render the 16-pad Moody Pad Chords kit with vst3render and convert to 24-bit WAV."""

from __future__ import annotations

import argparse
import array
import json
import math
import os
import struct
import subprocess
import sys
import tempfile
import wave

# Dark bank from SoulChordsData.h, transposed around C3.
CHORDS = [
    ("Cm9", [0, 3, 7, 10, 14]),
    ("Cm11", [0, 3, 7, 10, 14, 17]),
    ("Cm6", [0, 3, 7, 9]),
    ("Cm_add9", [0, 3, 7, 14]),
    ("Dbmaj7", [1, 5, 8, 12]),
    ("Ebmin9", [3, 6, 10, 13, 17]),
    ("Fm9", [5, 8, 12, 15, 19]),
    ("Fm11", [5, 8, 12, 15, 19, 22]),
    ("G7b9", [7, 11, 14, 17, 20]),
    ("G7_sharp9", [7, 11, 14, 17, 22]),
    ("Abmaj7", [8, 12, 15, 19]),
    ("Abmaj9", [8, 12, 15, 19, 22]),
    ("Bbmaj7_sharp11", [10, 14, 17, 21, 28]),
    ("Am7b5", [9, 12, 15, 19]),
    ("Dm7b5", [2, 5, 8, 12]),
    ("Ebmaj7_sharp11", [3, 7, 10, 14, 21]),
]

# Afterglow parameter rows: Attack, Release, Cutoff, Movement, Detune, Chorus, Air, Level.
AFTERGLOW_PARAMS = "0=0.444,1=0.705,2=0.481,3=0.55,4=0.35,5=0.55,6=0.30,7=0.922"


def read_float_wav(path: str) -> tuple[list[float], int]:
    with open(path, "rb") as f:
        data = f.read()
    if data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        raise ValueError("not a WAV file")
    fmt = None
    pcm = None
    pos = 12
    while pos + 8 <= len(data):
        chunk_id = data[pos : pos + 4]
        size = struct.unpack_from("<I", data, pos + 4)[0]
        body = data[pos + 8 : pos + 8 + size]
        if chunk_id == b"fmt ":
            fmt = struct.unpack_from("<HHIIHH", body, 0)
        elif chunk_id == b"data":
            pcm = body
        pos += 8 + size + (size & 1)
    if fmt is None or pcm is None:
        raise ValueError("missing fmt or data chunk")
    format_tag, channels, rate, _, _, bits = fmt
    if format_tag != 3 or bits != 32 or channels != 2:
        raise ValueError(f"expected stereo float32 WAV, got format {format_tag}/{bits}/{channels}")
    samples = array.array("f")
    samples.frombytes(pcm[: len(pcm) - (len(pcm) % 4)])
    if sys.byteorder != "little":
        samples.byteswap()
    return list(samples), rate


def scale_and_fade(samples: list[float], rate: int, peak_db: float = -4.0) -> list[float]:
    peak = max((abs(x) for x in samples), default=0.0)
    gain = (10.0 ** (peak_db / 20.0) / peak) if peak > 0.0 else 0.0
    frames = len(samples) // 2
    fade_in = int(0.015 * rate)
    fade_out = int(0.18 * rate)
    out = [0.0] * len(samples)
    for frame in range(frames):
        f = 1.0
        if frame < fade_in:
            f = frame / fade_in
        if frame >= frames - fade_out:
            f = min(f, (frames - 1 - frame) / fade_out)
        f = max(0.0, f)
        out[2 * frame] = max(-1.0, min(1.0, samples[2 * frame] * gain * f))
        out[2 * frame + 1] = max(-1.0, min(1.0, samples[2 * frame + 1] * gain * f))
    return out


def write_wav24(path: str, samples: list[float], rate: int) -> None:
    pcm = bytearray(len(samples) * 3)
    for i, x in enumerate(samples):
        v = int(round(max(-1.0, min(1.0, x)) * 8388607.0))
        if v < 0:
            v += 1 << 24
        pcm[3 * i] = v & 0xFF
        pcm[3 * i + 1] = (v >> 8) & 0xFF
        pcm[3 * i + 2] = (v >> 16) & 0xFF
    with wave.open(path, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(3)
        w.setframerate(rate)
        w.writeframes(bytes(pcm))


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--render", required=True, help="path to vst3render")
    parser.add_argument("--plugin", required=True, help="path to Afterglow.vst3")
    parser.add_argument("--out", required=True, help="output directory")
    parser.add_argument("--seconds", type=float, default=5.0)
    parser.add_argument("--note-seconds", type=float, default=3.0)
    parser.add_argument("--rate", type=int, default=48000)
    args = parser.parse_args()

    os.makedirs(args.out, exist_ok=True)
    manifest = []
    for index, (name, intervals) in enumerate(CHORDS):
        notes = []
        for note_index, interval in enumerate(intervals):
            start = 0.05 + note_index * 0.025
            velocity = 0.80 if note_index == 0 else 0.72
            notes.append(f"{48 + interval}:{start:.3f}:{args.note_seconds:.3f}:{velocity:.2f}")
        with tempfile.TemporaryDirectory() as tmp:
            raw = os.path.join(tmp, "chord.wav")
            subprocess.run(
                [
                    args.render,
                    "--out", raw,
                    "--rate", str(args.rate),
                    "--seconds", str(args.seconds),
                    "--block", "256",
                    "--plugin", args.plugin,
                    "--params", AFTERGLOW_PARAMS,
                    "--notes", ",".join(notes),
                ],
                check=True,
            )
            samples, rate = read_float_wav(raw)
        filename = f"{index + 1:02d}_{name}.wav"
        path = os.path.join(args.out, filename)
        write_wav24(path, scale_and_fade(samples, rate), rate)
        manifest.append({"pad": index + 1, "name": name, "file": filename, "root": "C3"})
        print(f"rendered {filename}", flush=True)

    with open(os.path.join(args.out, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump({"kit": "Moody Pad Chords", "pads": manifest}, f, indent=2)
        f.write("\n")
    print(f"wrote {len(manifest)} pads to {args.out}")


if __name__ == "__main__":
    main()
