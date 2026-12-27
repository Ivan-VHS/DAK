# LCO Facility Device Evidence — OPlague NEXT-10

**Scope:** read-only inventory and capability evidence for environmental/preservation-facility equipment. OPlague does not ingest measurement time-series, configure devices, install drivers or control cryogenic hardware.

## Known / Inferred / Unknown
- **Known:** OPlague is a read-only device/package evidence workbench with an LCO sensor profile; the facility snapshot records inventory, reported modalities/ranges and provenance only.
- **Inferred:** device evidence can support DAK facility readiness when joined by stable asset references, while Pytyliki/DAK own measurements.
- **Unknown:** approved vendors, calibration authority, hardware provider API, trusted signing roots and actual deployment.

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Reconcile snapshot with read-only LCO device evidence | Inventory and snapshot contracts | No telemetry series or actuation fields in snapshot | Duplicate observation system; keep readings in Pytyliki/DAK | High | In progress |
| 2 | Validate schema and inventory fixtures | Snapshot schema | Valid, invalid, oversized, duplicate and unknown-modality cases | Untrusted vendor metadata; strict shape/bounds | High | Ready |
| 3 | Add capability/range evidence mapping | Sensor descriptor | Each range carries source/evidence reference and unit | Vendor range mistaken for calibration | Medium | Predicted |
| 4 | Add firmware/package hash and signing provenance | INF/ZIP/UDRV inspection | Hash, signing and source revision preserved | Hash is not trust; separate review state | Medium | Predicted |
| 5 | Add stale inventory and contradiction diagnostics | Last-seen and provider data | Stale/unknown/missing remains explicit | False readiness; fail closed to unknown | Medium | Predicted |
| 6 | Export stable device evidence to DAK | DAK service envelope | Version/hash round-trip and pseudonymous asset IDs | Interface drift; pin schema version | Medium | Predicted |
| 7 | Add explicitly read-only provider adapters | Approved host APIs | Tests prove no install, flash, configuration or device write | Implicit provider mutation; disable pending review | Low | Predicted |
| 8 | Add hostile input and resource-budget tests | Existing package parsers | Limits enforced on malformed/oversized input | Parser exhaustion; fixed entry/path/byte budgets | High | Predicted |
| 9 | Security review and audit event coverage | Stages 2–8 | No untrusted content execution; reports attributable | Metadata injection; normalize at presentation boundary | Medium | Predicted |
| 10 | Field qualification and operator guidance | Selected device profiles | Real device identity and vendor evidence independently reviewed | No physical access; retain fixture status | Low | Predicted |

Branch status: inventory-only schema and integration notes present. No live sensor reading, device control or field qualification is claimed.
