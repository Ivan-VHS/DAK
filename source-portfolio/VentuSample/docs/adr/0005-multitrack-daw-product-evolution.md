# ADR-0005 — Ventu multitrack DAW product evolution

- Status: Accepted
- Date: 2026-12-08
- Scope: VentuSample product architecture and desktop application

## Context

VentuSample began as a deterministic offline sample generator. The repository now contains a standalone C++20 multitrack graph with audio clips, takes, buses, sends, automation, insert chains, transport, bounded recording capture and offline bounce. Keeping the product described as offline-only contradicts the intended product direction and the engine foundation already present.

## Decision

VentuSample becomes a desktop multitrack DAW while retaining its deterministic sample generator as a first-class work area.

The implementation is layered:
1. Portable C++20 graph and DSP remain independent of Qt.
2. Qt Multimedia provides explicit application-level device input/output at the desktop boundary.
3. The existing offline mastering path is used for a predictable master print.
4. Steinberg VST3 hosting remains optional and requires an explicit local SDK path.
5. Third-party native plug-ins are loaded only after explicit user selection and are treated as trusted in-process code.

No custom kernel driver, firmware access, global system audio capture, or background recording is added.

## Consequences

Positive:
- The existing project graph can be used by a desktop transport instead of remaining a test-only API.
- Track/take workflows, device I/O, recording, bus mixing and master print are exposed in a single DAW tab.
- Portable engine builds remain independent from Qt and the Steinberg SDK.

Accepted limitations for v1:
- Audio-file import uses PCM16 WAV; clips in a session must currently share the session sample rate.
- The UI does not yet provide waveform drag editing, project persistence, undo/redo, MIDI playback/instruments, send/automation lane editors, plug-in editor embedding/state save, or automatic PDC.
- Qt Multimedia's QIODevice transport path is bounded/preallocated but is not hard-real-time certified.
- VST3 support is optional, effect-only, mono/stereo Float32 and single-main-bus in the current adapter.

## Verification gates

- Portable DAW graph and offline renderer tests pass.
- Qt desktop CI builds with Qt Multimedia present.
- Device playback/recording must be checked on actual supported Windows and Linux devices before claiming hardware verification.
- VST3 compatibility must be tested with known plug-ins and the official SDK on a machine where the SDK is installed.
