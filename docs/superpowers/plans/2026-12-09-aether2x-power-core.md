# AETHER-2X Power Policy Core Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox syntax for tracking.

**Goal:** Add a tested C17 power-policy core to DAK that evaluates validated telemetry, applies thermal/battery hysteresis, and requests existing processor profiles only through the capability-gated native adapter.

**Architecture:** A pure provider-independent module lives beside native/processor_control. It returns bounded scheduling hints; existing DakProcessorPlatformOps remains the only route for applying a power profile. The current early kernel has no live power manager, so this work does not claim kernel boot-path enforcement.

**Tech Stack:** C17, CMake/CTest, Markdown and JSON.

**Spec:** docs/superpowers/specs/2026-12-09-aether2x-power-core-design.md

## Global Constraints

- Preserve the dak_processor_control C17 target, public processor-control ABI and existing status codes.
- No direct MSR/XCR0/SVID/VRM/DRAM/PCIe register or firmware writes.
- Telemetry is read-only and timestamped; missing metrics remain unavailable.
- No hosted-library dependency enters a freestanding kernel target.
- Hardware changes require DAK_PROCESSOR_CAP_POWER_CONTROL and an installed platform callback.
- Add C regression tests and .vhs/tasks/aether2x-power-core-v1.json.
- Describe the result as a native policy core, not a complete kernel power-management subsystem.

## Review Focus

- Stale, future, replayed or out-of-order telemetry must be rejected without mutating policy state.
- An expired or future-dated decision must never reach the platform callback.
- Missing thermal data while Thermal Guard is active must retain the guard.
- Values around entry/exit thresholds must show hysteresis.
- The initialized non-thermal profile preference must survive temporary battery-saver changes and be restored when conditions clear.
- Unknown metric bits, reserved fields and out-of-range values must fail closed.
- Missing platform capability or a failing callback must not be reported as success.

## Task 1: Native policy contract and implementation

Files:
- Create native/processor_control/include/dak/power_policy.h
- Create native/processor_control/power_policy.c
- Create native/processor_control/tests/test_power_policy.c

Interfaces:
- Consumes existing processor profile/status/platform adapter contracts.
- Produces DakPowerPolicyConfig, DakPowerTelemetry, replay-protected DakPowerPolicyState with baseline preference, freshness-bound DakPowerDecision, evaluator and apply functions.

- [x] Write failing tests for defaults, missing telemetry, invalid/stale/replayed samples, hysteresis, worker budget, dwell, priority, decision expiry and capability gating.
- [x] Run tests before implementation and observe the missing-interface failure.
- [x] Implement the C17 evaluator and adapter wrapper.
- [x] Run strict standalone compile and native policy tests.

## Task 2: Build integration and engineering records

Files:
- Modify CMakeLists.txt
- Create .vhs/tasks/aether2x-power-core-v1.json
- Create docs/DAK_AETHER2X_POWER_SUBSYSTEM_V1.md
- Modify docs/IMPLEMENTATION_STATUS.md
- Create docs/engineering/next10/aether2x-power-core.md

- [x] Add source to dak_processor_control and a separate CTest target with C17 warning policy.
- [x] Add subsystem maturity documentation and explicit deferred hardware boundaries.
- [x] Add task-local language manifest and ten-stage forecast.

## Task 3: Verification and delivery

- [x] Run strict GCC and Clang C17 test builds and test executables.
- [x] Run minimal Release CMake configure/build/CTest fixture (1/1 passed).
- [x] Attempt repository access; full checkout unavailable because the container cannot resolve github.com, so full repository CMake/CTest remains unverified.
- [x] Review the GitHub branch diff and open draft PR #479; do not merge or claim physical hardware qualification.
