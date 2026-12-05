# DAK Game Runtime Services v1 — Render Graph, Assets and Replay

These host/user-space C17 modules extend the game runtime without creating device or kernel authority.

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
