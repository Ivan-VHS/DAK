# DAK × Reaper × HopeYouRise (HYR) host integration v1.1

**HYR identity:** general-purpose game engine only  
**Engine source:** Ivan-VHS/Reaper, pinned as a native C17 dependency  
**DAK role:** unprivileged user-space host and platform boundary  
**Status:** generic HYR host adapter is present on the integration branch; platform providers and release qualification remain separate gates.

## 1. Product and runtime boundary

HopeYouRise (HYR) is a reusable game engine. It is not a game, game catalogue, character roster, or game-specific combat product. Reaper supplies language-level contracts and game-policy modules; DAK supplies the host and platform mechanisms. Individual games remain separate applications.

HYR must not be copied into the DAK kernel or loaded as a kernel module. The integration builds the standalone C17 engine from the pinned Reaper source dependency.

## 2. Ownership

| Layer | Owner | Responsibility |
|---|---|---|
| Generic game engine | HYR | Bounded world storage, generation-safe entities, Q16.16 fixed ticks, AABB candidate queries and CPU reference renderer |
| Language and policy | Reaper | Versioned Reaper contracts, command admission, game policies, rendering/pipeline descriptors and conformance tests |
| User-space host | DAK | Session lifecycle, capability checks, ordered input ingestion, monotonic clock, surface lifecycle and presentation callback |
| Hardware providers | DAK platform services / qualified native backend | Real keyboard/controller, window/surface, GPU and other device operations |
| Game-specific simulation | Consuming game | Authoritative gameplay state, rules, match/level lifecycle and domain data |

A policy approval is not native authority. The DAK host revalidates session identity, generation, authority epoch, sequence order, buffer bounds and surface dimensions before executing the corresponding callback.

## 3. Two explicit runtime modes

Exactly one authoritative mutable world is allowed per session.

### A. HYR-owned world mode

Use this mode when the application wants HYR to own the hosted world:

1. DAK creates a user-approved session and grants only the required bounded rights.
2. The host supplies monotonic elapsed time and a contiguous, bounded input batch.
3. The engine adapter advances one HYR world through hyr_advance.
4. DAK validates and acquires a host-owned ARGB8888 surface.
5. The adapter renders through hyr_render; DAK presents and releases the surface.
6. Any provider or engine failure faults the session. Restart uses a new session generation.

The adapter and its callback context are caller-owned. The context must outlive every host session using its callback table. Stop the session before stopping the adapter.

### B. External-world presentation mode

Use this mode when the game or DAK Game Engine already owns the authoritative simulation:

1. The game commits its simulation tick and creates a generation-bound snapshot.
2. HYR/Reaper validates and maps the snapshot into render-facing data.
3. The engine produces presentation output only.
4. Render interpolation, animation time, camera effects and visual feedback never mutate the authoritative game state.

Do not instantiate a second mutable HYR world to simulate the same match. The application manifest must declare which mode is active.

**Potreby is designed for mode B:** its native C17 combat runtime remains the authority for fighter state, hit confirmation, damage, rounds and replay. The intended HYR presentation path consumes Potreby match snapshots; it must not create another combat world.

## 4. Build composition

The pinned Reaper submodule exposes:

- hyr — standalone HYR C17 engine.
- reaper_hope_you_rise_combat — optional Reaper game/combat policy library.
- reaper_hope_you_rise_presentation — optional Reaper sprite/animation policy library.

The DAK integration branch exposes:

- dak_hyr_host — bounded frame/session host.
- dak_hyr_engine_adapter — binds DAK callbacks to hyr_advance and hyr_render.
- dak_hope_you_rise — interface composition target for HYR and the selected Reaper policy libraries.
- dak_game_hope_you_rise_bridge — optional read-only projection from the DAK game world.

The policy libraries are game-facing extensions, not mandatory modules in every HYR application.

## 5. Engine adapter contract

The platform callback table owns only the host-side boundary:

- authorize a session using session ID, session generation, authority epoch and requested rights;
- read and submit bounded input batches with monotonic sequence/tick ordering;
- acquire a caller-owned surface and validate pixel format, dimensions, pitch and byte length;
- present and release the surface;
- stop sessions before tearing down the adapter context.

The adapter is allocation-free after initialization and uses caller-owned engine/session storage. It does not grant access to files, processes, the network, GPU devices or kernel facilities.

## 6. Potreby bridge status

The target Potreby profile is external-world presentation. The game remains the authoritative simulation; HYR presentation must only consume a read-only, generation-bound snapshot.

An earlier Potreby adapter proposal in DAK PR #768 described mapping the authoritative match snapshot to seven visual motions (idle, walk, light, heavy, special, guard and hit reaction) and freezing clip time during Potreby hitstop. However, the newer DAK integration audit in PR #898 records that the proposed adapter does not match the current public animation/render APIs and references undeclared CMake targets. The bridge was deferred pending interface reconciliation. Do not treat PR #768 as a working or merge-ready implementation.

Before implementing the bridge, reconcile the snapshot schema, public DAK animation/render ABI, declared CMake targets and test fixtures. Then add a new adapter path that consumes the game-owned snapshot without creating a second mutable world. Atlas decoding, ARGB8888 buffer production and composition with the Potreby arena/HUD must be qualified in the live window host.

## 7. Verification

Focused native targets on the HYR host integration branch:

- dak-hyr-host-adapter — host lifecycle, input ordering, capability denial and surface failure.
- dak-game-hope-you-rise-bridge — deterministic read-only DAK snapshot, generation checks, alias rejection and no-partial-write behavior.
- dak-hyr-engine-adapter — actual HYR world and software renderer through the DAK frame transaction.

Recommended local check:

    cmake -S . -B build/hyr -DBUILD_TESTING=ON -DDAK_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
    cmake --build build/hyr --target dak_hope_you_rise dak_hyr_engine_adapter_tests --parallel
    ctest --test-dir build/hyr --output-on-failure -R dak-hyr

CI evidence must be checked on the exact branch head before any capability is marked verified. This document does not claim the native desktop launch path is complete.

## 8. Remaining platform gates

- Real DAK session/capability provider and authority revocation.
- Keyboard/controller provider with hotplug, remapping and ordered input delivery.
- Native window/surface provider and user-visible presentation lifecycle.
- Mora application catalogue/launch integration and offline package delivery.
- Reconcile the Potreby snapshot adapter with the current public animation/render ABI and CMake targets.
- Production sprite-atlas decoding, composition with arena/HUD and screenshot parity.
- Qualified GPU provider, resource lifetime, device-loss handling and performance evidence.
- Target-hardware soak, sanitizer and failure-injection evidence.

The CPU renderer is a fallback. GPU rendering, asset decoding/streaming, a rigid-body solver, a complete editor and release-quality 2D/2.5D/3D support are not claimed by this integration.

## 9. Explicit audio boundary

HYR and this DAK integration do not add an audio mixer, DSP engine, codec stack or audio-device path. Game cue metadata may be consumed by a separately owned audio/content system; audio generation and DSP remain outside HYR. No audio module is linked into the DAK kernel.
