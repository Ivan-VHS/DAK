# Potreby combat simulation migration receipt v1

**Status:** PARTIAL — a Reaper implementation of the small native combat simulation core is added.
**Target:** `reaper/combat_simulation_v1.rpr`
**Compatibility source retained:** `Potreby/src/combat_simulation.cpp`
**Native contract:** `Potreby/include/potreby/combat_simulation.hpp`
**Native test reference:** `Potreby/tests/combat_tests.cpp`

## Ported behavior

The Reaper module mirrors the C++ simulation's abstract 1,000-unit arena, 12-unit movement, 60 Hz logical rate, fighter states, startup/active/recovery timing, hitstun/blockstun, front-and-range checks, health damage, pushback, simultaneous contact collection, knockout and round freeze.

The Reaper fixture includes the four existing C++ test scenarios and adds simultaneous trades and arena-edge movement cases.

## Important separation

This is the small deterministic combat simulation in `Potreby/src/combat_simulation.cpp`. It is not a port of the larger tactical game engine, AI, renderer, asset pipeline, input device layer or the separate existing Reaper fighting prototype. The README's canonical product remains the C++20/X11 game until feature parity and packaging are demonstrated.

## Verification gaps

- The Reaper source fixture has not been executed in this migration run.
- No differential run against the C++ test executable has been performed.
- The C++ simulator and tests remain unchanged.
- The Reaper function returns list-based state records rather than C++ class instances; a versioned public interface/host adapter is still needed.
- Reaper's current `number` kind does not distinguish integer-valued floats from integers. The port checks whole-valued numeric inputs and native bounds, but strict native integer-type parity needs a typed-number predicate or ABI boundary check.
- Integer overflow semantics at extreme native-width boundaries need explicit cross-engine tests.

## Retirement gate

Retain C++ until the Reaper test is run in CI, all C++ test vectors and boundary cases compare identically, the caller and native game build consume the Reaper implementation through a qualified runtime/ABI, deterministic 60 Hz replay is verified, and packaging/clean-host execution no longer depends on the C++ implementation.
