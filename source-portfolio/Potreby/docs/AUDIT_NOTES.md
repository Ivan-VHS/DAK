# Potreby repository audit — 100-point execution record

**Date:** 2026-12-25  
**Repository:** `Ivan-VHS/Potreby`  
**Audit branch:** `audit/unification`  
**Base:** current `main` at audit-branch creation (`f92b0d5`)  
**Scope:** the 100-point audit plan supplied with the request.

Legend: **[x] verified or implemented in source**, **[~] partial / inspected but not fully verified**, **[ ] not completed**. A source-code change is not marked as a passing build until CI reports success.

## Findings and decisions

- The root CMake project adds only `02-Current-Source/v0.4.0`; this is the active native game build.
- The active host is C++20 / Linux / X11 and links X11 plus libpng.
- The procedural game runtime is now in `source/procedural_combat.cpp/.hpp`: 8 locked cells, 3 actions, 15 procedure phases per cell, random 5–15 second cell windows, a deterministic 60 Hz step, AABB hitbox/hurtbox collision, guard, hitstun, knockback, wall-splat, pushboxes and adjacent-cell combo modifiers.
- The runtime uses a seeded xorshift32 generator. The UI host and simulation both cap catch-up to 250 ms per update.
- The root README, active README, active controls, bootstrap guide and architecture guide now describe the same input and runtime contract.
- Historical roots such as `Potreby/`, `Potreby_Reaper_Fighting/`, root `src/`, Reaper materials and dated archives remain preserved. Their provenance is not established well enough to delete or merge blindly.
- The older tactical resolver helpers remain in `source/main.cpp` for legacy self-test coverage. The live Fight screen calls `ProceduralCombat`; the old helpers are still technical debt and should be relocated or removed in a separately verified change.
- This work is staged on `audit/unification`. No force-push, deletion of archives, tag, release or merge to `main` has been performed.

## 100-point status

### 1. Inventory and initial state

1. [~] The audit branch is a remote rollback point based on current `main`; a full offline snapshot including untracked files and `.git` was not possible through the repository API.
2. [x] Enumerated local/remote branches through GitHub; `main` is protected and multiple feature, fix, design and migration branches exist.
3. [~] Recent commits and PR history were inspected. Tags were not independently validated; stash entries and dangling objects require a local clone and `git fsck`.
4. [~] Historical/source snapshot folders and dated archives were identified. No mass rename was attempted because archive provenance matters.
5. [ ] Nested `.git` folders and broken local submodules were not verifiable through the remote contents listing.
6. [~] SHA-256 provenance/manifests exist for some assets; no complete hash sweep of external or untracked copies was possible.
7. [ ] A complete comparison matrix across every backup, executable, engine version and file copy remains open.
8. [x] Created `audit/unification` from current `main`; the protected default branch was not modified directly.
9. [~] The source documents C++20, CMake and Linux/X11 dependencies; exact compiler/SDK versions of a clean local environment are not available yet.
10. [x] Recorded direct build dependencies from CMake: C++20 compiler, CMake, X11 and libpng; Python is used by repository data validation.

### 2. Deduplication and source of truth

11. [~] Compared the procedural-combat branch with `main` and ported its relevant code to the audit branch; every historical backup has not been diffed.
12. [x] Selected `02-Current-Source/v0.4.0` as the active build root because the root CMake project includes that directory as the sole product target.
13. [~] Reviewed the unique procedural combat changes from the feature branch; old backup-only fixes still need a full comparison.
14. [x] Ported the procedural combat source, header, tests, CMake integration and product documentation to `audit/unification`.
15. [ ] Did not delete duplicate/old files. Their ownership and provenance must be checked before removal.
16. [~] `.gitignore` covers build and IDE output; a full `git rm --cached` sweep for every tracked generated file remains unverified.
17. [~] Historical archives remain in place; a separate archival policy and off-repository archive copy have not been completed.
18. [~] The live game uses one `ProceduralCombat` simulation, but legacy resolver helpers still remain in `source/main.cpp` for compatibility self-tests.
19. [~] Active source filenames follow a consistent English naming pattern; a repository-wide case and encoding audit remains open.
20. [x] The active native product target has one C++ application entry point in `source/main.cpp`.

### 3. Repository structure and build

21. [x] The active source snapshot has distinct `source/`, `assets/`, `data/`, `docs/`, `tests/` and `reaper/` areas.
22. [x] A root `.gitignore` exists and excludes common build, IDE, cache and temporary outputs.
23. [x] The root CMake entry point and active subproject CMake configuration are present; the active target now includes `procedural_combat.cpp`.
24. [~] No user-specific absolute build paths were found in the active build instructions. The asset directory is intentionally supplied from `CMAKE_CURRENT_SOURCE_DIR` at configure time.
25. [x] Profile and asset paths use environment-based or project-relative resolution instead of a user-specific desktop path.
26. [~] CMake supports Debug and Release configurations; an independent Debug build has not yet been run.
27. [x] GCC/Clang warning flags include `-Wall -Wextra -Wpedantic -Wconversion -Wshadow` on active targets.
28. [ ] A clean-clone build has not yet been observed. The audit PR must pass CI first.
29. [~] Required libraries are identified, but system package versions are not pinned in a lockfile or vendored dependency manifest.
30. [ ] A packaged release has not been extracted and launched on a clean machine.

### 4. Game loop and deterministic timing

31. [x] The active combat engine advances on a fixed 60 Hz simulation tick.
32. [x] `advance()` uses a fractional tick accumulator; tests can use exact `step_ticks()`.
33. [x] Host and simulation catch-up are limited to 250 ms / 15 simulation ticks per update.
34. [~] Pause prevents simulation advancement. Minimize, focus-loss and resume behavior still need an interactive host test.
35. [x] Procedural decisions use an explicit seeded xorshift32 generator; CPU planning is seeded from the host's match RNG.
36. [x] Automated tests compare same-seed, same-plan simulation states.
37. [~] The combat step performs no file I/O. Profile and match-summary writes happen outside the simulation, at match boundaries.
38. [x] Tick rate, attack phase lengths, jump timing and cell-window bounds are explicit constants/configuration values.
39. [~] The HUD displays cell, procedure and elapsed cell time; a debug FPS/frame-time/seed overlay is not implemented.
40. [~] A new simulation start resets fighters, timers and event state. Match-to-match HP carryover on drawn rounds remains a product rule that needs explicit acceptance testing.

### 5. Fighter state and combat logic

41. [~] Motion states are explicit enum values, but a formal transition-table FSM has not replaced every state flag.
42. [x] The motion vocabulary includes Idle, Advancing, Retreating, Jumping, Attacking, Guarding, Hitstun and Knockout.
43. [ ] Exhaustive tests for unreachable/stuck states are not present yet.
44. [x] A connected hit interrupts the defender's current attack and applies hitstun.
45. [x] Contacts are gathered before application, allowing simultaneous trades.
46. [x] Menu, planning, fight and result screens route input separately; plan input cannot directly execute an in-fight command.
47. [~] KO, health comparison and draw resolution are implemented; dedicated tests for every double-KO/time-limit combination remain open.
48. [x] Player 1 and Player 2 share one `FighterRuntime` implementation.
49. [~] Startup/active/recovery values are structured inside the runtime but remain source constants rather than external move data.
50. [~] Starting a new simulation resets fighter runtime state; exact across-round reset/carryover semantics still need a dedicated match test.

### 6. Hitboxes, hurtboxes, physics and arena

51. [x] Hitboxes and hurtboxes are separate AABB rectangles with independent horizontal and vertical extents.
52. [ ] A hotkey overlay for hitboxes, hurtboxes and pushboxes is not implemented.
53. [~] AABB uses strict non-touching edge intersection; dedicated tests for touching edges, negative coordinates and reversed bounds remain open.
54. [x] Hitbox direction is mirrored through the fighter's facing sign.
55. [x] Pushbox separation is implemented and has an automated non-overlap test.
56. [~] Fighter positions are clamped to arena bounds; extreme knockback and corner stress tests remain open.
57. [~] Jump height follows a deterministic parabolic integer formula; a dedicated landing/double-jump test is still needed.
58. [x] Hit-stop now freezes fighter motion/attack frames for a bounded window on confirmed hit, block and counter contacts; the authoritative cell clock continues.
59. [x] `hit_applied` prevents repeated damage from one attack during its active window.
60. [~] Guarded contacts do not apply health damage and health is clamped at zero; chip damage and guard-break mechanics are not implemented.

### 7. Input and responsiveness

61. [~] Keyboard inputs are normalized to the `CombatAction` enum before simulation. Gamepad support is not present.
62. [ ] No tick-indexed command buffer or live input buffer exists; plans are locked before the round.
63. [~] SOCD is not applicable to the current discrete planning controls; no separate SOCD policy is defined.
64. [~] The host consumes key-down events rather than held movement states; focus-loss behavior has not been manually tested.
65. [x] The simulation receives `Hand`, `Foot` or `Guard`, not raw OS scan codes.
66. [x] Player 1 and Player 2 use distinct planning key sets.
67. [ ] Gamepad discovery, reconnect and disconnect handling are not implemented.
68. [~] Enter supports rematch/continue from the result screen; there is no dedicated one-key round reset in Training.
69. [~] Menus are keyboard-driven; mouse navigation is not implemented.
70. [x] Input handling is screen-scoped, separating menu and combat planning.

### 8. Graphics, sprites, UI and audio

71. [~] Portrait atlas loading validates dimensions and falls back to monograms; a complete asset-reference scan has not been run.
72. [~] Historical assets remain preserved; a full unused-asset cleanup is deferred until rights/provenance review.
73. [ ] Frame animation pivots are not applicable to the current procedural character drawing; a real frame animation library is not implemented.
74. [~] Attack phase timing is in the simulation; animation playback is not yet data-bound to startup/active/recovery.
75. [~] The host canvas is 1280×720 (16:9). Dynamic aspect-aware resizing and fullscreen scaling are not implemented.
76. [x] HUD shows health, cell/procedure progress, selected actions and event feedback.
77. [ ] No runtime audio playback is included; Potreby intentionally has no audio-production subsystem.
78. [ ] No sound concurrency limiter or audio normalization is needed by the current audio-free build.
79. [x] X11 image, font, graphics-context and window resources are released by the host destructor.
80. [x] The game does not require an audio device and can run without audio hardware.

### 9. Testing, stability and profiling

81. [x] Added a headless test that completes 100 seeded eight-cell rounds; CI execution is still pending.
82. [~] Tests cover action validation, durations, collisions, guard, combos, contacts, pushboxes and determinism; exhaustive AABB boundary and balance matrices remain open.
83. [ ] ASan/UBSan or equivalent sanitizer CI jobs are not configured yet.
84. [ ] A 30-minute soak run has not been executed.
85. [~] Invalid fighter stats, action enums, arena bounds and elapsed time are now rejected; full overflow analysis and sanitizer/fuzz coverage remain open.
86. [~] Data manifests have repository validation tooling; runtime behavior for a missing/corrupt external combat config has not been independently verified.
87. [ ] Worst-case frame-time profiling has not been performed.
88. [ ] Structured crash logs with seed, state and call stack are not implemented.
89. [ ] A second clean environment has not been tested.
90. [~] The host explicitly releases X11 resources and the active runtime creates no worker threads; shutdown under forced window/display loss still needs testing.

### 10. Finalization and release

91. [~] The audit branch contains the intended source, test and documentation changes by GitHub comparison; a local `git status`/full diff review is not available from this remote-only session.
92. [~] Changes are committed with descriptive messages; commits have not been squashed into a final release history.
93. [x] Root and active README/bootstrap/control documents have been aligned with the procedural runtime.
94. [x] Added `CHANGELOG.md` with the audit workstream changes.
95. [x] Updated `docs/ARCHITECTURE.md` to separate active runtime from legacy research code and list known gaps.
96. [~] A GitHub Actions build/test/data-validation/package workflow already exists. The new audit PR still needs a green run.
97. [ ] Not merged to `main`; merge is blocked until all required checks pass.
98. [ ] No release tag has been created.
99. [ ] No final distributable archive has been assembled and manually launched.
100. [ ] Temporary branches and archival copies have not been deleted; they are intentionally retained pending provenance and release verification.

## Merge gate

Do not merge while any required check is queued, failing or missing. Minimum gate: CMake configure, full build, CTest (including the procedural 100-round test), repository data validation, and package generation. After merge, create the release tag and verify the extracted package before marking the audit complete.
