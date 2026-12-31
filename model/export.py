# SPDX-License-Identifier: GPL-3.0-or-later
"""Writes engine/params.inc, the model's figures for the C++ engine, from params.json and guitar.py.

    python model/export.py            # writes it
    python model/export.py --check    # fails if the file is not what would be written
"""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import guitar as g

OUT = Path(__file__).parent.parent / "engine" / "params.inc"


def numbers(values):
    return "{" + ", ".join(repr(float(v)) for v in values) + "}"


def text():
    p = g.load()
    strings, points = p["strings"], len(p["strings"][0]["decay_hz"])
    assert len(strings) == len(g.OPEN) and all(len(s["decay_hz"]) == len(s["decay"]) == points for s in strings)
    bands = len(g.CONTACT_BAND_DB)
    lines = [
        "// Made by model/export.py from model/params.json and model/guitar.py's figures. Do not edit: run the script again.",
        f"// The recordings the figures are fitted to: {p['source']}",
        f"constexpr double kScale = {g.SCALE!r};",
        f"constexpr int kOpen[{len(g.OPEN)}] = {{{', '.join(str(n) for n in g.OPEN)}}};",
        f"constexpr double kContactMs[2] = {numbers(g.CONTACT_MS)};",
        f"constexpr double kContactDb = {float(g.CONTACT_DB)!r};",
        f"constexpr int kContactBands = {bands};",
        f"constexpr double kContactHz[{bands + 1}] = {numbers(g.CONTACT_HZ)};",
        f"constexpr double kContactBandDb[{bands}] = {numbers(g.CONTACT_BAND_DB)};",
        f"constexpr double kPeakDb = {float(g.PEAK_DB)!r};",
        f"constexpr int kPlanes = {len(g.PLANES)};",
        f"constexpr double kPlaneLevel[{len(g.PLANES)}] = {numbers(level for level, _ in g.PLANES)};",
        f"constexpr double kPlaneHz[{len(g.PLANES)}] = {numbers(hz for _, hz in g.PLANES)};",
        f"constexpr double kRise = {float(g.RISE)!r};",
        f"constexpr double kMute[2] = {numbers(g.MUTE)};",
        f"constexpr double kMuteSpread = {float(g.MUTE_SPREAD)!r};",
        f"constexpr double kMuteStays = {float(g.MUTE_STAYS)!r};",
        f"constexpr double kPluck = {float(p['pluck'])!r};",
        f"constexpr int kBodyPoints = {len(p['body']['hz'])};",
        f"constexpr double kBodyHz[{len(p['body']['hz'])}] = {numbers(p['body']['hz'])};",
        f"constexpr double kBodyDb[{len(p['body']['db'])}] = {numbers(p['body']['db'])};",
        f"constexpr int kBoxModes = {len(p['box'])};",
        f"constexpr double kBox[{max(1, len(p['box']))}][3] = {{{', '.join(numbers(m) for m in p['box']) or '{0.0, 0.0, 0.0}'}}}; // Hz, decay per s, strength",
        f"constexpr int kDecayPoints = {points};",
        f"constexpr double kB[{len(strings)}] = {numbers(s['B'] for s in strings)};",
        f"constexpr double kLevelDb[{len(strings)}] = {numbers(s['level_db'] for s in strings)};",
        f"constexpr double kDecayHz[{len(strings)}][{points}] = {{{', '.join(numbers(s['decay_hz']) for s in strings)}}};",
        f"constexpr double kDecay[{len(strings)}][{points}] = {{{', '.join(numbers(s['decay']) for s in strings)}}};",
    ]
    return "\n".join(lines) + "\n"


if __name__ == "__main__":
    if "--check" in sys.argv:
        if not OUT.exists() or OUT.read_text(encoding="utf-8") != text():
            sys.exit(f"{OUT} is not what model/export.py would write: run it")
        print("engine/params.inc is up to date")
    else:
        OUT.write_text(text(), encoding="utf-8", newline="\n")
        print(f"wrote {OUT}")
