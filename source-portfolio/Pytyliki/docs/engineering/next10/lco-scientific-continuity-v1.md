# LCO Measurement Backend — Pytyliki NEXT-10

**Scope:** bounded native measurement frames, clocks, unit checks, buffer contracts and deterministic numeric kernels. No medical policy, cryostat control, sensor writes or live-hardware claim.

## Known / Inferred / Unknown
- **Known:** Pytyliki has an LCO environmental telemetry proposal and bounded native numeric mechanisms; a read-only observation-frame schema now defines clock uncertainty, UCUM units, buffer ownership and resource limits.
- **Inferred:** the frame can become a stable envelope for pure calibration, normalization and quality functions before a hardware-specific adapter is selected.
- **Unknown:** selected sensor vendors/protocols, target ABI, traceable calibration certificates, sampling rates, hardware-in-the-loop access and complete CMake/CTest integration.

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Bind LCO telemetry profile to native frame schema | LCO proposal and schema | One native adapter envelope; DAK observation remains canonical payload | Contract duplication; keep transport and domain records separate | High | In progress |
| 2 | Implement bounded parsing and frame-size validation | Schema and native buffer utilities | Invalid lengths, counts, NaN/infinity and overflow rejected | Hostile input; cap every dimension | High | Ready |
| 3 | Add clock-domain normalization and uncertainty | Clock metadata | UTC/monotonic/device fixtures with drift and late-arrival tests | Device clock unknown; preserve unsynchronized state | Medium | Predicted |
| 4 | Add UCUM unit/dimension validation | Unit registry | Compatible conversions pass; ambiguous units fail | Registry scope; start with explicit subset | Medium | Predicted |
| 5 | Add calibration/freshness/quality classification | Instrument descriptors and methods | Missing, expired, stale, saturated and invalid remain distinct | Vendor metadata mistaken for calibration | Medium | Predicted |
| 6 | Add deterministic aggregation and uncertainty propagation | Stages 2–5 | Golden vectors, checked arithmetic and stable ordering | Unsupported uncertainty; reject unimplemented operations | Medium | Predicted |
| 7 | Add buffer ownership/lifetime and deadline tests | Native frame ABI | No use-after-release, alias violation, overrun or deadline breach | ABI uncertainty; keep immutable caller-owned buffers | High | Predicted |
| 8 | Add DAK/Reaper serialization adapters | Stable observation mapping | Round-trip IDs, units, timestamps, quality and hashes | Schema drift; pin versions | Medium | Predicted |
| 9 | Qualify one read-only hardware provider | Approved device/target access | Reference-instrument comparison and hardware-in-loop evidence | Hardware unavailable; mark fixture path simulated | Low | Predicted |
| 10 | Retire bootstrap path only after parity | Cross-target tests | C11/native parity report and compatibility sign-off | Premature retirement; retain C11 until proven | Low | Predicted |

Branch status: frame schema and docs added; JSON syntax parsed. No new adapter, sensor accuracy or hardware test is claimed.
