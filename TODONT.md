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
