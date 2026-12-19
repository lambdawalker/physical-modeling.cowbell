#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["numpy>=1.26,<3"]
# ///
"""Fit one isolated cowbell strike, optionally paired with a softer take."""
import argparse
import wave
from pathlib import Path
import numpy as np


def read(path):
    with wave.open(str(path), 'rb') as f:
        size, rate = f.getsampwidth(), f.getframerate()
        raw = f.readframes(f.getnframes())
        if size == 3:
            b = np.frombuffer(raw, 'u1').reshape(-1, 3).astype('int32')
            data = ((b[:, 2] << 24) | (b[:, 1] << 16) | (b[:, 0] << 8)) >> 8
        else:
            data = np.frombuffer(raw, {1:'u1', 2:'<i2', 4:'<i4'}[size]).astype(float)
        x = data.reshape(-1, f.getnchannels()).mean(axis=1)
    if not len(x):
        raise ValueError('Empty recording')
    x -= x.mean()
    peak = np.abs(x).max()
    if peak < 1:
        raise ValueError('Silent recording')
    x /= peak
    x = x[np.argmax(np.abs(x) > .04):][:rate*6]
    if len(x) < .12*rate:
        raise ValueError('Include at least 120 ms of ringing')
    attack = 1000*np.argmax(np.abs(x[:rate//50]) > .6)/rate
    return x, rate, np.clip(attack, .05, 6)


def modes(x, rate):
    y = x[:int(rate*.24)]
    # Preserve the early transient while tapering the far end of the window.
    spectrum = abs(np.fft.rfft(y*np.hanning(2*len(y))[len(y):], rate))
    peaks = np.where((spectrum[1:-1] > spectrum[:-2]) & (spectrum[1:-1] > spectrum[2:]))[0]+1
    selected = []
    for f in peaks[np.argsort(-spectrum[peaks])]:
        if 90 < f < min(16000, rate*.45) and all(abs(f-g)>32 for g in selected):
            selected.append(f)
            if len(selected) == 8:
                break
    if not selected:
        raise ValueError('No resonant peaks found')
    return sorted(selected)


def measure(x, rate, frequencies):
    n = int(rate*.05)
    blocks = np.lib.stride_tricks.sliding_window_view(x, n)[::max(1,n//5)]
    t = (np.arange(len(blocks))*.01+.025)
    basis = np.hanning(n)[:,None]*np.exp(-2j*np.pi*np.outer(np.arange(n)/rate,frequencies))
    levels = np.abs(blocks@basis)
    amplitude = levels[:3].max(axis=0)
    decay = []
    for y in levels.T:
        db = 20*np.log10(np.maximum(y,1e-12)/max(y.max(),1e-12))
        start = np.argmax(y[:4])
        end = next((i for i in range(start+3,len(y)) if db[i] < -36),len(y))
        slope = np.polyfit(t[start:end], db[start:end], 1)[0]
        decay.append(np.clip(-60/min(slope,-10),.03,6))
    return amplitude/max(1e-12,amplitude.max()), decay


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('hard', type=Path)
    p.add_argument('--soft', type=Path)
    p.add_argument('--slot', type=int, choices=range(1,9), default=1)
    p.add_argument('--output', type=Path)
    args = p.parse_args()
    x, rate, attack = read(args.hard)
    freq = modes(x,rate)
    amp, decay = measure(x,rate,freq)
    soft, gentle = amp, attack
    if args.soft:
        y, sr, gentle = read(args.soft)
        soft, _ = measure(y,sr,freq)
    rows = [[f,a,d,np.clip(b/max(a,1e-9),0,4)] for f,a,d,b in zip(freq,amp,decay,soft)]
    print('Hz     strength    T60 (s)    soft ratio')
    for row in rows:
        print('%5d  %9.4f  %9.3f  %9.3f' % tuple(row))
    rows.extend([[500,0,1,1]]*(8-len(rows)))
    dest = args.output or Path.home()/'.foundry'/f'fit{args.slot}.txt'
    dest.parent.mkdir(exist_ok=True, parents=True)
    values = [221,*np.ravel(rows),attack,gentle]
    dest.write_text(''.join(f'{v:.9g}\n' for v in values))
    print(f'Attack {attack:.2f} ms, soft {gentle:.2f} ms. Saved {dest}')


if __name__ == '__main__':
    main()
