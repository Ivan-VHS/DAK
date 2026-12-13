# DAK AETHER-2X Power Subsystem v1

**Status:** native C17 policy core implemented; live telemetry providers and hardware adapters are not yet shipped.  
**Source catalog:** user-supplied AETHER-2X Catalog of Energy-Efficiency System Subsystems, Volume II.  
**Native owner:** native/processor_control.

## What is implemented

dak_power_policy_evaluate() accepts a bounded timestamped telemetry record, validates every declared metric, and returns one of DAK's existing processor profiles plus a background-work budget and maintenance cadence. It is deterministic, allocation-free and has no device side effects.

dak_power_policy_apply() routes the selected profile through the established dak_processor_apply_power_profile() path. That path requires DAK_PROCESSOR_CAP_POWER_CONTROL and a platform set_power_profile callback. Without both, the request is denied.

Defaults are configurable:
- stale-sample cutoff: 15 s (hard maximum 60 s);
- battery efficiency entry/exit: 30% / 35%;
- critical battery: 10%;
- thermal pressure guard entry/exit: 850 / 700 permille;
- resource-pressure threshold: 850 permille;
- normal profile dwell: 10 s.

The policy treats missing values as unavailable, retains Thermal Guard when its sensor becomes unavailable, rejects duplicate/out-of-order samples, preserves the initial non-thermal profile preference (including Quiet) across temporary power modes, and applies thermal/battery hysteresis and profile dwell. Each decision carries its telemetry timestamp and sample-age limit; application rejects stale or future-dated decisions before calling the platform adapter. Worker budgets are advisory hints, not scheduler enforcement.

## AETHER-2X mapping and maturity

| Catalog area | DAK v1 disposition |
|---|---|
| CPU power profiles / frequency control | Existing capability-gated processor adapter reused; C17 policy chooses a profile. Frequency caps remain adapter-specific and are not auto-written. |
| CPU topology / SMT / C-state coordination | Deferred until DAK has a live per-CPU scheduler, topology manager and qualified platform backend. |
| Memory compression, rank placement, DRAM refresh/ECC | Deferred; requires a real memory manager and memory-controller specification. No ECC or timing changes. |
| GPU/display, PSR/MPO, HDR, OLED mapping | Deferred to display/GPU driver and compositor contracts. No forced visual degradation. |
| NVMe, filesystem write coalescing, TRIM and logging | Deferred; durability, flush/FUA, filesystem and device guarantees must be preserved. No delayed durable-write buffer or TRIM suppression. |
| Wi-Fi/Bluetooth/network offload | Deferred to firmware/driver APIs with explicit privacy, connectivity and security review. |
| Background scheduling and app lifecycle | Policy emits a budget only. No process freeze, app injection or service shutdown. |
| ACPI/VRM/fans/sensors/battery | Read-only telemetry can feed the policy when a trusted adapter exists; no raw VRM, SVID, EC, fan or voltage writes. |
| Developer workloads | Future scheduler/service consumer of the emitted budget; no process-name heuristics added here. |
| Survival mode | Critical-battery policy modifier implemented; display/radio/storage/audio power gating remains platform-specific and opt-in. |
| Closed-loop adaptive learning | Not implemented. No automatic exploration or reinforcement learning changes hardware settings. |

## Explicit safety boundary

The catalog includes mechanisms that depend on exact CPU family/model/stepping, microcode, board VRM, firmware, panel, storage firmware and driver APIs. Generic code must not assume a register exists, a proposed value is safe, or a wattage reduction is portable. Direct voltage/LLC/SVID/tREFI/ECC/MSR/PCIe changes, write buffering that can lose durable data, and blanket service/security shutdown are excluded from this implementation.

## Verification

The policy contract test covers missing metrics, stale/future telemetry, invalid metric masks, reserved bytes, out-of-range values, thermal hysteresis, unavailable thermal sensors, battery hysteresis, critical battery, user override precedence, resource-pressure budget reduction, dwell, replay protection, decision expiry, Quiet-preference restoration and capability-gated profile application.

Strict standalone C17 compilation and policy tests passed. Full repository CMake/CTest and physical hardware measurements remain unverified because the current container cannot resolve GitHub for a full checkout and no target hardware session is available.
