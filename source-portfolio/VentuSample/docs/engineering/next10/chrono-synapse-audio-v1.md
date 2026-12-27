# NEXT-10 — CHRONO-SYNAPSE audio integration

| # | Stage / outcome | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect current RT boundary | SPSC/telemetry source and documentation reviewed | None identified | High | Verified |
| 2 | Define ownership split | Audio accepts prepared graph only; DAK owns sensors/haptics | Cross-repo contract drift | High | Verified |
| 3 | Define RT-safe handoff | Preallocated buffers, fixed queue, lock-free atomics | Atomic not lock-free on target | High | Added, unverified |
| 4 | Define sonification profile | Bounded gain, duration and output policy | Avoid psychological/diagnostic interpretation | Medium | Specified |
| 5 | Add offline worker profile | Deterministic fixture and exact expected PCM | Current engine architecture may require new worker API | Low | Planned |
| 6 | Implement prepared graph input | Versioned graph descriptor and validation | Ownership/lifetime hazards | Low | Planned |
| 7 | Add output tests | Queue full/empty, underrun, invalid graph and clipping | Host/device variance | Medium | Planned |
| 8 | Add DAK haptic contract | Consent, lifecycle, accessibility and bounded pulse | API support differs by platform | Low | Planned |
| 9 | Measure target behavior | Offline determinism; real-time metrics explicitly bounded | Percentiles are not WCET proof | Low | Planned |
| 10 | Release gate | Reproducible artifacts and documented limitations | No live engine currently exists | Low | Planned |

## Known / Inferred / Unknown

- Known: the SPSC queue is fixed-capacity and avoids allocation, locking and I/O; no live RT engine is shipped.
- Inferred: a prepared control graph can be sonified offline before attempting a live callback.
- Unknown: actual callback host, device API, pulse profile, haptic API and target timing.
