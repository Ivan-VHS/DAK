# VentuSample Workstation — Folder Command Deck

**Purpose:** create deterministic offline audio assets from explicit seeds and bounded musical/audio parameters, then analyze, organize and export them as versioned packs.

**Maturity:** native Qt 6 workstation with C11 DSP primitives and C++20 core. Current audio contract is offline rendering, not a full real-time DAW engine.

## Three-region layout

| Region | Responsibility | Contents |
|---|---|---|
| **Left — Capability Index** | Navigate production stages and source material | Generation session, sample import/chop, pitch/resample, drum/loop/arrangement, texture, routing, mix, mastering, analysis and print |
| **Center — Context Workbench** | Configure one reproducible render or edit | Seed, style profile, bounded parameters, sample source, musical timebase, effect parameters and preview/export request |
| **Right — Live State, Schema & Execution Log** | Show the exact render context and output evidence | Render state, sample rate/frames, seed, pack manifest, PCM format, peak/RMS/crest/LUFS and diagnostics |

## Capability Index

- **Generation:** melody, drum, bass and phrase-level variations from explicit or derived seeds.
- **Sample workflow:** bounded PCM16 WAV import, four-slice chopping and semitone resampling with explicit pitch/speed coupling.
- **Offline processing:** filters, saturation, linked-stereo bus compression and seeded effects routing.
- **Musical coordinates:** 960 ticks per quarter note, bounded variable-tempo map, time-signature changes and named sections; this is a reusable timing contract, not proof of a complete arrangement editor.
- **Analysis/print:** peak, RMS, crest and gated integrated loudness; PCM16 WAV and versioned pack manifest export.
- **Session state:** versioned creative-session and preset records.

## Context Workbench

Each render must record the seed, profile, parameter set, input references and tool/build identity. Keep PCM and frame limits visible. Imported sample, source slices and generated output must remain distinguishable. A render preview does not become a durable export until the file/manifest operation reports success.

## Live State, Schema & Execution Log

- **Observed:** actual offline render result, sample/frame count, selected parameters, analysis and exported files.
- **Derived:** musical coordinates, timing conversion, effect/variation decisions and analysis aggregates.
- **Pending:** real-time transport, multitrack live engine, recording path, VST/AU host, cloud service and hardware audio-driver lifecycle.
- **Unknown:** device latency, live input/output behavior and any hardware acceleration not measured by a supported provider.

## Safety and audio boundary

No third-party samples or artist/recording emulation are implied by presets. Keep DSP changes deterministic and bounded; preserve channel, sample-rate, frame-count and numerical semantics. Do not advertise low-latency or real-time behavior from offline tests.

## Verification status

Build the Qt workstation and portable core separately. Run deterministic DSP/generator tests and exact output/state parity tests for ring-buffer changes. Measure speedups on target hardware before publishing performance claims.
