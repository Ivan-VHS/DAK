# Potreby verification — v0.5.0

Native CTest covers all 15 playable fighter definitions, unique signatures/comeback routes, the retained Ivan/Mora passives, Shcherbaty Row Ledger, close-range 12-point Pickpocket Guard reflection, guard-break super, PCG32 seeding, anti-spam, Fake-Out, Just Guard and Wall-Splat.

Reaper acceptance tests cover the 15-fighter data table, per-fighter stats/signatures, Shcherbaty guard-break/meter budget, nine arenas and campaign opponent rotation. They are authored but remain unexecuted until the Reaper reference runtime is present.


## Final Ray arena regression

The native self-test now expects the original nine arena identifiers in their existing order followed by thirteen distinct Final Ray stages (22 total). The test checks the full stage-name catalogue; the backdrop renderer is indexed from the same zero-based arena order.