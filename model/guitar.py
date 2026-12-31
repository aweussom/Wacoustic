# SPDX-License-Identifier: MIT
"""A steel-string acoustic guitar from modal strings: each partial is a damped sine.

The string physics (inharmonicity, two polarisations, losses that rise with frequency) follows the Wbass prototype, which took it from
ResonantGand (MIT, see CREDITS.md). What a partial starts at and how fast it dies come from params.json, which fit.py measures from
CC0 recordings. Notes are named by string and fret, as a guitar is played: key = 20 * string + fret, string 0 the low E.
"""
import json, sys
from pathlib import Path
import numpy as np

for s in (sys.stdout, sys.stderr):
    s.reconfigure(encoding="utf-8", errors="replace")

RATE = 48000
SCALE = 0.648                                   # metres, open string
OPEN = [40, 45, 50, 55, 59, 64]                 # E2 A2 D3 G3 B3 E4
PARAMS = Path(__file__).with_name("params.json")


def hz(note):
    return 440.0 * 2 ** ((note - 69) / 12)


def key(string, fret):
    return 20 * string + fret


def pluck_shape(k, pluck, fret):
    """The bridge force of partial k of a string plucked `pluck` metres from the bridge and stopped at `fret`."""
    return np.abs(np.sin(k * np.pi * pluck / (SCALE * 2 ** (-fret / 12)))) / k


def load():
    return json.loads(PARAMS.read_text(encoding="utf-8"))


def note(p, string, fret, hold, velocity=80, tail=0.3, seed=0):
    rng = np.random.default_rng(seed + key(string, fret) * 131 + velocity)
    s = p["strings"][string]
    f0, b = hz(OPEN[string] + fret), s["B"] * 4 ** (fret / 12)      # B grows as the sounding length shrinks
    t = np.arange(int((hold + tail) * RATE)) / RATE
    out = np.zeros_like(t)
    body_f, body_db = np.log(p["body"]["hz"]), np.array(p["body"]["db"])
    soft = (80 - velocity) / 127                                    # params are measured at 80: gentler loses top, harder gains
    for k in range(1, 200):
        fk = k * f0 * np.sqrt((1 + b * k * k) / (1 + b))
        if fk > 12000:
            break
        amp = (pluck_shape(k, p["pluck"], fret) + 0.02 / k) * 10 ** (np.interp(np.log(fk), body_f, body_db) / 20)
        amp *= np.exp(-soft * min(fk, 5000) / 2500)
        sigma = np.interp(np.log(fk), np.log(s["decay_hz"]), s["decay"])
        for level, detune in ((1.0, 0.0), (0.4, 0.3)):              # two planes, slightly apart in pitch
            env = np.exp(-sigma * t) * (1 - np.exp(-t / 0.0012))
            out += level * amp * env * np.sin(2 * np.pi * (fk + detune) * t + rng.uniform(0, 0.3))
    top = max((pluck_shape(k, p["pluck"], fret) * 10 ** (np.interp(np.log(k * f0), body_f, body_db) / 20) for k in (1, 2, 3)))
    for mode_hz, mode_decay, strength in p.get("box", []):          # the body's own ringing: the same at every note
        out += strength * top * np.exp(-mode_decay * t) * (1 - np.exp(-t / 0.002)) * np.sin(2 * np.pi * mode_hz * t)
    off = t > hold
    out[off] *= np.exp(-(t[off] - hold) * 30)                       # the hand stops the string
    n = min(len(out), int(0.01 * RATE))
    out[-n:] *= np.linspace(1, 0, n)
    return out * 10 ** (s["level_db"] / 20) * (velocity / 80) ** 0.8


def play(p, events, length):
    """events: (start s, string, fret, velocity). A new note on a string stops the one sounding there."""
    out = np.zeros(int(length * RATE))
    events = sorted(events)
    for i, (at, string, fret, velocity) in enumerate(events):
        later = [e[0] for e in events[i + 1:] if e[1] == string]
        x = note(p, string, fret, (later[0] if later else length) - at, velocity, 0.08, i)
        a = int(at * RATE)
        out[a:a + len(x)] += x[:len(out) - a]
    return out
