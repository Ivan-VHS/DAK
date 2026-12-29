# Ventu real-DAW evolution — NEXT-10 forecast

Date: 2026-12-08
Repository: Ivan-VHS/VentuSample
Working branch: feat/ventu-daw-foundation
Baseline commit: 9d55b7fa07e95eeb242c1c8a7c20e7bc92b96a86

| # | Stage / outcome | Status | Acceptance gate / risk |
|---:|---|---|---|
| 1 | Portable multitrack graph, frame transport, clips, takes, buses, sends, automation, bounded capture and offline render | Implemented in foundation | Native CTest graph/render suites; still needs full run evidence |
| 2 | Qt Multimedia device enumeration, format negotiation and preallocated block adapter | Implemented in branch | Qt Linux/Windows CI compile; real device latency/xrun tests still unknown |
| 3 | DAW desktop tab with track/bus tree, PCM16 WAV clip import, take selection and transport | Implemented in branch | Qt CI build; user workflow review |
| 4 | First mixer surface: gain, pan, mute, solo, record arm, bus output, master gain and meter | Implemented in branch | Mixer graph/API and device integration test |
| 5 | Explicit armed-track capture and offline true-peak master print | Implemented in branch | Record/stop/restart and render/compare tests on hardware |
| 6 | VST3 scan/load/insert and generic parameter UI | Optional implementation | Official Steinberg SDK build plus known plug-in compatibility tests |
| 7 | Versioned session save/load, relative asset registry, crash recovery and autosave | Ready next | Define project schema and transactional asset copy/relink tests |
| 8 | Waveform timeline editing, clip drag/trim/fades, grid/snap, loop and punch regions | Predicted | Frame-accurate operations and bounded GUI virtualization |
| 9 | MIDI playback/recording, piano roll, virtual instruments and automation lane editor | Blocked by runtime contract | Define event buffers and instrument processor ABI first |
| 10 | Plug-in editor/state persistence, PDC, sidechain/multibus and configurable mastering | Blocked by adapter capability work | Processor state/latency contracts and independent mastering tests |

## Known

- The graph is a separate C++20 library; its model and tests predate the Qt desktop adapter.
- Tracks, clips, takes, buses, sends, gain/pan automation, insert processors, recording capture, meters and offline bounce are represented in the engine.
- The optional VST3 adapter requires an explicitly supplied Steinberg SDK.
- The desktop WAV import reuses the bounded PCM16 generator loader.
- The device adapter negotiates mono/stereo Float32 or Int16 at the project sample rate through Qt Multimedia QIODevice streams.

## Inferred

- Session persistence and asset relinking should precede deeper timeline editing because clip editing needs a durable project model.
- Qt/OS device timing varies; preallocation alone does not establish hard-real-time behavior.
- Third-party VST3 compatibility requires per-vendor tests and a trust boundary because plug-ins execute native code in-process.

## Unknown

- End-to-end device latency, underrun behavior and stable capture on real audio interfaces.
- Compatibility of individual VST3 plug-ins on Windows/Linux.
- Session autosave/recovery requirements and preferred media-relocation workflow.
- Requirements for MIDI clock, time-stretch quality, latency compensation and loudness-target mastering.

## Acceptance protocol

Build/test portable C++ targets and the Qt desktop in CI. Test device enumeration, playback, capture and stop/restart on actual supported hardware before claiming hardware validation. Build the optional VST3 target only where the official SDK is installed. Keep unsupported functions marked planned until executable tests or reproducible manual qualification support their status.
