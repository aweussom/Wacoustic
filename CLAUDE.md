# Wacoustic: invariants

- No sound files in the repository. Fit and publish only from CC0 recordings and the owner's own; no vendor sound in any fit.
- Key coding stays key = 20 x string + fret, the same as the sample sets, so rules and listening tests serve both.
- Python scripts set UTF-8 on stdout/stderr and on every text file.
- Lessons from ResonantGand's CPU work, for a real-time port: let quiet strings sleep; no helper threads that spin-wait; build with
  GCC or Clang (MSVC was 4-5 times slower there).
- Body resonances are added as independent modes; a body filter made by summing modes as waves cancelled between neighbours on the
  bass prototype.
