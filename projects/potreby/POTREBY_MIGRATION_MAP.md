# Potreby — consolidated source and migration map

## Recovered runnable baseline

| Increment | State in this DAK branch |
|---|---|
| Ponble 0.2.0 | Complete C++20/X11 source snapshot recovered, renamed to Potreby, hash-pinned and buildable through CMake |
| Ponble 0.3.0-alpha | Specifications and build reports retained; full later source tree unavailable |
| Ponble 0.4.0-alpha | Four authored MP3 roles and 41 WAV effects described in reports; binaries are not in the recovered package |
| Ponble 0.4.1-alpha | Inkbound art pass documented; sprites and full arena art are not in the recovered package |
| Ponble 0.5.0-alpha | Latest documented combat design; full 0.5.0 source tree not available for direct source-level merge |
| Pondl Music Pack v1 | Six unique MP3 tracks and SHA-256 metadata documented separately; original audio binaries are not in this source package |

The active C++ source baseline is `0.2.0-recovered`. It is a genuine playable fighting-game foundation, not a claim that the 0.5.0-alpha implementation has been recovered. The CMake build extracts the source archive into the build tree and verifies its SHA-256 before compilation.

## Current implemented gameplay

- 16 fighters with individual statistics, signature attacks and passive behavior;
- 9 arenas with procedural 2D presentation;
- Arcade/Story, Local Versus, Training Dojo and Fighter Gallery;
- planning up to 10 raw inputs and resolving them into 8 tactical cells;
- deterministic combat resolver and built-in self-test;
- local win/loss profile and last-match log;
- first-run profile copy from legacy Ponble paths without deleting the original or overwriting existing Potreby data.

## 0.5.0-alpha upgrade target — not yet in recovered code

- Dodge and Parry, Stamina, Momentum and Overdrive;
- timed Perfect Guard, Clash and arena hazards;
- replay v2 with per-cell resource and event summaries;
- Inkbound fighter sprites, cel-shaded fallback, layered arenas and fighting HUD;
- game-owned music and SFX asset packs.

The historical 0.5.0 documents and synthetic balance reports are design/evidence references only. They are not test results for this recovered 0.2.0 application.

## Audio inventory

The documentation records two distinct groups: four earlier tracks from the 0.4.0 pass and six additional tracks from the Pondl music pack. The newer group has SHA-256 metadata; the older report did not include hashes. The audio files themselves are not included in the current runnable package. Keep all future MP3/WAV assets in Potreby's package and user-space playback path; do not install them into the Duck kernel or global OS audio bundle.

## Assets

The recovered source includes procedural presentation. The later Inkbound sprites and full visual/audio packs remain pending import and checksum verification. Separate Pondl side-scroller/platformer art is excluded; Potreby remains a fighting game.

## DAK application integration

- Mora ID: `potreby`; category: `Games`.
- Native launcher: package-contained `projects/potreby/release/bin/potreby`.
- Runtime supported by this recovery: Linux/X11 only.
- Explicit user launch with fixed arguments, no shell, no elevation and no driver installation.
- Catalog status: `needs-build` until the executable is produced; `ready` when the binary is present and path validation passes.
- User data lives in the Potreby profile directory; legacy Ponble profile copy is non-destructive.

## Verification evidence from this branch

- GCC 14 Release build: 3/3 CTest tests passed.
- Clang 17 Release build: 3/3 CTest tests passed; no compiler warnings after the source-warning baseline was controlled.
- Xvfb smoke: a 1280x720 Potreby window was created and identified by its window title.
- No Windows/macOS compilation, real-device audio acceptance, online play or kernel game session is claimed.
