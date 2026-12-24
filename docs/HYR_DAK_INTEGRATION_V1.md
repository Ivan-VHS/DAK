# DAK × Reaper × HopeYouRise (HYR) host integration v1.2

**HYR identity:** general-purpose game engine only  
**Engine source:** Ivan-VHS/Reaper, pinned as a native C17 dependency  
**DAK role:** unprivileged user-space host and platform boundary  
**Status:** generic HYR host adapter and native engine systems are being integrated; real platform providers and release qualification remain separate gates.

## 1. Product and runtime boundary

HopeYouRise (HYR) is a reusable game engine. It is not a game, game catalogue, character roster or game-specific combat product. Reaper supplies language-level contracts and optional game-policy modules; DAK supplies host and platform mechanisms. Individual games remain separate applications.

HYR is built as a standalone C17 user-space library from the pinned Reaper source dependency. It is not copied into the DAK kernel and is never loaded as a kernel module.

## 2. Ownership

| Layer | Owner | Responsibility |
|---|---|---|
| Generic game engine | HYR | Bounded world, generation-safe entities, Q16.16 fixed ticks, scene graph, projection math, collision primitives, animation clock and CPU reference renderer |
| Language and policy | Reaper | Versioned Reaper contracts, command admission, game policies, render/pipeline descriptors and conformance tests |
| User-space host | DAK | Session lifecycle, capability checks, ordered input, monotonic clock, surface lifecycle and presentation callback |
| Hardware providers | DAK platform services / qualified native backend | Real keyboard/controller, window/surface, GPU and other device operations |
| Game-specific simulation | Consuming game | Authoritative gameplay state, rules, match/level lifecycle and domain data |
| Audio | VentuSample / external host | Audio generation, DSP, assets and device transport; not a HYR engine subsystem |

A policy approval is not native authority. The DAK host revalidates session identity, generation, authority epoch, sequence order, buffer bounds and surface dimensions before executing the corresponding callback.

## 3. Two explicit runtime modes

Exactly one authoritative mutable world is allowed per session.

### A. HYR-owned world mode

Use this when the application wants HYR to own its hosted world:

1. DAK creates a user-approved session and grants only the required bounded rights.
2. The host supplies monotonic elapsed time and a contiguous, bounded input batch.
3. The engine adapter advances one HYR world through the bounded fixed-step API.
4. DAK validates and acquires a host-owned ARGB8888 surface.
5. The adapter renders through HYR's CPU fallback; DAK presents and releases the surface.
6. Any provider or engine failure faults the session. Restart uses a new session generation.

The adapter and callback context are caller-owned. The context must outlive every host session using its callback table. Stop the session before stopping the adapter.

### B. External-world presentation mode

Use this when the game or DAK Game Engine owns authoritative simulation:

1. The game commits its simulation tick and creates a generation-bound snapshot.
2. HYR/Reaper validates and maps the snapshot into render-facing data.
3. The engine produces presentation output only.
4. Interpolation, animation time, camera effects and visual feedback never mutate authoritative game state.

Do not instantiate a second mutable HYR world to simulate the same match. The application manifest must declare which mode is active.

**Potreby is designed for mode B:** its native game runtime remains authoritative. HYR presentation must consume a read-only game snapshot; no second combat world is allowed.

## 4. Native engine systems

The pinned HYR C17 source is being extended with:

- Q16.16 4×4 matrix multiplication and homogeneous point transformation.
- Fixed-capacity scene graph with generation-safe parent handles, cycle rejection and transactional world-transform evaluation.
- Orthographic and perspective projection matrix construction.
- 3D AABB validation/intersection and deterministic minimum-translation contact selection.
- Tick-based once/loop/ping-pong animation with frame events and atomic event-buffer admission.
- Strict warning-as-error compilation and a focused ASan/UBSan CTest workflow.

These APIs use bounded/caller-owned memory. Collision contact output is narrow-phase evidence; it is not a rigid-body impulse solver. Animation is a clip clock, not a complete skeletal blend graph. Projection math does not create GPU render passes.

## 5. Build composition and source pin

The native targets in Reaper include:

- hyr — standalone HYR C17 engine.
- reaper_hope_you_rise_combat — optional Reaper game/combat policy library.
- reaper_hope_you_rise_presentation — optional Reaper sprite/animation policy library.

The DAK integration branch exposes:

- dak_hyr_host — bounded frame/session host.
- dak_hyr_engine_adapter — binds DAK platform callbacks to the HYR runtime and CPU renderer.
- dak_hope_you_rise — interface composition target.
- dak_game_hope_you_rise_bridge — optional read-only projection from the DAK game world.

Reaper policy libraries are optional game-facing extensions; they are not mandatory modules in every HYR application.

The integration manifest pins Reaper commit `e861041ffe528a2212ee6fdb1bc0d3d4aeb56e24`, which contains the native scene/collision/animation source increment. DAK's Reaper submodule pointer must resolve to the same commit before the integration PR is considered fully reproducible.

## 6. Engine adapter contract

The platform callback table owns only the host boundary:

- authorize a session using session ID, generation, authority epoch and requested rights;
- read/submit bounded input batches with monotonic sequence/tick ordering;
- acquire a caller-owned surface and validate format, dimensions, pitch and byte length;
- present and release the surface;
- stop sessions before tearing down the adapter context.

The adapter remains allocation-free after initialization and uses caller-owned engine/session storage. It does not grant access to files, processes, network, GPU devices or kernel facilities.

## 7. Potreby bridge status

The target Potreby profile is external-world presentation. Its C17 game runtime remains the sole authority for fighter state, hit confirmation, damage, rounds and replay.

The earlier adapter proposal in DAK PR #768 is deferred: the DAK integration audit in PR #898 records mismatches with the current public animation/render APIs and undeclared CMake targets. Do not treat PR #768 as a working or merge-ready implementation. Reconcile the snapshot schema, public DAK animation/render ABI, declared CMake targets and fixtures before introducing a replacement adapter.

The eventual presentation profile may map a versioned game snapshot to idle, walk, light, heavy, special, guard and hit-reaction clips, freezing visual clip time during game hitstop. Atlas decoding and composition with arena/HUD remain host responsibilities and require live-window evidence.

## 8. Verification

The HYR standalone workflow is:

    cmake -S hyr -B build/hyr -DBUILD_TESTING=ON -DHYR_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
    cmake --build build/hyr --parallel
    ctest --test-dir build/hyr --output-on-failure

The DAK host tests must cover lifecycle, input ordering, capability denial, surface failure, HYR world advancement, renderer bounds and callback teardown. Run them against the exact pinned Reaper commit and exact PR head. CI evidence must be checked before marking the cross-repository integration verified.

## 9. Remaining platform gates

- Update and verify the Reaper submodule pointer to the exact source pin.
- Real DAK session/capability provider and authority revocation.
- Keyboard/controller provider with hotplug, remapping and ordered input.
- Native window/surface provider and user-visible presentation lifecycle.
- Mora catalogue/launch integration and offline package delivery.
- Reconcile and implement Potreby's read-only snapshot presentation adapter.
- Sprite/texture decoding, asset package/streaming and arena/HUD composition.
- Qualified GPU provider, resource lifetime, device-loss handling and hardware performance evidence.

The CPU renderer is a fallback. GPU rendering, asset decoding/streaming, full rigid-body physics, editor tooling and release-quality 2D/2.5D/3D support are not claimed by this integration.

## 10. Audio exclusion

HYR and its DAK host do not add an audio mixer, DSP engine, codec stack or audio-device path. Game cue metadata may be consumed by a separate audio/content owner. Audio authoring and DSP remain outside HYR; no audio module is linked into the DAK kernel.
