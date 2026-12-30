# Pytyliki DSP compatibility migration

The C11 audio-analysis ABI was moved out of Pytyliki because audio generation, DSP,
analysis and genre contracts have one owner: **VentuSample**.

The former implementation is retained only under
`src/native_dsp/compat/pytyliki/` to preserve its versioned ABI while downstream
consumers migrate. It is not linked into the canonical VentuSample engine. The
canonical APIs remain `ventu::analyzeAudio`, integrated loudness analysis and
`ventu::evaluateGenreContract`.

The compatibility target and all original C test vectors are built and executed
by the VentuSample test suite. Pytyliki no longer exports or compiles audio code.
