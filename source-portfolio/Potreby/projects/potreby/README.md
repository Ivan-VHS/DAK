# Potreby 0.4.0 — offline-first Duck fighting game

**Potreby is the fighting game for Duck.** Canonical project location: `projects/potreby/` in `Ivan-VHS/DAK`. This package preserves that repository layout.

## Product contract

Potreby is designed to work completely offline. No login, account, network connection, matchmaking service, cloud save, remote asset download, or remote entitlement is required. Arcade, CPU fights, local two-player, training, gallery, profile storage, and replay are local.

The playable roster is deliberately fixed to **Ivan and Mora**. The nine arenas are the approved project catalog: Factory Yard, Night Bridge, Arcade Hall, Harbor Crane, Underground Ring, Tower Rooftop, Neon Dock, 16-Bit Rooftop, and Metro Depot. “Neon Dock” is a location name, not a neon-art direction. The visual language is black / white / yellow with a restrained violet identity for Mora; no neon glow or gratuitous cyber-noise.

## What changed in 0.4.0

- Versioned local profile storage with checksum validation, atomic replacement, and migration of the previous two-counter save.
- Local campaign progress: unlocked stage and completed-stage flags persist between launches.
- Last-round replay file stores both input streams, fighter selection, arena, mode, CPU difficulty, match seed, round-start health/positions, arena damage state, and final health.
- Replay playback uses the saved inputs, then verifies the final winner and health totals.
- Storage failures are reported in the UI; the session can continue without writing progress.
- New offline persistence tests cover migration, round-trip, malformed data, checksum mismatch, integer narrowing, file-size limits, and replay validation.
- Arena accent colors are restrained; stage identities and roster remain unchanged.

## Architecture and maturity

| Layer | Responsibility | Status |
|---|---|---|
| Reaper `.rpr` | Canonical deterministic real-time combat rules, state machine, frame data, CPU, campaign route | Implemented source; reference runtime tests still need execution |
| Native C++20/X11 | Current tactical ten-input/eight-cell playable host, menus, local versus, training/gallery surfaces | Builds and has four passing CTest checks |
| Offline store | Native profile, arcade progress, last-round replay, corruption checks | Implemented and covered by tests |
| Reaper/native bridge | Fixed-step host loop, normalized physical input, Reaper snapshot renderer | Not yet integrated |
| Art pipeline | Approved pixel-art sprite sheets, atlases, final animations and backgrounds | Not yet final; current silhouettes are procedural placeholders |
| Audio events/assets | Local playback of authored game cues | Not integrated; no audio-production subsystem is included |

**Important:** the current native screen still uses the older tactical planning ruleset. It is not being represented as the Reaper real-time engine. The Reaper combat core is the target real-time ruleset, but the host adapter remains an open integration gate.

## Build

Requires CMake 3.20+, a C++20 compiler, and X11 development headers.

```sh
cmake -S projects/potreby -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure
```

CLI checks:

```sh
projects/potreby/release/bin/potreby --self-test
projects/potreby/release/bin/potreby --version
```

## Controls

See `docs/controls.md`. Main menu: `1` Arcade, `2` Local Versus, `3` Training, `4` Gallery, `5` Watch Last Local Replay. Two-player uses the same keyboard/device.

## Local data and replay

See `docs/offline-architecture.md`. The native replay flow was opened via the menu and its recorded result was verified under Xvfb; see `docs/verification/local-replay-result.png`. Data is stored under `XDG_DATA_HOME/potreby/`, or `HOME/.local/share/potreby/` when XDG is not set. No remote data store exists.

## Reaper tests

When the reference Reaper runtime is installed:

```sh
cd projects/potreby/reaper
./run_tests.sh
```

The reference runtime is not installed in the current build environment, so the `.rpr` acceptance suite is authored but has not been executed here.

## Canonical project boundaries

- `data/fighters.v1.json` and `data/arenas.v1.json` are the source-of-truth content catalogs.
- `reaper/source/` contains the Reaper public API, combat engine, fighter data, CPU, and arcade campaign.
- `source/main.cpp` is the current native tactical host.
- No generated workbook placeholders become game content.
- No unapproved fighter slots are added.
- Online PvP, online matchmaking, online ranking, cloud sync, and remote telemetry are out of scope.
- Keep game logic in Reaper where appropriate; do not move operating-system privileges or hardware driver work into the game.

## Tests

`ctest` runs the native combat self-test, CLI help/version smoke tests, and the offline store test suite. Passing native checks does not imply Reaper runtime conformance or a release-qualified Duck desktop build.
