# Potreby verification — v0.5.0

Native CTest covers all 15 playable fighter definitions, unique signatures/comeback routes, the retained Ivan/Mora passives, Shcherbaty Row Ledger, close-range 12-point Pickpocket Guard reflection, guard-break super, PCG32 seeding, anti-spam, Fake-Out, Just Guard and Wall-Splat.

The combat regression executable additionally checks the eight-slot input ring, input retention during hit-stop, zero-frame Recovery, 20 seeded replay encode/decode/playback scenarios with per-step digest verification, and 1,000 headless scripted-bot rounds across the 15-fighter roster.

Reaper acceptance tests cover the canonical 15-fighter roster, frame-data bounds, the eight-slot/eight-frame input profile and the generated `.neka` input-admission composite. They are wired into `potreby-check.yml`; results are considered verified only after the corresponding CI run completes successfully.
