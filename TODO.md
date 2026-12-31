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
- [ ] Dead and palm-muted strokes (2026-12-31): a first trial is on the listening page for the owner, not in the model yet. The
      hand adds to a partial's decay the note's frequency times what it takes at each passing of the wave: a finger on the string
      1.2 of every partial, the palm at the bridge 0.1 and 0.3 more per kHz. Figures from reasoning, with no recording to fit: the
      owner's ears decide. Then: guitar.py, the engine, and how a host asks for them (a controller before the stroke, or key switches).
- [ ] Slides, hammer-on and pull-off, harmonics.
- [ ] Level from note to note (2026-12-31, 119 notes, 0.5 s rms): the recordings span 27 dB, the model 19 dB, so it is evener than
      the guitar it was fitted to, and the loud notes are the body's (G#2 on 104 Hz, F#3 on 188 Hz). Note by note the model is
      2.6 dB rms from the recordings, the worst 8 dB (high E string, frets 7 and 11), and F#3 to G3 steps 6.5 dB where the
      recordings step 2. If it is heard in a mix: a control that evens the notes out.
- [ ] Asked for by a host that plays arranger styles (2026-12-31), most useful first: a soft strum noise without pitch (on keys of
      its own or as a control: in such styles it carries the rhythm between the chords); palm mute and dead note by key switch or
      controller; a 12-string; a high-strung guitar. And a rule for notes outside E2 to B5, which are silent today.
- [ ] Dynamics: not from Meta (one take per note, two soft layers about 2 dB apart); from the owner's own guitar, with repeats.
- [ ] The plug-in (2026-12-31: engine, product and tests are in; the engine is the model by check_engine.py):
  - [ ] the owner listens to the plug-in's own render beside the model's;
  - [x] the level against the other W instruments: -23.2 dB on the test chord, as Wpiano's grand (trim 0);
  - [x] installed and the hosts told (2026-12-31); two hosts measured the note at the latency it reports, to 0.6 ms;
  - [ ] a list of one (the one instrument) told the host 0 / 0 as its value: mended in Wcommon's working copy, with a test;
  - [x] the shell's change (an engine's own latency, a name that is W from the start) is in Wcommon since c779e43;
  - [ ] played by hand it is 40 ms late: a switch that lets the touch start at the key and the note follow, for live playing;
  - [ ] an installer and a release workflow, as the other W instruments have.
