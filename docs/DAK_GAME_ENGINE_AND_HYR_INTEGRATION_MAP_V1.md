# DAK Game Engine & HYR Integration Map v1

**Contract:** dak.game-engine-hyr-map/v1  
**Owner:** DAK  
**Status:** architecture and source consolidation. This records implementation slices and qualification gates; it does not declare a completed OS game stack.

## 1. Two engine layers, not one replacement

DAK has a general-purpose game runtime and also hosts HYR as an independent engine technology. They serve different roles:

1. **DAK Game Engine / Game Runtime** is the OS-owned, reusable user-space foundation for game worlds, input/event routing, animation, scene services, render planning, asset lifecycle, replay and session integration.
2. **HYR (HopeYouRise Engine)** is an independent C17 runtime with its own world/tick, entity handles, broad-phase queries, state digest and software/presentation renderer.
3. **Potreby** is a DAK-hosted fighting game that uses selected HYR facilities through a game-specific adapter. Potreby remains the authority for its match/combat state.

Do not merge the codebases into duplicate ECS, duplicate scheduler or second combat resolver. Share contracts and adapters; keep ownership explicit.

## 2. Ownership map

| Layer | Owner | Responsibility |
|---|---|---|
| OS identity, native host services, session/capability broker and device lifecycle | DAK | User-space host and privileged platform mechanisms |
| Shared game runtime services | DAK | Bounded C17 world/entity services, fixed-step facilities, animation, input routing, render-graph planning, replay/editor models |
| HYR world and engine runtime | HYR upstream source, hosted by DAK | Independent C17 runtime; no kernel privileges |
| Game-domain decisions and command policy | Reaper | .rpr validation, action admission, policy and decision contracts |
| Potreby match state and combat rules | Potreby implementation within DAK project | Fighter state, contact/damage adjudication, hit/hurt/push geometry, rounds and replay |
| Hardware/device mechanisms | DAK native providers | Input, graphics, storage, process, scheduling and privileged operations |

## 3. DAK Game Engine Core and services

### Implemented/recorded source areas

- docs/DAK_GAME_ENGINE_CORE_V1.md — generation-safe entities, caller-owned arrays, Q16.16 transforms/velocity, bounded deterministic fixed-step updates, input/event queues and render snapshots.
- docs/DAK_GAME_RUNTIME_SERVICES_V1.md — bounded ECS registry, 2D scene graph, animation graph, controller router, lockstep/rollback coordinator, render-graph planner, asset-lifecycle registry, replay journal and UI-neutral editor model.
- docs/DAK_GAME_ANIMATION_RUNTIME_V1.md — bounded C17 sprite/animation runtime and its limits.
- docs/DAK_GAME_RUNTIME_ARCHITECTURE_V2.md — normative system target architecture and project/host ownership.
- projects/potreby/ — game-specific combat, AI, replay and HYR bridge implementations.

Important limits remain: ECS and scene services are separate bounded components, not proof that every service is integrated into one live world; render-graph compilation plans dependencies but does not submit GPU work; animation support is not a complete 3D skeletal/retargeting pipeline; lockstep/snapshot primitives are not a qualified public network transport.

## 4. HYR as a user-space engine

The shared DAK host integration is located at:

- include/dak/hyr/host.h
- native/services/hyr_host/hyr_host.c
- docs/HYR_USER_SPACE_INTEGRATION_V1.md

Its transaction boundary is intentionally narrow:

1. The caller supplies monotonic time; regressions and excessive pauses fail closed.
2. The host authorizes input/simulation for the current session generation.
3. A bounded input batch is checked for device generation, event kind, tick ordering and contiguous sequence.
4. The engine advances within a caller-specified step budget.
5. The host separately authorizes render/present, validates a caller-owned ARGB8888 surface and presents through its provider.
6. Provider or validation failures fault the session; they are not silently skipped.

The host adapter is not a kernel module, launcher, compositor or capability issuer. It does not create windows, poll HID, acquire GPU resources or grant permissions by itself. The real process/session provider, capability-ledger wiring, input provider, surface provider, compositor path and packaging still require qualification.

## 5. Potreby's concrete HYR adapter

Potreby already has a game-specific HYR integration under projects/potreby/:

- src/hyr_engine.c — bounded HYR world setup, fixed-step clock bridge, generation-checked fighter proxies, match synchronization, broad-phase/debug query, deterministic hash and software-render entry points.
- src/hyr_ai.c — maps HYR/Reaper decision policy into Potreby's existing input mask.
- src/combat.c — authoritative Potreby match/combat state.
- src/replay.c — Potreby replay recording/playback logic.
- src/round_director.c and simulation/round_director.rpr — procedural round direction and policy.
- docs/HOPE_YOU_RISE_ENGINE_INTEGRATION_RU.md — pinned source, ownership, frame flow and known limitations.

This adapter uses HYR as the host's fixed-step clock and synchronized world/render projection. After each successful Potreby match step, the host synchronizes the current fighter snapshots into HYR. HYR does not create a second authoritative fighter simulation. Potreby remains authoritative for startup/active/recovery, hitboxes, hurtboxes, pushboxes, hit confirmation, damage, stun, hitstop, rounds and replay state.

HYR AABB pairs are broad-phase/debug candidates only. They must never directly authorize damage. The AI policy may recommend an action, but the translated action is submitted through Potreby's ordinary bounded input path and validated by Potreby.

The integration profile documents three CPU styles: Aggressor, Duelist and Breaker. Translation is conservative: Dodge is ordinary movement without invulnerability; Slide is disabled; Feint is a no-op; Block maps to Guard; Ability maps to the existing Special move. Do not advertise unsupported mechanics from the upstream policy.

## 6. 2D / 2.5D / 3D direction

The wider game-engine blueprint defines a shared deterministic core with selectable presentation/geometry profiles:

- **2D:** orthographic camera and 2D collision geometry; depth is a render-layer value.
- **2.5D:** deterministic gameplay on a constrained plane with perspective/volumetric presentation and decorative depth.
- **3D:** full 3D collision, camera, navigation and material pipeline.

This is a target architecture, not proof that DAK or HYR has a production-ready 3D renderer/physics system. HYR's present implementation and DAK shared services have narrower documented scopes. Any new mode needs its own ABI, implementation, positive/negative/boundary fixtures, visual tests and target evidence.

## 7. Maturity matrix

| Capability | Current record | Remaining gate |
|---|---|---|
| DAK bounded C17 Game Engine Core | Implemented source/contracts | Confirm complete CI, sanitizer and integration evidence on current target |
| DAK ECS/scene/input/render-planning/replay services | Individual bounded modules documented | Prove live service composition and host integration |
| HYR fixed-step world/entity lifecycle/state hash | Implemented in standalone C17 runtime | Continue standalone and cross-runtime conformance |
| HYR broad-phase AABB query | Implemented candidate query | Independent narrow phase and response solver; no damage authority |
| HYR software fallback renderer | Implemented bounded surface drawing | Texture/atlas decoding, production asset path and visual regression |
| DAK C11 HYR host adapter | Adapter source and host-independent tests recorded | Real session/capability/input/window/surface/compositor providers |
| Potreby-specific HYR bridge and AI adapter | Source exists in projects/potreby/src/ | Reproducible full integration tests, render-loop and asset evidence |
| Potreby animation-to-render packet bridge | C17 animation service and C++20 host adapter recorded | Packaged X11 loop consumption, GPU uploads/shaders, complete atlases and visual/performance qualification |
| Online PvP/rollback | Design and bounded coordinator/snapshot primitives | Authenticated transport, prediction/rollback integration and cross-peer replay proof |
| 3D/PBR/production editor | Target architecture | Implementation, provider qualification and actual build evidence |

The current Potreby project status note records a 15-fighter roster and a 0.5.0 workstream. Historical eight-fighter integration documents describe an earlier slice. Source code, versioned manifests and current tests decide the actual roster; older counts are not a competing canonical roster.

## 8. Build and verification entry points

Standalone HYR (upstream Reaper checkout):

~~~sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
~~~

DAK host adapter: configure DAK with BUILD_TESTING=ON, build dak_hyr_host and dak_hyr_host_tests, then run CTest filtered to dak-hyr-host-adapter.

Potreby project: build the documented dak_game_engine_tests, dak_potreby_combat_tests, dak_potreby_round_director_tests, dak_potreby_hyr_ai_tests and dak_potreby_hyr_engine_tests; run the matching CTest filters. Reaper policy tests must run on the pinned Reaper runtime/CI path. A test file existing is not evidence that it has executed successfully.

## 9. Integration laws

1. No HYR or game-specific runtime code in the DAK kernel.
2. No privileged device access from Reaper policies or Potreby game code.
3. No second Potreby match state: Potreby combat remains authoritative; HYR projection is synchronized.
4. Every host adapter validates ABI version, session/world generation, sequence, capacities, dimensions and caller-owned buffer bounds.
5. Broad-phase geometry is not narrow-phase contact confirmation.
6. Native process launch, graphics presentation, input, asset streaming and online transport remain unavailable until their providers are qualified.
7. Keep audio engines and audio production modules outside DAK, HYR, Reaper and Potreby; no audio runtime module is introduced by this consolidation.
