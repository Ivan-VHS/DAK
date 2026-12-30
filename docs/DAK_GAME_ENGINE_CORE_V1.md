# DAK Game Engine Core v1

**Contract:** dak.game-engine-core/v1  
**Command contract:** dak.game-engine-command.v1  
**Owner:** DAK  
**Language policy:** Reaper ([Game Engine policy PR #656](https://github.com/Ivan-VHS/Reaper/pull/656))  
**Native implementation:** C17 host/user-space library  
**Status:** partial implementation submitted; CTest, sanitizer and Reaper CI evidence pending  
**Issue:** [DAK #408](https://github.com/Ivan-VHS/DAK/issues/408)

## 1. Purpose

This increment creates an executable, bounded foundation for the DAK Game Runtime. It is not a catalogue-only proposal: it adds a C17 library, a public header, a deterministic C test executable, CMake/CTest integration, a JSON command contract and Reaper policy validation.

The implementation is deliberately a user-space/host library. It does not run from the Stage 1 kernel, obtain device privileges, or claim that the complete DAK Game Runtime is delivered.

## 2. Ownership and call direction

    Game/application source
        -> Reaper game policy
            -> dak.game-engine-command.v1
                -> DAK Game Engine Core (bounded world/simulation)
                    -> render snapshot intent
                    -> audio cue intent
                    -> input/event queues
                        -> future qualified DAK services
                            -> Pytyliki capability gate
                                -> native device/kernel mechanism

- **Reaper** validates command intent, tick budgets, world generation, monotonic sequence and policy constraints. It does not mutate a DAK process, GPU, audio device or kernel state.
- **DAK** owns the public command contract, runtime data model, ECS state, fixed-step simulation, bounded input/event queues and render/audio intent records.
- **Pytyliki** owns privileged scheduling, physical memory, page pinning, DMA/IOMMU, interrupt and device/driver mechanisms. The new engine does not cross those boundaries.
- **Mora** will own game-library/session UI and user-visible controls, not simulation or kernel authority.

## 3. Implemented core

### World and identity

DakGameWorld uses caller-provided arrays for entity slots, input events and output events. The runtime does not allocate memory or acquire locks. Calls on one world must be serialized by its owner.

An entity handle consists of world generation, slot index and slot generation. Destroying an entity advances its generation. A slot whose generation is exhausted is retired rather than reused. A stale handle from a prior entity lifetime or world generation is rejected.

### Components

| Component | Data | Purpose |
|---|---|---|
| Transform | Q16.16 x/y, rotation turns, x/y scale | Deterministic 2D placement |
| Velocity | Q16.16 x/y units per second | Fixed-step motion |
| Sprite | Opaque asset ID, ARGB tint, layer | Render intent only |

The asset ID is an opaque identity issued by the user-space asset importer/host. It is not a pointer, file path, memory mapping or permission.

### Sprite asset import

The C17 `dak_game_sprite_import` target decodes bounded BMP/TGA input and optional system PNG/WebP codecs, converts decoded images to premultiplied RGBA8, registers versioned sprite assets in `DakGameAssetRegistry`, and publishes sorted page/frame records into `DakGameRenderCatalog`. The platform host supplies texture-array upload/destroy callbacks. See [DAK Game Sprite Import v1](DAK_GAME_SPRITE_IMPORT_V1.md) for format support, limits, rollback behavior and the Reaper Sprite Forge hand-off.

This does not mean the GPU backend is complete: the callback must still be implemented by a qualified platform renderer, and actual instance submission/presentation remains a separate host integration gate.

### Deterministic fixed-step simulation

Simulation state uses signed Q16.16 fixed-point integers; it does not use floating-point arithmetic. The configured tick rate is bounded to 1–1000 Hz. Elapsed monotonic nanoseconds are accumulated as integer elapsed_ns * tick_rate_hz units; each simulation tick consumes 1,000,000,000 units.

Per-entity division remainders are retained so repeated fractional per-tick motion does not lose a fraction on every tick. Before each tick, the engine checks all affected coordinate updates. If any update would overflow int32, no entity in that tick is mutated.

The caller sets maximum frame delta, maximum substeps per advance and maximum backlog. Clock jumps are rejected. Backlog is reported as backpressure; the runtime does not silently discard simulation time or execute an unbounded catch-up loop.

### Input and event queues

Input records carry ABI version, event kind, device identity, monotonic timestamp and strictly increasing sequence. Duplicate/decreasing sequence values or regressing timestamps are rejected. Queue capacity is fixed at initialization.

The output event queue contains entity lifecycle events and audio cue intents. An audio cue is not audible playback; a future audio service must validate the resource, session, capability and device before executing it.

### Render snapshots

The snapshot builder copies transform and sprite data into a caller-owned buffer in stable entity-slot order. A too-small buffer returns the required item count without writing a partial snapshot. It does not submit GPU commands, allocate VRAM, create swapchains or present a frame.

### Sprite animation playback

The shared dak_game_engine target also owns the C17 sprite animation player described in docs/DAK_GAME_ANIMATION_RUNTIME_V1.md. Clip descriptors and frame arrays are immutable caller-owned views; the engine stores no fixed global clip table. Each actor owns its playback state. The player supports once, loop and ping-pong modes, Q16.16 rate/time scaling (including zero-scale hitstop), move-phase labels, support anchors, draw offsets, explicit root motion, independent palette IDs and composite raster parts. A bounded prefetch query returns upcoming opaque asset IDs but does not perform storage I/O or GPU work.

This is a sprite timeline/pose contract, not a full animation graph, skeletal system or asset streamer. Reaper remains authoritative for combat and the simulation tick. Potreby's C++20 bridge consumes those ticks and exposes the resulting pose to the host; the packaged X11 render-loop call site remains a separate integration gate.

### State digest

The state digest is a deterministic non-cryptographic 64-bit fingerprint over canonical simulation state. It is useful for repeatability checks and test comparisons. It is **not** a signature, message authentication code, anti-cheat proof or trust attestation.

## 4. Reaper command boundary

The JSON Schema is schemas/dak.game-engine-command.v1.schema.json. Example: contracts/game-engine/dak.game-engine-command.v1.json.

The normalized Reaper tuple is:

    [schema, world_generation, sequence, tick_index, operation, entity, payload]

Supported operations:
- entity.create
- entity.destroy
- transform.set
- velocity.set
- sprite.set
- audio.emit

The schema rejects unknown properties, pointer-like fields, paths and operation/payload mismatches. Reaper policy checks the expected world generation and monotonic command stream. DAK still repeats all memory, handle, lifecycle and range checks at the runtime boundary. Policy approval is not native authority.

## 5. Build and verification

The native target is dak_game_engine; its CTests are dak-game-engine-core and dak-game-animation-stream.

    cmake -S . -B build -DDAK_BUILD_NATIVE_MORA=OFF -DDAK_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
    cmake --build build --target dak_game_engine_tests dak_game_animation_tests --parallel
    ctest --test-dir build --output-on-failure -R 'dak-game-engine-core|dak-game-animation-stream'

The new workflow .github/workflows/dak-game-engine.yml is intended to run:
- JSON Schema positive/negative/boundary tests;
- Reaper source checks and tree-walk + bytecode-VM command policy tests;
- the native C17 engine and animation test executables under AddressSanitizer and UndefinedBehaviorSanitizer;
- the Potreby C++20 adapter link test in .github/workflows/potreby-animation-bridge.yml.

CI evidence is pending. Do not mark this increment verified until the workflow completes successfully on the exact PR head.

## 6. Current limits — not yet a complete game engine

This first native slice provides a deterministic 2D world substrate, not a complete general-purpose game engine. It does not yet provide:

- 3D scene graph, cameras, transforms hierarchy, spatial partitioning or culling;
- collision detection, rigid-body/soft-body physics, constraints or deterministic solver;
- full animation graphs/blend trees, skeletal deformation, particles or navigation (the separate sprite clip player is documented above);
- signed package manifests, asynchronous asset streaming/cancellation, package-level dependency resolution and transactional hot reload (the bounded BMP/TGA plus optional PNG/WebP sprite importer and texture-provider registration path are implemented separately);
- Vulkan/graphics API, GPU command recording/submission, swapchains, presentation feedback, shader compilation or direct scanout;
- audio graph, DSP/mixing, spatial audio, device streams or audio DMA;
- real HID/input driver delivery, hotplug service or controller mapping runtime;
- game process/session manager, sandbox, package installation or compatibility runtime;
- network transport, replication, lockstep, rollback netcode, server authority or anti-cheat certification;
- editor, asset pipeline, visual scripting, profiler UI, replay recorder or game launcher integration.

Those are separate modules with their own ABI, owner, lifecycle, bounds, tests and evidence. GPU/audio/input/physical-memory mechanisms remain Pytyliki/device-provider work. The kernel must remain generic and must not acquire a game-specific scheduler path.

## 7. Next implementation gates

1. Add generation-safe scene hierarchy, deterministic command batching and transaction/rollback for world mutations.
2. Add broad-phase spatial indexing and a fixed-point collision/physics module with replay fixtures.
3. Extend the sprite importer with signed package/asset manifests, async streaming, cancellation/backpressure and versioned hot reload contracts.
4. Add camera, render graph, material/texture/shader artifact contracts and a host renderer interface.
5. Integrate a qualified Vulkan user-space provider and presentation feedback; require device-specific CI/hardware evidence.
6. Add input routing and a real-time-safe audio graph through Pytyliki-owned device providers.
7. Add deterministic replay journal, state-diff diagnostics, rollback and network session contracts.
8. Add Mora Game Library / launch/session surfaces through DAK authenticated service APIs.
9. Add isolated compatibility runtime only with a declared title/ABI support matrix and publisher/anti-cheat evidence.
10. Qualify the full runtime on declared hardware with failure injection, leak/queue saturation tests and reproducible latency distributions.

No future stage is promoted by a schema, mock, host demo or policy-only test. The engine is complete only when the declared feature matrix has implementation evidence, failure behavior, resource ownership, security boundaries and repeatable target verification.
