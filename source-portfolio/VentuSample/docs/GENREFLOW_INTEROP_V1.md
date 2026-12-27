# GENREFLOW MIDI interoperability v1

**Owner:** VentuSample  
**Exchange format:** Standard MIDI File (SMF) format 1  
**Division:** 480 ticks per quarter note  
**Execution:** offline import only

## Boundary

Reaper supplies the language runtime for the GENREFLOW source fixture. VentuSample owns the canonical product genre-profile schema, offline MIDI import and sound-processing pipeline. The alpha C17 bootstrap exports SMF format 1. This integration compiles a versioned
source fixture and validates its output with the existing bounded parser; it
does not add a MIDI player, sequencer, device host or real-time callback.

## Golden source

- Source: `tests/fixtures/genref/harlem_after_dark.gen`
- Compiled output (created in CI): `tests/fixtures/genref/harlem_after_dark.mid`
- Tempo: 93 BPM
- Meter: 4/4
- Musical key in source: F minor
- Deterministic source seed: 40918
- Expected output: SMF 1, two tracks, 480 PPQ

The MIDI file carries tempo and time-signature metadata plus note-on/note-off
events. MIDI does not preserve the GENREFLOW source seed, genre contract,
harmony semantics, sound samples, plugin state or rendered audio. Keep the
`.gen` source as provenance; CI compiles it rather than checking in a derived
binary.

## Existing parser contract

The test links the existing C11 MIDI parser source directly. It checks format,
track count, PPQ, minimum event count, note events, tempo and meter metadata.
It does not modify the production parser ABI or root workstation build.

The parser remains bounded by its existing limits: 32 MiB input, 256 tracks
and 1,000,000 events. It accepts SMF format 0 and 1, not format 2 or SMPTE
division. It parses bytes supplied by the caller and never opens a MIDI device
or schedules playback.

## Verification

The CI workflow checks out Reaper at the pinned compiler commit, verifies the
source archive checksum, builds and tests the C17 bootstrap, compiles the
fixture and runs this parser test:

```sh
cmake -S tests/genreflow -B build-genref -DCMAKE_BUILD_TYPE=Release
cmake --build build-genref --parallel 2
ctest --test-dir build-genref --output-on-failure
```

WAV/FLAC synthesis, plugin hosting, real-time playback and DAW transport are
outside this integration and remain unimplemented here.
