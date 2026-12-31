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
