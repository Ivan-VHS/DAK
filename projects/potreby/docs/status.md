# Potreby status — 0.5.x

## Confirmed in the current source tree

- **Product:** Potreby is one offline local fighting-game project under `projects/potreby/`.
- **Roster:** 15 selectable fighters with stable IDs; a match contains two fighter slots. The compiled C registry, JSON manifest and Reaper input policy are checked for ID parity by CI.
- **Combat:** native C17 authority at 60 Hz, bounded sequenced input, startup/active/recovery, hit/hurt/push geometry, guard, damage, hitstop, stun, combo scaling, resource state, round timer and best-of-three result handling.
- **CPU:** Aggressor/Duelist/Breaker adapter submits through the same input queue as a local player.
- **Procedural rounds:** deterministic seeded AI-only 3–8 beat phrases with bounded candidates, anti-repeat history, presentation metadata and per-beat legality revalidation.
- **Replay:** v1 input/step/round event stream with versioned little-endian encoding, CRC32 corruption detection and deterministic state-digest playback. Replay validation uses the canonical fighter registry, so each selectable roster member is supported.
- **Presentation:** Qt 6 local host, HopeYouRise 60 Hz budget, entity projection, Q16.16 transforms, software rendering and sprite/animation APIs.
- **Content:** 15 fighter records and nine arena records are present. The host's stage catalog is data; finished nine-stage artwork and hazards are not yet considered complete.
- **Sound:** the host may play packaged short voice effects from combat events. Audio remains presentation-only and does not affect simulation or replay digests.

## Verification

- Native test sources exist for combat/replay, procedural rounds, CPU and HopeYouRise integration. The combat tests include a replay round-trip check across the full selectable roster.
- Reaper contract tests cover combat input/replay validation and procedural-round constraints.
- The Potreby CI workflow is responsible for strict C17 builds, sanitizer-backed tests, JSON/profile validation, roster parity and Reaper policy runs.
- Do not mark a check as passed until the corresponding GitHub Actions run has completed successfully for the commit under review.

## Remaining release gates

- Production-approved full-body sprites and complete frame-by-frame animations for all 15 fighters.
- Finished stages, transitions, lighting and reviewed arena hazards for all nine arenas.
- Final move catalogs and human-tested matchup/balance tuning.
- Full Training Lab, Arcade campaign, Fighter Archive and local progression/save integration.
- Replay browser and a versioned extension for procedural-director decisions.
- Controller hotplug/remapping, accessibility, resize/focus and presentation regression checks.
- Duck shell registrar, standalone game-window lifecycle, package update/rollback path.
- Long seeded soak tests, allocation instrumentation and target-hardware p95/p99 frame-time qualification.
- Online PvP/rollback remains unimplemented and is not claimed as part of the current offline build.
