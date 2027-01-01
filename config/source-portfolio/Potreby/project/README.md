# Potreby

**Potreby** is a tactical fighting game for **DAK**. The repository has one default product build: the native C++20/X11 game in 02-Current-Source/v0.4.0.

## The playable game

The canonical gameplay path is a procedural tactical duel: each player locks eight cells using only hand attack (P), foot attack (K) or guard (G). The native 60 Hz simulation resolves each cell for 5–15 seconds through fifteen procedural decision phases. Fighters move, jump, close or break distance, attack continuously or defend; damage requires a real hitbox/hurtbox intersection. Neighboring cells unlock combo routes. The separate Reaper path remains a technical prototype, not a second game.

The native game includes:

- Arcade / story run against adaptive CPU opponents;
- local two-player Versus;
- Training mode and a fighter Gallery;
- 14 named fighters and 9 arenas;
- eight-cell hand/foot/guard planning, procedural movement and jumping, hitbox-accurate contacts, blocking, knockback, wall-splat and neighbor-cell combo routes;
- local win/loss profile and last-match log.

This is a playable tactical prototype. It is not a claim of finished production art, online PvP, rollback netcode, final sprite animation or DAK release certification.

## Install a published release (Linux x86_64)

The normal user path is the prebuilt release installer; it does not compile the source tree.

From a Potreby checkout:

    python3 tools/install_potreby.py

The installer selects the newest stable GitHub Release containing both the Linux x86_64 TGZ package and SHA256SUMS. It verifies the archive before extraction and rejects unsafe archive entries.

Installed files go to ~/.local/opt/potreby/<release-tag>/. The launcher is placed at ~/.local/bin/potreby; add ~/.local/bin to PATH when needed. To install a specific preview or tagged release, pass --release <tag>.

**Availability:** the current GitHub Releases page does not yet contain a compatible install package. The installer reports this clearly until a tagged release publishes the package and checksum. Windows and macOS packages are not claimed.

## Developer build on Linux

Requirements: CMake 3.20+, a C++20 compiler, X11 development headers and libpng.

On Ubuntu/Debian:

    sudo apt-get update
    sudo apt-get install -y build-essential cmake libx11-dev libpng-dev
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure

Run the game from a graphical X11 desktop:

    ./build/bin/potreby

CLI checks:

    ./build/bin/potreby --help
    ./build/bin/potreby --version
    ./build/bin/potreby --self-test

The interactive window needs an X11 display. The automated self-test and CLI checks do not.

## Deterministic reference tools

The root C++ reference core is built as a supporting static library; it is not a second game executable. The build also provides:

    ./build/verify_replay <file.rply>
    ./build/potreby_replay_to_json <input.rply> [output.json]
    ./build/potreby_replay_diff <left.rply> <right.rply>
    ./build/potreby_tournament --matches 10000 --seed 42 --max-ticks 1800

The replay verifier re-simulates each normalized input frame and compares the recorded state hash. The JSON exporter produces a readable frame log. The tournament runner is a deterministic, headless CPU-vs-CPU reference-core workload; its output is not a balance certification for the active tactical game.

The reference core uses Q24.8 fixed-point positions, a 60 Hz fixed-step accumulator, explicit replay versions and FNV-1a state hashes. FrameSnapshot save/load and rollback resimulation are covered by C++ acceptance tests. These guarantees apply to the reference core, not automatically to the separate native tactical mode or the external Reaper runtime.

## Repository audit and pre-commit

Run the read-only repository audit:

    python tools/repository_audit.py --check

Install the optional staged-file guard:

    python -m pip install pre-commit
    pre-commit install

The audit reports repository history/hotspots, local stash and reflog visibility, large files, duplicate content, similar source files, encoding issues, conflict markers and suspicious credential patterns. It does not rewrite Git history, delete archives or modify local backups.

## Controls

The title screen lists the four modes. In fighter select, Player 1 uses the arrow keys or A/D/W/S; Player 2 uses I/J/K/L. During planning, fill all eight cells. Player 1 uses Z (hand), X (foot), C (guard), Backspace (undo) and Enter (start once the plan is 8/8). Local Player 2 uses N (hand), M (foot) and comma (guard); both plans must be 8/8 before the round starts.

## Release package and installation

The tagged release workflow compiles and tests the Linux x86_64 executable, validates the finished TGZ payload, and attaches the executable, package, SHA-256 checksums and a source-bound `POTREBY-RELEASE-MANIFEST.json` to the GitHub Release only after all checks pass. The manifest records the exact source revision, target platform and artifact digests; the installer continues to verify the TGZ against `SHA256SUMS`. The TGZ contains the executable, this README and the Apache-2.0 license.

The portable package excludes the historical portrait atlas until its redistribution rights have been verified per asset. A source checkout can load the local atlas; the binary package uses a built-in monogram fallback and does not require archived artwork.

## Repository map

- 02-Current-Source/v0.4.0/ — the one active native game, roster data, Reaper source material and native self-tests.
- include/potreby/, src/, tests/ — deterministic reference library, replay code and acceptance tests.
- tools/ — installers, project-data validators, replay utilities and repository audit.
- 01-Product-Canon/ — product decisions, identity, visual contract and asset provenance.
- 03-DAK-Integration/ — DAK adapter contracts; these require the corresponding DAK source tree and are not standalone builds.
- Art/, Manifests/, 2026-12-22-23/, Project-Source-Snapshots/ and dated archives — preserved source/reference material, not extra game executables.

Historical prototypes and input archives are preserved for provenance, not presented as active competing products.

## License and content

The code distribution includes the repository's Apache License 2.0. Third-party libraries retain their own licenses. Archived artwork and media remain subject to the per-asset provenance and redistribution audit; their presence in Git does not grant permission to bundle them.

## Polyglot Native

Optional native interop module: ABI, build instructions and project-specific boundaries are documented in modules/polyglot-native/README.md. The C ABI header is modules/polyglot-native/include/ivhs_polyglot.h and the smoke test is modules/polyglot-native/tests/polyglot_smoke.c.

## Engineering workflow

The repository also includes issue and pull-request templates, a security policy, editor and Git attributes, and a machine-checked repository profile. Validate project data with:

    python tools/validate_data.py
    python tools/validate_assets.py

See docs/REPOSITORY_PROFILE.md, docs/REPO_MAP.md and docs/AUDIT_REPORT.md for repository conventions and current limits.
