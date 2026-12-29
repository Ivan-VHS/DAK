# HopeYouRise Native Provider Boundary v1

**Native module:** `pytyliki_hope_you_rise`  
**Language:** C11  
**ABI:** `pl_hyr_*`, major 1 / minor 0  
**Owner:** Pytyliki  
**Domain contract owner:** Reaper / HopeYouRise  
**Status:** native validation leaf and CTest fixtures added; no GPU provider or rendering implementation is claimed.

## Purpose

This module is a second, native validation boundary for data produced by Reaper's HopeYouRise contracts. It is designed to be statically linked by a future trusted provider or host adapter. It contains no device handles, privileged commands, ambient file access, network access, allocation policy or direct hardware effects.

The module deliberately does not replace DAK's game simulation ECS. DAK remains authoritative for world/tick state and produces a versioned render snapshot. HopeYouRise/Reaper maps that snapshot into render-facing data. Pytyliki revalidates it before a later provider consumes it.

## Added source

- `src/hope_you_rise_native.h` — fixed-layout C ABI, enum identifiers, caller-owned scene and stream records.
- `src/hope_you_rise_native.c` — independent checks for pipeline identity/lifecycle, scene columns, asset ranges and streaming order.
- `tests/test_hope_you_rise_native.c` — positive, negative, stale-generation, overlap, budget, malformed-data and lifecycle tests.
- `CMakeLists.txt` — standalone C11 static target `pytyliki_hope_you_rise` and CTest `hope-you-rise-native-contract-v1-tests`.

The target is intentionally separate from `pytyliki_core`: a small game should be able to link the relevant leaf without acquiring the workstation's full processor-diagnostics aggregate. The public header is installed with the native include set.

## Native contracts

| Area | Validation |
|---|---|
| Pipeline metadata | ABI size/version, target API, valid state, nonzero generations, bounded identifiers and SHA-256 hex syntax |
| Pipeline lifecycle | Explicit allowed state edges; ready pipeline must match API and backend generation |
| Cache identity | Shader, resource layout, compiler, provider/driver, target, variant and backend generation must match |
| Hot reload | Both pipelines ready; logical identity, API, layout, variant and backend generation compatible; candidate generation newer |
| Render-facing SoA | Caller-owned parallel columns, capacity/count, world generation, sorted unique slots, valid entity generations, resource IDs, visual kind, finite row-major matrices |
| Asset chunks | Nonzero IDs and sizes, power-of-two alignment, aligned offsets, no integer overflow and known compression enum |
| Asset package | Unique IDs, no overlapping stored ranges, maximum chunk count, total stored/decoded budgets |
| Streaming batch | Package generation, unique request IDs, non-expired deadlines, priority/deadline/ID ordering and transfer budget |

All pointer-backed arrays remain caller-owned and must stay valid for the duration of the call. The module does not retain pointers. Validation functions do not mutate caller input. Totals are written only after full successful validation.

The SHA-256 metadata in the Reaper contract is a string-shape check. The native C ABI accepts fixed 32-byte digests for chunks and checks their record structure, but it does not itself hash the payload or authenticate a package. A trusted loader/provider must calculate and verify the actual digest against the bytes it reads.

## Integration direction

```text
DAK C17 simulation / fixed-step world
             |
             | generation-bound render snapshot
             v
Reaper / HopeYouRise scene projection + RenderIR
             |
             | versioned metadata, never authority
             v
Pytyliki native validation leaf
             |
             | accepted descriptors + host-issued capability
             v
future qualified graphics / asset provider
             |
             v
WebGPU or target-specific native API
```

A Reaper render packet is not a device permission. A valid C record is not a GPU handle. The future provider must independently check caller identity, capabilities, device generation, bounds, synchronization, resource lifetime, target feature support and API validation requirements.

## Explicitly not implemented

This module does not:

- enumerate GPUs or create a graphics device;
- open a window, create a surface/swapchain or present frames;
- allocate VRAM or issue queue submissions, barriers, fences, DMA or MMIO;
- compile shaders or execute a shader cache;
- load files, decompress Basis/KTX2/meshopt/SPZ data or verify payload digests;
- perform mesh/splat sorting, rasterization, ray tracing or a CPU reference renderer;
- run neural upscaling, denoising or model inference;
- create a thread scheduler, streaming I/O queue or asynchronous hot-reload transaction.

Those are separate provider mechanisms with versioned ABIs, bounded storage, capability grants, device-loss behavior and real target evidence. An enum, descriptor or validator is never promoted into an implemented GPU capability.

## Build and test

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DPYTYLIKI_ENABLE_SANITIZERS=ON
cmake --build build --target pytyliki-hope-you-rise-tests --parallel
ctest --test-dir build --output-on-failure -R hope-you-rise-native-contract-v1-tests
```

The target uses the repository's C11 compiler profile. The focused test validates the native contracts only; it is not evidence of a hardware renderer.

## Related sources

- [HopeYouRise Reaper contract](https://github.com/Ivan-VHS/Reaper/blob/main/docs/HOPE_YOU_RISE_ENGINE_V1.md)
- [HopeYouRise technology roadmap](https://github.com/Ivan-VHS/Reaper/blob/main/docs/HOPE_YOU_RISE_TECHNOLOGY_ROADMAP_V1.md)
- [DAK Game Engine Core](https://github.com/Ivan-VHS/DAK/blob/main/docs/DAK_GAME_ENGINE_CORE_V1.md)
- [DAK runtime-services work (draft PR #410)](https://github.com/Ivan-VHS/DAK/pull/410)
- [Pytyliki native backend binding](REAPER_BACKEND_BINDING_V1.md)
