# Wild Infrastructure — Pytyliki NEXT-10

**Scope:** deterministic, bounded sensor-value calibration and quality classification. No sensor discovery, MMIO, DMA, robotics actuation or live hardware claim.

## Known / Inferred / Unknown
- **Known:** Pytyliki owns bounded native mechanisms; its existing Reaper robotics contracts use integer Q15 values and explicitly avoid physical hardware access.
- **Inferred:** sensor calibration and freshness checks can be implemented as pure bounded functions first.
- **Unknown:** actual sensor protocols, calibration certificates, units, sampling rates and target-specific adapter ABI.

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Add bounded Q15 sensor calibration and state classification | Existing robotics numeric conventions | Positive, invalid and boundary vectors | Arithmetic semantics; keep input bounds explicit | High | In progress |
| 2 | Add deterministic trailing filter | Stage 1 | Window and malformed-vector tests | Overflow; restrict count and values | High | Ready |
| 3 | Pin canonical measurement envelope | OPlague / Reaper contracts | JSON/RPR contract parity | Units and timestamp origin need agreement | Medium | Predicted |
| 4 | Add device-neutral sensor adapter ABI | Stage 3 | ABI conformance build | No real target selected | Low | Predicted |
| 5 | Add sensor source provenance mapping | Stage 3 | Source identity validated | Vendor identities unknown | Medium | Predicted |
| 6 | Add sensor fault taxonomy | Stages 1–5 | Fault-injection vectors | Hardware-specific semantics | Medium | Predicted |
| 7 | Add bounded batch ingestion | Stable ABI | Maximum buffer tests | Memory budget unknown | Medium | Predicted |
| 8 | Add host simulator fixtures | Stage 7 | Deterministic replay | Simulator may not match field hardware | Medium | Predicted |
| 9 | Qualify target-specific readers | Hardware selection | Hardware-in-the-loop evidence | Physical hardware unavailable here | Low | Predicted |
| 10 | Retire bootstrap/compatibility path only after parity | Stage 9 | Cross-target parity report | Migration risk; preserve old ABI | Low | Predicted |

The pure RPR sensor primitives and fixtures are implemented on the feature branch; CI execution is pending.
