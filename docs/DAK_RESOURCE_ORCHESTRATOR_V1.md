# DAK Resource Orchestrator v1

**Status:** experimental host-side C# adapter, C11 policy bridge and Reaper admission contract.  
**Runtime:** .NET 8 user mode.  
**Native anchor:** C11 `dak_resource_policy`; not linked into the freestanding kernel.  
**Authority:** explicit per-instance host capabilities; no ambient device or kernel authority.

## 1. Requested systems

| Requested subsystem | Implementation | Actual behavior |
|---|---|---|
| Preprocessor of staircase choices | `LadderChoicePreprocessor` | Filters by CPU/RAM budget, then ranks by priority, deadline, memory, CPU and stable sequence. |
| Move unifier | `MoveUnifier` | Removes identical idempotent intents and rejects an idempotency key reused for a different operation. |
| Substate archivist | `SubsystemSnapshotArchivist` | Stores versioned snapshots with sequence, SHA-256, random archive token and an 8 MiB state cap. |
| File regenerator | `FileRegenerator` | Restores a verified snapshot to a confined destination using a same-directory temporary file and replacement. |
| Stream regenerator | `StreamRegenerator` | Replays snapshot bytes in cancellable chunks up to 1 MiB. |
| Quasar memory waves | `MemoryWaveController` | Evaluates externally supplied memory samples with hysteresis and reduces the host cache budget as pressure rises. No busy polling is introduced. |
| SSD/HDD unification | `IStorageBackend` + `StoragePlanner` | Exposes one file-storage API for both media classes; chunk sizes and read concurrency use an explicit media profile. SSD/HDD latency and throughput remain different; media detection is not automatic. |
| RAM revolver | `RamRevolver` | Bounded, thread-safe LRU cache with copy-in/copy-out and pressure-driven capacity reduction. It is not a page allocator or swap manager. |
| Task concretizer | `TaskConcretizer` | Turns a typed request into a bounded task with prepare/execute/verify steps and an acceptance criterion. |
| Enhanced balancers | `EnhancedWorkBalancer` + C11 load function | Selects the least-loaded declared worker using 75% task occupancy and 25% memory pressure, with deterministic tie-breaking. |

## 2. Host/kernel boundary

The C# module is a host-user-mode adapter. It does not allocate or reclaim physical pages, change page tables, control CPU clocks, issue MMIO/DMA, manage block devices directly, load drivers, or make an HDD perform like an SSD. Snapshots are stored under one configured host directory; storage accepts relative paths only.

The C11 native library provides deterministic hysteretic memory-pressure transitions and weighted worker-load scoring. Those functions do not touch hardware. Reaper policy supplies admission decisions and a separate policy fixture; neither policy success nor host-adapter execution grants kernel authority.

The in-process capability boundary is an application-level allow-list and path boundary, not OS process isolation. Before production service use, the DAK service supervisor must provide a dedicated identity, OS-level sandbox, state-directory-only mounts, no network, process/resource quotas and authenticated caller identity.

## 3. Capabilities

| Capability | Permitted operation |
|---|---|
| `task.plan` | Concretize tasks, preprocess choices, unify intents and choose a declared worker. |
| `memory.telemetry.read` | Feed ordered memory samples into the host cache controller. |
| `memory.cache.manage` | Store, retrieve and evict module-owned RAM-cache entries. |
| `snapshot.archive.write` | Append a bounded substate archive entry. |
| `storage.read` | Read and verify an archived snapshot. |
| `file.regenerate.write` | Regenerate a file inside the configured storage root. |
| `stream.replay.read` | Replay a verified snapshot as bounded chunks. |

Unknown capabilities and absent grants fail closed. No raw-memory, kernel-map, device-control, raw-block-I/O, process-launch or network capability exists.

## 4. Integrity and limits

- Maximum stored file: 64 MiB.
- Maximum archived state: 8 MiB.
- Maximum stream chunk: 1 MiB.
- Snapshot bytes are SHA-256 checked before restoration. Receipts bind subsystem, snapshot ID, sequence and random archive token, avoiding collisions after an archivist restart.
- Archive writes use a temporary file in the destination directory, flush it, then replace the destination.
- Absolute paths, `.`/`..`, invalid path components, symbolic-link/reparse-point traversal and archive-overwrite attempts are rejected.
- Memory samples are supplied by the host telemetry provider. They must satisfy `0 <= used <= total` and carry strictly increasing sequence numbers; this module does not gather system-wide memory telemetry itself.
- Worker capacity must be positive; malformed native-policy input fails closed.
- The RAM cache copies data on insertion and read so callers cannot mutate resident bytes via a returned buffer.
- Path validation is not a substitute for an OS sandbox: a hostile concurrent process could race filesystem path checks. The service manager must isolate the storage root.

## 5. Build and test

Prerequisites: CMake 3.21+, a C11 compiler and .NET SDK 8.0.

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build --target dak_resource_policy dak_resource_policy_tests --parallel
ctest --test-dir build --output-on-failure -R dak-resource-policy

# Linux: expose the C11 shared library to P/Invoke.
LD_LIBRARY_PATH="$PWD/build${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" \
  dotnet run --project host/resource-orchestrator.tests/Dak.ResourceOrchestrator.Tests.csproj --configuration Release
```

The GitHub Actions workflow runs the native and .NET checks. A successful host test does not qualify a kernel memory manager, physical storage driver or hardware-specific scheduler.

## 6. Maturity and next integration gates

**Implemented in this branch:** C# task planning, choice filtering, idempotent intent normalization, native weighted selection, host cache control, bounded LRU cache, unified storage API, substate archive, file regeneration, stream replay, capability checks, diagnostics bridge, source map, Reaper admission policy and conformance fixtures.

**Not integrated yet:** DAK service-manager unit, authenticated DABI64 caller identity, Reaper runtime dispatch from the C# process, kernel-owned memory telemetry, persistent VFS/block-queue backend, OS-level sandbox policy and hardware-qualified storage/worker telemetry. The adapter remains experimental and host-only.
