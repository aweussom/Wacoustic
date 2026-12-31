# SPDX-License-Identifier: MIT
"""Writes the model and the recordings side by side to the listening page: Gitar-*.wav.

    python model/compare.py <Meta steel guitar wav folder> <listening page folder>
"""
import sys, wave
from pathlib import Path
import numpy as np
sys.path.insert(0, str(Path(__file__).parent))
import guitar as g, fit

SCALE_NOTES = [(s, f) for s in range(6) for f in (0, 4)]
# string by string frets of open chords, None: not struck
CHORDS = {"G": [3, 2, 0, 0, 0, 3], "C": [None, 3, 2, 0, 1, 0], "D": [None, None, 0, 2, 3, 2], "Em": [0, 2, 2, 0, 0, 0]}


def strum():
    events, t = [], 0.0
    for name in ("G", "C", "D", "G", "Em", "C", "D", "G"):
        for beat, down, velocity in ((0, True, 100), (1, True, 80), (1.5, False, 60), (2.5, False, 65), (3, True, 85), (3.5, False, 60)):
            strings = [s for s in range(6) if CHORDS[name][s] is not None]
            for i, s in enumerate(strings if down else strings[::-1][:4]):
                events.append((t + beat * 0.6 + i * (0.012 if down else 0.008), s, CHORDS[name][s], velocity))
        t += 4 * 0.6
    return events, t + 2.0


def sampled(folder, events, length):
    out = np.zeros(int(length * g.RATE))
    events = sorted(events)
    for i, (at, string, fret, velocity) in enumerate(events):
        later = [e[0] for e in events[i + 1:] if e[1] == string]
        x = fit.read(fit.file_of(folder, string, fret))[:int(((later[0] if later else length) - at + 0.02) * g.RATE)].copy()
        n = min(len(x), int(0.02 * g.RATE))
        x[-n:] *= np.linspace(1, 0, n)
        a = int(at * g.RATE)
        x = x[:len(out) - a]
        out[a:a + len(x)] += x * (velocity / 80) ** 0.8
    return out


def write(path, x, gain):
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(g.RATE)
        w.writeframes((np.clip(x * gain, -1, 1) * 32767).astype("<i2").tobytes())


def main():
    folder, page = Path(sys.argv[1]), Path(sys.argv[2])
    p = g.load()
    rec = np.concatenate([fit.read(fit.file_of(folder, s, f))[:int(1.5 * g.RATE)] for s, f in SCALE_NOTES])
    mod = np.concatenate([g.note(p, s, f, 1.4, 80, 0.1)[:int(1.5 * g.RATE)] for s, f in SCALE_NOTES])
    events, length = strum()
    pairs = {"skala": (rec, mod), "strumming": (sampled(folder, events, length), g.play(p, events, length))}
    for name, (r, m) in pairs.items():
        m = m * np.sqrt((r ** 2).mean() / (m ** 2).mean())           # the same loudness, for a fair comparison
        gain = 0.7 / max(np.abs(r).max(), np.abs(m).max())
        write(page / f"Gitar-{name}-opptak.wav", r, gain)
        write(page / f"Gitar-{name}-modell.wav", m, gain)
        print(f"Gitar-{name}: {len(r) / g.RATE:.1f} s")


if __name__ == "__main__":
    main()
