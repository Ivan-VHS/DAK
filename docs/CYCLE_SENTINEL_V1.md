# DAK Cycle Sentinel v1

**Status:** experimental kernel reliability contract  
**Policy owner:** Reaper, in `kernel/cycle_sentinel.rpr`  
**Native owner:** DAK, in `kernel/core/cycle_sentinel.c` and `.h`  
**Current integration:** early x86_64 boot path; passive event capture only

## Purpose

Cycle Sentinel translates the repeating-cycle and ancient-sentinel motif into a practical kernel reliability mechanism. It keeps a small evidence window, validates event order and logical time, scores explicit kernel-originated integrity and reliability events, and reports an advisory state.

It is not an autonomous control authority. A recommendation does not stop a process, revoke a capability, disable a device, write firmware, alter a boot record, or trigger a recovery. Any later containment operation must use the existing DAK capability ledger, a narrowly scoped request, operator review, and its own rollback/audit path.

## Event contract

Each event is represented as:

`[sequence, logical_tick, subject_id, event_code, impact_permille]`

The C API stores sequence, logical tick and subject identifiers as unsigned 64-bit values. Impact is bounded to 0–1000 permille. The Reaper policy contract uses the safe-integer range supported by the current language runtime; this is not a narrowing of the C kernel record format.

| Event | C code | Weight | Validation |
|---|---:|---:|---|
| `boot` | 1 | 0 | Impact must be zero |
| `observation` | 2 | 0 | Impact must be zero |
| `access-denied` | 3 | 250 | Non-zero subject and impact |
| `replay-detected` | 4 | 1250 | Non-zero subject and impact |
| `integrity-failure` | 5 | 2500 | Non-zero subject and impact |
| `resource-pressure` | 6 | 750 | Non-zero subject and impact |
| `recovery-verified` | 7 | 0 | Impact must be zero; evidence is retained |

Risk points for one event are `weight × impact_permille / 1000`. The score is calculated over the latest 64 events.

| Score | State | Recommendation |
|---:|---|---|
| 0–1999 | Watching | Continue observation |
| 2000–4999 | Review required | Operator review |
| 5000+ | Containment recommended | Human-reviewed containment |

Thresholds only select advisory output. They do not confer capability or directly change system state.

## Bounded journal and lifecycle

- The native journal uses a fixed 64-record ring and does not allocate memory.
- Event sequence values are strictly increasing; logical ticks may stay equal or advance but cannot move backward.
- Invalid event codes, invalid impact, zero subject identifiers for incident events, corrupted state and reversed time are rejected.
- Once the ring is full, the oldest volatile record is overwritten by the next event. Persistent archival is not yet implemented.
- The Reaper policy can permit an explicit export request when the caller has export authority. It does not write storage or stop the volatile C ring from overwriting the oldest record. A durable archive service must be implemented separately.
- The initial Stage-1 boot path records a boot event and a failed Limine/initramfs integrity event when those checks fail. In this stage the logical tick is a monotonic event ordinal, not a hardware clock reading. No general sensor fabric or SMP synchronization is connected yet.

## Files and verification

- `kernel/cycle_sentinel.rpr` — pure Reaper validation, score and recommendation functions.
- `kernel/system.rpr` — system-level contract export.
- `kernel/core/cycle_sentinel.c` / `.h` — C11 fixed-window native mechanism.
- `native/kernel/src/kernel.c` and `native/kernel/Makefile` — Stage-1 boot integration.
- `tests/cycle_sentinel_tests.rpr` — Reaper contract fixtures.
- `tests/test_cycle_sentinel.c` — native regression tests.

The host C contract test is intended to run through CMake/CTest. The Reaper workflow checks and executes its fixture with both reference and VM engines. Neither test is evidence of a successful QEMU boot or SMP safety.
