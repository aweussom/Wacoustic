# SPDX-License-Identifier: GPL-3.0-or-later
"""Is the C++ engine the model? Plays the same notes through both and compares them sample for sample.

    python model/check_engine.py <render.exe>

The engine draws a note's random figures (the pick's time on the string, the partials' phases, the touch's place in the noise) from a
generator of its own, and makes its own noise for the touches; here the model is given both, so that the two can be the same.
"""
import subprocess, sys, tempfile
from pathlib import Path
import numpy as np
sys.path.insert(0, str(Path(__file__).parent))
import guitar as g, compare, export

MASK = (1 << 64) - 1


class Mix:
    """SplitMix64, as engine/guitar.cpp's Random."""

    def __init__(self, seed):
        self.state = int(seed) & MASK

    def next(self):
        self.state = (self.state + 0x9E3779B97F4A7C15) & MASK
        z = self.state
        z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK
        z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK
        return z ^ (z >> 31)

    def uniform(self, low=0.0, high=1.0):
        return low + (high - low) * ((self.next() >> 11) / 9007199254740992.0)

    def normal(self):
        u, angle = self.uniform(), 2 * np.pi * self.uniform()
        return np.sqrt(-2 * np.log(1 - u)) * np.cos(angle)


def run(exe, *args):
    done = subprocess.run([str(exe), *map(str, args)], capture_output=True, text=True, encoding="utf-8")
    if done.returncode:
        sys.exit(f"{exe} {' '.join(map(str, args))}: {done.stderr.strip()}")
    return done.stdout


def play(exe, folder, frames, lines):
    (folder / "events.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    run(exe, "play", folder / "out.f32", frames, folder / "events.txt")
    return np.fromfile(folder / "out.f32", "<f4").astype(float)


def main():
    exe = Path(sys.argv[1])
    failed = []
    if export.OUT.read_text(encoding="utf-8") != export.text():
        sys.exit("engine/params.inc is not what model/export.py would write: run it, and build the engine again")
    p = g.load()
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)

        # the engine's noise has the model's spectrum
        run(exe, "noise", folder / "noise.f64")
        noise = np.fromfile(folder / "noise.f64", "<f8")
        power, f = np.abs(np.fft.rfft(noise)) ** 2, np.fft.rfftfreq(len(noise), 1 / g.RATE)
        bands = np.array([power[(f >= lo) & (f < hi)].sum() for lo, hi in zip(g.CONTACT_HZ, g.CONTACT_HZ[1:])])
        off = 10 * np.log10(bands / bands.sum()) - (np.array(g.CONTACT_BAND_DB) - 10 * np.log10((10 ** (np.array(g.CONTACT_BAND_DB) / 10)).sum()))
        print("the touch's noise, dB from the model's band levels:", " ".join(f"{v:+.2f}" for v in off))
        if len(noise) != len(g.NOISE) or np.abs(off).max() > 1.5:
            failed.append("noise")

        g.NOISE = noise
        np.random.default_rng = Mix

        # single notes: struck, held for a second, stopped by the hand
        hold, tail, worst = g.RATE, 0.3, 0.0
        assert int((hold / g.RATE + tail) * g.RATE) == hold + int(tail * g.RATE)
        for string in range(6):
            for fret in (0, 5, 12, 19):
                for velocity in (35, 80, 120):
                    model = g.note(p, string, fret, hold / g.RATE, velocity, tail)
                    lead = g.lead(string, fret, velocity)
                    frames = 1920 + len(model) - lead + 200
                    engine = play(exe, folder, frames, [f"on 0 {string} {fret} {velocity}", f"off {hold} {string} {fret}"])
                    padded = np.zeros(frames)
                    padded[1920 - lead:1920 - lead + len(model)] = model
                    worst = max(worst, np.abs(engine - padded).max() / np.abs(model).max())
        print(f"72 single notes: the largest difference is {worst:.1e} of the note's peak")
        if worst > 2e-6:
            failed.append("single notes")

        # the same under the palm, a little, as measured out and a lot
        worst = 0.0
        for string in range(6):
            for fret in (0, 5, 12, 19):
                for mute in (0.6, 1.0, 1.5):
                    model = g.note(p, string, fret, hold / g.RATE, 80, tail, 0, mute)
                    lead = g.lead(string, fret, 80)
                    frames = 1920 + len(model) - lead + 200
                    engine = play(exe, folder, frames, [f"mute 0 {string} {fret} 80 {mute!r}", f"off {hold} {string} {fret}"])
                    padded = np.zeros(frames)
                    padded[1920 - lead:1920 - lead + len(model)] = model
                    worst = max(worst, np.abs(engine - padded).max() / np.abs(model).max())
        print(f"72 palm-muted notes: the largest difference is {worst:.1e} of the note's peak")
        if worst > 2e-6:
            failed.append("palm-muted notes")

        # the palm's amount from stroke to stroke
        amounts = g.palm(Mix(2), 24)
        told = [float(line) for line in run(exe, "palm", 24).split()]
        worst = max(abs(a - b) for a, b in zip(amounts, told)) if len(told) == 24 else 1.0
        print(f"the palm's amount for 24 strokes, from {min(amounts):.2f} to {max(amounts):.2f}: the largest difference is {worst:.1e}")
        if worst > 1e-12:
            failed.append("the palm's amounts")

        # passages: the next touch on a string stops the note before it. The model knows a note's length when it starts it and
        # counts it in fractions of a sample; the engine learns it at the next touch, in whole samples
        fast = [(0.25 + 0.05 * i, 2, i % 5, 60 + 5 * (i % 9)) for i in range(40)]
        # palm-muted eighths on the three low strings, an open stroke at the end of each bar
        chug = [(0.25 + 0.3 * i + 0.006 * j, j, fret, 95 if i % 4 == 0 else 78) + (() if i % 8 == 7 else (amounts[i],))
                for i in range(16) for j, fret in enumerate((0, 2, 2))]
        for name, (events, length) in (("strumming", compare.strum()), ("one string, 20 notes a second", (fast, 2.5)),
                                       ("palm-muted eighths", (chug, 5.6))):
            events = sorted(events)
            model = g.play(p, events, length)
            lines = [f"on {int(at * g.RATE)} {string} {fret} {velocity}" if not mute else f"mute {int(at * g.RATE)} {string} {fret} {velocity} {mute[0]!r}"
                     for at, string, fret, velocity, *mute in events]
            engine = play(exe, folder, len(model) + 1920, lines)[1920:]
            worst = np.abs(engine - model).max() / np.abs(model).max()
            print(f"{name}: {len(events)} notes, the largest difference is {worst:.1e} of the peak")
            if worst > 3e-3:
                failed.append(name)
    if failed:
        sys.exit("NOT the same: " + ", ".join(failed))
    print("the engine is the model")


if __name__ == "__main__":
    main()
