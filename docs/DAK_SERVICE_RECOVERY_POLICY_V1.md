# DAK Service Recovery Policy v1

**Status:** implemented as a deterministic Reaper policy contract and a host-testable C11 policy core. Native service-manager scheduling, timers, durable state and process supervision remain separate integration work.

## Purpose

A desktop operating system must recover from ordinary service failures without turning repeated crashes into an unbounded CPU, I/O or launch loop. This slice adds a shared restart governor for DAK services and application supervisors:

- capped exponential backoff, with a bounded retry budget;
- a fixed-duration failure window and threshold-based quarantine;
- explicit operator approval to clear quarantine;
- reset of counters only after a caller-defined healthy-service check;
- monotonic-time validation and fail-closed handling of malformed policy state.

## Ownership and execution boundary

- policy/specs/services/supervisor.rpr is the canonical Reaper policy model.
- foundation/service_recovery.c and foundation/service_recovery.h provide a bounded C11 counterpart for native integration.
- tests/reaper/service_recovery_policy_tests.rpr checks the policy on the Reaper reference runtime and VM in CI.
- tests/test_service_recovery.c checks the native C API through CTest.

The C library is host-testable policy code. It does not create or terminate processes, own timers, persist state, launch applications, or enforce kernel capabilities. The service manager must call it from its own bounded lifecycle path and independently enforce caller identity, capabilities, quotas and persistence rules. A passing Reaper test is not proof of native supervisor integration.

## Policy record

The v1 record contains retry count/limit, failure count/limit, the start and last-failure timestamps of a fixed-duration window, the window duration, base and maximum backoff, and the quarantine flag.

Limits are fixed by the implementation: at most eight retries and eight failures per window, a fixed-duration failure window no longer than one hour, base backoff no longer than 30 seconds, and maximum backoff no longer than five minutes.

A retry number of one uses the base delay; each following retry doubles the delay until the configured cap. A non-quarantined window resets after it expires. Reaching the failure threshold quarantines the service; quarantine does not expire on its own.

## Verification

Run:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

Run the Reaper policy with both engines:

~~~sh
PYTHONPATH=projects/reaper python -m reaper --check policy/specs/services/supervisor.rpr
PYTHONPATH=projects/reaper python -m reaper tests/reaper/service_recovery_policy_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm tests/reaper/service_recovery_policy_tests.rpr
~~~

## Remaining production gates

1. Integrate the C API into the DAK-owned service supervisor and application lifecycle broker.
2. Supply a trusted monotonic clock and durable, crash-safe recovery state.
3. Connect scheduler/timer delivery, process generations and capability revocation.
4. Add fault-injection and reboot-recovery tests, then qualify the exact booted user-session target.

Until those gates pass, this is a tested policy/native library increment, not a complete process supervisor or a claim that DAK is a Windows replacement.
