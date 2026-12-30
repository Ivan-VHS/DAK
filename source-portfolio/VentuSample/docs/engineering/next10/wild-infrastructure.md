# Wild Infrastructure — VentuSample NEXT-10

**Scope:** offline audio signal evidence and metadata exchange. This is not a real-time audio host, ultrasound inspection system or structural diagnosis engine.

## Known / Inferred / Unknown
- **Known:** VentuSample processes bounded offline audio and already has signal diagnostics, source hashes, frame-window validation and evidence serialization.
- **Inferred:** a stable Reaper-facing evidence contract can expose those measurements without changing the DSP core.
- **Unknown:** any approved ultrasonic transducer format, sampling profile, sensor calibration method or structural NDT method.

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Add bounded offline acoustic evidence envelope | Existing audio evidence rules | Range/window/hash tests | Keep format compatible with current audio evidence | High | In progress |
| 2 | Connect envelope to native analysis report | Stage 1 | Identical metrics for known fixture | Do not change DSP core | High | Ready |
| 3 | Preserve provenance and analysis window | Stage 2 | Source hash and frame offsets survive round trip | Missing source metadata | High | Predicted |
| 4 | Add deterministic comparison report | Stage 3 | Same input gives same report | Floating-point formatting | Medium | Predicted |
| 5 | Add ultrasonic-capable source format discovery | Hardware/source survey | Explicitly supported format inventory | No ultrasound implementation currently proven | Low | Predicted |
| 6 | Add calibration metadata if a sensor format is selected | Stage 5 | Invalid calibration is rejected | Calibration authority unknown | Low | Predicted |
| 7 | Add Pytyliki bounded signal preprocessing bridge | Stages 5–6 | Numeric parity vectors | Native port needs measured parity | Low | Predicted |
| 8 | Add Reaper job orchestration | Stable contract | Offline job state tests | Preserve no-network, no-callback rules | Medium | Predicted |
| 9 | Add acoustic fixture corpus | Supported format | Golden file and metadata checks | Licensing/provenance of recordings | Medium | Predicted |
| 10 | Evaluate any structural NDT method independently | Validated hardware and method | External engineering validation | Not part of the current backend contract | Low | Predicted |

The offline evidence contract and regression fixtures are implemented on this branch. No ultrasonic scanning or structural assessment is claimed.
