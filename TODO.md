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
- [x] Palm mute (2026-12-31): in the model (note()'s mute, MUTE), the engine (noteOn's mute, palm()) and the plug-in (controller
      20: under 43 open, from 43 palm-muted, until it is sent again). The palm adds to a partial's decay the note's frequency
      times what it takes at each passing of the wave, 0.1 and 0.3 more per kHz, and the amount moves by about 20 % from stroke
      to stroke, half of it staying to the next. Figures from reasoning, approved by ear ("Bra", then with the spread
      "Godkjent").
- [ ] The dead stroke (2026-12-31): not in the model. Trial A (the note dying fast) was fairly good between open strokes and
      very wrong alone (TODONT). What a dead stroke is, from a CC0 archtop's muted strings (Karoryfer Shinyguitar, microphone):
      the string dies at once and the body rings for 30-50 ms, 10 dB down after 20 ms and 22 after 50, nearly all of it between
      150 and 1000 Hz. The model's body has no ringing of its own above its two low modes. The steel-string recordings have it,
      between the partials of a note's first 85 ms: 19 tops from 258 to 1465 Hz, 30-43 dB under the note, dying by 27-59 a
      second. Trial C starts those modes at every dead stroke. The owner: between open strokes "Bra"; alone "I do not know
      what it sounds like, but an acoustic guitar it is not". So no further trial before he has recorded dead strokes on his
      own guitar (dead strums, each string dead by itself, a few open chords for the level). When there is one that holds
      alone: the modes go into params.json (fit.py) and the engine, and the dead stroke takes the top third of controller 20.
      The same modes under open notes are worth a trial of their own (they may be the 400-1000 Hz and the snap at the attack
      that the two entries above miss).
- [ ] A new engine starts open: when a voicing knob rebuilds the engine, the stroke's state is lost until controller 20 is sent
      again (the shell sends only the pedal to a new engine).
- [ ] Tuning (2026-12-31): the model puts every note on equal temperament. The recorded guitar does not (119 notes: 5 cents of
      spread, frets 1-4 two to seven cents sharp on four of the strings), and the approved strumming with those cents was heard as
      "a tiny bit less sour". The owner tunes with a strobe tuner's sweetened setting for acoustic guitar; a trial with each
      string flat by the figures reported for it (-12, -10, -8, -4, -6, -3 cents, low E to high E; the maker prints none) was
      "all right, vaguely sour in D". It is: those figures take off what a real guitar adds (a fretted, hard-struck string goes
      sharp, the low ones most), and the model adds nothing, so its D chord gets the third 5 cents wider than equal temperament
      has it (root on the D string at -8, third on the high E at -3). Not to be put in as it is. If a tuning goes in: the
      guitar's own measured deviations, or cents per string as a control, new and last.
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
