# Arcade1B / Duck OS ecosystem bridge v1

This document defines the Duck OS side of the shared Ecosystem.Contracts integration.

## Contracts

- schemas/gaming/dak.arcade-run-report.v1.schema.json validates the shared RunReport JSON payload.
- include/dak/game/engine.h owns the existing DakGameInputEvent C ABI.
- The shared control-plane headers ecosystem_frame_input_v1.h and ecosystem_loop_modifiers_v1.h are checked against the existing Duck OS input layout by tests/test_ecosystem_bridge_abi.c.
- The managed bridge uses FrameInput and LoopModifiers; native flags are explicitly represented as uint8_t with a reserved byte so the C ABI is stable.

## Telemetry archive

EcosystemSink writes each validated report as JSON using a temporary file in the destination directory followed by an overwrite move. The filename retains author, task, repository and game ID, and also includes phase, loop index, UTC capture time and seed so separate rounds do not collide.

On Duck OS, set DUCKOS_STATE_HOME to the user's state directory. The sink writes under:

    $DUCKOS_STATE_HOME/Arcade1B/C#/

When that variable is absent, XDG_STATE_HOME is used; other platforms fall back to the standard application-data directory. Missing metrics are not synthesized.

## Degraded-profile decision

The shared evaluator compares P95/P99 frame times with an explicit budget and refuses to compare reports whose seeds differ. Duck OS must supply the per-game budget from its existing profile data. No universal frame-time threshold is hard-coded by this bridge.

The v1 decision API reports Healthy, Degraded or IncomparableSeed. It does not change CPU affinity, compositor settings, audio scheduling or launcher modes by itself; those actions remain under Duck OS's existing gaming-profile policy and must consume this evidence explicitly.

## URI boundary

The shared parser accepts only arcade1b://game/NN with a two-digit ASCII game ID. It rejects query strings, fragments, credentials and unexpected hosts.

The current connected source tree does not contain the Arcade1B DX executable or its game-slot catalog. Therefore this change establishes and tests the URI contract but does not register an OS protocol handler or claim that game slots 01, 12 or 22 can already be launched. The host launcher binding belongs in the Arcade1B DX repository when that source is available.
