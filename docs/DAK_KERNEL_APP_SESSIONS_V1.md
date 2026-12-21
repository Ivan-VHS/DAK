# DAK Kernel Application Sessions v1

**Status:** implemented bounded kernel control-plane core; process execution integration pending.  
**Native contract:** C11, `kernel/core/app_session.c` and `app_session.h`.  
**Policy mirror:** Reaper, `dak/kernel/app_sessions.rpr`.

## Scope

This subsystem gives the kernel one authoritative, generation-safe owner for application membership and lifecycle inside a user session. It is a control-plane primitive: the process supervisor attaches a process only after its process object has been created and admitted. The session manager does not pretend to be an ELF loader, address-space manager, CPU scheduler, compositor or user-mode launcher.

## Bounded resources

- Up to 16 live session slots.
- Up to 64 application-instance records.
- A 64-record ordered event queue. Events are never overwritten; when the queue is full, a state-changing operation returns `event-queue-full` before changing state. The supervisor/desktop event consumer must acknowledge records in sequence order.
- At most 8 restart attempts per application instance, selected at attach time.
- No heap allocation, filesystem access, device I/O or implicit background worker.

The manager stores fixed-width IDs and generations. A session handle and application handle each bind a slot to both a generation and a boot epoch. Slot reuse, application restart and kernel epoch change invalidate stale handles.

## Identity and authority

A principal is `(id, generation)`, not a PID or process name. The configured kernel authority is the only principal allowed to attach a process, confirm that startup succeeded, finish a process, or request a restart. A session owner may inspect its session, choose foreground/background, suspend/resume, request application stop and close the session. Kernel authority may perform the same owner-scoped operations.

The app attach API requires an already existing process principal. The process supervisor remains responsible for creating the process and enforcing capabilities; this manager tracks the binding and lifecycle after admission. Old process identities are rejected while their application records remain retained. The syscall adapter must derive the session owner from the authenticated current process, never from an unchecked user-supplied owner field.

## Lifecycle

Session: `ACTIVE -> CLOSING -> CLOSED`. Closing is graceful: all nonterminal application instances are moved to `STOPPING`, then the supervisor reports each process's terminal outcome. The session becomes `CLOSED` only when its active-process count reaches zero.

Application instance: `STARTING -> BACKGROUND/RUNNING -> SUSPENDED/BACKGROUND/RUNNING -> STOPPING -> EXITED/CRASHED/FAILED`. A crash or failure is terminal for that instance. Restart creates a new process principal, increments the application generation and the internal record generation, resets the exit status and returns to `STARTING`; the old handle becomes stale. Restart limits are explicit and bounded.

The session has at most one foreground application. Focusing a second app backgrounds the previous foreground app in the same committed operation. A suspended or stopping app cannot be focused. The session owner does not directly assert process creation or process exit; those facts arrive from the kernel supervisor.

## Event delivery and ordering

Every committed lifecycle change appends a monotonically sequenced event with a monotonic timestamp, session/app/process identities, state and exit code. Event queue capacity is reserved before any multi-record transition. For example, focus-switch reserves both the old-app background event and the new-app focus event. If the queue cannot hold the whole transition, no state is changed. Consumers use `event_peek` and acknowledge only the oldest expected sequence with `event_ack`.

The optional platform IRQ-save/restore hooks must be supplied together. Kernel adapters must mask interrupt re-entry that could acquire the same lock; NMI callers are forbidden. SMP callers use the internal atomic lock. No callbacks are invoked while the lock is held.

## Build and regression coverage

The library is exposed as `dak_app_session` and its contract tests as `dak_app_session_tests` (`dak-kernel-app-sessions` in CTest). Tests cover owner authority, lifecycle transitions, foreground switching, suspension/resumption, graceful session close, crash/restart generation invalidation, restart budgets, duplicate process identities, stale session handles, monotonic timestamps and transactional event backpressure.

## Integration boundary — not yet claimed complete

This commit does **not** wire the manager into the current freestanding Stage 1 boot image, the legacy cooperative `kernel/src/process.c`, a ring-3 syscall path or the Reaper DABI64 process dispatcher. In particular, current DAK architecture documentation still marks user-mode process isolation, real process launch/ELF mapping, preemptive scheduling, syscall enforcement, service supervision, IPC event consumption and the kernel compositor as missing or partial. A complete desktop session is reached only after those providers call this contract and demonstrate an emulator/hardware run.

Next integration steps are recorded in `docs/engineering/next10/kernel-app-sessions-v1.md`.
