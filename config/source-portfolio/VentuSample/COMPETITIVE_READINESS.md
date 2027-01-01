# VentuSample — Competitive Readiness and Release Qualification

**Baseline:** 2026-12-15. This plan qualifies the existing offline generation and processing path. A musical-timebase contract is not evidence that a full arrangement editor or real-time workstation is already shipped.

## Product promise

VentuSample should let a producer turn source material and a reproducible creative recipe into an editable, organized and exportable sample pack. It is the sole owner of audio, DSP, routing and rendering in the ecosystem.

## Current documented scope

The repository describes deterministic seed/profile generation, melody/drum/bass/phrase variations, bounded PCM16 WAV import, four-slice chopping, semitone resampling, offline processing, seeded effects routing, loudness/peak analysis, PCM16 export and pack manifests. The core uses C11 DSP primitives with a C++20 application core. Qt 6 desktop availability and release publication have separate requirements.

## P0 — Make the production loop complete

Qualify one end-to-end session:
1. Create a project and choose a seed/profile.
2. Import a supported WAV and inspect its format/limits.
3. Slice and resample material.
4. Apply processing and route it through the supported graph.
5. Save the session, close the app and reopen it.
6. Export the result and validate the manifest and checksums.

Persist project identity, source fingerprints, seed, profile revision, parameter values, processing graph, export settings and output hashes. A generated pack must be reproducible from the stored recipe within the explicitly documented determinism boundary.

## P0 — Protect audio correctness and safety

- Keep offline rendering separate from real-time preview.
- For every callback path, prohibit allocation, blocking locks, filesystem/network I/O and waiting for UI work.
- Transfer control changes through bounded queues and apply them at safe block boundaries.
- Test clipping, NaN/Inf, zero-length input, unsupported sample rates/channels, extreme pitch shifts, channel mapping, denormal behavior and buffer boundaries.
- Verify stereo-link behavior and meter calculations with reference fixtures.
- Keep loudness measurements separate from claims of EBU R128 programme compliance; report analysis conditions and limitations.
- Verify cancellation and cleanup after failed or interrupted renders.

**Acceptance:** sanitizer-enabled tests and numerical reference fixtures pass; real-time paths are reviewed separately from offline processing.

## P1 — Close the workstation experience

- Make Crate, Chop, Pocket, Drum, Loop, Arrangement, Texture, Beat Routing, Mix and Print surfaces reflect only implemented operations.
- Prioritize reliable asset browsing, waveform display, undo/redo, non-destructive edits, preset management and session recovery.
- Connect the 960-PPQ tempo-map/time-signature model to the UI only after bidirectional tick/frame conversion and tempo-boundary tests pass.
- Do not claim automatic transcription, tempo detection, full plugin hosting or a complete arrangement editor unless they are implemented and tested.

## P1 — Qualify performance and export

Measure render throughput, peak memory, latency where relevant, block-size behavior and scaling across named host configurations. Publish workload, sample rate, channels, graph, build and hardware with every benchmark. Verify pack manifests independently and include source/output hashes.

## Release gate

- [ ] Supported audio formats and resource limits are visible before import.
- [ ] Session save/reopen preserves the creative recipe.
- [ ] Offline render is reproducible within the declared boundary.
- [ ] DSP numerical and boundary tests pass.
- [ ] Real-time safety review is complete for any live path.
- [ ] Export manifest and checksums verify.
- [ ] Windows release artifact is explicitly published, not merely draft-created.
- [ ] Clean install, upgrade, uninstall and recovery are tested.

## Metrics

Track project reopen success, export verification rate, render failure rate, render time per audio minute, peak memory, audio callback deadline misses (for live paths), and first-session completion. Never compare speed without workload and host metadata.
