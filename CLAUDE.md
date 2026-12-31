# Wacoustic: invariants

- No sound files in the repository. Fit and publish only from CC0 recordings and the owner's own; no vendor sound in any fit.
- Key coding stays key = 20 x string + fret, the same as the sample sets, so rules and listening tests serve both.
- Python scripts set UTF-8 on stdout/stderr and on every text file.
- Lessons from ResonantGand's CPU work, for a real-time port: let quiet strings sleep; no helper threads that spin-wait; build with
  GCC or Clang (MSVC was 4-5 times slower there).
- Body resonances are added as independent modes; a body filter made by summing modes as waves cancelled between neighbours on the
  bass prototype.
- A note starts with the pick's touch: note() returns the touch first and lets the note go lead() samples in; play() puts the
  release on the beat and lets the next touch on a string stop the note sounding there. A real-time version has to do the same: the
  host sends the note early by the lead, or the plug-in reports the lead as its latency.
- The owner judges by ear, on the listening page, and writes his comment under the sample. One change per sample, so that the comment
  says what it is about; a model that sounds different gets the next letter in compare.py's VERSION, so that a comment stays with
  the sound it was about. Read his comments before changing the model.
- Licence: GPL-3.0-or-later for the whole repository (the owner, 2026-12-31). `engine/` and `model/` still hold only our own code
  and figures: nothing copied from the shell or from anybody's GPL or AGPL source, and `engine/` uses nothing but the standard
  library. That keeps the owner free to put the guitar into a program of his own under other terms.
- **The engine is the model.** `engine/guitar.cpp` follows `model/guitar.py` line for line; after a change to either, to
  `params.json` or to a figure in guitar.py: `python model/export.py`, build `render`, and `python model/check_engine.py` must say
  so (single notes to 2e-6 of the peak; passages to 3e-3, since the model counts a note's length in fractions of a sample).
  `engine/params.inc` is written by export.py: never by hand.
- The engine runs at 48 kHz only (the shell's resampler does the rest), allocates nothing after its constructor, and works a note's
  figures out in noteOn(), before the touch: nothing in a note may need the rendered note (the touch's level is set against the
  partials, PEAK_DB).
- `Guitar::kLead` (40 ms) is `Product::engineLatencyMs` in product/Product.cpp: change both or neither.
- Saved in projects, so never renamed or reordered: `Product::name` "Wacoustic", the plug-in code WAcG, the controls `guitar_pick`,
  `guitar_tone`, `guitar_decay`, `guitar_body`, `guitar_keys` and their order, the presets' places (their MIDI programs) and names.
  New ones at the end.
- Written into hosts' rules, so never renumbered: controller 20 is how the strokes are played, a state that stays until it is
  sent again; under 43 open, from 43 palm-muted, and from 85 kept for the dead stroke. `prepare()` and CC121 open the hand.
- The shell's rules hold here too (`../../common/CLAUDE.md`): nothing allocated, locked or printed on the audio thread; plain drawn
  controls.
- No chorus on an acoustic guitar (the owner, 2026-12-31): no such effect in the plug-in, none in a preset. Dimension and reverb only.
