# ADR-0004: Input-sequence replay with post-step checksums

- Status: Accepted as format/API contract
- Date: 2026-12-24
- Scope: Deterministic simulation diagnostics and replay interchange

## Context

A screenshot or final score cannot explain why a round diverged. Persisting complete renderer or audio state would bind a replay to a presentation implementation and enlarge the format. The combat engine already consumes compact, normalized input packets.

## Decision

A replay is a header plus an ordered sequence of per-tick input records. Each frame stores both players' input packets and a checksum of the world immediately after that tick. Playback must reject out-of-order ticks, invalid input packets and checksum mismatches.

The checksum is a small deterministic diagnostic digest, not a cryptographic authenticity mechanism. Replay files must be versioned, and the header records format version, tick rate, seed, stage and fighter identifiers.

## Consequences

Positive:
- Replays preserve player intent rather than presentation output.
- A mismatch can be localized to the first failing simulation tick.
- The format is independent of the current renderer and asset layout.

Cost:
- Every gameplay-relevant state field must be included in checksum coverage.
- Schema changes require a format/version policy.
- A compact checksum can collide; it detects many divergences but cannot prove authenticity or eliminate all false matches.
- Production persistence, indexing, UI playback and long-term compatibility are separate work.

## Implementation status

potreby_replay.rpr adds header/frame constructors, input validation, a deterministic world digest and strict one-tick playback with checksum verification. test_replay.rpr covers a reproduced step and a corrupted checksum. These Reaper tests have not been run without the reference runtime.
