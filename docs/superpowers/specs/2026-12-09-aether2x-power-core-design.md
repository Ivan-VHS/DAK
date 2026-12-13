# AETHER-2X Power Policy Core v1 — Design

**Owner:** DAK  
**Status:** first native policy slice; live platform providers and kernel enforcement remain separate milestones.  
**Input:** user-supplied AETHER-2X energy-efficiency subsystem catalog, Volume II, plus existing DAK AETHER-PULSE, processor-control and kernel contracts.

## Intent

Add a real system-level power-policy core to DAK. It consumes timestamped, read-only aggregate pressure and optional battery telemetry, selects an existing processor power profile, and emits a bounded background-work budget. A platform may apply the profile only through the existing DakProcessorPlatformOps capability gate.

This is a provider-independent native C17 contract. It is not a sensor driver, privileged kernel daemon, or proof that a particular machine can execute a requested power state.

## Goals

- Reject stale, future-dated, malformed and out-of-range telemetry.
- Preserve unavailable metrics as unavailable; never coerce missing values to zero.
- Apply temperature and battery hysteresis to avoid rapid profile oscillation.
- Give thermal guard and critical battery priority over ordinary preference changes.
- Produce deterministic profile, background-budget and maintenance-cadence hints.
- Require DAK_PROCESSOR_CAP_POWER_CONTROL and a platform callback before changing a hardware profile.
- Keep the core allocation-free, bounded and host-testable.

## Non-goals

- Direct MSR, XCR0, SVID/SVI, VRM, voltage, LLC, memory-controller, DRAM-timing, ECC or PCIe configuration writes.
- Claiming PASR, rank power-gating, hardware prefetch control, C-state coordination, PSR/MPO, fan or sensor power gating without an exact supported platform adapter.
- Delaying durable filesystem writes or changing filesystem/SSD consistency semantics.
- Freezing unrelated applications, disabling security/updates, or changing Wi-Fi/Bluetooth firmware behavior.
- Automatic reinforcement learning or exploratory hardware tuning.
- Claiming the current early kernel has a live scheduler, ACPI power manager, device model or sensor stack.

## Approaches

1. **Direct register/firmware control from the policy core.** Rejected: the catalog is cross-vendor and includes operations whose semantics, privileges and stability depend on exact processor, firmware and board revisions. A generic implementation would be unsafe and difficult to roll back.
2. **Host-only preference panel.** Rejected as the core deliverable: it can show preferences but cannot provide a reusable native contract for system services.
3. **Provider-independent C17 policy core with capability-gated application.** Selected: it delivers executable deterministic behavior now, reuses DAK's current processor adapter contract, and leaves unsupported hardware features unavailable until a qualified adapter is supplied.

## Inputs and defaults

DakPowerTelemetry carries a monotonic capture time, valid-metric bitmask, CPU/memory/thermal/I/O pressure in permille, an optional battery percentage, explicit power-source enum and user-selected performance override.

Defaults:
- Maximum telemetry age: 15,000 ms; hard maximum configurable age: 60,000 ms.
- Battery efficiency entry/exit: 30% / 35%; critical battery: 10%.
- Thermal guard entry/exit: 850 / 700 permille.
- Resource-pressure threshold: 850 permille.
- Normal profile dwell: 10,000 ms; urgent thermal, critical-battery and explicit user-override changes bypass dwell.

Missing metrics are represented only by an unset valid bit. Battery percentage is considered only when the power source is explicitly BATTERY. The state retains the initial non-thermal profile as the user's baseline preference, restoring it after temporary battery/thermal modes. Once accepted, a sample timestamp is recorded and duplicate or out-of-order samples are rejected.

## Output contract

Existing profiles are reused: Balanced, Performance, Efficiency, Quiet and Thermal Guard. The policy emits a background-work budget in permille and a maintenance interval. The decision carries its sample timestamp and configured maximum age; application rechecks freshness against the caller's monotonic clock. These are advisory inputs for a future scheduler/service adapter; they do not themselves suspend processes or guarantee power savings.

| Profile | Background budget | Maintenance cadence |
|---|---:|---:|
| Performance | 1000‰ | 10 s |
| Balanced | 750‰ | 15 s |
| Quiet | 600‰ | 30 s |
| Efficiency | 400‰ | 60 s |
| Thermal Guard | 200‰ | 60 s |
| Critical battery modifier | 100‰ | 120 s |

High CPU/memory/thermal/I/O pressure caps background budget at 300‰ and increases maintenance cadence to at least 60 s. Critical battery overrides this to 100‰ / 120 s. These are scheduling policy values, not measured wattage claims.

## Safety and failure semantics

- The evaluator has no device side effects and performs no dynamic allocation.
- State and output are committed only after inputs and state pass validation.
- Stale/future, replayed or out-of-order samples and unknown metric bits are rejected with DAK_PROCESSOR_INVALID_EVIDENCE.
- A decision that expires or is future-dated before adapter application is rejected before the platform callback.
- Invalid or uninitialized policy state is rejected with DAK_PROCESSOR_INVALID_STATE.
- Missing thermal data does not clear an active thermal guard.
- Hardware application forwards only through the existing capability-gated processor profile path. Missing capability or callback means no change.
- Platform callbacks remain responsible for topology-generation validation, OS permissions, supported ranges, rollback and hardware-specific safety.

## Integration boundary

The C17 module lives in native/processor_control, is linked into dak_processor_control and has a separate CTest executable. No current kernel boot-path connection is claimed: DAK's documented early kernel has no live power manager or complete scheduler enforcement.

## Later AETHER-2X work

Subsequent independently verifiable phases can add OS telemetry adapters; CPU-frequency governor integration; scheduler budget consumers; ACPI thermal/battery and device power-state adapters; storage/network/display workload coalescing; and real-device power/latency benchmarks. Each needs a platform contract, capability grant, rollback path and tests before activation.
