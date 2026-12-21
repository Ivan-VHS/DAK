# DuckOS reliability v1 — NEXT-10 execution horizon

**Task:** `duckos-reliability-v1`  
**Branch:** `feat/duckos-reliability-v1`  
**Status:** implementation prepared; CI and target qualification are pending.

## Outcome

Deliver executable Reaper reliability decision gates for all eight requested areas, a bounded C11 crash-record integrity primitive, integration into existing DAK CTest and Reaper CI, and an operator-facing maturity/runbook document. Reuse the existing AUR A/B transaction engine rather than create a competing updater.

## Ten stages

| # | Stage / outcome | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect DAK architecture, language routing, contracts, native tests and CI. | Repository ownership and applicable rules inspected; source owners and CI entry points identified. | Overlapping policy may need reuse. | High | Verified |
| 2 | Freeze scope and maturity boundaries across the eight areas. | Every user requirement maps to a real owner and an explicit policy/native/target boundary. | Avoid turning policy booleans into claimed hardware evidence. | High | Verified |
| 3 | Add Reaper reliability module and positive/negative conformance suite. | Parser/runtime executes the module and emits `DAK_KERNEL_RELIABILITY_V1:PASS` on reference and VM. | Grammar/runtime incompatibility; revise to established Reaper idioms. | Medium | Implemented; CI pending |
| 4 | Add deterministic C11 crash-record sealing and validation. | Strict C11 warning build; canonical field encoding; tamper, invalid CPU/reason/sequence tests. | CRC is corruption detection only, not authentication or persistence. | High | Implemented; CTest pending |
| 5 | Reuse the existing AUR A/B updater, DABI64 and kernel invariant contracts. | No duplicate updater or breaking ABI change; AUR callback boundary and current tests documented. | Real durable adapters are outside host policy. | High | Verified by source inspection |
| 6 | Register C test and Reaper suite in existing build/CI. | CTest target exists; current Reaper workflow checks/runs suite on reference and VM. | Do not create a duplicate generic workflow. | High | Implemented; CI pending |
| 7 | Publish maturity map and operational runbook. | Each requested area has implementation status, evidence boundary and recovery instructions. | Keep target/unrun checks explicitly unknown. | High | Implemented |
| 8 | Run focused C compile/CTest and Reaper reference/VM checks. | Exact commands and results captured; unavailable tools labeled NOT RUN. | Host toolchain or Reaper runtime may be unavailable in this execution. | Medium | Ready |
| 9 | Review full diff, refresh task manifest and evidence ledger. | Paths, CMake, workflow, tests and docs agree; no unrelated edits or public ABI changes. | Update branch using expected-head checks. | High | Ready |
| 10 | Commit changes and open reviewable PR; inspect CI results. | PR targets `main`; include exact commit and CI status; never merge automatically. | GitHub Actions can remain queued or need external hardware. | High | Ready |

## Known / Inferred / Unknown

### Known
- DAK owns OS-specific Reaper source and integration; Reaper owns the language/compiler, Pytyliki the qualified hardware mechanisms.
- The root build uses C11 and already builds `kernel/core/invariants.c`.
- Existing `aur/` provides a native C11 A/B transaction core with explicit platform callbacks and tests. Its README says callback adapters must supply durable WAL, inactive-slot IO, slot readback and boot-control operations.
- Existing boot, telemetry, patch, DABI64, IPC and system-platform contracts are already present.
- Existing Reaper system-platform workflow runs policy tests on reference and VM engines.

### Inferred
- The new bounded C crash record can reuse the existing CRC-32 primitive without heap allocation or ABI changes.
- A focused suite can be added to the existing Reaper workflow without replacing system-platform checks.

### Unknown
- Reaper runtime pass status until the updated workflow runs.
- CTest/compiler pass status until the targeted build is executed.
- Crash-record persistence/panic-handler integration, physical boot/recovery behavior, power-loss guarantees and driver/network device coverage.
- 24–72+ hour stress results, a zero-P0/P1 state and reproducible tagged-release evidence.

## Evidence discipline

A Reaper policy result is not hardware enforcement. A passing C test proves only the crash-record helper. CRC-32 is not a signature. AUR's state machine is implemented, while durable/platform callbacks still require qualification. Do not claim production readiness or release cleanliness from this task alone.
