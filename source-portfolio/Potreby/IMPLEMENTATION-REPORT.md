# Potreby — implementation report for the 456-point audit

Repository: `Ivan-VHS/Potreby`  
Inspected base: `a854edf8d08a9a5e1a73fb7b327e81b9b001b05af829ccbe3eeda05d9ce594a1`  
Target: active native source under `02-Current-Source/v0.4.0/`

## Implemented in this patch set

| Area | Code change | Related audit themes |
|---|---|---|
| Host cadence | Replace approximate 16 ms sleep with a monotonic 60 Hz frame deadline. | Fixed frame clock, drift control, frame fidelity |
| Render purity | Move shake, hit-flash and particle integration out of `drawFight()` into elapsed-time update. | Rendering/gameplay separation, replay determinism, reduced frame-rate dependence |
| Clock tests | Compare 60 host updates with 60 fixed ticks and compare alternative frame partitions; compare combat states and event streams. | Determinism and regression gates |
| Match replay | Add `POTREBY_REPLAY_V1` read/write format containing version, fighter indices, arena, seed, both plans, tick count, final fingerprint and winner. | Seeded replay, replay export/import and integrity checks |
| State fingerprint | Add 64-bit FNV-1a state fingerprint over combat state, RNG state, timing counters, plans and retained event history; bind it to replay metadata. | Deterministic replay comparison |
| Replay verification | Add headless `--verify-replay <file.rply>` command that re-simulates recorded ticks and checks winner/fingerprint. | Replay verification and regression testing |
| CI | Add dedicated Linux CI workflow for native configure/build, CTest, data validation and the existing repository audit script. | CI quality gates, deterministic simulation checks |

The replay fingerprint is a reproducibility/integrity check, not a cryptographic signature. The format is tied to game version and roster/arena index definitions; no silent compatibility migration is attempted.

## Not implemented or not verified

- The remaining points in the 456-item specification are not all implemented. This is a focused first slice, not a completed 456/456 audit.
- The existing `ProceduralCombat` 8-cell × 15-procedure × 60 Hz engine was already present and is reused, not duplicated.
- The Reaper reference runtime and DAK host integration were not available for end-to-end validation.
- Visual art completeness, sprite animation, frame-data overlays, visual regression screenshots and human balance/playtests remain open.
- Audio production code was not added to Potreby; its existing `allow_audio_production_modules: false` policy remains intact.
- No actual physical-hardware frame-time/CPU/GPU test was run.
- Full native CMake/CTest was not run against a complete checkout in this session. Serializer/parser tests were compiled and executed against a minimal `ProceduralCombat` interface stub, which validates the standalone format logic only; it does not prove that the complete patch compiles against the real project source.

## Remote status

A dedicated branch was attempted from the inspected base commit, but GitHub returned HTTP 403 API rate-limit responses on branch creation. Therefore no remote branch, commit or pull request was created. The package contains ordered patches and an apply script that refuses a mismatched or dirty checkout.
