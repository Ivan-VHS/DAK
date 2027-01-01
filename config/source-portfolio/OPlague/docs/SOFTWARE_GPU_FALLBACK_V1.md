# Pytyliki Software GPU fallback v1

**Owner:** Pytyliki native C11  
**Reaper role:** workload admission and backend selection policy  
**OPlague role:** read-only validation of the Pytyliki backend report

## What this is

The fallback is a portable, CPU-only software graphics/compute device. It provides a stable C ABI for bounded workloads when a physical GPU or platform graphics API is unavailable. The current scalar backend includes:

- single-precision vector addition;
- single-precision matrix multiplication;
- RGBA8 surface clearing;
- fixed-point-coordinate triangle rasterization;
- bounded device metadata and a JSON evidence report.

The implementation uses caller-owned buffers. It does not allocate GPU memory, issue MMIO/DMA, load drivers, enumerate physical GPUs, or claim hardware acceleration. It is intended for compatibility, correctness fallback, headless tools and deterministic-order reference work—not as a performance substitute for CUDA, Vulkan, Direct3D or Metal.

## Build and verify

From the Pytyliki repository root:

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release -R pytyliki-softgpu-v1 --output-on-failure
~~~

The installed public header is include/pytyliki/softgpu.h; the static library target is pytyliki_softgpu.

## C API sketch

~~~c
#include <pytyliki/softgpu.h>

pl_sg_context context;
pl_sg_device_info device;
pl_sg_init(&context, 256u * 1024u * 1024u);
pl_sg_query_device(&context, &device);
/* Submit bounded work using caller-owned buffers. */
~~~

memory_budget_bytes is an admission ceiling for each operation's declared working set, not a reservation or process-memory limit. Buffers must remain valid for the duration of the call. Matrix output must not alias either input. Vector output may alias an input only as the exact same base pointer; partially overlapping ranges are unsupported.

## Report handoff to OPlague

A trusted application can export the runtime report using pl_sg_write_report(FILE *, ...). Save it as pytyliki-softgpu-report.json, then run from the OPlague root:

~~~sh
python -m tools.softgpu_evidence \
  --input pytyliki-softgpu-report.json \
  --output dist/software-gpu-evidence.json
~~~

OPlague validates exact fields, backend identity, integer ranges, duplicate JSON keys and the declared no-hardware/no-controls flags. It hashes the original report bytes and emits oplage.software-gpu-evidence.v1. This is schema-and-bounds validation only: the digest is not a signature, the local report is not attested, and the evidence does not certify performance or a physical device.

## OPL v1 source inspection

The read-only OPL program at examples/softgpu/inspect_report.opl checks the Pytyliki report's schema identity, provider, CPU backend, dimensions, memory ceiling, feature bits, operation counters and explicit no-hardware/no-controls flags. It uses OPL's existing typed JSON configuration inspection; no language extension or host effect is introduced.

Place the exported report at examples/softgpu/pytyliki-softgpu-report.json, then run from the OPlague repository root:

~~~sh
python -m oplague.lang check examples/softgpu/inspect_report.opl
python -m oplague.lang run examples/softgpu/inspect_report.opl --output dist/softgpu-opl-report.json
~~~

The checked-in JSON is a fixture for the example, not a measurement of the current host. Replace it with the report emitted by Pytyliki before treating the result as a local runtime observation.

## Maturity

Implemented: scalar vector add, matrix multiply, RGBA8 clear/triangle rasterizer, bounded counters, report writer and native C11 tests.

Not implemented: Vulkan/D3D/Metal/CUDA providers, GPU shader compilation, general graphics pipeline compatibility, texture filtering, depth/stencil, blending, compute queues, SIMD/thread-pool acceleration, device hotplug, driver loading or kernel integration. A future accelerated provider must pass the same public conformance cases and remain separately identified from cpu-scalar.
