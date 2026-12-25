# Duck OS RVoid User-Space Inference Service v1

## Ownership

- Reaper owns the model architecture contract, prompt/request policy, tokenizer and inference API semantics.
- RVoid executes its decoder-only Transformer in a regular user-space process.
- DAK owns service identity, IPC, process admission, resource budgets and capability enforcement.
- Pytyliki may later provide qualified native CPU/GPU mechanisms; the v1 service does not gain direct MMIO, DMA, IRQ or kernel access.

## Request contract

`dak.neural-inference-request.v2` is an 11-field Reaper list:

1. schema;
2. request ID;
3. model ID;
4. task;
5. placement (`user_cpu` only in v1);
6. prompt text;
7. maximum output tokens;
8. memory budget bytes;
9. deadline in milliseconds;
10. privacy (`local_only`);
11. effects (exactly `["compute"]`).

The trusted model registry supplies a separate `dak.neural-model-binding.v1` record containing an opaque model-store reference, weights/tokenizer SHA-256 values, runtime ID, checkpoint format, bound lifecycle, context size and maximum memory ceiling.

## Service contract

`svc.neural.inference` is an on-demand DABI64 IPC user-space service. Admission requests only `process.spawn.userland`, `model.store.read`, `compute.user_cpu` and `ipc.reply`. Kernel, MMIO, DMA, IRQ, network, filesystem-write, tool-execution and generated-code-execution effects are denied.

The default limits are 64 MiB–8 GiB memory, 1–4096 generated tokens and 100–600000 ms deadline. The service manifest declares concurrency 1. An authenticated artifact provider must verify the model package/signature and digest; the Reaper policy's digest-shape check is not cryptographic verification.

## Similar neural backends

The service catalog reserves isolated user-space profiles for Reaper ImageForge / Diffusers, local ComfyUI workflows, Whisper speech recognition, SAM segmentation/tracking and qualified ONNX models. These are separate workers with their own model formats, IPC contracts and maturity gates. Their presence in the catalog does not mean they are installed or executable in Duck OS.

## Maturity

This change adds Reaper policy contracts and conformance fixtures. It does not claim that Duck OS can already spawn the worker, enforce process quotas, load the model store, execute inference or provide a GPU backend. Those require native process/IPC/capability enforcement and end-to-end QEMU/host evidence.
