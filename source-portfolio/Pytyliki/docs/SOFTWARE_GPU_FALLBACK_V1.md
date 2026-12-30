# Pytyliki Software GPU fallback v1

**Runtime owner:** Pytyliki native C11  
**Policy adapter:** Reaper (.rpr)  
**Evidence inspector:** OPlague

## Scope

The software backend is a portable CPU implementation that provides a GPU-like bounded API for software-only and headless workloads. The v1 scalar backend implements single-precision vector addition, matrix multiplication, RGBA8 surface clear and fixed-point-coordinate triangle rasterization. It exposes a C11 static library and a JSON report writer.

This is not a replacement for GPU hardware performance. It does not implement CUDA, Vulkan, Direct3D, Metal, shader compilation, device memory, DMA, MMIO, driver installation or kernel graphics services. The device descriptor always reports hardware_accelerated=false.

## Build

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release -R pytyliki-softgpu-v1 --output-on-failure
~~~

The target is pytyliki_softgpu. The public C header is src/softgpu.h in a source build and installed as include/pytyliki/softgpu.h.

## API and memory rules

Initialize a caller-owned pl_sg_context with pl_sg_init. A zero memory budget selects the 256 MiB default. Each operation checks its declared working set against that budget; this is admission accounting, not a physical memory reservation.

All data buffers and RGBA surfaces are caller-owned and remain valid for the complete call. Matrix output must not alias its inputs. Vector output may alias an input only at the exact same base pointer. Partial overlap is unsupported. RGBA surfaces require a valid stride and a capacity covering height × stride. Triangle coordinates use non-negative Q16.16 pixel coordinates.

## OPlague evidence export

Call pl_sg_write_report(FILE *, &context) to emit the versioned report. Pass that file to OPlague's read-only tools.softgpu_evidence validator. The validator records a digest of the original bytes but does not cryptographically attest the application or prove the backend was not modified.

## Maturity

Implemented and covered by native tests: vector add, matrix multiply, RGBA8 clear, triangle rasterization, bounded metadata, counters and report output.

Deferred: SIMD dispatch, worker threads, tiled rasterization, texture sampling, depth/stencil, blending, general shader/compute pipelines, platform graphics APIs and an accelerated hardware provider. Any future accelerated provider must identify itself separately and pass this scalar backend's conformance vectors.
