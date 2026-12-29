# VentuSample Live Humanizer 133 / Reaper

This integration ports the 133-entry registry from `VentuSample_133_Plugins.docx` into VentuSample's native offline audio engine and adds a Reaper-language contract audit.

## Ownership

- **Reaper (.rpr):** reads the versioned registry, validates the 133 entries, the five-value parameter tuple and the offline execution boundary.
- **VentuSample (C++20):** owns the audio buffer, DSP kernels, ordered effect chain, WAV import/export and transactional commit.
- **UI:** Extensions and Resources → **Ventu Live Humanizer — 133 modules**.

Reaper is orchestration and metadata validation here. It does not execute DSP in an audio callback and does not pretend to be the Cockos REAPER host. The original document's `live_humanizer.jsfx` was not supplied, so this patch does not create a broken JSFX reference or claim to ship a VST3/JSFX binary.

## Source fidelity

All 133 names, ordering, descriptions, category assignment and five numeric defaults are copied from the attached registry. The source gives values but does not name the five controls or specify a valid range for P5. The API therefore retains the neutral labels `P1`–`P5`; the adapter accepts P1–P4 in 0..100 and P5 in -1..1 as an explicit implementation boundary, then uses a generic projection (depth, motion, tone, family-dependent space/mix, signed bias). These bounds for P5, labels and projection are VentuSample implementation choices, not terminology inferred from the source. The source defaults are preserved exactly; in particular, `P5 = -0.5` for all entries.

## DSP maturity and limits

The catalogue has 133 stable IDs routed through seven category DSP families with module-specific variants and deterministic seeds. It is a useful, executable audio-domain humanization rack, not 133 independent low-level DSP algorithms. Timing entries create audio-domain micro-delay/groove movement; they do not rewrite MIDI note positions or tempo maps. Pitch entries use modulated short-delay/chorus behaviour; they are not a phase-vocoder pitch shifter and do not promise independent formant preservation. Room and modulation modules are bounded offline models. The engine does not create real-time plug-in binaries, host arbitrary third-party modules, or perform device I/O.

Processing is deterministic for the same input, module order and parameter values. A failed chain leaves the caller's original buffer untouched. The source WAV is never overwritten; export writes a new PCM16 WAV.

## Build and tests

The native suite is registered with CTest as `ventusample-live-humanizer`. The Reaper contract is parsed and executed by the Reaper reference runtime and bytecode VM in `.github/workflows/live-humanizer-reaper.yml`.

See `presets/live-humanizer/live-humanizer-133.v1.json` for the complete registry and `schemas/ventusample.live-humanizer-133.v1.schema.json` for its shape.
