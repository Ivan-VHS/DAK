# NEXT-10: DAK Game Engine Next-Level Subsystems v1

**State:** cross-repository contract and ownership map submitted on `feature/dak-game-engine-runtime-v1`.

| Stage | Outcome / dependency | Acceptance gate | Risk | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Canonical subsystem manifest | JSON Schema positive/negative tests | stale mirrored manifest | High | Implemented |
| 2 | Ownership/maturity map | all 12 areas have owner, evidence and next gate | overclaiming roadmap status | High | Implemented |
| 3 | Pytyliki physics broad phase | C11 tests and sanitizers | numeric edge cases | Medium | Submitted; CI pending |
| 4 | Ventu offline spatial mixer | C++20 numerical and boundary tests | deterministic output / saturation | Medium | Submitted; CI pending |
| 5 | OPL manifest audit | compile/run + negative safety test | OPL runtime path semantics | Medium | Submitted; CI pending |
| 6 | ECS component registry/archetypes | migration/query lifetime tests | ABI and component ownership | Medium | Predicted |
| 7 | Scene graph/camera | transform propagation and cycle tests | hierarchy mutation atomicity | Medium | Predicted |
| 8 | Physics narrow phase and solver | fixed-point reference vectors | solver determinism | Low | Predicted |
| 9 | Assets/render graph/animation | handle lifetime and graph validation | Vulkan/provider availability | Low | Predicted |
| 10 | Replay/network/script/editor qualification | rollback, sandbox and Mora tests | external backend dependencies | Low | Predicted |

## Known / Inferred / Unknown

- **Known:** DAK v1 owns a bounded 2D world core; Pytyliki offers C11 leaf modules; VentuSample is an offline audio application; OPL is read-only.
- **Inferred:** the next safest expansion is to keep physics, audio and resource providers modular and connect them with versioned DAK contracts.
- **Unknown:** Vulkan availability, physical controller providers, real-time audio device interfaces and target hardware qualification remain unverified.
