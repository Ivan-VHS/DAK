# ADR-0001: Integer simulation clock at 60 Hz

- Status: Accepted
- Date: 2026-12-24
- Scope: Reaper simulation and host scheduling boundary

## Context

A fighting simulation must advance in reproducible frames. Floating-point delta accumulation can make boundary decisions depend on host timing, compiler details or the sequence of render callbacks. Frame data such as startup, active, recovery, hitstun and blockstun is already expressed in whole logical frames.

## Decision

The simulation advances at exactly 60 logical ticks per second. The host measures elapsed time as integer microseconds and maintains an integer phase accumulator:

- add elapsed_microseconds × 60 to the phase;
- execute one simulation step for each complete 1,000,000 phase units;
- retain the remainder for the next host update.

Durations in gameplay data remain integer tick counts. Render cadence does not advance or mutate the combat world.

## Consequences

Positive:
- Frame boundaries are explicit and independently testable.
- A host can process zero, one or several simulation ticks without changing their logical order.
- Replays refer to integer tick numbers rather than wall-clock timestamps.

Cost:
- The host must handle catch-up and maximum-step policy explicitly.
- Long-running sessions must use a sufficiently wide integer accumulator.
- Presentation interpolation, where needed, stays outside the simulation contract.

## Implementation status

The Reaper clock module is added at 02-Current-Source/v0.4.0/reaper/source/potreby_time.rpr. Its tests are authored in test_replay.rpr. They have not been executed because the Reaper v1 reference runtime was unavailable during this update.
