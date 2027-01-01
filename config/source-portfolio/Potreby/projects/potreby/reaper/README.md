# Potreby — Reaper combat core

This directory contains the canonical deterministic real-time combat rules for Potreby.

## Modules

- `source/potreby.rpr` — public host API and composition root.
- `source/potreby_data.rpr` — the two approved fighter definitions, move data, nine arena records, and arcade route.
- `source/potreby_engine.rpr` — 60 Hz world tick, fighter state machine, movement, hit/block resolution, resources, round flow, and combat events.
- `source/potreby_ai.rpr` — deterministic local CPU decision policy.
- `source/potreby_arcade.rpr` — nine-stage arcade progression.
- `tests/test_potreby.rpr` — acceptance checks for roster, stage catalog, movement, damage, guard, and CPU packet shape.
- `docs/host_adapter_contract.md` — the host boundary and offline requirements.

## Run acceptance tests

With the pinned reference Reaper runtime installed:

```sh
./run_tests.sh
```

The Reaper reference runtime was not available in the current 0.4.0 build environment. The source and tests are present, but runtime conformance must not be marked as passed until that command is executed on the supported runtime.

## Runtime boundary

The Reaper rules are the target real-time combat system. The C++20/X11 application at `../source/main.cpp` remains a separate tactical ten-input/eight-cell presentation prototype until a fixed-step Reaper host adapter connects local input, simulation snapshots, and rendering.

Potreby is offline-first. CPU matches, local versus, training, campaign, save data, and replay must not require a network connection. Online PvP, rollback transport, matchmaking, accounts, cloud saves, remote telemetry, and network-dependent content are explicitly out of scope.

Only Ivan and Mora are canonical fighter identities. Workbook placeholder rows are not game content.
