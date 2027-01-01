# NEXT-10 — AAA game and OS audio packs

**Branch:** \`feat/aaa-game-audio-pack-engine\`  
**Owner:** VentuSample / domain-integration engineering  
**Outcome:** deterministic native generation of a complete two-minute music cue, editable audio stems, game SFX and Duck OS sound-theme WAV files.

## Forecast and acceptance gates

| # | Stage / outcome | Dependency and evidence gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect audio boundaries and routing | Read AGENTS, workstream map, DSP contracts, build graph and CI | Preserve offline-only product boundary | High | Verified |
| 2 | Define pack and provenance contract | Versioned C++ API, bounded inputs, JSON manifest | Do not imply model-generated audio | High | Verified |
| 3 | Implement deterministic music and SFX renderers | Fixed seed produces same PCM bytes | Keep memory and duration bounded | High | Verified locally |
| 4 | Add native CLI and test target | CLI builds without Qt; CTest checks WAV headers, schema, repeatability and non-overwrite | CI compiler differences | High | Verified locally |
| 5 | Render starter pack | 48 kHz stereo PCM24; full music master, five stems, game and OS sounds | Procedural result is a starter mix, not a final studio master | High | Verified locally |
| 6 | Integrate CMake and CI artifact publishing | PR workflow builds, tests, renders and uploads the pack | GitHub artifact size/retention limits | Medium | In progress |
| 7 | Review audio signal and loop behavior | Listen, meter, loop-boundary and clipping review against a named target | No human listening review available in this run | Medium | Predicted |
| 8 | Integrate pack profiles into Qt authoring UI | UI controls map to the versioned pack API | Preserve existing desktop UX | Medium | Predicted |
| 9 | Extend export formats and interactive arrangement | Add MIDI/project interchange and optional 24-bit/float controls | Maintain backwards compatibility | Medium | Predicted |
| 10 | Production readiness review | Game-context mix, loudness target, platform and accessibility sign-off | Requires project-specific human audio direction | Low | Predicted |

## Known / Inferred / Unknown

- **Known:** VentuSample owns offline audio and DSP; current core is C++20/C11 and CMake. Existing CineForge produces deterministic procedural stems and SFX layers. No live device/driver behavior is implied.
- **Inferred:** A dedicated native CLI and GitHub Actions artifact are the safest immediate delivery route for generated binary audio.
- **Unknown:** Whether the output meets the creative bar for any particular game, platform loudness target, middleware import profile or final shipping mix. Human listening and integration review remain required.

## Delivery boundary

The new renderer produces original procedural synthesis. It does not call a cloud model, import copyrighted reference audio, configure the operating system, or change device state. The generated sounds are a usable starter library for iteration and integration, not a claim of finished AAA audio-direction approval.
