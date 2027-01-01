# Potreby Reaper policy project

**Manifest:** `policy/reaper.project.json`  
**Contract:** `reaper.project/v1`  
**Status:** dependent on Reaper PR #1126

## Purpose

Treat the gameplay policy sources as one checked Reaper project rather than as unrelated scripts.

The manifest includes the current policy entrypoints:

- `combat_policy.rpr` — input command shape, fighter identity, move and replay policy validation.
- `round_director_policy.rpr` — bounded offline round-plan and action-selection validation.
- `offline_profile.rpr` — the four permitted local modes, two-slot match bound, 60 Hz profile, fifteen canonical fighter IDs and bounded replay admission.
- `training_policy.rpr` — local Training Lab dummy behavior, reset/health/meter options, frame-step, and bounded local input recording.

The canonical roster and arena data remain owned by Potreby's versioned game data. The policy files do not create a second roster authority.

## Check

After Reaper's project-check command is available:

~~~sh
python -m reaper project check projects/potreby/policy/reaper.project.json
python -m reaper project check projects/potreby/policy/reaper.project.json --json
~~~

This check parses and type-checks the complete import closure without executing source. The deny list blocks network, process, direct device, native and unsafe effects from the static function-effect closure. It does not replace runtime validation.

## Offline ownership boundary

- Potreby's C17 combat runtime remains authoritative for fixed-step state, hit confirmation, damage, stun, rounds and replay state.
- Reaper owns bounded input and round-policy contracts; it does not become a second combat simulator.
- CPU opponents and local two-player matches remain local.
- No lobby, matchmaking, server authority, online PvP or remote service dependency is introduced by this manifest.
- The host remains responsible for local presentation and input; static policy validation does not grant host capabilities.

## Merge dependency

This DAK manifest depends on [Potreby offline-policy PR #880](https://github.com/Ivan-VHS/DAK/pull/880), [Training Lab policy PR #885](https://github.com/Ivan-VHS/DAK/pull/885), and [Reaper PR #1126](https://github.com/Ivan-VHS/Reaper/pull/1126), which introduces `reaper project check`. Keep this PR in Draft until that command is merged and the project check is run against the DAK policy sources.
