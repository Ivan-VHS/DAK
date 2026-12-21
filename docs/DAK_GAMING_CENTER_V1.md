# DAK Gaming Center v1

## Product surface

The native Mora desktop exposes one Gaming Center through two existing application entries:

- **Illidia** opens the **Games** tab.
- **Mora Boost** opens the **Performance** tab.

Both are views of the same window and read the game inventory from `catalogs/games.v1.json`. Game metadata is not copied into app-specific local string collections.

## Registered games

| Game | Collection | Current state | Source |
|---|---|---|---|
| Potreby | Main DAK games | Draft implementation PR #659 | [PR files](https://github.com/Ivan-VHS/DAK/pull/659/files) |
| Pendulum Latch DX | Arcade DX Triple Pack | Game sources in PR #663; host launch not integrated | [PR files](https://github.com/Ivan-VHS/DAK/pull/663/files) |
| Phase Shift DX | Arcade DX Triple Pack | Game sources in PR #663; host launch not integrated | [PR files](https://github.com/Ivan-VHS/DAK/pull/663/files) |
| Pulse Vault DX | Arcade DX Triple Pack | Game sources in PR #663; host launch not integrated | [PR files](https://github.com/Ivan-VHS/DAK/pull/663/files) |
| Ponble | Illidia external games | External host integration proposal; process launch is not implemented | [PR files](https://github.com/Ivan-VHS/DAK/pull/646/files) |
| ORBITAL BREACH | Upcoming projects | Concept only; no source or built package in DAK | No source yet |

Arcade1B DX is the shared deterministic runtime/contract workstream for the three Arcade DX games; it is not counted as a separate game. The DAK Game Engine is platform infrastructure, not a game.

Potreby's canonical playable roster remains **Ivan and Mora**. A larger roster in an unmerged proposal is not treated as an approved product change.

## Maturity and execution policy

Version 1 supports only these catalogue states:

- `in_review`: source work exists on an unmerged pull request.
- `external_pending`: the game is external or host integration is incomplete.
- `planned`: a concept is recorded but source/build evidence is absent.

Every current entry has `launchable: false`. The UI therefore renders disabled launch state and only offers source/review navigation where an HTTPS GitHub URL is provided. It does not execute commands, install runtimes, download archives or launch external processes.

A future playable state requires a separate reviewed contract update plus an installed, hashed game package, a qualified runtime/host adapter, capability policy, explicit user launch action, and platform-specific build/test evidence. Until those gates exist, the center must not show a working Play action.

## Performance preferences

The Performance tab preserves the local preference controls for mode, FPS cap, display refresh, render scale, background budget, optional overlay, opt-in telemetry and restore preference. These values are stored in the user's application settings. They do not currently apply scheduler, GPU, driver, TDP, fan, display or other host changes; the panel states this explicitly.

## Validation

- `schemas/dak.game-catalog.v1.schema.json` defines the versioned data contract.
- `src/game_catalog_contract.c` rejects malformed IDs, unknown maturity states and every launchable claim in v1.
- `desktop-native/src/game_catalog.cpp` enforces bounded JSON size/count, unique IDs, known states and HTTPS links to github.com.
- Python schema tests and native C/C++ regression tests cover invalid IDs, duplicate records, unsafe URLs, unknown states, oversize input and fake launchable claims.
