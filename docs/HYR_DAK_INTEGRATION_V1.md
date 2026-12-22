# DAK × Reaper × HopeYouRise integration v1

## Result

DAK now has a concrete user-space host adapter for the standalone HYR C17 engine owned and versioned by Reaper. The DAK integration builds against the pinned Reaper submodule; it does not copy HYR sources into DAK and does not load game code in the kernel.

## Ownership

- Reaper owns the HopeYouRise project composition, .rpr game policy, combat decisions and sprite-presentation policy.
- HYR, the native library in the Reaper repository, owns its fixed-capacity game world, generation-checked entities, Q16.16 fixed ticks, AABB candidate queries and deterministic ARGB8888 software renderer.
- DAK owns the host session, capability checks, ordered input ingestion, monotonic clock, output-surface lifecycle and presentation callback.

The primary hosted mode uses one HYR world. The existing DAK game-world snapshot bridge remains a separate, read-only option for applications that deliberately keep the DAK game world authoritative. Do not combine two mutable worlds in the same session.

## Build composition

The pinned Reaper submodule exposes these native targets:
- hyr — HYR C17 engine.
- reaper_hope_you_rise_combat — Reaper-owned combat decision and contact policy.
- reaper_hope_you_rise_presentation — Reaper-owned atlas animation and fighter presentation policy.

DAK exposes these targets:
- dak_hyr_host — bounded DAK frame/session adapter.
- dak_hyr_engine_adapter — binds DAK platform callbacks to hyr_advance and hyr_render.
- dak_hope_you_rise — interface target composing the engine adapter and both Reaper policy libraries.
- dak_game_hope_you_rise_bridge — optional read-only projection from the DAK game world, built and tested independently.

## Frame transaction

1. DAK checks input and simulation rights against the session ID, generation and authority epoch.
2. The platform supplies a bounded, contiguous input batch. DAK rejects stale devices, sequence gaps, regressing target ticks and oversized batches.
3. The adapter forwards the batch to the platform/game-policy boundary. HYR advances only through its bounded fixed-step hyr_advance API.
4. DAK checks render and present rights, acquires a host-owned ARGB8888 surface and validates its dimensions, pitch and byte length.
5. The adapter calls HYR's software hyr_render; DAK then presents and releases the surface.
6. Any provider or engine failure faults the DAK session. Recovery requires a new session generation.

The engine adapter is caller-owned and allocation-free. Its platform callback context must outlive the adapter and every DAK host session created from the returned callback table. Stop the host session before stopping the engine adapter.

## Verification

The focused native tests are:
- dak-hyr-host-adapter — existing host lifecycle, input-order, capability-denial and surface-failure tests.
- dak-game-hope-you-rise-bridge — deterministic DAK-world render snapshot, generation checks, alias rejection and no-partial-write tests.
- dak-hyr-engine-adapter — drives the actual HYR world and software renderer through the DAK host frame transaction; also links and exercises Reaper combat and presentation APIs.

Recommended local check:

    cmake -S . -B build/hyr -DBUILD_TESTING=ON -DDAK_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
    cmake --build build/hyr --target dak_hope_you_rise dak_hyr_engine_adapter_tests --parallel
    ctest --test-dir build/hyr --output-on-failure -R dak-hyr

## Explicit remaining work

This is a native library composition and a tested callback seam, not yet a complete interactive desktop launch. A real DAK session/capability provider, keyboard/controller provider, native surface/window provider, Mora launch integration and package delivery still need their own implementations and target-specific tests. The software renderer is the fallback; GPU rendering, asset decoding/streaming, a rigid-body solver, audio and a complete editor are not claimed here.
