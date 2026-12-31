# SPDX-License-Identifier: GPL-3.0-or-later
"""Reads Robert Mores' guitar archive (Zenodo 4604577, CC BY 4.0): qualified_selected_impulses.mat.

The matrix is (guitar 1..65, 3 x 48000 samples: hammer at the bridge's bass, centre, treble, channel): channels 0 the impulse hammer,
1-2 the bridge's accelerometers, 3-5 near-field microphones 10 cm over the top (upper east, treble side, bass side).
body(guitar) gives what our model needs of a body: from a force at the bridge to the sound in front of the top.
"""
import struct, sys, zlib
from pathlib import Path
import numpy as np

for s in (sys.stdout, sys.stderr):
    s.reconfigure(encoding="utf-8", errors="replace")

RATE = 48000
TYPES = {1: "i1", 2: "u1", 3: "<i2", 4: "<u2", 5: "<i4", 6: "<u4", 7: "<f4", 9: "<f8"}


def element(data, at):
    """(type, payload, next position) of the MAT-5 data element at `at`."""
    kind, size = struct.unpack_from("<II", data, at)
    if kind >> 16:                                   # the small form: type and size in four bytes, the data in the next four
        return kind & 0xFFFF, data[at + 4:at + 4 + (kind >> 16)], at + 8
    return kind, data[at + 8:at + 8 + size], at + 8 + size + (-size % 8)


def load(path):
    """The one matrix of the file, as numpy (guitar, sample, channel)."""
    data = Path(path).read_bytes()
    kind, payload, _ = element(data, 128)
    if kind == 15:                                   # compressed
        payload = zlib.decompress(payload)
        kind, payload, _ = element(payload, 0)
    assert kind == 14, kind
    at, parts = 0, []
    while at < len(payload) and len(parts) < 4:      # flags, dimensions, name, the numbers
        k, p, at = element(payload, at)
        parts.append((k, p))
    dims = np.frombuffer(parts[1][1], "<i4")
    return np.frombuffer(parts[3][1], TYPES[parts[3][0]]).reshape(dims, order="F")


def body(m, guitar, length=0.030):
    """The body of guitar (1..65) as a spectrum on rfftfreq(RATE): sound pressure per force at the bridge, the three hammer places and
    the three microphones averaged as power. `length`: how much of the answer is kept, the room's first reflections come after it."""
    n, total = int(length * RATE), 0
    f = np.fft.rfftfreq(RATE, 1 / RATE)
    for place in range(3):
        seg = m[guitar - 1, place * RATE:(place + 1) * RATE, :].astype(np.float64)
        start = int(np.argmax(np.abs(seg[:, 0])))
        hammer = np.zeros(RATE); hammer[:96] = seg[max(start - 24, 0):max(start - 24, 0) + 96, 0] * np.hanning(96)
        force = np.abs(np.fft.rfft(hammer)) + 1e-12
        for mic in (3, 4, 5):
            x = np.zeros(RATE)
            cut = seg[max(start - 24, 0):max(start - 24, 0) + n, mic].copy()
            fade = int(0.005 * RATE); cut[-fade:] *= np.linspace(1, 0, fade)
            x[:len(cut)] = cut
            total = total + (np.abs(np.fft.rfft(x)) / force) ** 2
    return f, np.sqrt(total / 9)


if __name__ == "__main__":
    m = load(sys.argv[1])
    print(m.shape, m.dtype, "peak per channel of guitar 1:", np.abs(m[0]).max(axis=0))
