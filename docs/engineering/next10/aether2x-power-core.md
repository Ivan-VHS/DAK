# AETHER-2X Power Core — NEXT-10 Forecast

**Task:** aether2x-power-core-v1  
**Repository:** Ivan-VHS/DAK  
**Branch:** feat/aether2x-power-policy-v1  
**Updated:** 2026-12-09

| # | Stage / outcome | Dependency and evidence gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Identify DAK ownership and current branch contracts | Repository metadata, AGENTS.md, CMake, processor-control API and kernel maturity docs inspected | Use exact default-branch SHA | High | Verified |
| 2 | Select safe AETHER-2X implementation slice | Design selects pure C17 policy + existing capability-gated processor adapter | Keep non-portable register actions out | High | Verified |
| 3 | Define telemetry, thresholds, hysteresis and output contract | Header and design define bounded metrics, sample age, profiles and budgets | Missing sensor sources remain unavailable | High | Verified |
| 4 | Implement deterministic C17 policy core | Strict compile covers malformed/replayed data, dwell, hysteresis, preference restore, decision expiry and adapter gate | No live OS adapter; do not claim hardware effect | High | Verified |
| 5 | Register source and tests in root CMake | dak_processor_control compiles the new source; dedicated CTest target configured | Use a minimal fixture when full checkout is unavailable | High | Verified |
| 6 | Add maturity, language and subsystem records | Status docs, subsystem guide and task manifest added | Avoid overstating kernel enforcement | High | Verified |
| 7 | Verify standalone and minimal CMake builds | GCC and Clang strict C17 tests passed; Release CMake/CTest fixture passed 1/1 | Fixture uses a local adapter shim because full checkout is unavailable | High | Verified |
| 8 | Run complete DAK build and CTest | Requires a full checkout and pinned submodules | Container cannot resolve GitHub DNS; distinguish from code failure | Medium | Blocked |
| 9 | Add a platform telemetry provider and real power adapter | Supported OS API, explicit permission, device capability, topology generation and rollback tests | Hardware/vendor variation; start read-only | Low | Predicted |
| 10 | Connect policy to live kernel scheduling and benchmark devices | Kernel scheduler/service lifecycle and hardware matrix first; collect power and latency traces | Current Stage-1 kernel lacks live power manager/full scheduler path | Low | Predicted |

## Known / Inferred / Unknown

**Known**
- DAK has a C17 dak_processor_control library and DakProcessorPlatformOps with DAK_PROCESSOR_CAP_POWER_CONTROL.
- Existing profile application validates capability and delegates to the platform callback.
- The current early kernel documents power management and scheduler enforcement as unfinished.
- AETHER-PULSE uses opt-in read-only aggregate metrics, a 5 s default sample cadence and unavailable semantics for missing values.

**Inferred**
- A deterministic policy core is a useful first native subsystem because it can be tested without inventing hardware register access.
- The emitted worker budget can later be consumed by a live scheduler/service.

**Unknown**
- Which target devices expose trusted temperature, battery and OS pressure telemetry.
- Which vendor/firmware adapters can safely apply power profiles.
- Whether actual energy savings and latency satisfy an SLA on any device; no hardware benchmark has run.

## Evidence log

- RED: initial compile failed because dak/power_policy.h did not yet exist.
- GREEN: strict GCC and Clang C17 builds completed and printed “AETHER-2X power policy contracts passed”.
- RED→GREEN: added replay/out-of-order sample rejection, stale/future decision checks before adapter application, and restoration of the initial Quiet preference after battery saver; GCC, Clang, Release and ASan/UBSan tests passed.
- GREEN: minimal Release CMake build and CTest passed (1/1); the fixture uses a local shim for the existing processor-profile callback.
- Full repository CMake/CTest has not run; the container cannot resolve github.com.
