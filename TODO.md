# TODO

- [x] The owner listened (2026-12-31) and picked variant C for single notes and for strumming ("Bra"): the body fit by energy and
      the pick's touch before the note. That is the model now.
- [ ] 400-1000 Hz is still about 4 dB under the recordings over a passage.
- [ ] The first 30-100 ms: the recordings fall 1.5 dB more than the model there (a snap at the attack the model lacks).
- [ ] The contact figures as a fit step (they are constants from a one-off measurement of 30 notes).
- [ ] Bodies from Mores' archive (model/mores.py, compare.py's third argument): a first swap of the body curve only, on classical
      guitars' bodies. No body ringing of their own yet, and the measured answers are cut at 50 ms.
- [ ] Coupling through the bridge: sympathetic strings and the two-stage decay (not in yet; ResonantGand has it for the piano).
- [ ] Decay by fret, not only by string.
- [ ] Palm mute, slides, hammer-on and pull-off.
- [ ] Dynamics: not from Meta (one take per note, two soft layers about 2 dB apart); from the owner's own guitar, with repeats.
- [ ] Real time: C++ plug-in.
