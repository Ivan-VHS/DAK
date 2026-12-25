# Duck hardware benchmark evidence v1

The `dak-gpu-bench` executable records:

- adapter identity: backend, device index, vendor/device ID, name and driver version;
- PCI BDF only when an OS/API match is positively available;
- device-local memory and, when exposed, dynamic local memory budget/current usage;
- API queue capabilities and queue-family count;
- workload dimensions, input/output sizes, warmup and measured iteration counts;
- GPU timestamp min/median/mean and host wall time;
- operation count, GFLOP/s, maximum sampled element error, full-output checksum and checksum validation error.

The benchmark runs two warmups and ten measured dispatches by default. It is not a synthetic FLOPS estimator: A and B are copied into driver-managed resources, the compute shader runs on the selected adapter's queue, a fence signals completion, the output is read back and checked.

A report without a valid GPU timestamp is not a GPU-throughput result. A report that used `--allow-software` must be labelled as a software/reference execution. Never compare a software ICD benchmark with physical GPU throughput or present missing timestamp values as zero-cost execution.

No physical-card result is checked into this repository. The repository CI job exercises the Vulkan code through Mesa lavapipe where available and compiles the Windows D3D12 backend; the actual vendor hardware performance result must be collected on a machine containing the target card.
