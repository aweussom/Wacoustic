# SPDX-License-Identifier: GPL-3.0-or-later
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


# Measured on Meta's steel guitar (medium strength, 30 notes; 2026-12-31): before a note is let go the pick lies on the string for
# 15-32 ms (median 24), heard as a soft thump 30 dB under the note's peak, mostly under 400 Hz.
CONTACT_MS, CONTACT_DB = (15.0, 32.0), -30.0
CONTACT_HZ, CONTACT_BAND_DB = [100, 200, 400, 800, 1600, 3200, 6400, 12800], [-3, -4, -16, -20, -28, -25, -33]
# The peak of a note's first 100 ms (over 2 ms) lies this far over the rms of its partials once risen: the median of 210 notes (every
# string, frets 0-18, five strengths; from 2.7 to 7.6 dB). So the touch can be set against the note before the note is made, which
# a plug-in must.
PEAK_DB = 4.4
PLANES = ((1.0, 0.0), (0.4, 0.3))               # the string's two planes: level, Hz apart
RISE = 0.0012                                   # seconds: a partial comes in
# The palm of the picking hand on the strings at the bridge (palm mute). It takes this share of a partial at each passing of the
# wave, and this more per kHz of the partial, since it is soft and wide; so what it adds to a partial's decay goes with the note's
# frequency. Figures from reasoning, approved by ear (the owner, 2026-12-31): no recording of a palm mute was at hand.
MUTE = (0.1, 0.3)
# A hand does not mute the same at every stroke: the amount is exp(MUTE_SPREAD z), and z keeps MUTE_STAYS of the last stroke's.
MUTE_SPREAD, MUTE_STAYS = 0.2, 0.5


def lead(string, fret, velocity=80, seed=0):
    """Samples from the pick's touch to the note being let go, for note() with the same arguments."""
    rng = np.random.default_rng(seed + key(string, fret) * 131 + velocity)
    return int(rng.uniform(*CONTACT_MS) * (1.25 - 0.5 * velocity / 127) / 1000 * RATE)


def noise(rng, size=65536):
    """Noise with the touch's spectrum: each band has its share of the energy, whatever its width."""
    spec = np.fft.rfft(rng.standard_normal(size))
    f = np.fft.rfftfreq(size, 1 / RATE)
    gain = np.zeros(len(f))
    for lo, hi, db in zip(CONTACT_HZ, CONTACT_HZ[1:], CONTACT_BAND_DB):
        band = (f >= lo) & (f < hi)
        gain[band] = np.sqrt(10 ** (db / 10) / band.sum())
    return np.fft.irfft(spec * gain, size)


NOISE = noise(np.random.default_rng(1))         # made once; a note takes its piece from a place of its own


def contact(n_lead, rng):
    """The pick on the string: a piece of NOISE that swells a little until the note is let go and dies in a few ms after. Its level
    over the time on the string is 1."""
    n = n_lead + int(0.012 * RATE)
    start = int(rng.uniform(0, len(NOISE) - n))
    x = NOISE[start:start + n].copy()
    t = np.arange(n)
    shape = np.minimum(t / (0.003 * RATE), 1) * (0.7 + 0.3 * np.minimum(t / n_lead, 1))
    shape[n_lead:] *= np.exp(-(t[n_lead:] - n_lead) / (0.003 * RATE))
    x *= shape
    return x / np.sqrt((x[:n_lead] ** 2).mean())


def reached(sigma):
    """How far a partial that dies by sigma a second gets while it comes in: the top of exp(-sigma t) (1 - exp(-t / RISE))."""
    a = sigma * RISE
    return (a / (1 + a)) ** a / (1 + a) if a > 0 else 1.0


def palm(rng, count):
    """The palm's amount for each of `count` strokes, for note()'s mute."""
    z, out = 0.0, []
    for _ in range(count):
        z = MUTE_STAYS * z + np.sqrt(1 - MUTE_STAYS ** 2) * rng.normal()
        out.append(float(np.exp(MUTE_SPREAD * z)))
    return out


def note(p, string, fret, hold, velocity=80, tail=0.3, seed=0, mute=0.0):
    """mute: how much of the palm lies on the string, 0 none and 1 as measured out in MUTE."""
    rng = np.random.default_rng(seed + key(string, fret) * 131 + velocity)
    n_lead = int(rng.uniform(*CONTACT_MS) * (1.25 - 0.5 * velocity / 127) / 1000 * RATE)   # first draw: lead() gives the same
    s = p["strings"][string]
    f0, b = hz(OPEN[string] + fret), s["B"] * 4 ** (fret / 12)      # B grows as the sounding length shrinks
    t = np.arange(int((hold + tail) * RATE)) / RATE
    out = np.zeros_like(t)
    body_f, body_db = np.log(p["body"]["hz"]), np.array(p["body"]["db"])
    soft = (80 - velocity) / 127                                    # params are measured at 80: gentler loses top, harder gains
    risen = 0.0
    for k in range(1, 200):
        fk = k * f0 * np.sqrt((1 + b * k * k) / (1 + b))
        if fk > 12000:
            break
        amp = (pluck_shape(k, p["pluck"], fret) + 0.02 / k) * 10 ** (np.interp(np.log(fk), body_f, body_db) / 20)
        amp *= np.exp(-soft * min(fk, 5000) / 2500)
        own = np.interp(np.log(fk), np.log(s["decay_hz"]), s["decay"])
        sigma = own + f0 * mute * (MUTE[0] + MUTE[1] * fk / 1000)
        # the stroke is the same under the palm: a partial starts where an open one does, though it dies while it comes in
        up = reached(own) / reached(sigma) if mute > 0 else 1.0
        risen += sum(level * level for level, _ in PLANES) * amp * amp / 2
        for level, detune in PLANES:
            env = np.exp(-sigma * t) * (1 - np.exp(-t / RISE))
            out += level * amp * up * env * np.sin(2 * np.pi * (fk + detune) * t + rng.uniform(0, 0.3))
    top = max((pluck_shape(k, p["pluck"], fret) * 10 ** (np.interp(np.log(k * f0), body_f, body_db) / 20) for k in (1, 2, 3)))
    for mode_hz, mode_decay, strength in p.get("box", []):          # the body's own ringing: the same at every note
        out += strength * top * np.exp(-mode_decay * t) * (1 - np.exp(-t / 0.002)) * np.sin(2 * np.pi * mode_hz * t)
    off = t > hold
    out[off] *= np.exp(-(t[off] - hold) * 30)                       # the hand stops the string
    n = min(len(out), int(0.01 * RATE))
    out[-n:] *= np.linspace(1, 0, n)
    gain = 10 ** (s["level_db"] / 20) * (velocity / 80) ** 0.8
    out *= gain
    pre = contact(n_lead, rng) * np.sqrt(risen) * gain * 10 ** ((PEAK_DB + CONTACT_DB) / 20)
    whole = np.concatenate([np.zeros(n_lead), out])                 # the note is let go n_lead samples in
    whole[:len(pre)] += pre[:len(whole)]
    return whole


def play(p, events, length):
    """events: (the time a note is let go in s, string, fret, velocity) and, for a palm-muted note, note()'s mute after them. The
    pick's touch comes before that time, and stops the note the string was sounding."""
    out = np.zeros(int(length * RATE))
    events = sorted(events)
    leads = [lead(e[1], e[2], e[3], i) for i, e in enumerate(events)]
    for i, (at, string, fret, velocity, *mute) in enumerate(events):
        later = [e[0] - leads[j] / RATE for j, e in enumerate(events) if j > i and e[1] == string]
        x = note(p, string, fret, (later[0] if later else length) - at, velocity, 0.08, i, *mute)
        a = int(at * RATE) - leads[i]
        if a < 0:
            x, a = x[-a:], 0
        x = x[:len(out) - a]
        out[a:a + len(x)] += x
    return out
