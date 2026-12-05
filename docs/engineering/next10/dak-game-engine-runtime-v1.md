# NEXT-10 — DAK Game Engine Runtime v1

**Issue:** [DAK #408](https://github.com/Ivan-VHS/DAK/issues/408)  
**Branch:** feature/dak-game-engine-runtime-v1  
**Reaper Game Forge foundation:** [Reaper #652](https://github.com/Ivan-VHS/Reaper/pull/652) (merged)  
**Reaper Game Engine policy:** [Reaper #656](https://github.com/Ivan-VHS/Reaper/pull/656) (draft)  
**Goal:** establish an executable DAK-owned game-world substrate and Reaper-to-DAK command contract without claiming that the whole OS game runtime is complete.

## Known / Inferred / Unknown

**Known**
- DAK owns the OS/runtime contracts and implementation. Reaper owns game policy and command validation. Pytyliki owns privileged native mechanisms.
- DAK already has a normative Game Runtime architecture, Gaming Experience catalogue, session/profile policy, framebuffer compositor and a Stage 1 boot target.
- Stage 1 kernel evidence is a boot/early-memory milestone; it is not a complete process, scheduler, Vulkan, audio or game runtime.
- The submitted 250-step document is a compiler/runtime/ecosystem roadmap and includes pseudo-Reaper syntax and stub intrinsics; it is not executable Game Engine source.

**Inferred**
- A fixed-point, caller-owned, bounded C17 world/runtime is a safer first executable game engine increment than immediately adding kernel GPU/device access.
- A versioned data-only command contract allows Reaper policy and DAK runtime to evolve independently.

**Unknown**
- Actual target frame pacing, GPU/driver integration, input-to-photon latency, audio underrun behavior, physics stability and multi-platform determinism require native target and hardware evidence.

## Ten-stage rolling forecast

| # | Stage / outcome | Acceptance gate | Owner | Status |
|---:|---|---|---|---|
| 1 | Re-audit DAK and Reaper ownership, gaming architecture and present implementation | Exact repo contracts and source files inspected; no parallel game runtime invented | DAK/Reaper | Verified |
| 2 | Define DAK Game Engine C ABI and versioned command schema | Stable bounded records, explicit IDs, no user pointers or implicit capabilities | DAK | In progress |
| 3 | Implement deterministic ECS/world core | Generation-safe handles, fixed-point state, fixed-step scheduler, bounded caller-owned storage | DAK | In progress |
| 4 | Add input/event queues, render snapshots and audio intent | Monotonic queues, overflow and stale-sequence failures, no direct device side effects | DAK | In progress |
| 5 | Add Reaper policy library and conformance tests | Expected world generation, operation/payload shape, monotonic sequences, tick and profile bounds | Reaper | In progress |
| 6 | Integrate CMake, CTest, sanitizer and schema/policy CI | Exact PR head passes all new native, schema and Reaper checks | DAK | Pending |
| 7 | Add scene hierarchy, resource lifecycle and physics | Versioned ABI, deterministic fixtures, property/fuzz/resource-exhaustion coverage | DAK/Reaper/Pytyliki | Planned |
| 8 | Add asset streaming, render graph and Vulkan backend | User-space driver/provider, GPU synchronization, device-loss handling, frame traces | DAK/Pytyliki | Planned |
| 9 | Add input/audio/network/replay/session/Mora integration | Capability gates, cancellation, rollback, real device evidence and privacy/consent checks | DAK/Pytyliki/Reaper | Planned |
| 10 | Hardware qualification and release matrix | Reproducible latency distributions, failure injection, signed artifacts, rollback and supported-title matrix | DAK | Planned |

## Current execution record

- Created DAK issue #408 and branch feature/dak-game-engine-runtime-v1.
- Added C17 engine API and runtime source, bounded unit tests, CMake target and CTest.
- Added dak.game-engine-command.v1 JSON Schema/example and Reaper command validation module/tests.
- Added dedicated CI workflow for sanitizer-backed native tests and Reaper tree-walk/VM conformance.
- CI verification is pending. Do not infer successful native execution from the commits alone.
