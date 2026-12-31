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
- [ ] Asked for by a host that plays arranger styles (2026-12-31), most useful first: a soft strum noise without pitch (on keys of
      its own or as a control: in such styles it carries the rhythm between the chords); palm mute and dead note by key switch or
      controller; a 12-string; a high-strung guitar. And a rule for notes outside E2 to B5, which are silent today.
- [ ] Dynamics: not from Meta (one take per note, two soft layers about 2 dB apart); from the owner's own guitar, with repeats.
- [ ] The plug-in (2026-12-31: engine, product and tests are in; the engine is the model by check_engine.py):
  - [ ] the owner listens to the plug-in's own render beside the model's;
  - [x] the level against the other W instruments: -23.2 dB on the test chord, as Wpiano's grand (trim 0);
  - [ ] install, and tell the hosts: the preset by string for a strummer, the latency;
  - [x] the shell's change (an engine's own latency, a name that is W from the start) is in Wcommon since c779e43;
  - [ ] played by hand it is 40 ms late: a switch that lets the touch start at the key and the note follow, for live playing;
  - [ ] an installer and a release workflow, as the other W instruments have.
