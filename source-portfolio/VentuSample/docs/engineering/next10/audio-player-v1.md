# NEXT-10: VentuSample local Playback Deck v1

**Repository:** Ivan-VHS/VentuSample  
**Branch:** feat/ventusample-playback-deck-v1  
**Primary workstream:** Domain & Integration Engineering  
**Status:** implementation staged; GitHub CI validation pending

## Known / Inferred / Unknown

- **Known:** VentuSample owns audio workflow and offline DSP. The C++20 desktop already contained a Qt Multimedia AudioPlayerDialog, so the correct implementation is to extend that single dialog rather than add another player or playback widget.
- **Known:** the bounded C11 WAV loader accepts PCM16 mono/stereo files with explicit file/frame/sample-rate limits and publishes audio buffers through ventu_audio_buffer.
- **Known:** the current CMake desktop target finds Qt 6 Multimedia optionally, and Qt-enabled CI installs the Multimedia development module.
- **Inferred:** an independent QMediaPlayer/QAudioOutput path is the smallest local audition layer that does not disturb deterministic offline rendering.
- **Unknown:** supported codecs and selected audio-device behavior depend on the host Qt Multimedia platform backend. CI can validate compilation, queue logic and M3U policy, but not audible output or every codec.

## Rolling stages

| # | Outcome / acceptance gate | Reason, dependency and risk | Confidence | Status |
|---|---|---|---|---|
| 1 | Inspect current player, application entry point, C++20/C11 owners, file contracts and CI | Find the existing AudioPlayerDialog in main and avoid a competing player implementation | High | Verified |
| 2 | Define local-only playback boundary separate from offline renderer | Preserve render identity, DSP buffers, seed, manifests and pack compatibility | High | Verified |
| 3 | Add C11 min/max waveform envelope over existing bounded PCM16 WAV buffers | No new parser or decoder; reject invalid dimensions, non-finite samples and aliased outputs | High | Implemented; CI pending |
| 4 | Extend existing AudioPlayerDialog with bounded file queue and transport corrections | Queue ≤512, path dedupe, local-only paths, capped folder scan and safe shuffle/removal | High | Implemented; CI pending |
| 5 | Add output-device selection and device-change refresh through Qt Multimedia | Select only enumerated system outputs; no driver or hardware manipulation | High | Implemented; Qt test pending |
| 6 | Add M3U playlist import/export with path, size and remote-URL bounds | Atomic save, relative local paths, 1 MiB input, bounded line count and maximum queue | High | Implemented; Qt test pending |
| 7 | Add asynchronous WAV waveform preview with stale-result rejection | Worker must not block UI; discard results from earlier selected tracks | High | Implemented; Qt test pending |
| 8 | Add C11/Qt regression tests and CMake/Windows CI build wiring | Build Qt test only when desktop and Multimedia are present | Medium | Implemented; CI pending |
| 9 | Update ADR, project contract, feature matrix and EN/RU/UK/ZH-CN docs | Avoid claiming a DAW, live recording or realtime callback | High | Implemented; source review pending |
| 10 | Run Qt-enabled Linux and Windows builds, CTest, inspect PR checks and fix failures | Host codecs and actual audio-device output still require manual smoke tests | Medium | Pending |

## Evidence boundary

The proposal branch contains source, tests and build configuration. Full CMake configure/build, CTest and GitHub Actions have not been run yet in this execution environment. A passing CI result will prove only the tested runners and queue/UI behavior; physical audio output requires a manual workstation smoke test.
