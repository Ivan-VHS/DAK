# NEXT-10 — offline multitrack studio

**Task:** introduce a local multitrack project and stem-print workflow without changing the existing renderer contract or adding cloud dependencies.

| # | Stage | Acceptance gate | Status |
|---:|---|---|---|
| 1 | Inspect renderer, MIDI/WAV contracts and ownership rules | Existing APIs and ADRs reviewed | Verified |
| 2 | Define bounded project, track and clip model | 32 tracks, 64 clips/lane, frame and memory limits | Implemented |
| 3 | Render independent generator lanes | Drums, bass and melody use the local seeded renderer | Implemented |
| 4 | Add track mixer and master render | Gain, pan, mute, solo and peak guard | Implemented |
| 5 | Persist portable project packages | Versioned manifest, clip media and validated paths | Implemented |
| 6 | Export stems, master WAV and arrangement MIDI | Files reopen; MIDI has separated musical parts | Implemented |
| 7 | Integrate project create/open into Qt desktop | Background worker, status and local paths | Implemented |
| 8 | Run portable CMake/CTest and desktop CI | All checks report exact pass/fail status | Pending CI |
| 9 | Refresh user and architecture documentation | No live-DAW or cloud-independence overclaim | Implemented |
| 10 | Review diff and prepare integration handoff | PR contains tests, compatibility notes and open gaps | In progress |

## Known / Inferred / Unknown

- **Known:** VentuSample has a deterministic offline C++20 renderer, C11 DSP primitives, PCM16 WAV I/O, MIDI type-1 export and a Qt 6 Widgets workstation.
- **Known:** the current musical-time module is a coordinate contract, not a complete clip editor or real-time scheduler.
- **Inferred:** independent renders of the existing generator targets can be used as aligned CRATE lanes because they share the same validated BPM, bar count and sample rate.
- **Unknown until CI:** cross-platform compilation of the new filesystem/package code and the Qt worker callbacks.
- **Non-goals:** cloud generation, subscriptions, live audio-device I/O, real-time hosting, VST/AU loading and automatic sample transcription.

A stage is not verified because it was planned; it is verified only by its test or repository evidence.
