# DAK Neuro Runtime v1

**Contract:** `dak.neuro-runtime.v1`  
**ABI:** `DAK_NEURO_RUNTIME_ABI = 1`  
**Native owner:** DAK-owned Reaper ABI mirror  
**Build target:** `dak_neuro_runtime`  
**Status:** bounded CPU primitives for host-side/native service use; not linked into the freestanding kernel.

## Implemented C11 API

- Matrix descriptor validation with explicit dimensions and element capacity.
- F32 matrix multiplication with double-precision accumulation.
- Stable row-wise softmax.
- Row-wise layer normalization with caller-supplied positive epsilon.
- Single-query scaled dot-product attention over key/value rows.
- Valid 1D convolution and 1D max pooling.

All input and output storage is caller-owned. The API performs no allocation, file I/O, network I/O, DMA, device discovery, model loading or privilege transition. Inputs must be finite. Matrices are row-major; all tensor extents are overflow-checked and limited to 1,048,576 elements. Output buffers must not overlap input buffers.

## Reaper source mirror

The matching Reaper v1 source module is mirrored at `native/reaper/stdlib/ai_primitives.rpr`. Its deterministic mathematical functions execute through the Reaper reference runtime. DAK's native C module is a separate host-side acceleration/ABI layer and does not embed a Python interpreter into the kernel.

## Deliberate integration boundary

- This library is a DAK host/native service primitive, not a kernel subsystem.
- The early kernel has no completed process, syscall, driver, DMA or NPU execution path; no kernel binding is claimed.
- No ONNX/Safetensors/GGUF loader, Transformer graph scheduler, multi-head batching, GPU/CUDA/TPU/NPU backend, distributed training or hosted LLM is implemented here.
- A future compute service must add explicit model loading, allocator ownership, capability admission, driver/NPU adapter, deadlines/cancellation and audit integration before dispatch is enabled.

## Build and tests

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target dak_neuro_runtime_tests --parallel
ctest --test-dir build --output-on-failure -R dak-neuro-runtime-contracts
```
