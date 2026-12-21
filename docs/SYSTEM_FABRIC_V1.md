# DAK System Fabric v1

**Status:** Host-testable C11 policy and accounting core. Hardware, cloud and privileged execution adapters are not connected by this change.

System Fabric gathers the requested processor-reversal, thermal, PCB-load, power-budget, boost, hardware-equivalence, system-fairness, debugger and accumulator ideas behind one bounded native contract. It is a measurement and policy layer: it does not write firmware, voltage rails, PCIe configuration, CPU registers or device power controllers.

## Capability map

| Requested capability | v1 behavior | Boundary |
|---|---|---|
| Reverse processor direction | Restores an adjacent, previously captured generic CPU checkpoint into a host-side state object. | Not reverse execution of arbitrary machine instructions. A stopped-CPU architecture backend must apply the context. |
| Cold difference subtraction | Computes signed before/after CPU, GPU and board temperature deltas and elapsed time. | Requires timestamped sensor samples from a trusted provider. |
| Cloud exponent compute | Checked integer exponentiation plus a local-versus-cloud cost recommendation including network latency. | No remote dispatch, cloud credentials or data transfer. |
| Copper processor cooling | Estimates temperature and headroom using a supplied copper-spreader thermal resistance. | Software cannot install copper or improve a heatsink; resistance must come from a physical measurement/model. |
| PCB load analysis | Estimates trace loss using I²R and compares it with an explicit loss budget. | Does not infer copper thickness, trace geometry or safe current rating without board data. |
| Sum peripheral power | Sums measured device draw against one platform budget. | Accounting only. It does not parallel-connect rails, transfer energy between devices or raise GPU PCIe width/speed. RAM thyristors cannot create additional GPU bus lanes or power. |
| Boost outside the trap | Produces a bounded extra-power advisory only when OS policy, driver support, thermal headroom and power headroom agree. | Never bypasses firmware, driver, thermal or electrical limits; no frequency/voltage write is issued. |
| Hardware equality | Calculates the intersection of device capability masks: the portable common denominator. | Equality means interoperable feature contracts, not identical performance or physical resources. |
| System equality | Distributes integer units by stable weighted fair share, with deterministic remainder handling. | Scheduler/service integration is a subsequent step. |
| System debugger | Bounded 128-event ring buffer with monotonic sequence numbers and cursor-based reads. | Not a hardware single-step or breakpoint backend. Caller must serialize concurrent access. |
| Function accumulator | Calculates a checked weighted sum of function/metric outputs. | Rejects overflow rather than wrapping. |
| Monopoly accumulator | Tracks one resource owner's held time, waiting time and contention ratio to flag monopolization. | One state object per owner/resource pair; reset when ownership changes. It does not acquire or preempt locks. |

## Safety and units

All temperatures use millidegrees Celsius. Power uses milliwatts, current uses milliamps, resistance uses micro-ohms, time uses nanoseconds, and ratios use basis points.

PCB trace loss is estimated as:

loss_mW = current_mA² × resistance_µΩ / 1,000,000,000

The copper model is a first-order steady-state estimate:

temperature_m°C = ambient_m°C + package_power_mW × thermal_resistance_(m°C/W) / 1,000

The model is only as accurate as its inputs. Transient response, airflow, contact resistance, heat capacity, VRM losses and sensor placement are outside v1.

Peripheral power summation is an electrical budget check, not a power-combining circuit. Hardware rails must remain within their designed topology, current limits and protection circuitry. A GPU PCIe link is negotiated by endpoint/root-port capabilities and signal integrity; this accounting module cannot upgrade it.

## API and build

- Public API: native/system_fabric/include/dak/system_fabric.h
- Implementation: native/system_fabric/system_fabric.c
- Regression suite: native/system_fabric/tests/test_system_fabric.c
- CMake target: dak_system_fabric
- CTest contract: dak-system-fabric-contracts

The library is C11, allocation-free and independent of OS device privileges. Build it through the root CMake project or compile the C source and tests directly with strict C11 warnings enabled.

## Required adapters before hardware activation

1. Sensor providers must identify source, units, calibration age and validity; stale or implausible readings fail closed.
2. CPU checkpoint capture/restore requires architecture-specific register-frame definitions, interrupt/preemption exclusion, a quiescence proof and a signed capability grant.
3. Boost/frequency control requires a vendor/platform adapter, firmware limits, VRM/current telemetry, watchdog rollback and thermal emergency behavior.
4. PCB analysis requires a board profile with copper thickness, trace geometry, via count, material and rated current. Estimates are not certification.
5. Cloud offload requires an authenticated provider adapter, data-classification policy, cancellation, bounded cost/latency and local fallback.
6. Power inventory must distinguish measured load, rated capacity and available headroom. Do not combine independent rails unless a separately engineered, certified power-delivery controller explicitly supports it.
7. Debug capture needs privilege separation, bounded retention, redaction and a real architecture debug backend before register/memory access is exposed.

## Acceptance status

The C11 calculations, validation gates, bounded journal, overflow handling and regression tests are implemented in v1. CMake integration is included. Physical hardware, cloud service, kernel context restore, firmware writes, power-control operations and real-board measurements are not claimed as verified.
