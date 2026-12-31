# SPDX-License-Identifier: GPL-3.0-or-later
"""Writes the model and the recordings side by side to the listening page: Gitar-*.wav.

    python model/compare.py <Meta steel guitar wav folder> <listening page folder> [<Mores' qualified_selected_impulses.mat>]

With the third argument: the strumming also on bodies from Robert Mores' archive (CC BY 4.0), the body curve swapped.
"""
import sys, wave
from pathlib import Path
import numpy as np
sys.path.insert(0, str(Path(__file__).parent))
import guitar as g, fit, mores

BODIES = {"torres1859": 47, "devoe2018": 21, "fleta1953": 48}


def with_body(p, m, number):
    """p with the body curve of guitar `number` of the archive: its sound per force at the bridge, by the curve's own frequencies and
    at the level the measured curve has from 100 Hz to 5 kHz. Without the first body's own ringing."""
    f, h = mores.body(m, number, 0.05)
    centre = np.array(p["body"]["hz"])
    db = np.array([10 * np.log10((h[(f >= c / 1.06) & (f < c * 1.06)] ** 2).mean()) for c in centre])
    mid = (centre > 100) & (centre < 5000)
    db += np.array(p["body"]["db"])[mid].mean() - db[mid].mean()
    return dict(p, body={"hz": p["body"]["hz"], "db": [float(v) for v in db]}, box=[])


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


# The letter in the model's file names. Give it the next letter when the model changes how it sounds: the listening page keeps the
# owner's comment by file name, and a comment must stay with the sound it was about.
VERSION = "d"


def main():
    folder, page = Path(sys.argv[1]), Path(sys.argv[2])
    events, length = strum()
    p = g.load()
    sounds = {"skala-opptak": np.concatenate([fit.read(fit.file_of(folder, s, f))[:int(1.5 * g.RATE)] for s, f in SCALE_NOTES]),
              "strumming-opptak": sampled(folder, events, length),
              f"skala-modell-{VERSION}": np.concatenate([g.note(p, s, f, 1.4, 80, 0.1)[:int(1.5 * g.RATE)] for s, f in SCALE_NOTES]),
              f"strumming-modell-{VERSION}": g.play(p, events, length)}
    if len(sys.argv) > 3:
        archive = mores.load(sys.argv[3])
        for name, number in BODIES.items():
            sounds[f"strumming-modell-{name}-{VERSION}"] = g.play(with_body(p, archive, number), events, length)
    for name, x in sounds.items():                                   # each as loud as its recording, for a fair comparison
        r = sounds[name.split("-")[0] + "-opptak"]
        sounds[name] = x * np.sqrt((r ** 2).mean() / (x ** 2).mean())
    gain = 0.7 / max(np.abs(x).max() for x in sounds.values())       # one gain for all of them
    for name, x in sounds.items():
        write(page / f"Gitar-{name}.wav", x, gain)
        print(f"Gitar-{name}: {len(x) / g.RATE:.1f} s")


if __name__ == "__main__":
    main()
