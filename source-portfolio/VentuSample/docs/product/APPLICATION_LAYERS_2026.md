# VentuSample Workstation — Application Layers 2026

**Scope:** deepen the single audio-production product owned by VentuSample. Keep all sample generation, audio analysis, DSP, routing and rendering here; other repositories integrate through contracts but do not host a competing audio engine.

## Workstation surfaces

1. **Project Hub.** Recent sessions, templates, recovery copies, project health, sample-rate/device status and guided new-project flow.
2. **Crate Browser.** Searchable local sample library with waveform/preview, BPM/key where confidently detected, duration, tags, source fingerprint, licence/provenance notes and duplicate review.
3. **Chop Desk.** Transient/beat/manual slicing, slice markers, non-destructive trims, pitch/time mapping, region labels and keyboard-friendly audition.
4. **Pocket Editor.** Pattern and groove editor for step sequences, swing, velocity, microtiming and variation lanes; deterministic randomization preserves seed and recipe.
5. **Tone Lab.** Sampler voice, envelopes, filters, modulation, resampling, reversible processing chains and preset snapshots.
6. **Arrangement and Route Graph.** Track/clip arrangement, buses, send/return routing, effect order, parallel paths, gain staging and cycle detection.
7. **Meter Room.** Peak/RMS/LUFS, true peak where supported, stereo/phase, clipping, silence and sample-rate diagnostics, with explainable warnings.
8. **Print Queue.** Batch render, stems, alternate versions, naming tokens, progress/cancel, deterministic offline print and independently verifiable render receipts.
9. **Pack Studio.** Assemble cohesive sample packs with cover/metadata, file validation, loudness and format checks, manifest, checksum and licence report.
10. **Session History.** Autosave, undo/redo, named snapshots, recovery after crash, diff of project graph and non-destructive restore.

## Shared domain services

Versioned project graph, asset catalogue, source fingerprint, preset registry, undo journal, deterministic variation recipe, plugin/route graph, audio device profile, render job and render receipt. Metadata migrations are explicit and reversible.

The real-time callback must not allocate, block on locks, perform filesystem/network I/O or wait for UI work. Control changes cross bounded queues and apply at safe block boundaries. Offline rendering remains separate from real-time preview. Plug-in crashes or invalid outputs must not corrupt a project.

## Guided workflows

- Start project → select sample/tempo/profile → import or generate → arrange/chop → process → meter → render → verify receipt.
- Create pack → curate assets → validate formats/metadata/licence → batch render → generate manifest/checksums → export.
- Recover session → inspect last autosave and snapshot → preview differences → restore to a new revision.

## Product finish requirements

Every editor has empty/loading/error/disabled states, undoable operations, clear units and accessible keyboard routes. Projects survive restart. Sample provenance and licence remain visible. Render receipts capture graph state, source fingerprints, seed, parameters, engine/plugin versions, format and output hashes.

**Definition of complete:** a user can create, edit, organize, render, verify, back up and reopen a complete production project locally, with deterministic receipts and recoverable failure paths.