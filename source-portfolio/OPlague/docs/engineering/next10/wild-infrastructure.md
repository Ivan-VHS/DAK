# Wild Infrastructure — OPlague NEXT-10

**Scope:** import and classify read-only sensor evidence with provenance. This does not certify structures or alter host devices.

## Known / Inferred / Unknown
- **Known:** OPlague is a read-only device/package evidence workbench; existing reports preserve source mode, hashes and bounded records.
- **Inferred:** sensor observations can be imported as another evidence family with the same quarantine and provenance discipline.
- **Unknown:** approved sensor vendors, calibration authority, units catalog and trusted signing roots.

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Define read-only observation envelope and disposition rules | Existing snapshot policies | Positive/negative/stale/anomaly vectors | Untrusted input; strict shape and bounds | High | In progress |
| 2 | Add schema for observation snapshots | Stage 1 | Schema fixtures | Schema/RPR drift | High | Ready |
| 3 | Bind provenance hashes to source inventory | Stage 2 | Source revision tests | Hash does not prove calibration | High | Predicted |
| 4 | Add calibration certificate metadata | Sensor source definition | Unknown/failed calibration quarantined | Trust roots unknown | Medium | Predicted |
| 5 | Add append-only evidence history | Existing evidence case format | Stable ordered case export | Retention/privacy impact | Medium | Predicted |
| 6 | Add comparison/delta reports | Stage 5 | Deterministic before/after diff | Avoid interpreting deltas as diagnosis | Medium | Predicted |
| 7 | Add Reaper orchestration report adapter | Reaper event contract | Versioned report parity | Contract version mismatch | Medium | Predicted |
| 8 | Add source-specific read-only providers | Pytyliki ABI | Provider fixtures and permissions | No hardware provider selected | Low | Predicted |
| 9 | Security review imported sensor metadata | Stable formats | Hostile/malformed input suite | Parser resource exhaustion | Medium | Predicted |
| 10 | Field qualification and operator guidance | Trusted sensors | Documented field test evidence | Physical tests unavailable here | Low | Predicted |

The read-only policy and regression fixtures are implemented on this feature branch; no hardware scan has been performed.
