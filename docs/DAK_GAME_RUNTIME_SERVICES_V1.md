# DAK Game Runtime Services v1 — Render Graph, Assets and Replay

These host/user-space C17 modules extend the game runtime without creating device or kernel authority. The current service library contains an ECS registry, scene graph, 2D skeletal animation graph, input router, lockstep/rollback coordinator, render-graph planner, asset-lifecycle registry, replay journal and editor model.

## 2D skeletal animation graph

`dak_game_animation` accepts a caller-owned rig (up to 64 joints), keyframe clips (up to 16 clips and 8192 keyframes per clip), state mappings and action-triggered transitions. Rig parents must precede their children; clip keys are validated and sorted by joint/tick. Sampling uses caller-provided scratch poses and Q16.16 integer interpolation. Clips may loop or clamp at the end. Transitions cross-fade local poses for a bounded duration; evaluation composes model-space transforms in rig order and publishes the output only after all validation and numeric checks succeed.

This first slice animates 2D translation and positive scale only. It has no rotation/quaternions, 3D skeletons, blend trees/layers, retargeting, root motion, event tracks, skinning or GPU upload. The graph is a standalone runtime service, not yet a Mora timeline or an integrated `DakGameWorld` component.

## Editor model, selection, inspection and history

`dak_game_editor` provides a UI-neutral model over existing runtime APIs. Selection validates all generation-qualified scene handles before replacing the current selection and rejects duplicates. Scene and asset inspectors return read-only snapshots. ECS debug queries reuse the bounded ECS query contract. Transform edits are applied through `dak_game_scene_node_set_local`; a caller-owned bounded history records before/after transforms and supports undo/redo, including branch truncation after a new edit. Full history returns backpressure before changing scene state.

This is not a GUI. It does not render widgets, implement gizmos, persist documents, import assets, pause/resume a game session, or provide breakpoints/watchpoints. Those interactions belong in Mora and must call this model/runtime through explicit commands.

## Lockstep peer ingress and rollback snapshot ring

`dak_game_network` is the provider-neutral session coordinator. Peer handles carry generations; peer IDs must be unique. Each active peer may submit one bounded input record per tick through a reliable/ordered adapter contract with contiguous sequence numbers and non-regressing ticks. Tick windows and per-peer ring slots are bounded. A tick is ready only when all active peers have provided input; collection is sorted by ascending peer ID and publishes no partial output when peers are missing or the destination is too small.

`DakGameRollbackStore` is a caller-owned fixed-stride ring for world-state byte snapshots. Capture/restore are bounded, snapshots are keyed by tick and checked with a non-cryptographic FNV-1a checksum. This is an in-memory primitive only. Transport, cryptographic packet security, authority migration, prediction, delta replication, durable snapshots and an adapter that restores the actual DAK world remain separate work. The reliable/ordered ingress requirement must be provided by the selected transport.

## Controller routing and hotplug lifecycle

`dak_game_input_router` receives explicit provider attach/detach and input events. A generation-qualified device handle binds a provider device to a controller profile. Profile mappings translate button/axis codes into action IDs; Q15 axis deadzones are remapped with bounded arithmetic. Routing pre-counts all matching mappings and queue capacity before publishing any event, so fan-out either succeeds completely or returns backpressure without consuming sequence numbers. Per-device provider timestamps may not regress. The consumer drains the caller-owned bounded event queue through an explicit pop API.

This is a provider-neutral routing layer. It does not discover controllers, poll HID, call OS APIs, send vibration/rumble reports or claim actual hardware hotplug. Platform-specific providers must translate their own event notifications into the attach/detach/route API.

## 2D scene graph and orthographic camera

`dak_game_scene` provides caller-owned generation-safe nodes with optional parent handles. Local and world transforms use Q16.16 translation and positive scale. A bounded topological recomputation calculates candidate world transforms in scratch storage and publishes them only after every active node succeeds. Reparenting rejects cycles; destroying a node with children is rejected; transform overflow rolls back the mutation. The camera contract derives a 2D orthographic viewport from vertical world span and pixel aspect ratio while exposing the camera node's world transform.

Rotation, 3D matrices, camera layering, editor bindings and automatic attachment to the original world are not included. The hierarchy is a separate C17 service at this stage.

## ECS registry and archetype membership

\`dak_game_ecs\` provides a 32-entry component registry, up to 64 archetype signatures and a bounded 4096-entity table. Each component type receives a caller-owned, aligned, tightly packed SoA column indexed by entity slot. Archetypes own caller-supplied membership rows; structural add/remove operations migrate membership without moving component column bytes. Handles carry entity generations. Required/excluded-mask queries pre-count results, return entities in ascending slot order and leave output unchanged on insufficient capacity.

The ECS module is a standalone service and is not yet the storage implementation inside the original \`DakGameWorld\`. Component values are plain byte records: no allocation, destructor dispatch, entity relationship system or thread-safe structural mutation is provided.

## Render graph

`dak_game_render_graph_compile` validates a closed pass dependency DAG (64 passes maximum, 8 dependencies per pass). It rejects duplicate IDs, duplicate dependencies, missing dependencies and cycles. The output is a deterministic topological order; simultaneously ready passes are ordered by ascending pass ID. The function completes validation and planning in fixed local storage before touching the caller output buffer.

This is a dependency planner only. It does not allocate GPU resources, compile shaders, insert API-specific barriers or submit Vulkan commands.

## Asset lifecycle

`DakGameAssetRegistry` uses caller-owned slots and generation-bearing handles. It models registration, external load request, completion/failure, references and staged hot reload. Request sequence tokens bind an asynchronous provider completion to the current load generation. A reload is invisible until the caller commits the staged version; a failed/aborted reload preserves the previous ready version.

The registry contains metadata only. It does not read files, decompress packages, allocate VRAM or upload resources. External providers own byte storage and cancellation mechanics.

## Replay journal

`DakGameReplayJournal` appends bounded records with contiguous sequence numbers, nondecreasing ticks and a canonical little-endian FNV-1a 64-bit record checksum. Replay validates the entire journal before invoking the application callback, preventing corrupted later records from causing partial application.

The checksum is non-cryptographic and is not an authenticity proof. The journal is caller-memory only; durable WAL, checkpoint storage, rollback snapshots and crash-consistent restore remain separate storage/runtime gates. If an application callback fails after earlier callbacks applied, the caller must restore its own checkpoint before retrying.

## Build and test

```sh
cmake -S . -B build -DDAK_BUILD_NATIVE_MORA=OFF -DDAK_ENABLE_SANITIZERS=ON
cmake --build build --target dak_game_runtime_services_tests --parallel
ctest --test-dir build --output-on-failure -R dak-game-runtime-services
```
