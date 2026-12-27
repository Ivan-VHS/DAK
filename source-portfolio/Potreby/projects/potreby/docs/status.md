# Potreby — implementation status

Date: 2026-12-25. Patch version: 0.4.0.

## Canonical decisions

- Canonical project: `Ivan-VHS/DAK/projects/potreby/`.
- Product: Potreby, fighting game for Duck.
- Fighter roster: Ivan and Mora only.
- Arena catalog: nine approved stages from `data/arenas.v1.json`.
- Target real-time combat logic: Reaper `.rpr`, deterministic 60 Hz simulation.
- Product policy: offline-first; network, account, cloud, matchmaking, online ranking and remote telemetry are not required or in scope.

## Implemented in 0.4.0

- Native local profile format `POTREBY_PROFILE_V2`, with FNV-1a corruption detection, bounded file reads, atomic temp-write/rename, and legacy `wins losses` migration.
- Local match statistics and arcade progress persisted to the user's data directory.
- Last-round replay format `POTREBY_REPLAY_V3`, storing both input streams, match selectors, seed, round-start health and positions, arena damage state, and final health.
- Replay playback restores the recorded round-start health and reuses stored inputs; final result and health are checked against the recorded summary.
- Storage errors are surfaced in the title UI instead of aborting the entire session.
- Native offline-store tests cover profile/replay round trips, migration, checksum corruption, malformed trailers, oversized files, integer narrowing, and invalid button streams.
- Muted arena accents replace the previous saturated cyan/cobalt treatment; the canonical arena names and two-fighter roster remain fixed.

## Verification performed

| Check | Result |
|---|---|
| CMake configure, Release, C++20 | PASS |
| Native build | PASS |
| `potreby.self-test` | PASS |
| `potreby.cli-help` | PASS |
| `potreby.cli-version` | PASS |
| `potreby.offline-store` | PASS |
| Native CTest total | **4/4 PASS** |
| Reaper `.rpr` acceptance suite | Not run: reference runtime unavailable in this environment |
| Native GUI smoke launch under Xvfb | PASS |
| Local replay opened through menu key `5` under Xvfb | PASS — result screen showed `REPLAY VERIFIED / IDENTICAL RESULT` |
| Real Duck desktop package/device input | Not verified |

## Known remaining work — not falsely marked complete

1. Connect Reaper's 60 Hz deterministic world to the native host scheduler, keyboard/gamepad adapter, and renderer. The native app still runs the tactical ten-input/eight-cell prototype.
2. Build the final pixel-art pipeline and approved fighter animation sets; current silhouettes are procedural placeholders.
3. Add a true training overlay with frame/state/input history and hitbox/hurtbox visualisation to the Reaper host.
4. Run the `.rpr` acceptance suite under the pinned reference Reaper runtime and reconcile diagnostics.
5. Add local-language strings and accessibility options, then verify them on actual Duck display targets.
6. Add authored game sound assets through a game-event adapter only; no audio-production tool suite is to be placed inside Potreby.
7. Qualify installation, launcher handoff, DPI/display handling, clean uninstall, and data preservation on Duck.

## Important replay boundary

The current tactical host saves the final round that ended the match, not every round in a full set if a draw caused another round to be played. Full match-history replay belongs to the Reaper real-time host integration. A capture of the verified native replay result is stored at `docs/verification/local-replay-result.png`.
