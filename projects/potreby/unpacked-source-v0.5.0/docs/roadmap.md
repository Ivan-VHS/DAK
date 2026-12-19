# Potreby roadmap 0.5.0

## Completed in this increment

- Unified 15-fighter identity: 14 named Library fighters plus retained Shcherbaty/GAPJACK.
- Unlocked select/gallery, 5×3 grid, stable IDs and data-driven profiles.
- Native Shcherbaty mechanics: Row Ledger, close-range 12-point Pickpocket Guard reflection and guard-breaking Lost Fruit.
- Reaper data/action integration for fighter 15, meter theft and arcade opponent pool.
- Native deterministic PCG32 seed and seed capture in match trace.

## Next engineering gates from the attached engine specification

1. Replace dynamic containers in the authoritative hot simulation with permanent arena, frame scratch and fixed pools; instrument zero allocations per logical tick.
2. Connect the native host to the Reaper 60 Hz authority via a versioned adapter; test pause, hitstop, input loss and frame pacing.
3. Add caller-owned replay buffers, snapshot/restore and corrected-input rollback, then compare deterministic state digests over 500 seeded rounds.
4. Build a verified Reaper/MOST compile pipeline: lexer/parser, semantic validation against fighter/move/frame-data schemas, then flat bytecode; do not interpret source strings during combat.
5. Expand art validation: atlas dimensions/padding/pivots, per-fighter palette LUTs, frame-data/hitbox authoring and deterministic visual regression. The current 64×64 atlas contains portraits, not full-body animation clips.
6. Integrate Duck app manifest, user-data boundaries, file associations, atomic package activation and rollback only through a real host/updater interface.

Release claims require concrete evidence per gate; a documented contract or CI workflow alone is not proof of runtime completion.
