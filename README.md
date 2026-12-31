# Wacoustic

A steel-string acoustic guitar as a VST3 instrument for Windows 11, computed as it is played: **no samples**. GPL-3.0-or-later.

Early days: it plays and is tested, but there is no installer yet. Build it from source (below).

**What is computed.** Each string is its partials, every one a damped sine: stretched as a stiff string stretches them, in the
string's two planes, dying faster the higher they are. A partial starts at what the pluck gives it, where the pick meets the string,
and what the body makes of it; the body's own resonances ring under every note. And the pick: before a note sounds, it lies on the
string for 11 to 40 ms, and that soft thump is heard, as on a recording. Every figure is measured from recordings of one guitar,
[Meta Open Sound](https://github.com/facebookincubator/Meta-open-sound)'s Meta Steel Guitar (CC0): `model/fit.py` measures them,
`model/guitar.py` is the guitar in some 130 lines of Python, and `engine/guitar.cpp` is the same guitar for real time, sample for sample.

**What it is for.** Strumming open chords, with up- and downstroke response. A stroke is given string by string, a few
milliseconds from one string to the next, so a downstroke (the low string first, across all the strings of the chord) and an
upstroke (the high string first, often only the highest few) differ as they do on a guitar. That is why a key can be a string and
a fret (*Keys* at *Strings*, below): the one who strums says which string, a string struck again stops its old note, and the pick
is heard on every string. Picked single notes and lines play too.

One of the W instruments: it is built with their shared shell, [Wcommon](https://github.com/aweussom/Wcommon) (panel, presets,
reverb, build script), and does not build without it.

## Playing

- **Keys** is a control with two settings.
  *Notes*: a key is its note, E2 to B5, and a chord's notes take strings of their own, as a player's fingers would.
  *Strings*: a key is a string and a fret, for a player or a program that strums: key = 20 x string + fret, string 0 the low E,
  frets 0 to 19.
  The same keys play a sampled guitar in [Wrompler](https://github.com/aweussom/Wrompler): an SFZ file with each string a group
  that stops itself, at key = 20 x string + fret. A strummed part then plays either guitar, unchanged.
- A stroke on a string stops the note that string was sounding. Letting a key go is the hand stopping the string; the sustain
  pedal (CC64) holds. CC11 is expression.
- **Palm mute**: controller 20 is how the strokes are played, and it stays until it is sent again: under 43 open, from 43
  palm-muted (send 0 and 64). A palm-muted stroke starts as an open one and dies fast, the high partials first, and no two
  strokes are muted quite alike. Reset All Controllers (CC121) opens the hand. Values from 85 are kept for the dead stroke.
- **Pick, Tone, Decay, Body**: at 0 the guitar as it was fitted. Every control can be learned to a MIDI controller: right-click it.
- It is dry, with a reverb in the panel that is off from the start. There is no chorus, on purpose.
- **Latency: about 43 ms, told to the host.** So that the notes keep their places although the pick comes before them, every note
  sounds 40 ms after its note-on, the touch inside that time. A host that plays from a track puts the notes where they were
  written. Played by hand, it is that much late.

**Factory presets, with their MIDI program numbers from 0:** 0 Steel-String Guitar, 1 Steel-String Room, 2 Steel-String by String
(*Keys* at *Strings*). A program change loads one only when the parameter **MIDI Program Change** is on; it is off from the start.

Load: 2 to 4 % of one core with all six strings ringing (Ryzen 9 5950X, 48 kHz, 2026-12-31).

## Building

Windows 11. The folder belongs in `instruments/guitar/`, beside `instruments/common` (Wcommon). From `instruments/`, with what
`common/README.md` lists (the Visual Studio 2022 Build Tools with C++, JUCE 9.0.5 in `../../JUCE`):

```
pwsh -File common\build.ps1 guitar\Wacoustic            # build
pwsh -File common\build.ps1 guitar\Wacoustic -Test      # build and test; no sound card or MIDI port is opened
pwsh -File common\build.ps1 guitar\Wacoustic -Install   # build and copy Wacoustic.vst3 to %LOCALAPPDATA%\Programs\Common\VST3
```

## The model

Python with NumPy. The recordings are not in this repository: they are release `meta-steel-guitar-v1.0.1` of Meta Open Sound.

```
python model/fit.py <Meta steel guitar wav folder>                      # measures model/params.json from the recordings
python model/compare.py <Meta steel guitar wav folder> <output folder>  # recordings and model side by side, to listen to
python model/export.py                                                  # the figures for the engine: engine/params.inc
python model/check_engine.py build/render.exe                           # is the engine the model?
```

`check_engine.py` plays the same notes through the model and the engine (`cmake --build build --target render`) and compares them
sample for sample: single notes, open and palm-muted, agree to 2 parts in 10 million, passages to a few in 10 000.

With a third argument, Robert Mores' archive of measured guitar bodies (Zenodo 4604577, CC BY 4.0), `compare.py` also puts the
strings on bodies from it. A first try, and classical guitars' bodies.

## Licence

GPL-3.0-or-later (`LICENSE`). What it is made from, and whose that is: `CREDITS.md`. What was tried and not kept: `TODONT.md`.
