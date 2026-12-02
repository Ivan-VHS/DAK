# DAK System Event Journal v1

**Status:** native C11 component implemented; kernel/host event producers are not yet connected.

## Purpose

The journal provides a deterministic, bounded record of system events for boot diagnostics, allocator faults, policy decisions and future service lifecycle evidence. It is a storage contract, not a logger that discovers events by itself.

## Contract

- Caller-owned fixed-capacity storage; no allocation, file I/O, locks, interrupts, hardware access or hidden global state.
- Every accepted record receives a monotonically increasing sequence beginning at 1.
- Monotonic ticks may remain equal but must not regress within one journal.
- Subsystem and event codes are non-zero; severity is one of INFO, WARNING, ERROR or CRITICAL.
- Message bytes are bounded printable ASCII and must be NUL-terminated.
- A full journal never overwrites earlier evidence. It increments a saturating dropped-record counter and returns \`DAK_EVENT_JOURNAL_FULL\`.
- Read operations copy one indexed record into caller-owned output.

## API

\`dak_event_journal_init\`, \`dak_event_journal_append\` and \`dak_event_journal_read\` are declared in \`foundation/event_journal.h\`. \`DAK_EVENT_JOURNAL_MAX_RECORDS\` limits capacity to 4096 records. The module is built as the independent \`dak_event_journal\` CMake target and is available through the compatibility boot-contract aggregate.

## Current boundary

The API and host contract tests are implemented. No Stage 1 boot, exception, allocator or scheduler code currently emits records into it. The journal is not persistent storage and does not claim cryptographic integrity. A future kernel producer must define interrupt-safety and per-CPU merge policy before using it from asynchronous contexts.

## Verification

\`duckos-event-journal\` tests accepted ordering, stable reads, full-capacity behavior, dropped-event accounting, timestamp regression, invalid severity, malformed messages and invalid initialization.
