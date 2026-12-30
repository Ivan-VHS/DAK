# Duck hardware benchmark evidence v1

The `dak-gpu-bench` executable records:

- adapter identity: backend, device index, vendor/device ID, name and driver version;
- full PCI BDF on Vulkan when the driver exposes it; partial PCI bus/device/function on Windows when the exact PnP match is unique;
- device-local memory and, when exposed, dynamic local memory budget/current usage;
- API queue capabilities and queue-family count;
- workload dimensions, input/output sizes, warmup and measured iteration counts;
- GPU timestamp min/median/mean, host submit/fence wait time and full host-call time;
- operation count, GFLOP/s, maximum sampled element error, full-output checksum and checksum validation error.

The benchmark runs two warmups and ten measured dispatches by default. It is not a synthetic FLOPS estimator: A and B are copied into driver-managed resources, the compute shader runs on the selected adapter's queue, a fence signals completion, the output is read back and checked.

A report without a valid GPU timestamp is not a GPU-throughput result. The host-call duration includes adapter/device/pipeline/buffer setup, dispatch, readback and bounded result validation; it is not the same as kernel time. A report that used `--allow-software` must be labelled as a software/reference execution. Never compare a software ICD benchmark with physical GPU throughput or present missing timestamp values as zero-cost execution.

No physical-card result is checked into this repository. The repository CI job exercises the Vulkan code through Mesa lavapipe where available and compiles the Windows D3D12 backend; the actual vendor hardware performance result must be collected on a machine containing the target card.
