# SPDX-License-Identifier: GPL-3.0-or-later
"""Measures params.json from Meta Open Sound's steel guitar (CC0), the medium strength.

    python model/fit.py <folder with the INSGuitarSteel_*.wav files>

Per string: inharmonicity, the decay of the partials by frequency, the level. For the whole guitar: the pluck's place and the body
curve (what is left of a partial's strength when the plucked string's own shape is taken out, median by frequency).
"""
import json, sys, wave
from pathlib import Path
import numpy as np
sys.path.insert(0, str(Path(__file__).parent))
import guitar as g

NAMES = ["LowE", "A", "D", "G", "B", "HighE"]
LETTER = ["C", "Cs", "D", "Ds", "E", "F", "Fs", "G", "Gs", "A", "As", "B"]
BINS = np.geomspace(70, 12000, 46)              # for the body curve, about a sixth of an octave
DECAY_BINS = np.geomspace(70, 12000, 14)


def read(path, threshold=0.03):
    with wave.open(str(path), "rb") as w:
        channels, width, rate, n = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()
        raw = w.readframes(n)
    assert rate == g.RATE, rate
    if width == 3:
        d = np.frombuffer(raw, np.uint8).reshape(-1, 3).astype(np.int32)
        v = d[:, 0] | (d[:, 1] << 8) | (d[:, 2] << 16)
        x = np.where(v >= 1 << 23, v - (1 << 24), v) / float(1 << 23)
    else:
        x = np.frombuffer(raw, f"<i{width}") / float(1 << (8 * width - 1))
    x = x.reshape(-1, channels).mean(axis=1)
    onset = int(np.argmax(np.abs(x) > np.abs(x).max() * threshold))
    return x[max(onset - 48, 0):]


def file_of(folder, string, fret, layer="Vel02"):
    n = g.OPEN[string] + fret
    return folder / f"INSGuitarSteel_String{NAMES[string]}_{layer}_{LETTER[n % 12]}{n // 12 - 1}_01.wav"


def partials(x, f0):
    """(k, frequency, strength) of the partials found, and the inharmonicity they lie on."""
    seg = x[int(0.03 * g.RATE):int(0.73 * g.RATE)]
    size = 1 << 18
    win = np.hanning(len(seg))
    spec = np.abs(np.fft.rfft(seg * win, size)) * 2 / win.sum()
    hzbin = g.RATE / size
    b = 5e-5
    for top in (8, 16, 30, 45):
        found = []
        for k in range(1, top + 1):
            fk = k * f0 * np.sqrt((1 + b * k * k) / (1 + b))
            if fk > 11000:
                break
            lo, hi = int((fk - 0.2 * f0) / hzbin), int((fk + 0.2 * f0) / hzbin) + 1
            i = lo + int(np.argmax(spec[lo:hi]))
            if spec[i] > 4 * np.median(spec[lo:hi]):
                found.append((k, i * hzbin, spec[i]))
        k, f, a = (np.array(c, float) for c in zip(*found))
        w = np.sqrt(a)
        coef = np.linalg.lstsq(np.stack([w, w * k * k], 1), w * (f / k) ** 2, rcond=None)[0]
        f0, b = np.sqrt(coef[0] + coef[1]), float(np.clip(coef[1] / coef[0], 0, 5e-4))
    return found, b


def decay(x, f, f0):
    """(sigma per second, strength at the start) of the partial at f."""
    n = int(max(0.05, 4 / f0) * g.RATE) | 1
    x = x[:int(4.0 * g.RATE)]
    z = x * np.exp(-2j * np.pi * f * np.arange(len(x)) / g.RATE)
    win = np.hanning(n)
    size = 1 << int(np.ceil(np.log2(len(z) + n)))
    env = np.abs(np.fft.ifft(np.fft.fft(z, size) * np.fft.fft(win / win.sum(), size)))[n // 2:n // 2 + len(z)] * 2
    at = np.arange(n, len(env) - n, int(0.02 * g.RATE))
    t, a = at / g.RATE, env[at]
    good = a > max(a.max() * 10 ** (-40 / 20), 3e-5)
    stop = int(np.argmin(good)) if not good.all() else len(good)     # up to the first time it is lost
    if stop < 4:
        return None
    slope, start = np.polyfit(t[:stop], np.log(a[:stop]), 1)
    return (float(-slope), float(np.exp(start))) if slope < 0 else None


def by_bin(pairs, bins):
    """Median of the values per frequency bin; empty bins take their neighbours'."""
    f, v = (np.array(c) for c in zip(*pairs))
    centre = np.sqrt(bins[:-1] * bins[1:])
    value = np.array([np.median(v[(f >= lo) & (f < hi)]) if ((f >= lo) & (f < hi)).sum() >= 3 else np.nan for lo, hi in zip(bins, bins[1:])])
    have = ~np.isnan(value)
    return centre, np.interp(np.log(centre), np.log(centre[have]), value[have])


WIDE = np.geomspace(70, 12000, 13)               # about half an octave and more: narrow bands hold no partial in many notes


def bands(x):
    """Level (dB, of the whole note's) per wide band of a note's first second."""
    x = x[:g.RATE]
    spec = np.abs(np.fft.rfft(x * np.linspace(1, 0, len(x)) ** 0.5, 1 << 17)) ** 2
    f = np.fft.rfftfreq(1 << 17, 1 / g.RATE)
    e = np.array([spec[(f >= lo) & (f < hi)].sum() for lo, hi in zip(WIDE, WIDE[1:])])
    return 10 * np.log10(e / e.sum() + 1e-9)


def box(folder, notes, count=3):
    """The body's own resonances, excited by every pluck: what rings under the fundamental of high notes. [(Hz, decay, strength)],
    the strength against the note's strongest partial."""
    size = 1 << 17
    f = np.fft.rfftfreq(size, 1 / g.RATE)
    high = [(read(file_of(folder, s, fr)), g.hz(g.OPEN[s] + fr)) for s, fr, _, _ in notes if g.hz(g.OPEN[s] + fr) > 280]
    spectra = []
    for x, _ in high:
        seg = x[:g.RATE // 2]
        spec = np.abs(np.fft.rfft(seg * np.linspace(1, 0, len(seg)), size))
        spectra.append(spec / spec.max())
    mean = np.median(np.array(spectra), axis=0)
    low = np.where((f > 60) & (f < 240))[0]
    peaks = sorted((i for i in low if mean[i] == mean[i - 40:i + 41].max()), key=lambda i: -mean[i])[:count]   # 15 Hz apart
    modes = []
    for i in peaks:
        found = [d for d in (decay(x, f[i], 80.0) for x, _ in high) if d]
        strengths = []
        for x, f0 in high:
            d, top = decay(x, f[i], 80.0), decay(x, f0, f0)
            if d and top:
                strengths.append(d[1] / top[1])
        if found and strengths:
            modes.append((round(float(f[i]), 1), round(float(np.median([d[0] for d in found])), 2), round(float(np.median(strengths)), 4)))
    print("body resonances (Hz, decay/s, strength):", modes, flush=True)
    return modes


def correct(folder, out, notes, passes=6):
    """The body curve again, by rendering: the medians of single partials left the mids and treble weak, the whole notes say by how much."""
    target = [bands(read(file_of(folder, s, f))) for s, f, _, _ in notes]
    # under a note's fundamental the recording has only the body's own ringing, which box() gives: not the curve's to mend
    target = [np.where(WIDE[1:] > g.hz(g.OPEN[s] + f), w, -99.0) for w, (s, f, _, _) in zip(target, notes)]
    centre = np.sqrt(WIDE[:-1] * WIDE[1:])
    for n in range(passes):
        ratio = []
        for (s, f, _, _), want in zip(notes, target):
            have = bands(g.note(out, s, f, 1.0, 80, 0.0))
            ratio.append((np.where(want > -45, 10 ** (want / 10), np.nan), np.where(want > -45, 10 ** (have / 10), np.nan)))
        # by energy over the notes, not the median of dB: partials that land on a body resonance are much stronger, and a median
        # leaves the mids 4-6 dB weak over a passage (measured)
        wanted, had = (np.nanmean(np.array([r[i] for r in ratio]), axis=0) for i in (0, 1))
        diff = np.clip(np.nan_to_num(10 * np.log10(wanted / had)), -6, 6)
        step = np.interp(np.log(out["body"]["hz"]), np.log(centre), diff)
        out["body"]["db"] = [round(float(v), 2) for v in np.array(out["body"]["db"]) + 0.6 * step]
        print(f"body pass {n + 1}: missing dB per band", " ".join(f"{v:+.0f}" for v in diff), flush=True)


def main():
    folder = Path(sys.argv[1])
    notes = []                                  # (string, fret, B, [(k, f, sigma, strength)])
    for string in range(6):
        for fret in range(20):
            path = file_of(folder, string, fret)
            if not path.exists():
                continue
            x, f0 = read(path), g.hz(g.OPEN[string] + fret)
            found, b = partials(x, f0)
            measured = []
            for k, f, _ in found:
                d = decay(x, f, f0)
                if d:
                    measured.append((k, f, d[0], d[1]))
            notes.append((string, fret, b, measured))
        print(f"string {NAMES[string]}: {sum(n[0] == string for n in notes)} notes", flush=True)

    # the pluck's place: the one that leaves the smoothest rest over each note's partials
    def rest(pluck, fret, measured):
        return [20 * np.log10(a / (g.pluck_shape(k, pluck, fret) + 0.02 / k)) for k, _, _, a in measured]
    places = np.arange(0.07, 0.20, 0.0025)
    score = [np.median([np.std(np.diff(rest(p, fret, m))) for _, fret, _, m in notes if len(m) > 4]) for p in places]
    pluck = float(places[int(np.argmin(score))])

    pairs, level = [], []
    for string, fret, _, m in notes:
        r = rest(pluck, fret, m)
        mid = np.median(r)
        level.append((string, mid))
        pairs += [(f, v - mid) for (_, f, _, _), v in zip(m, r)]
    body_hz, body_db = by_bin(pairs, BINS)

    strings = []
    for string in range(6):
        mine = [n for n in notes if n[0] == string]
        hz_, sigma = by_bin([(f, s) for _, _, _, m in mine for _, f, s, _ in m], DECAY_BINS)
        strings.append({"B": float(np.median([b / 4 ** (fret / 12) for _, fret, b, _ in mine])),
                        "level_db": round(float(np.median([v for s, v in level if s == string])), 2),
                        "decay_hz": [round(float(v), 1) for v in hz_], "decay": [round(float(v), 3) for v in sigma]})
    out = {"source": "Meta Open Sound, Meta Steel Guitar 1.0.1 (CC0), Vel02", "pluck": round(pluck, 4), "strings": strings,
           "body": {"hz": [round(float(v), 1) for v in body_hz], "db": [round(float(v), 2) for v in body_db]}}
    out["box"] = box(folder, notes)
    correct(folder, out, notes)
    g.PARAMS.write_text(json.dumps(out, indent=1), encoding="utf-8")
    print(f"pluck {pluck:.3f} m;", "B per string:", " ".join(f"{s['B']:.1e}" for s in strings))


if __name__ == "__main__":
    main()
