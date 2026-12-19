#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["av>=14", "numpy>=1.26,<3", "scipy>=1.11,<2"]
# ///
"""Compare dry Foundry renders with selected hits from local demo audio."""
# SPDX-License-Identifier: MIT
import argparse
import os
from pathlib import Path
import subprocess
import tempfile
import wave

import numpy as np

# Profile order from ID 15 onward. Source IDs and strike offsets (milliseconds
# from decoded start) for open mouth and open body. No media is downloaded.
HITS = [
    ("ES-13", "5ZQEX6pJ5-k", [12480, 12702, 12926], [11531, 11756, 11985]),
    ("PCB6", "C9JLqrgUV1s", [11542, 12232, 12917], [7322]),
    ("LP206AVH", "7hWUf7JzD4E", [3143, 3852, 4559], []),
    ("TC-4", "X99IQncMUnU", [2717], [7703]),
    ("CMS 5", "8ecA8hvHhlU", [3665], [3405]),
    ("CMS 6", "0ECo5SuLJWs", [3113], [2853]),
    ("CMS 7", "6ZRykEwYpwI", [2982], [2741]),
    ("Herch 5", "-LoD5W3EG3w", [3267], [3017]),
    ("Herch 7", "mBSdzKmMZVs", [3085], [2818]),
    ("Herch 9", "zUx-mXVNJ-c", [3119], [2865]),
    ("La Rosa 4", "WxMWttxcphU", [4097], [3835]),
    ("La Rosa 5", "AkL5EXoYDWo", [3045], [2783]),
    ("La Rosa 7", "gZ0kZOqWnH0", [2869], [2632]),
    ("ES-12", "n0ECxIL7aIU", [], [887]),
    ("ES-3", "n0ECxIL7aIU", [], [1920]),
    ("ES-8", "n0ECxIL7aIU", [], [2951]),
    ("ES-14", "n0ECxIL7aIU", [], [3976]),
    ("ES-10", "n0ECxIL7aIU", [], [5037]),
    ("ES-11", "n0ECxIL7aIU", [], [6088]),
    ("ES-17", "n0ECxIL7aIU", [], [7139]),
]


def render():
    source = Path(__file__).resolve().parent
    with tempfile.TemporaryDirectory() as folder:
        exe = Path(folder) / "render"
        subprocess.run([os.getenv("CXX", "c++"), "-std=c++20", "-O2", "-I", source.parent,
                        source / "reference-render.cpp", "-o", exe], check=True)
        return np.frombuffer(subprocess.check_output([exe]), np.float32).reshape(-1, 2, 48000)


def demo(models, path):
    notes = models[15:15 + len(HITS)].copy()
    notes[:, :, -1440:] *= np.linspace(1, 0, 1440)
    with wave.open(str(path), "wb") as output:
        output.setparams((1, 2, 48000, 0, "NONE", ""))
        output.writeframes((notes * (30000 / np.max(abs(notes)))).astype("<i2").tobytes())


def decode(folder, key):
    import av
    files = [p for p in folder.iterdir() if key in p.stem and p.is_file()]
    if len(files) != 1:
        raise ValueError(f"Expected one audio file with {key} in its name in {folder}")
    with av.open(str(files[0])) as source:
        converter = av.AudioResampler(format="fltp", layout="mono", rate=48000)
        return np.concatenate([out.to_ndarray().ravel() for frame in source.decode(audio=0)
                               for out in converter.resample(frame)])


def spectrum(samples):
    from scipy.ndimage import gaussian_filter1d
    windows = []
    for start, end in [(0, 20), (18, 65), (60, 110), (110, 158)]:
        segment = samples[start * 48:end * 48]
        fft = np.fft.rfft(segment * np.hanning(len(segment)), 4800)
        windows.append(gaussian_filter1d(abs(fft[:900]) / len(segment), 1.8))
    vector = np.concatenate(windows)
    return vector / np.linalg.norm(vector)


def peak(x):
    fft = np.fft.rfft(x[:5200] * np.hanning(5200), 48000)
    return np.argmax(abs(fft[270:9000])) + 270


def compare(models, folder):
    spectra = np.array([[spectrum(x) for x in pair] for pair in models])
    peaks = np.array([[peak(x) for x in pair] for pair in models])
    rows = []
    previous = None
    for i, (name, key, mouth, body) in enumerate(HITS, start=15):
        if previous != key:
            clip = decode(folder, key)
            previous = key
        for art, strikes in enumerate([mouth, body]):
            for ms in strikes:
                hit = clip[ms * 48:(ms + 158) * 48]
                if len(hit) != 158 * 48:
                    raise ValueError(f"Short source for {name} at {ms} ms")
                scores = spectra[:, art] @ spectrum(hit)
                errors = abs(peaks[:, art] - peak(hit))
                rows.append((max(scores[:15]), scores[i], min(errors[:15]), errors[i]))
                print(f"{name:10} {'body' if art else 'mouth':5} {ms:5} ms  "
                      f"{rows[-1][0]:.3f} -> {rows[-1][1]:.3f}")
    results = np.array(rows)
    print(len(rows), "hits, mean similarity", results[:, :2].mean(axis=0))
    print("Median absolute peak error (Hz)", np.median(results[:, 2:], axis=0))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--audio", type=Path, help="Local reference audio directory")
    parser.add_argument("--demo", type=Path, help="Save a synthesized WAV")
    args = parser.parse_args()
    if not (args.demo or args.audio):
        parser.error("Supply --demo, --audio or both")
    models = render()
    if args.demo:
        demo(models, args.demo)
    if args.audio:
        compare(models, args.audio)
