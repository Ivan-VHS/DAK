# Next 10 — Kernel application sessions v1

**Workstream:** kernel-core-runtime  
**Baseline:** DAK `main`, 2026-12-11  
**Execution rule:** implement only stages whose dependencies and evidence are available; preserve explicit unknowns.

| Stage | Outcome | Dependency | Evidence | Risk | Confidence | Status |
|---|---|---|---|---|---|---|
| 1. Bounded session control plane | Fixed-capacity session/app tables, generation handles, owner/supervisor checks, foreground/background, suspend/resume, stop/exit/crash/restart and lossless lifecycle events | Existing kernel/core C11 library conventions | `app_session.c/.h`, C11 host tests with `-Werror`, ASan and UBSan | Incorrect transitions or partial event publication | High | **DONE** |
| 2. Process-manager adapter | Attach and detach real kernel process objects using process-manager-issued `(id,generation)` principals | Stage 1; native process table and stable process lifecycle API | Native adapter tests for create, attach, exit, reap and stale process generation | The current Stage 1 path has no qualified ring-3 process manager | High | BLOCKED |
| 3. Capability enforcement | Bind session owner, process attach, focus control, suspend and restart authority to real process-owned DABI64 capabilities | Stages 1–2; process handle table and capability ledger callsites | Deny/allow tests proving rights, epochs, revocation and cross-session isolation | Identity-only authorization is not a replacement for capability enforcement | High | BLOCKED |
| 4. DABI64 session ABI | Publish versioned session/app handles and fixed-width request records to user mode | Stages 2–3; syscall entry and safe user-copy | ABI layout assertions, malformed-frame and user-range tests | Existing DABI64 process code validates frames but does not enforce the syscall path | High | BLOCKED |
| 5. Real application launch | Load admitted executable, create isolated address space/stack, enter Ring 3, associate the process with an app instance | Stages 2–4; ELF loader, VM permissions, user return path | Boot-emulator launches a signed test image and obtains a process exit record | No native launch provider is qualified yet | High | BLOCKED |
| 6. Session event consumer and IPC | Deliver ordered lifecycle events to a supervised desktop/session service over generation-bound IPC | Stages 2–4; IPC endpoint revocation and service supervisor | Saturation, restart, stale-endpoint and event-ack integration tests | Event consumer failure can apply backpressure to lifecycle state changes | Medium | BLOCKED |
| 7. Scheduler and foreground policy | Connect focus, suspension, resume and resource budgets to actual scheduler decisions without treating foreground as an authority grant | Stages 2–6; preemptive scheduler, timer and per-process budget API | SMP/emulator test with two processes and measured state transitions | Cooperative policy must not be mistaken for CPU preemption | Medium | BLOCKED |
| 8. Durable session recovery | Persist only approved restart/session metadata and recover using a new kernel epoch and fresh process identities | Stages 2–7; VFS, storage transactions, integrity provider | Power-cut/reboot recovery tests and stale-handle rejection | No durable storage provider is currently qualified | Low | BLOCKED |
| 9. Service supervision | Bind application sessions to dependency readiness, health checks, bounded restart budgets and shutdown ordering | Stages 2–8; service supervisor and dependency graph | Crash-loop, dependency-cycle, shutdown timeout and restart-budget tests | Session restart and service restart must not become competing authorities | Medium | BLOCKED |
| 10. Full desktop session acceptance | Launch Mora and multiple native apps from a user session with keyboard/pointer, windows, IPC, suspend/resume, crash recovery and clean logout | All previous stages; compositor, input, display and device broker | Reproducible QEMU/hardware acceptance scenario with logs and evidence artifacts | Major integration risk across still-missing kernel services | High | BLOCKED |

## Knowledge register

- **Known:** DAK has host-testable C11 capability ledger, boot journal, app-sector validator and bounded desktop IPC primitives. Its current Stage 1 boot path is not a complete process kernel.
- **Inferred:** The new bounded manager can be the lifecycle authority for a future process supervisor without owning scheduling, loader or compositor behavior.
- **Unknown:** Actual user-mode launch, process isolation, DABI64 syscall enforcement, scheduler preemption, service supervision, durable recovery and Mora integration remain unverified until their native providers and emulator evidence exist.

## Refresh rule

Advance a blocked stage only when its dependency is merged and the corresponding native evidence exists. Do not promote a policy-only Reaper test or host contract test into a claim that DAK has a working user desktop session.
