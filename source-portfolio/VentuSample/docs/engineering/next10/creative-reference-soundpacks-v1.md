# NEXT-10: Creative reference music and domain sound packs

**Repository:** Ivan-VHS/VentuSample  
**Branch:** feat/creative-reference-sound-packs-2026-12  
**Primary workstream:** Domain & Integration Engineering  
**Primary language:** C++20 domain implementation; C11 bounded analysis primitive  
**Outcome:** Local reference-driven music creation and parameterized/random/reference-driven complete sound packages for games, operating systems and applications.

## Known / Inferred / Unknown

### Known

- VentuSample's canonical audio core is C++20 with bounded C11 offline DSP; Qt 6 is an optional desktop target.
- Existing import supports PCM16 mono/stereo WAV and existing music generation supports deterministic WAV/MIDI export.
- CineForge already renders deterministic Dry/Wet/Attack/Body/Tail layers and has no neural prompt-to-audio backend.
- Reference input remains explicit and local; the user selects the file in the visible Qt workflow.
- New implementation files use C++20/C11 only. No Python implementation or helper scripts are added.

### Inferred

- Tempo autocorrelation, chroma scoring, offbeat timing and band/transient measurements provide useful adaptation cues without trying to reproduce the reference.
- A single domain selector with domain-specific asset families is a clearer product contract than separate game/OS/application generators.
- A fixed non-zero seed should reproduce random parameter selection; seed zero should request a new random seed.

### Unknown

- Whether BPM and tonal estimates remain reliable across dense percussion, atonal ambience, tempo changes and very short source clips; confidence thresholds must gate adaptation.
- Whether future stems should become sample-exact additive outputs; current separate render passes do not claim that property.
- Whether broader compressed formats (FLAC/MP3/OGG) should be imported later; the current reference contract stays PCM16 WAV.

## Observed GitHub language inventory

The GitHub Linguist Languages API was queried during this task. Its byte-count snapshot is repository-wide, not the selected implementation stack:

| Language | Bytes |
|---|---:|
| C++ | 946,382 |
| Python | 525,707 |
| C | 138,792 |
| CMake | 24,248 |
| JavaScript | 18,054 |
| CSS | 5,652 |
| Lua | 4,592 |
| Shell | 3,120 |
| HTML | 2,523 |

This task adds implementation and test code only in C++20 and C11, plus CMake registration. The pre-existing Python byte count reflects existing repository files/tooling; no Python source, Python helper, or Python test was added or executed for this task.

## Rolling ten-stage forecast

| # | Stage / outcome | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect Ventu ownership, generator, CineForge, C11 audio buffer contract, Qt workflow and build graph | Source/API/build entry points read; no new language or audio-owner boundary | Avoid parallel generator/DSP stack | High | Verified |
| 2 | Define reference profile, mode and package-domain contracts | Versioned C++ API covers tempo/key/groove/texture, fixed/random/reference modes and three domains | Keep uncertain estimates confidence-gated | High | Verified |
| 3 | Add C11 band/transient analysis and C++20 reference estimator | Valid input returns finite ratios; malformed/non-finite input is rejected | Preserve source buffer and frame bounds | Medium | Implemented; test added |
| 4 | Extend CineForge with Game / OS / Application sound palettes | Each domain chooses its own 12 named families and retains five-layer export | Preserve existing Game family behavior | High | Implemented; test pending |
| 5 | Add creative pack orchestration: music, stems, MIDI, one-shots, SFX, manifest | One call writes all selected assets and rejects output collisions | Retain partial folder on errors; no atomicity claims | Medium | Implemented; test added |
| 6 | Connect optional Qt Foundry dialog and main menu entry | UI exposes domain/mode/parameters/reference/output/assets; worker keeps UI responsive | Qt may be unavailable in a target build | High | Implemented; build pending |
| 7 | Add C and C++ regression fixtures | Reference metrics, deterministic replay, no-overwrite, manifest and domain outputs pass | Tune thresholds only from fixture evidence | Medium | Verified — new tests pass |
| 8 | Publish user-facing workflow and architecture notes | README, docs index and architecture agree with implemented limits | Do not imply neural generation or additive stems | High | Verified |
| 9 | Build portable core, run targeted CTest and full supported CI | Actual compiler and CTest output recorded; desktop build attempted where Qt exists | Full suite contains known legacy failures; Windows job was still running at last inspection | Medium | Partial — native and Linux Qt builds pass; new tests pass |
| 10 | Review diff, record exact verification and open a reviewable PR | No new CTest failures versus base; native build and feature tests pass; existing CI failures are recorded | Keep merge/release separate from implementation | High | In progress — draft PR #449 open; not merged |

## Execution log

- **Reconnaissance:** read AGENTS.md, workstream map/schema, language profile, router, architecture, CMake source/test registration, generator API/implementation, CineForge implementation/dialog, native C11 audio buffer and test, and MainWindow UI.
- **C11 implementation:** added ventu_audio_reference_stats and ventu_audio_analyze_reference; the routine computes low/mid/high energy ratios and a bounded transient count without changing samples.
- **C++20 implementation:** added reference BPM, chroma/tonal profile, swing estimate, texture adaptation and confidence gates.
- **CineForge implementation:** added 12 named families each for Game, Operating System and Application domains; retained the original Game family set.
- **Pack orchestration:** added Parameters / Random / Reference modes and Music / Stems / MIDI / OneShots / SoundFX / manifest output.
- **Qt integration:** added Creative Pack Foundry dialog and main menu action.
- **Tests:** added C11 analysis assertions and a C++20 test covering reference analysis, Application-domain pack creation, MIDI/stems/one-shots/SFX, manifest, no-overwrite and random-seed replay.
- **Verification limitation:** the container cannot resolve GitHub for a source clone, so no local CMake build or CTest result is claimed. CI evidence is still required before merge.

- **2026-12-16 — Native verification:** GitHub Actions compiled the C++20 core, the C11 DSP target and the Linux Qt 6 desktop application successfully. The C11 native-DSP test, existing generator test and new `ventusample-creative-reference-packs` test all passed. The creative-pack test verifies reference analysis, C-major key mapping, seeded replay, full Application pack output and the Operating System SFX palette.
- **Full CTest comparison:** the branch reports the same seven legacy failures as the base commit `7c67c73`: `genre-contract-v1`, `project-quality-v1`, `manifest-fixture`, the three Python unittest module imports (`pack-audit`, `media-preservation`, `lco-sonification`) and `clife-checkpoint-recovery` (segfault). The branch adds one test and that new test passes; no additional CTest failure appeared relative to the base commit.
- **Desktop verification:** Linux Qt 6 configure and build completed successfully; Qt/C++ compilation included `creative_pack_dialog.cpp`. Its CTest phase is subject to the same seven legacy failures. The Windows Qt build was still running at the last status check and is not reported as passed.
- **Workflow notes:** repository-wide README parity, GUI-scope, and separate security/federation policy workflows also report failures outside the changed feature contract; the existing main README locale layout/policy checks are not rewritten in this task. No Python implementation or helper was added, and no Python command was run by this task.
