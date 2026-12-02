# DAK Gaming System Architecture v1

**Status:** normative design and Reaper reference-policy integration; native enforcement is pending.  
**Scope:** game-session lifecycle, scheduling intent, frame-budget accounting, notification quieting, reversible profile admission and performance evidence.

## 1. System objective

DAK treats gaming as a system-level workload, not as a cosmetic desktop toggle. The operating system must coordinate the path from trusted game-process identity through task admission, CPU placement, memory pressure, storage and network work, input handling, graphics presentation and power/thermal safety.

The objective is predictable end-to-end behavior under sustained load: bounded scheduling interference, stable frame-time distribution, measurable input-to-display latency, and reversible system changes. Average FPS alone is not an adequate acceptance metric.

This document does not claim zero latency, exclusive ownership of all CPU time by a game, or a completed gaming kernel. Safety-critical kernel work and input/presentation work remain serviceable while optional background work is controlled.

## 2. Architectural ownership

| Boundary | Canonical owner | Responsibility | Current evidence boundary |
|---|---|---|---|
| Gaming policy and session decisions | Reaper | Validate session descriptors, classify work, choose policy admission, calculate target frame budgets and decide notification/profile actions | Reference-policy execution only |
| Privileged scheduling and device mechanisms | Pytyliki | Native context switching, per-CPU state, timers, interrupts, affinity, device queues and enforcement | Not yet delivered as a complete kernel runtime |
| Versioned ABI and records | DAK contracts | Session/task descriptors, trusted process identity, capability grants, measurement envelopes and snapshot metadata | Existing contracts are partial; this increment adds a Reaper policy record |
| Hardware observation | Pytyliki / approved providers | CPU topology, clocks, thermal headroom, memory pressure, GPU and display state, storage/network counters | Provider-dependent; unknown remains unknown |
| Desktop and game discovery | Reaper policy + Mora/user-space adapters | Explicit user session, game catalogue, profile UI, quiet notifications and launch intent | Host surfaces and detection policy are not kernel enforcement |
| Independent validation | DAK CI and evidence | Reaper tree-walk/VM conformance, native build/boot checks and repeatable frame-time/input experiments | Contract CI can verify policy; physical-device evidence remains separate |

Reaper must never perform MMIO, DMA, interrupt programming, page-table changes, driver loading or a context switch. It describes an admissible decision. Pytyliki owns the native mechanism and must independently validate caller identity, capability, resource bounds and ABI version.

## 3. Session state and identity

The Reaper session descriptor is:

`[session_id, profile_id, owner_pid, foreground_pid, process_ids, generation, state, snapshot_valid]`

The idle descriptor is explicit and empty. A non-idle descriptor carries a bounded process set (1–128 unique positive process IDs), non-empty bounded identifiers, a positive generation, and both owner and foreground process identities. Active, background and restoring states require a valid pre-change snapshot.

**Trust rule:** the process set must be supplied by a trusted native process manager using authenticated process ancestry and foreground-window ownership. A catalogue basename match, executable path, command line, app-provided PID or Reaper request is not sufficient authority to claim that a process belongs to the game.

## 4. Task arbitration

The task descriptor is:

`[task_id, pid, priority, deadline_us, state, work_class]`

The work classes have explicit policy precedence:

1. `kernel-critical` — interrupts, fault handling and kernel safety work; never suppressed by a gaming session.
2. `input-render` — input dispatch and compositor/presentation work.
3. `game` — only tasks whose process identity is inside the trusted active session.
4. `interactive` — remaining user interaction and session coordination.
5. `background` — optional background tasks, deferred during active/background game sessions.
6. `maintenance` — optional maintenance, deferred during active/background game sessions.

Within one class, higher declared priority wins; equal priority is resolved by the earlier non-zero deadline. A zero deadline means no deadline and sorts last. Remaining ties preserve input order. When the game loses foreground focus, its tasks are demoted below interactive work. Unknown or unowned game tasks are denied rather than guessed.

These are deterministic policy decisions only. They do not preempt a CPU or guarantee a latency bound until a native scheduler consumes the contract.

## 5. Frame-time and display budget

For a selected display refresh rate (r), the integer target budget is:

`budget_us = floor(1,000,000 / r)`

The policy accepts refresh rates from 30 through 1,000 Hz and compares a measured frame duration with that budget. It reports `within-budget` or `over-budget`; it does not claim the compositor presented the frame on time, account for VRR scanout, or measure input-to-photon latency.

Production evidence must record the active display mode, refresh/VRR state, provider identity, monotonic timestamps and validity. Report frame-time distributions (including p50, p95, p99 and 1%/0.1% low where sample size permits), missed-present events and input-to-display latency. Compare equal hardware, driver, game build, scene and power/thermal conditions.

## 6. Quiet mode, consent and rollback

During a foreground game session, ordinary notifications are deferred. Authenticated system-critical notifications remain deliverable; a user-space sender cannot self-assign system priority.

A system-changing game profile requires a valid request, a pre-change snapshot and explicit user consent. The Reaper decision authorizes only a reversible policy request. A native provider must still enforce capabilities, preserve a durable rollback record, validate safety bounds and report the applied result. No profile may disable security, anti-cheat, thermal protection, device fault handling or required kernel work.

Game exit follows a restoring phase. The session is not considered idle until the native provider confirms restoration and resource release. A failed or unknown restoration remains visible and must not be silently reported as success.

## 7. Existing 66-rule catalogue

The canonical GPR-01…GPR-66 catalogue remains the source for six domains: detection, CPU, memory, graphics, I/O and power/reliability. This increment does not duplicate or renumber those rules. The Reaper session policy connects their intent to task admission and session state; provider readiness remains evidence-driven, and absent sensors stay unavailable.

## 8. Repository integration map

- `duckos/gaming/session.rpr` — new Reaper reference contract for session validation, trusted-process membership, task admission/selection, frame budgets, notification quieting, reversible profile gates and lifecycle transitions.
- `system_platform_tests.rpr` — conformance cases run by the existing Reaper system-platform workflow on the tree-walk engine and VM.
- `duckos/kernel/scheduler.rpr` — existing deterministic priority/deadline selection policy; it still does not perform context switches.
- `duckos/kernel/processor.rpr` — existing CPU topology and ISA/capacity admission policy; it does not program APIC/ACPI or migrate work.
- `duckos/kernel/deadline_admission.rpr` and `duckos/kernel/timing.rpr` — existing bounded utilization, deadline, jitter and IRQ-budget contracts.
- `catalogs/game-performance-rules.v1.json` and `duckos/gaming/game-performance-rules.v1.json` — canonical and packaged 66-rule catalogues; retain byte-for-byte parity.
- `duckos/gaming/policy.py` and `detection.py` — existing compatibility/host policy and read-only process discovery; they are not kernel scheduling or identity enforcement.
- `docs/GAMING_PERFORMANCE_INTEGRATION.md` — OPlague/Mora boundary and native bridge constraints.
- `.architecture/reaper-system-platform.v1.json` — machine-readable source/test/workflow registration.

## 9. Acceptance gates

A policy change is accepted only when:

- session, process-list and task descriptors reject malformed types, empty/oversized identifiers, duplicate identities and invalid state combinations;
- unowned game tasks are denied; kernel-critical and input/render work remain admissible;
- active sessions prefer game work over ordinary interactive/background work, while background sessions demote game work;
- ordinary notifications are quieted without suppressing authenticated system-critical events;
- system-changing profile requests require a pre-change snapshot and explicit consent;
- frame-budget arithmetic is deterministic and rejects unsupported refresh rates;
- both Reaper engines pass the same conformance suite;
- a native implementation independently verifies identity, capabilities, resource limits, rollback and ABI compatibility;
- hardware claims are supported by reproducible QEMU/device runs and measured frame-time/input evidence.

## 10. Explicitly pending native work

This Reaper increment does **not** implement a preemptive or multicore scheduler, per-CPU run queues, APIC/HPET/clockevent delivery, priority inheritance, interrupt-safe wakeups, memory working-set reservation/reclaim, storage/network QoS, USB polling, GPU scheduling/command submission, accelerated presentation, native input dispatch, VRR/ HDR control, thermal governors, process-tree tracking, native notifications or a compositor.

The current x86-64 Stage 1 boot image remains a boot/exception/early-frame-allocation milestone, not a complete desktop or gaming OS. These mechanisms must be delivered by the native Pytyliki path in separately reviewed, testable increments.

**DAK's gaming principle:** protect system correctness first, shorten and stabilize the path to the frame, and defer only work that is genuinely optional.
