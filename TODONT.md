# TODONT

- **Body curve from the medians of single partials alone.** Verdict: too dark. The mids and treble were 5-10 dB weak; correcting by
  rendering whole notes and comparing bands fixes it.
- **Correcting the curve in sixth-octave bands, or under a note's fundamental.** Verdict: diverges. Narrow bands hold no partial in many
  notes, and under the fundamental the recording has the body's own ringing, which no curve on the partials can make. Half-octave-and-up
  bands above the fundamental, and the body resonances as their own modes.
- **Pick noise as "what the recording's first 10-30 ms have over the model's".** Verdict: measures nothing. The model's start was the
  louder one by 19-29 dB in every band: the recordings start with the pick lying on the string (a soft thump for about 24 ms), and only
  then let the note go. Measure the touch and the rise by themselves, aligned at the steepest rise.
- **Body curve by the median of dB over the notes.** Verdict: leaves the mids and treble weak over a passage (4-6 dB at 400 Hz-6 kHz).
  Partials that land on a body resonance are far stronger than the median; fitting by energy over the notes gets within 2 dB above 1 kHz.
- **Two planes with different losses (the strong one dying 1.35 times faster, the weak one 0.6) and each partial's decay spread at
  random, to get a two-stage decay.** Verdict: no. The owner heard "ducking" a short time after the attack, and a nylon-string guitar.
  Measured on twelve single notes: 16.4 dB down at 0.8 s against 12.1 dB in the recordings and 12.3 dB in the first version. The
  measured decay is already the whole note's; a two-stage decay has to keep that sum, and belongs with the bridge coupling.
- **A slower rise of each partial, as measured on the recordings (10 to 90 % in about 10 ms up to 1.6 kHz, 6 ms up to 6.4 kHz, under
  2 ms above; the model's is 1.2 ms everywhere).** Verdict: not picked. Heard by itself as variant D beside C (the same without it), the
  owner wrote "Bra" under C and nothing under D (2026-12-31). The code is taken out; a time constant by frequency in note()'s
  envelope, 4 ms at 1.6 kHz, 2.5 ms at 3.2 kHz, 0.8 ms at 8 kHz, was the whole of it.
- **The touch's level set against the peak of the rendered note (the first version of the pick's touch).** Verdict: not in real
  time. The touch comes before the note, so the note would have to be rendered ahead: 100 ms of up to 290 partials at every
  note-on, on the audio thread. The peak lies 4.4 dB over the rms of the note's partials once risen (median of 210 notes, from 2.7
  to 7.6 dB), and that is known at the note-on: PEAK_DB. The sound moved by 35 dB under itself, all of it in the touch.
- **The touch's noise made anew for every note (8192 normal numbers, two FFTs).** Verdict: no. About half a millisecond at every
  note-on, six at once in a chord, on the audio thread. One table made once, and a note takes its piece from a place of its own.
- **A latency of its own for each note (the note sounds when the pick lets go, 11 to 40 ms after the note-on).** Verdict: no. It
  is how the first samples were (the recordings start with the touch), and a strum's strings then land up to tens of ms from where
  they were asked. Every note sounds 40 ms after its note-on, the touch inside that time, and the host is told.
- **A hand's damping that only rises with the partial's frequency (dead and palm-muted strokes, the first trial, 2026-12-31).**
  Verdict: not kept, before anybody listened. A dead stroke was an open one with 120 + 0.15 per Hz added to every partial's decay
  [1/s], a palm mute with 15 + 0.085 per Hz. Nothing of the string was left but the body's thump: a dead stroke's first 30 ms had
  its centre at 160-250 Hz on every string (an open high E: 810 Hz) and its peak 5-10 dB under the open stroke's, because the
  high partials died faster than the 1.2 ms they take to rise. A finger lying on a string takes its share at each passing of the
  wave, the same of every partial, so what it adds goes with the note's frequency, not the partial's; and the partial must start
  where an open one does. That is the trial in TODO.
- **A dead stroke as the note dying fast: every partial loses 1.2 at each passing of the wave (trial A, 2026-12-31).** Verdict:
  very wrong alone; the owner heard "white noise or something" in two bars of dead sixteenths. Between open strokes, on beats two
  and four, the same stroke was "fairly good": the chord covers it. Measured on one downstroke over six strings: the partials die
  within about 10 ms on the low E and 3 ms on the high, so six strings 12 ms apart make one burst of some 70 ms with no pitch in
  it, and what is left after it is the two body resonances (of a single dead string, everything above 400 Hz lies 25-45 dB under
  them). The pick's touch is 20 dB under the rest, so it is not the noise he heard. A second attempt, the open string under three
  fingers, each taking most where a partial moves and little at its nodes, measured the same on all of this and was not put
  before him. Not a third guess: a recording to go by first.
  **Update 2026-12-31:** with the body's own ringing in the mids under the same stroke (trial C: 19 modes from 258 to 1465 Hz,
  as strong as the recordings have them between a note's partials) it was "Bra" between open strokes, and alone still no
  guitar: "I do not know what it sounds like, but an acoustic guitar it is not". The ringing is measured and may stay; the dead
  stroke by itself waits for a recording of one on a flat-top.
