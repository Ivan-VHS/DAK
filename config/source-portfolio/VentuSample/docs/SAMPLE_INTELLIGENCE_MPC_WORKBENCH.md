# CRATE Sample Intelligence & MPC Workbench

## Purpose

The Sample Intelligence & MPC Workbench is a native, local-first CRATE room for inspecting a selected WAV, building a reusable chop map and printing a deterministic sample flip. It is a separate workflow from the legacy generator's four-slice source layer; existing generator, preset and pack contracts remain unchanged.

The workbench is implemented in the portable C++20 core and exposed by the optional Qt 6 desktop application. It renders offline and never edits the imported source file.

## Supported source and resource bounds

The workbench uses the shared RIFF/WAVE reader:

- PCM16, PCM24 or IEEE Float32 WAV.
- Mono or stereo source; mono is expanded into the stereo work buffer.
- 8–192 kHz sample rates.
- At most 128 MiB on disk and 20,000,000 source frames, enforced by the shared WAV import contract.
- All sample values must be finite.
- Render output is limited to 8,000,000 frames and the chop map to 64 slices.
- A render sequence is limited to 256 steps.

Import is user-directed. The source remains unchanged; export asks for a new destination. The workbench does not scan folders or scrape sample libraries.

## Crate Scout: source diagnostics

Read-only analysis reports:

- Sample peak, RMS and crest factor.
- RMS across the first 150 ms as a rough opening-energy indicator.
- Approximate 20–110 Hz and 200–450 Hz energy bands using first-order one-pole filters.
- Whole-file stereo correlation where the signal has enough variance.
- Listening advisories for high peaks, negative stereo correlation, a prominent low band or low opening energy.

These are bounded diagnostics, not an objective “good sample” score, automatic key/BPM detection, transient truth, or mastering certification. The 150 ms measurement is not a transient classifier. A producer must audition the source and decide whether its attack, timbre, harmonic content and phrase work musically.

No automatic licence, copyright, ownership or royalty-free status is inferred. Source provenance and permission remain user-supplied facts.

## Chop Bench: four slice-map modes

| Mode | Result |
|---|---|
| Transient | Scans 1 ms RMS blocks for local energy rises, with bounded sensitivity, a minimum slice length and a maximum slice count. If no confident onset is found, it returns one full-source slice and marks the fallback. |
| Grid | Divides the selected phrase into 4, 8, 16 or 32 equal divisions per bar, bounded by the selected bar count and slice limit. |
| Micro | Divides the source into fixed 30–120 ms fragments. |
| Asymmetric | Uses a repeating uneven rhythmic-unit pattern to produce non-uniform phrase fragments. |

Internal boundaries can be nudged toward a nearby low-amplitude point within a bounded ±20 ms search. This reduces the chance of an abrupt discontinuity; it is a local minimum search, not a guarantee of a mathematically exact zero crossing. Minimum slice length defaults to 35 ms. All final ranges are validated against source-frame bounds.

The legacy generator retains its existing four-slice source workflow. This new map supports up to 64 chops without silently changing old generator output, presets or manifests.

## Pocket Engine: MPC timing

The shared \`GrooveProfile\` defines separate sixteenth-step swing values for:

- Kick: 50–52%.
- Snare: 50–58%, plus an independent −12…+12 ms drag/push.
- Hats: 54–58%.
- Percussion: 54–58%.
- Sample chops: 54–58%.

\`laneOffsetFrames\` converts a lane's offbeat sixteenth-step percentage and the snare offset into sample frames for a caller's scheduler. The new chop renderer consumes the Sample lane. Existing generator drum scheduling remains on its established timing contract; the helper does not claim to have silently retimed those existing patterns.

The UI's Sample swing defaults to 56%. It remains an intentional timing displacement, not a claim that every transient or every note is quantized to a grid.

## Chop rendering and time effects

The Qt dialog exposes the chop map as a drag-reorderable list. The item identity is kept separately from its row position, so moving a chop changes the exported playback sequence without changing its source range. The default order remains the original ascending chop order.


- Semitone repitching is implemented by resampling from −12 to +12 semitones. Pitch and duration therefore move together; this is not formant-preserving time-stretch.
- \`cutOnNext\` limits a chop's tail at the next scheduled event.
- Bounded attack and release ramps reduce discontinuities at slice boundaries.
- A parallel half-speed layer can be blended up to 35%, with an optional high-pass stage on that layer.
- Rhythmic gate supports 1/8, 1/8-triplet, 1/16, 1/16-triplet and 1/32 subdivisions, with a short fade to reduce hard edges.
- Tape-stop warps the selected final 0–50% of the render and fades its end to silence.

These functions are original offline DSP operations. There is no Gross Beat dependency, plug-in automation, live transport or real-time effect scheduling.

## Mix Booth: low-end and phase discipline

The optional sample-bus guard provides:

- A second-order high-pass filter with a bounded cutoff up to 300 Hz.
- A low-frequency mono fold below a bounded cutoff up to 300 Hz.
- A configurable sample-peak headroom guard, enabled by default at −6 dBFS; it attenuates hot prints only and never boosts quiet samples.
- A default mono fold at 120 Hz, with no high-pass applied by default.

Keep the 32 Hz sub lane deliberate: the sample workbench is intended to prepare a sample lane, not automatically remove the song's sub fundamental. The default HPF is off. Apply a high-pass only when the selected sample has unwanted low-frequency content and audition the result against the kick and sub.

The low-band and stereo-correlation metrics are diagnostic estimates. Use the existing offline stereo phase monitor and mastering report for their dedicated contracts. The Workbench sample-peak guard defaults to −6 dBFS and only applies attenuation when needed; it is not a true-peak limiter. VentuSample's existing mastering stage performs linked-channel true-peak-aware limiting and remains a separate final-print stage.

## Determinism and verification

Given the same source samples, chop map, sequence and bounded options, the renderer is deterministic. It does not use random variation or global state. Unit tests cover signal analysis, transient/grid/micro/asymmetric maps, bounds, per-lane groove offsets, repeated bit-identical renders, gate/tape-stop output and low-end mono fold behavior.

The workbench does not add source hashes or chop maps to the existing preset/pack formats in this change. Persisting a chop arrangement will require a separately versioned schema and round-trip compatibility tests.

## Product boundary

This room is a native offline sample workflow. It does not add live recording, audio-device routing, a full arrangement timeline, automatic musical-key/BPM detection, automatic rights verification, cloud upload, neural inference or a VST/AU host.
