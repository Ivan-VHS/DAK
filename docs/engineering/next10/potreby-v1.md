# Potreby — delivery status and next gates

**Scope:** DAK-owned module at `projects/potreby/`; playable roster: Ivan and Mora only; application policy: Reaper; deterministic native mechanism: C17.

| Workstream | Implemented evidence | Status |
|---|---|---|
| Repository ownership | DAK host game engine and language profile reviewed; module moved to canonical projects path | Complete |
| Combat foundation | 60 Hz integer-step combat, bounded input buffer, hit/hurt/push boxes, states and round rules | Implemented; CI qualification pending |
| Determinism | Seeded PCG32, seed/RNG in digest, monotonic host-step counter | Implemented |
| Presentation timing | Previous/current snapshot coordinates and Q16.16 interpolation helper | Implemented; live host integration pending |
| Replay | Caller-owned recording, ordered input events, versioned .rpl, CRC32, digest-checked playback | Implemented; host recording hook must call the documented API |
| Reaper | Input/move and replay event policy plus reference/VM conformance workflow | Implemented; CI pending |
| Asset pipeline | Strict sprite manifest and visual grid contract for Ivan/Mora | Contract implemented; source art and atlas missing |
| Duck package contract | Strict app manifest, .pak + SHA-256 build target, install metadata | Package implemented; actual shell registrar/updater missing |
| Playable host | Existing render snapshot bridge | Window, controller host, audio and lifecycle integration pending |
| Release qualification | CTest, schema/policy tests and package build in workflow | Remote CI, 500-round soak, p99 and target hardware gates pending |

## Verified boundaries

- No third fighter is selectable.
- Replay storage is caller-owned; replay recording/serialization does not allocate in the frame loop.
- Every accepted input sample must be recorded in order; every host step including hitstop must be recorded.
- CRC32 detects accidental corruption; it is not a digital signature. The state digest is not anti-cheat evidence.
- Sprite assets remain explicitly `awaiting_source_art`.
- The Duck manifest is a host integration contract. No unavailable shell API is represented as implemented.
- `.fmod` and `.fpal` associations remain disabled until safe import/validation exists.

## Release gates

1. Supply approved art and animation data; implement atlas generation, palette LUTs, and visual regression.
2. Implement the Duck shell registrar and interactive window host, then wire real lifecycle, controller, rendering, audio, and package rollback services.
3. Add jump/gravity, throw/parry and rollback netplay only from reviewed gameplay contracts.
4. Run 500 seeded soak matches, native allocation instrumentation, p99 frametime and host-change tests on target hardware.
5. Review and tune provisional frame data with actual matchup evidence.
