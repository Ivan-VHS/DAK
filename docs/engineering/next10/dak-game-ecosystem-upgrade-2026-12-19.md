# NEXT-10 — DAK Game Ecosystem Upgrade (2026-12-19)

**Task:** stabilize and advance the complete Duck gaming stack without collapsing its ownership boundaries.  
**Primary repository:** `Ivan-VHS/DAK`  
**Execution branch:** `fix/dak-game-input-order-contract-20261219`  
**Related work:** DAK #410, #617, #646, #659; Pytyliki #472; VentuSample #323; OPlague #348; Reaper #660.

## Known / Inferred / Unknown

### Known
- DAK owns the game-world runtime and host-facing game services; Reaper owns game policy/authoritative combat rules; Pytyliki owns privileged native mechanisms and bounded physics primitives; VentuSample owns audio/DSP; OPlague owns read-only audit and diagnostics; Illidia/DuckBridge own game catalogue and explicit compatibility launch planning.
- The DAK C17 base engine has fixed-point world state, bounded input/event queues, and render snapshots. The broader ECS, scene, assets, replay, render-graph, network, editor and input-router work is still in open PR #410 and is not integrated into `main`.
- DAK PR #617 adds logical-CPU placement/topology work; its current CI log contains a compile error caused by an undeclared `cpu_index` in two scheduler lifecycle functions.
- Potreby PR #659 contains 15 fighters and 9 arenas, plus C17 animation/render APIs and a C++20 bridge. The packaged X11 host does not yet consume those sprite packets in its render loop. Final sprite sheets, GPU upload backend, screenshot regression, production replay playback and online rollback remain unqualified.
- Illidia's catalogue/launcher is currently a host-side tool. DuckBridge primarily inspects compatibility and prepares explicit launch plans; this is not yet a complete native Duck process/session service.
- Related cross-repository PRs for physics, audio, auditing and Reaper game-script policy are open and have failing or incomplete checks. Their presence is not proof of integration.

### Inferred
- The safest path is to harden the shared DAK C17 runtime first, then integrate each game-facing service through versioned contracts and bounded interfaces.
- The game host should own windowing, input capture, assets, GPU resources and presentation; authoritative combat state and deterministic tick transitions must stay in the declared simulation/policy layer.
- Local deterministic play, replay evidence and a verified asset/render pipeline should precede claims about rollback networking, universal compatibility or production GPU performance.

### Unknown
- Target-hardware frame pacing, GPU backend correctness, input-to-photon latency, real-time audio underruns, physics stability and cross-platform determinism have not been established by current evidence.
- The final sprite sheets and all approved character animation states are not yet present as production-ready assets.
- The native Duck launch/session boundary and supported set of installed compatibility runtimes still need end-to-end qualification.

## Ten-stage rolling forecast

| # | Stage / outcome | Acceptance evidence | Owner(s) | Status |
|---:|---|---|---|---|
| 1 | Repair the existing C17 game-core test oracle and restore a truthful baseline | Stale sequence/timestamp test matches the runtime contract; sanitizer-backed game-core CTest is green on the exact PR head | DAK | In progress |
| 2 | Restore compile/test coverage for the submitted ECS and game-runtime services | Explicit ECS public-header include; runtime-services target builds; ECS, asset, replay and render-graph tests pass | DAK | In progress |
| 3 | Repair hybrid CPU logical-ID mapping in scheduler lifecycle operations | Sparse logical IDs resolve through the CPU slot map; native build and scheduler tests pass | DAK / Pytyliki | In progress |
| 4 | Integrate and qualify the common game runtime services | ECS, scenes, input, assets, replay, render graph, network and editor expose stable versioned contracts; no duplicate sources of truth | DAK / Reaper | Planned |
| 5 | Make Potreby use the authoritative deterministic combat/simulation path | Fixed 60 Hz simulation evidence, replay/state checksum parity, explicit ownership of frame data; C++ host limited to input/presentation | Reaper / DAK | Planned |
| 6 | Connect Potreby animation, sprite packets and content pipeline | Real host render loop consumes the shared animation/render ABI; atlas integrity, palettes, pivots, hitbox overlays and fixed-seed screenshot tests pass | DAK / Potreby | Planned |
| 7 | Complete bounded and deterministic game physics | Pytyliki broad-phase integrates with a tested narrow-phase/solver; overflow, degeneracy, fuzz and deterministic replay tests pass | Pytyliki / DAK | Planned |
| 8 | Integrate game audio through the owning DSP layer | DAK audio intents reach VentuSample through a bounded contract; offline DSP tests plus real device/underrun evidence pass | VentuSample / DAK | Planned |
| 9 | Complete Illidia and DuckBridge native game sessions | Catalogue discovery, user-approved launch, process/session lifecycle, compatibility profile, sandbox and logs work end-to-end; no blind execution | DAK | Planned |
| 10 | Qualify and ship the complete gaming stack | Supported Linux/Windows/CPU/GPU matrix; p50/p95/p99 frame and input latency; soak/failure injection; SBOM, artifact provenance and rollback evidence | All owning repositories | Planned |

## Immediate execution ledger

1. This branch corrects the stale-input assertion in `tests/test_game_engine.c`; no production runtime behavior is changed by this assertion correction.
2. A separate stacked fix is being prepared for the missing `dak/game/ecs.h` include in `tests/test_game_runtime_services.c` on top of DAK #410.
3. A separate stacked fix is being prepared for `cpu_index` references in `kernel/processor/scheduler.c` on top of DAK #617. Existing sparse-topology tests exercise non-contiguous logical IDs.
4. The relevant CI checks must be inspected on the exact resulting heads before any stage is marked verified. Missing checks, unrelated failures and hardware-dependent checks remain visible as blocked or unknown.

## Risk and rollback

- Do not merge the open game PRs as a bundle. Keep each owning repository and each dependency boundary independently reviewable.
- Never mark a GPU, audio device, HID, physics solver, native launch path or network transport complete based on a manifest, host-only mock or documentation.
- If a contract change breaks an existing ABI, preserve the old major version or provide an explicit compatibility adapter and migration test.
- Revert only the isolated feature branch/commit if its new checks regress; do not rewrite user-owned open branches or bypass branch protection.

## Current readiness

The first ready slice is test/build recovery for the existing game runtime work. The remaining stages are an execution forecast, not a declaration that the listed systems already exist or have passed qualification.
