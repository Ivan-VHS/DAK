# DAK Game Engine — Next-Level Subsystem Map v1

**Contract:** `ivan-vhs.game-engine-subsystems.v1`  
**Owner:** DAK  
**Status:** partial vertical slices; not a complete game engine

This document maps the requested runtime subsystems to actual repository ownership, current source evidence and the next acceptance gate. The machine-readable source of truth is [`contracts/game-engine/subsystems.v1.json`](../contracts/game-engine/subsystems.v1.json), validated by [the JSON Schema](../schemas/dak.game-engine-subsystems.v1.schema.json).

## Language and repository ownership

- **DAK / C17 runtime:** world identity, simulation state, public game contracts, deterministic tick, bounded ingress/event queues and render/audio intent.
- **Reaper:** gameplay policy, command validation, admission, capability decisions and orchestration. Its current Game Engine module validates commands; it does not issue syscalls or directly operate devices.
- **Pytyliki / C11:** bounded native numerical mechanisms. The first game-specific leaf is deterministic 2D AABB broad-phase candidate generation. It is not a physics solver or device driver.
- **VentuSample / C++20 + C11 DSP:** offline audio rendering and DSP. The new spatial mixer operates on caller-owned PCM buffers; it is not a live OS audio backend.
- **OPlague / OPL:** read-only static validation of the game-engine manifest and resource metadata. OPL is not the gameplay scripting language.
- **Mora:** future editor, scene authoring, asset inspection and debugging UI. UI ownership does not grant runtime or device authority.

## Subsystem maturity

| Subsystem | Implemented evidence | Remaining implementation gate |
|---|---|---|
| ECS | DAK core keeps the original generation-safe Transform/Velocity/Sprite world; a separate C17 module adds a 32-type registry, per-component caller-owned SoA columns, archetype signatures/membership and stable required/excluded queries | Integrate the new registry behind the world API, add deferred structural command buffers, query caching/invalidation and full component lifecycle hooks |
| Scene Graph | Standalone DAK C17 2D hierarchy: generation-safe node handles, parent/child links, Q16.16 local/world translation+scale, atomic transform propagation, cycle rejection, leaf-only destroy and orthographic camera viewport/aspect calculation | Rotation, 3D transforms, projection matrices, camera stacking/priority, editor bindings and integration into the original DakGameWorld remain pending |
| Physics | Pytyliki AABB broad-phase candidate generator, Q16.16 bounds, stable pair ordering and caller-owned buffers | Narrow phase/contact manifolds, fixed-step rigid bodies, deterministic solver, constraints/joints, CCD and reference fixtures |
| Rendering | DAK copies render-intent snapshots and compiles a bounded render-pass dependency DAG into deterministic topological order | Resource barriers, materials, shaders, texture residency, swapchain/presentation contract, qualified Vulkan user-space backend |
| Assets | DAK has generation-safe asset handles, bounded metadata slots, async provider request tokens, reference counts and staged atomic hot-reload metadata swap | File/package loader, byte storage, decompression, streaming transport/cancellation, GPU residency and provider lifetime integration |
| Animation | Standalone DAK C17 2D skeletal runtime: rig joints, sorted keyframe clips, looping/non-looping sampling, action-triggered state graph, deterministic Q16.16 cross-fades and local/model pose composition | Rotation/quaternions, 3D skeletons, blend trees/layers, retargeting, root motion, event tracks, skinning/GPU upload and Mora timeline/editor integration |
| Audio | DAK emits cue intent; Ventu offline spatial mixer provides mono-to-stereo equal-power pan and distance attenuation | Device stream provider, realtime scheduling, DSP graph bridge, spatial effects, underrun/backpressure policy and audio-thread qualification |
| Input | DAK has bounded sequenced world input plus a standalone controller router with generation-safe provider device attach/detach, profile-to-action mappings, Q15 axis deadzones and atomic bounded event fan-out | OS HID/GameInput/evdev provider adapters, controller discovery, rumble/output reports and target-specific hotplug evidence |
| Networking | Standalone C17 lockstep coordinator validates peer generations, ordered input sequence/tick windows, bounded per-peer frames and all-peer readiness; deterministic peer-ID collection; in-memory rollback ring captures/restores state bytes with checksum validation | Transport, packet authentication/encryption, authority/host migration, prediction, delta replication, rollback-to-world adapter and target network tests |
| Replay | DAK has a bounded in-memory event journal with contiguous sequence, monotonic ticks, canonical record checksum and full-journal prevalidation before callbacks | Durable journal/WAL adapter, checkpoints, world snapshots, rollback restore, divergence report and crash-recovery evidence |
| Scripting | Reaper has pure command/policy validators; OPL audits metadata only | Separate sandboxed gameplay runtime, explicit capability set, memory/instruction budgets, deterministic host-call ABI and denial tests |
| Editor | Standalone DAK C17 editor-facing model: generation-safe scene selection, read-only scene/asset inspection, ECS debug query adapter and bounded transform undo/redo history | Mora GUI panels, drag/gizmo interaction, hierarchy tree, asset browser/import pipeline, debugger breakpoints/watchpoints, play-in-editor lifecycle and persistent editor documents |

## Integration sequence

1. Treat the DAK command schema and subsystem manifest as the cross-language wire contracts. Reject unknown fields and preserve explicit schema versions.
2. Feed only validated commands from Reaper policy into the serialized DAK world API. DAK repeats handle, range, lifecycle and ownership checks.
3. Keep Pytyliki modules as independently linkable C11 leaves. DAK may call them through a versioned adapter; no physics function receives kernel or device authority.
4. Keep Ventu's spatial mixer an offline module until a separate realtime audio-provider design and timing evidence exist.
5. Let OPL inspect versioned manifests and resource metadata. Never turn its read-only language into an executable game scripting environment.
6. Add Mora authoring and debugging UI only over stable DAK service contracts; editor actions produce commands, not direct memory writes.

## Non-goals of this increment

This stage does not claim Vulkan presentation, live audio, HID hotplug, DMA/IRQ, a network transport, a physics solver, a scripting sandbox, an editor GUI, or full replay restoration. A schema, fake backend, offline render, host test or policy pass is not evidence of a production device implementation.

## Acceptance gates

- All public structs declare ABI version, width, capacity and ownership.
- All mutable world operations have a defined serialized order and lifecycle.
- Resource and entity handles reject stale generations and handle exhaustion fail-closed.
- Fixed-step simulation and physics use bounded deterministic arithmetic.
- Failed operations do not leave partial state or output.
- Replay/network use canonical command encoding, monotonic sequence and explicit retention/backpressure.
- Platform backend claims are linked to target-specific CI or hardware evidence.
