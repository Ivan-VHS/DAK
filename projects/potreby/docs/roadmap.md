# Potreby roadmap — 0.5.x

Canonical project: `projects/potreby/` in `Ivan-VHS/DAK`. One offline fighting game, one authoritative C17 combat runtime, one canonical 15-fighter roster and a nine-entry arena catalog.

## P0 — Product identity and content registry

- [x] Establish Potreby as the only active fighting-game project in DAK.
- [x] Store the project manifest, fighter manifest and arena catalog in the canonical project folder.
- [x] Lock 15 stable fighter IDs and keep the two match slots separate from roster size.
- [x] Preserve nine named arena records.
- [x] Record the source and acceptance boundaries for design workbooks, assets and host integration.

## P1 — Deterministic offline combat

- [x] Native C17 combat library with a fixed 60 Hz simulation.
- [x] Bounded input queue, sequence checks and deterministic seeded state.
- [x] Fighter state transitions, startup/active/recovery, hit/hurt/push geometry, block, damage, hitstop and stun.
- [x] Resource/meter, combo scaling, round timer and best-of-three adjudication.
- [x] All 15 named fighters available through the canonical registry and native select flow.
- [ ] Complete reviewed move catalogs and matchup/balance passes for all 15 fighters.

## P2 — Local game host and presentation

- [x] Qt 6 desktop host with keyboard controls and local 1v1 match flow.
- [x] Player-two local/CPU toggle and pause handling.
- [x] HopeYouRise fixed-step budget, presentation projection, software-renderer fallback and animation/atlas APIs.
- [ ] Ship approved full-body fighter atlases and complete idle/walk/guard/attack/hit/KO/win animation sets.
- [ ] Wire all nine arena records to finished stage backgrounds, transitions and reviewed, telegraphed hazards.
- [ ] Complete controller hotplug/remapping, focus/resize handling and visual regression capture.

## P3 — CPU, round director and replay

- [x] Aggressor/Duelist/Breaker CPU decision adapter using the standard combat input queue.
- [x] Seeded 3–8 beat procedural action director with candidate legality checks and player-input protection.
- [x] Replay v1 event stream, CRC32 corruption check and deterministic playback.
- [x] Extend replay validation to every selectable fighter through the canonical registry.
- [ ] Version a replay extension for director-plan/decision events; v1 intentionally does not claim to record those events.
- [ ] Add broader seeded soak, long-match replay and cross-build compatibility tests.

## P4 — Game modes and player progression

- [ ] Arcade campaign flow with stage selection, opponent route, progression and final encounter.
- [ ] Training Lab with frame/state/input history, hitbox overlays and repeatable scenarios.
- [ ] Fighter Archive with complete move data, tutorials and approved character biographies.
- [ ] Versioned local profiles, unlock state and save migration.
- [ ] Replay browser, round-by-round navigation and practice-from-replay workflows.

## P5 — Art, audio and accessibility

- [ ] Approve original production artwork and provenance for every fighter and arena asset.
- [ ] Complete atlas slicing/packing, palette validation, pivot checks and animation lint.
- [ ] Connect camera/VFX/animation metadata to the native host and add fixed-seed screenshot tests.
- [ ] Complete HUD scaling, color-contrast and input accessibility options.
- [ ] Keep all audio presentation-only and driven by combat events; no audio-production modules belong in Potreby.

## P6 — Release and platform integration

- [ ] Run clean Release and sanitizer builds, all CTest targets and native host smoke tests on supported machines.
- [ ] Qualify 60 Hz frame pacing, memory/allocation behavior and long seeded match soak tests.
- [ ] Finish Duck shell registration, app-window lifecycle, package activation and rollback integration.
- [ ] Review package contents, asset licenses and third-party provenance.
- [ ] Consider rollback/online PvP only after local deterministic parity, security review and a separate approved network design.

A milestone is complete only when implementation and repeatable test evidence exist. A workbook row, design note, manifest entry or README statement alone is not acceptance.
