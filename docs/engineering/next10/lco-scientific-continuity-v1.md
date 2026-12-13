# LCO Durable Evidence Archive — DAK NEXT-10

**Scope:** local-first user-space ingest, integrity, replication, audit, restore and MORA evidence presentation. No kernel, driver, medical, cryogenic-control or person-enrollment authority.

## Known / Inferred / Unknown
- **Known:** DAK has an LCO service proposal and lco-observation.v1 payload schema; this branch adds a separate archive wrapper for digital objects and independent copies.
- **Inferred:** the wrapper can persist observation/evidence packages without replacing the LCO payload or changing kernel/on-disk structures.
- **Unknown:** production storage targets, key provider, service process model, measured RPO/RTO, retention/legal policy and actual restore results.

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Bind LCO payloads to archive wrapper | LCO and archive schemas | Observation remains payload; accepted archives require independent copies | Competing envelope; separate payload and storage metadata | High | In progress |
| 2 | Add schema fixtures and semantic validators | Draft 2020-12 schema | Positive, negative, unknown-field and boundary fixtures | JSON parse mistaken for schema validation; run meta-schema validator | High | Ready |
| 3 | Implement bounded local-first ingest/quarantine | User-space service boundary | Size/rate limits, format ID, rights and hash validated | Kernel scope leakage; remain host/user-space | Medium | Predicted |
| 4 | Add append-only audit events and chain verification | Archive identity and hash model | Tamper and mutation fixtures detected; correction creates new event | Hash chain is not trusted time; store timestamp source | Medium | Predicted |
| 5 | Implement independent failure-domain replication | Storage provider | Two verified copies for accepted archives | Correlated failure; model site/power/network domains | Medium | Predicted |
| 6 | Add periodic fixity and corruption alerting | Replication | Corruption and missing-copy fixtures detected | Hash proves bytes only, not truth | Medium | Predicted |
| 7 | Run restore drills with measured RPO/RTO | Stages 3–6 | Clean restore, dependency checks and recovery report | Untested keys/media; restore from isolated copy | Medium | Predicted |
| 8 | Add format migration and rollback | Restore-tested objects | Original retained; migration logged and validated | Converter obsolescence; pin tools and retain source | Medium | Predicted |
| 9 | Connect MORA board to evidence freshness/rights | Verified storage service | No mock-as-live data; stale/unknown/withdrawn shown correctly | UI overstates status; label fixture and forecast | Medium | Predicted |
| 10 | Complete security/disaster recovery review | Stages 3–9 | Threat model, access review, restore evidence and runbook | Deployment assumptions unresolved; block release | Low | Predicted |

Branch status: archive schema and lifecycle docs present. No persistent service, storage replication or restore drill is claimed.
