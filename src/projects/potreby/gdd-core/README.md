# Potreby GDD Combat Profile v1

This C17 library turns the rules in the supplied 66-sheet workbook into a bounded, deterministic compatibility simulation. It is deliberately separate from the active Potreby 0.6.0 eight-cell host runtime: it records and tests P/K/G rules without replacing the current 15-fighter roster, nine arenas, or Attack/Maneuver/Mobile Guard controls.

## Implemented contracts

- Standard eight-cell queue; optional ten-cell queue; ten-round match cap.
- Three actions only: P (hand attack), K (kick attack), G (guard). G blocks P and K for zero direct damage unless the guard has been broken by ignoring a static warning.
- Deterministic priority exchange using hit history, action type, inertia and derived mobility; no random winner selection. The 96-unit close-range cutoff used for P priority is an implementation default, not a workbook-authored balance constant.
- Static warning after three identical actions or three idle registrations; switching actions clears an unbroken warning. A fourth identical action breaks guard. A counter against an attacking fighter in Static Warning applies the workbook's 1.35 damage factor and requests one skipped next slot.
- Perfect parry on G versus K in slots 4 or 8, or against a third combo hit: zero damage, +2 next-cell priority and 350 ms slow motion.
- Combo-derived short dodge (G→P/K), side roll (K→G→P), high jump (P→K→K) and clash rebound. Short dodge halves counterattack damage; high jump avoids a low attack.
- P damage 45, K damage 75, slot-eight finisher ×1.5 after at least four confirmed combo hits, and +5% damage taken per round from round 6 through round 10.
- Ordinary and critical clashes, including the slot-four/slot-eight flow shockwave and 500 ms slow motion.
- Caller-owned fighter state, fixed-size histories, integer arithmetic and no heap allocation in the simulation path.

## Compatibility boundary

The active 0.6.0 native host keeps its existing three tactical choices (Attack, Maneuver, Mobile Guard). The workbook's P/K/G model is exposed here as a versioned rules profile: P maps to an attack candidate, K to a heavy/special candidate, G to mobile guard; mobility is derived from action history and is not another button. Type-specific fighter data continues to come from ../data/fighters.v1.json.

The workbook's presentation and technology chapters describe targets and content direction. This increment does not claim the complete procedural animation stack, production art, GPU submission, rollback transport, online PvP, game audio, or target-hardware 60 FPS qualification.

## Build and test

    cmake -S projects/potreby/gdd-core -B build/potreby-gdd -DCMAKE_BUILD_TYPE=Debug -DPOTREBY_GDD_ENABLE_SANITIZERS=ON
    cmake --build build/potreby-gdd --parallel 2
    ctest --test-dir build/potreby-gdd --output-on-failure
