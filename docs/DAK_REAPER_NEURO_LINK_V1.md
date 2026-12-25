# DAK ↔ Reaper NeuroLink v1

**Policy owner:** Reaper  
**OS and user-space admission owner:** DAK  
**Native ABI:** \`dak.neuro-job.v1\`  
**Existing CPU primitive ABI:** \`dak.neuro-runtime.v1\`  
**Execution layer:** user-space/host-side only

## Existing components reused

- Reaper owns RVoid model contracts, local Transformer runtime, tokenizer, learning governance and the shared Neural Contract System.
- DAK's existing \`native/reaper/src/neuro_runtime.c\` provides bounded F32 CPU operations: matrix multiplication, stable softmax, normalization, attention, convolution and pooling.
- The new \`neuro_job.c\` validates request identity, model/input digest presence, tensor rank/extent, batch/deadline/memory budgets, backend capabilities, privacy and training governance.
- Reaper policy is in \`policy/specs/neuro/neurolink.rpr\`; it only emits a host action after validation.

## DIND tensor handoff

DIND sends its `neuro.tensor_op` action with a nested `dak_request`. DAK validates that object with `validate_tensor_request()` and `prepare_tensor_host_action()`. The trusted host resolves opaque references into caller-owned F32 buffers, populates the broker-backed `DakNeuroJobRequest`, and calls `dak_neurolink_execute_tensor()`. The C dispatcher admits the request, then invokes only the existing CPU primitive ABI. The output is returned with a digest/evidence manifest for DIND's tensor-result validator.

## Security and execution rules

1. The neural runtime and model files are not part of the freestanding kernel.
2. CPU inference primitives require \`compute.tensor\` and \`mem.region\` capabilities.
3. GPU selection requires an independently verified device profile plus accelerator and DMA capability evidence. A request cannot mark its own GPU profile verified.
4. DAK NeuroLink v1 is local-only. Remote inference and external data transfer are denied by this ABI; a later remote provider requires a separate security and privacy review.
5. Training is offline-only and requires explicit operator approval, verified consent, provenance, rights evidence, distinct train/validation/test splits and a held-out test partition.
6. Native admission is not a model loader, Transformer runtime, ONNX/Safetensors/GGUF parser, NPU driver or GPU kernel implementation.
7. The existing NeuroLink system-service operations 121–125 remain \`planned\` until their privileged providers, compiler lowering, syscall delivery and end-to-end tests exist.

## Build and tests

\`\`\`sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_neuro_runtime_tests dak_neuro_job_tests dak_neurolink_host_tests --parallel
ctest --test-dir build --output-on-failure -R 'dak-neuro-runtime-contracts|dak-neuro-job-admission|dak-neurolink-host-tensor-execution'
\`\`\`

The host dispatcher test executes CPU matmul and attention through the DAK ABI and checks resource, shape and backend denials. These host tests qualify the C ABI and deterministic CPU primitives only. They do not prove kernel scheduling, GPU/NPU execution, model loading, Transformer serving or full RVoid inference.
