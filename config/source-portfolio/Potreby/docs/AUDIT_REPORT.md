# Potreby repository audit — checklist 101–300

Audit baseline: main commit f92b0d522e15 (2026-12-25). Changes proposed by this audit are isolated on branch audit/potreby-101-300. This report distinguishes repository evidence from runtime and manual checks that cannot be inferred from source files.

## Executive result

The repository already had a versioned C++20/X11 product, fighter and arena data, a deterministic fixed-point reference simulation, replay serialization, documentation, release packaging and GitHub Actions. The critical engineering gap was that the reference simulation and its tests were not part of the root CMake build. The audit changes connect that code to real build/test targets, correct compile-blocking source defects, add snapshot restore and rollback tests, and provide replay verification, JSON export and headless tournament tooling.

A passing CI run proves only the targets and commands that CI actually executes. It does not certify the external Reaper interpreter, DAK desktop integration, final art, physical-device behavior or manual playtests.

## Implemented in this change

| Checklist area | Change |
|---|---|
| 115–117 | Added an optional staged-file guard through pre-commit configuration. It blocks compiled/archive artifacts, build-output paths, conflict markers and credential-shaped values while allowing normal image assets. The hook does not rewrite Git history or mutate a developer's local Git config. |
| 120 | Added a curated repository map for the active product, reference core, validation tools and preserved archives. |
| 121–140 | Connected the already-separated reference simulation/presentation/replay sources as a static library. The active X11 game remains the only game executable. |
| 141–146 | Built the fixed-point simulation and replay code in CI; added replay contract tests and end-to-end record/verify/diff/JSON checks. |
| 147–150 | Added versioned FrameSnapshot save/load, validation of restored state, and rollback/resimulation parity tests. The current reference core has no simulation-owned PRNG; its versioned DeterministicRng remains independently tested. |
| 152, 157 | Added readable JSON replay export and verify_replay, which re-simulates inputs and checks every recorded state hash. |
| 205–209 | Added a deterministic headless tournament runner with configurable match count, seed and tick cap. CI executes a small smoke tournament; the 10,000-match batch is an available command, not a performance claim. |
| 212–215 | Added mirrored-player symmetry, snapshot validation, rollback and replay-format regression tests. |
| 261–266 | Expanded CI acceptance to both Debug and Release configurations, plus AddressSanitizer/UndefinedBehaviorSanitizer runs. |
| 269 | Added a read-only audit for conflict markers, suspicious credential shapes in the current tracked worktree, OS debris, text encoding/line endings, oversized files, duplicate content and highly similar source files. It reports visible Git history/hotspots, stash and reflog counts when available. |
| 281–285 | Added this evidence-based audit report and repository map; existing README, architecture, roadmap, controls and release checklist remain the project documentation baseline. |

## Existing evidence retained

- Root .gitattributes and .editorconfig specify LF and UTF-8 defaults for text sources.
- .gitignore already excludes common OS metadata and local build output.
- LICENSE is present at the repository root.
- Root CMake builds the active native product; this change adds the reference library and its tools/tests without installing another game.
- The codebase already contains Q24.8 fixed-point coordinates, a 60 Hz fixed-step accumulator, deterministic PRNG v1, FNV-1a state hashes, and versioned .rply v1 headers/frames.
- The active native game has 14 fighter entries, 9 arenas, a 1280×720 design surface and a portrait atlas. Portraits are not full-body animation atlases.
- The release workflow creates a Linux package and SHA-256 checksum file. The product README correctly describes the release platform as Linux/X11.

## Still partial, missing or unverified

| Checklist numbers | Status and reason |
|---|---|
| 101, 103, 105, 108–110, 118 | The audit summarizes visible local Git history and hotspots, but does not yet scan every historical blob for credentials; that needs a dedicated history scanner such as Gitleaks on the full object database. Remote GitHub views cannot expose a developer's local reflog, stash entries, unpushed commits or backup-folder timestamps. The audit does not rewrite history or create a last-known-good tag without a verified green build. |
| 102, 103, 109 | Stash extraction, reflog recovery and filesystem timestamp comparison require the original developer machine and its local backup directories. |
| 106–107 | The repository contains historical ZIP archives larger than 5 MiB. Moving them to Git LFS or rewriting history is deliberately not automatic because it changes clone history and can break existing checkouts; each archive needs an explicit custody decision. |
| 111, 114 | Duplicate removal and nested-license consolidation require provenance and legal review; the audit reports candidates rather than deleting evidence. |
| 121–140 | The reference core is separated, but the active native product still has a large Game implementation. Zero-allocation guarantees, fixed-size effect pools, a complete event queue, universal POD data, and registry-based fighter/arena loading are not claimed. |
| 141–160 | Snapshot/restore and rollback dry-run are testable in the reference core. Ten curated golden replay files, frame rewind UI, online rollback networking, spectator support, and full integration of replay into the active tactical game remain outstanding. |
| 161–180 | The reference MoveSpec carries startup/active/recovery, damage, stun and hitbox fields. A complete production frame-data catalog, full cancel/scaling/pushback/wakeup system, and acceptance of every visual combat effect are not established by that generic reference move. |
| 181–200 | The visual direction includes 16:9 desktop composition and the native surface is 1280×720. Full 16:10/21:9 behavior, complete keyboard/gamepad focus navigation, rebinding, localization, photosensitivity settings, DPI behavior and real-device visual checks remain unverified. |
| 201–220 | The active prototype contains CPU opponent logic and training mode. The new tournament runner is a reference-core load test, not a balance certification. Win-rate charts, matchup thresholds, long-run fuzzing, >85% coverage and full 27-trigger validation under the Reaper runtime remain outstanding. |
| 221–240 | Audio runtime and audio production features are intentionally outside Potreby's current product boundary. No audio subsystem is introduced by this audit. |
| 241–260 | A 14-portrait atlas and 9 arena records exist. Full frame-by-frame fighter animation, animation-atlas import validation, GPU performance budgets, dynamic camera and automated screenshot baselines remain open. |
| 261–280 | The automated product target is Linux/X11. Windows/macOS builds, a native Windows clean-machine check, clang-tidy/cppcheck adoption, a dedicated PowerShell clean script, and complete release-size certification are not claimed. |
| 281–300 | Documentation is present and extended, but blind playtests, 20 uninterrupted manual rounds, clean-machine install validation, cold-storage backup, archive cleanup, release publication and final working-tree cleanliness require external/manual confirmation. |

## Important architectural boundary

Potreby currently has one active native tactical game target under 02-Current-Source/v0.4.0 and a supporting deterministic reference core at the repository root. Reaper source files and tests are authored in the repository, but the external Reaper runtime is not bundled by this C++ build. DAK integration requires the matching DAK host environment. The report therefore does not mark either runtime path as production-ready.

## Required acceptance after this PR

1. GitHub Actions must pass both Linux Debug and Release builds.
2. The sanitizer job must pass without ASan, UBSan or leak reports.
3. Native game tests, reference combat/runtime/replay tests, replay tools and headless tournament smoke must pass.
4. Project-data, asset and repository audits must pass blocking checks.
5. The complete Reaper acceptance suite and DAK host integration must be run separately in their supported runtimes.

No item is marked production-ready solely because documentation or a test fixture exists.
