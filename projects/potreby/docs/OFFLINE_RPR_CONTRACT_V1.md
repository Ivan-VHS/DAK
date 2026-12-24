# Potreby — offline Reaper policy v1

`policy/offline_profile.rpr` is the Reaper admission contract for local game sessions. It does not implement combat or grant host capabilities: C17 remains authoritative for movement, hitboxes, collision, damage, stun, rounds and replay state.

## Allowed modes

- `arcade`: one local controller and one CPU-controlled fighter.
- `local-versus`: two local controllers.
- `training`: one local controller and a training target.
- `replay`: playback/inspection without live match controllers.

All modes use exactly two active combat slots, a deterministic 60 Hz simulation profile, zero remote peers and no network requirement. Online Versus, ranked matchmaking, servers and rollback networking are deliberately outside this contract.

## Replays

The policy validates the current native replay envelope: 60-byte header, 24-byte event record and 4-byte trailer. The Reaper admission cap is 262,144 events (6,291,520 encoded bytes). The C17 replay reader remains responsible for validating the actual buffer, version, event ordering, fighter IDs, checksums and playback state.

## Fighter IDs

The module pins the currently selectable fifteen IDs. Historical technique profiles and the unapproved 16–30 source atlas are not selectable fighters. Matchups with an unknown or duplicate fighter ID are rejected.

## Verification

Run from the repository root:

```sh
PYTHONPATH=projects/reaper python -m reaper --check projects/potreby/policy/offline_profile.rpr
PYTHONPATH=projects/reaper python -m reaper --check projects/potreby/policy/offline_profile_tests.rpr
PYTHONPATH=projects/reaper python -m reaper projects/potreby/policy/offline_profile_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm projects/potreby/policy/offline_profile_tests.rpr
```
