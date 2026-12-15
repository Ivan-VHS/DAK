# Duck gaming energy-efficiency qualification v1

**Purpose:** define a reproducible route toward a fourfold improvement in gaming energy efficiency without confusing a target with a measured result.

## Product target

The engineering target is **at least 4.0× frames per joule** compared with a named baseline OS on the same hardware and game workload, while maintaining equal rendered quality and no regression in frame-time quality.

`frames_per_joule = successfully_presented_frames / measured_energy_joules`

`joules_per_frame = measured_energy_joules / successfully_presented_frames`

A 4.0× frames-per-joule result means the tested system produces four times as many presented frames per joule. At equal frame throughput and quality, it corresponds to no more than 25% of the baseline energy per frame. It does **not** mean four times the FPS, and it is not a claim that Duck currently achieves this result.

There is no honest universal comparison against every operating system, every device and every game. A result is valid only for the exact OS builds, hardware, driver/runtime versions, firmware, title and settings recorded in its report.

## Matched-run rules

1. Use the same physical machine, firmware, CPU/GPU, memory, storage, display, game build, save/scene, resolution, rendering API, graphics settings, upscaler, frame cap and network conditions.
2. Record each OS version, kernel/build identifier, GPU driver, compatibility layer, game launcher, runtime and power/thermal policy.
3. Warm the game and shader cache before measurement. Do not compare a cold shader-cache run on one OS with a warm run on another.
4. Use the same repeatable route, replay or benchmark scene. Randomize OS run order where practical and record background services and update activity.
5. Measure total system energy at the wall when possible. If only CPU/GPU package counters are available, label the result as component energy, not whole-system energy. Record provider, unit, sample interval, calibration and missing-data periods.
6. Capture presented frames and frame-time samples from a trusted provider. Record median FPS, 1% lows, 0.1% lows, p95/p99 frame time, missed presentation deadlines, input-to-present latency, shader compilation stalls and thermal throttling.
7. Run at least five independent measured passes per OS and workload after warm-up. Preserve raw samples; publish median, spread and a confidence interval. Reject runs with missing or incomparable telemetry rather than filling missing values with zero.

## Quality gate

A run can support the energy target only when:

- the same visual quality and output settings are maintained;
- median presented FPS is not lower than the baseline beyond measurement uncertainty;
- 1% and 0.1% low FPS do not regress beyond the agreed tolerance;
- p95 and p99 frame times do not regress beyond the agreed tolerance;
- input-to-present latency and missed-frame rate do not materially worsen;
- no OS safety, anti-cheat, driver-signing or thermal protections are disabled to obtain the result.

A power saving obtained by lowering resolution, detail, render scale, frame rate, display refresh, CPU/GPU stability or visual fidelity is not a fourfold efficiency win under this target.

## Recommended qualification matrix

Begin with supported x86_64 hybrid and homogeneous CPU systems, integrated and discrete GPU systems, and at least three game workload classes: latency-sensitive competitive, sustained graphics-heavy and CPU/streaming-heavy. Expand to additional architectures and compatibility runtimes only after their device providers and benchmark paths are verified.

Report a ratio separately for every hardware/workload cell. Publish a geometric mean only alongside the individual results; never hide a regression behind an aggregate score. "Better than any other OS" may only be used for a specifically enumerated and measured comparison set.

## Implementation boundary in this change

This change adds:
- validated topology partitioning into critical and background CPU masks;
- caller-sized multiword masks, including sparse logical IDs above 64;
- a read-only/degraded fallback that cannot authorize native affinity;
- validated frames-per-joule and joules-per-frame calculations;
- Reaper placement plans carrying both CPU pools and the topology generation.

This change does **not** yet add:
- a production Pytyliki topology/energy provider;
- kernel KAPI affinity enforcement or an applied-state response;
- GPU scheduler, Vulkan/DirectX translation, frame presentation or shader-cache drivers;
- hardware measurements against Windows, Linux or other OSes;
- a shipped gaming session or a fourfold performance result.

The current root kernel remains an early experimental foundation. Contract tests and host-side C tests qualify these primitives only; they do not prove bootable native gaming or measured hardware gains.

## Safety and recovery

No automatic overclocking, undervolting, firmware changes, driver replacement, anti-cheat bypass, security-service shutdown or persistent host power-profile mutation is part of this qualification. Any future hardware-affecting profile must be user-consented, capability-gated, based on a captured before-state, bounded by thermal/power limits and restored on session exit or failure.


## Topology identifier and resource bounds

The existing `dak.hardware-topology.v1` contract accepts up to 1,024 logical CPU records and logical/core IDs from 0 through 65,535. The C11 helper mirrors those bounds and builds caller-owned bitsets sized to the highest validated logical ID. This supports sparse topology IDs above 64 without allocating memory or silently truncating affinity. The upper bound is the current versioned topology contract, not a universal CPU count limit.


## Kernel placement capacity

The kernel scheduler has been extended from a fixed 64-CPU representation to up to 1,024 topology slots, with per-thread affinity in sixteen 64-bit words. A raw logical CPU ID (0–65,535, potentially sparse) is mapped during topology initialization to a dense scheduler slot; the sorted lookup map avoids treating raw IDs as array offsets. The helper that adds affinity by raw logical ID rejects IDs absent from the current topology. Masks with no CPU or bits past the configured topology are invalid.

This increases representational capacity; it does not itself produce a performance gain. The scheduler still requires platform startup/context-switch wiring and real hardware qualification, and the game-session KAPI still emits plans only.
