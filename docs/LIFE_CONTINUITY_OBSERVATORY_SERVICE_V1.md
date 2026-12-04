# Life Continuity Observatory service and MORA information board

**Status:** architecture proposal · **Version:** 1.0.0 · **Date:** 2026-12-04  
**Target:** Reaper-first DAK services and MORA presentation layer.

## Purpose and boundary

Add an optional, local-first **Life Continuity Observatory (LCO)** service for climate preparedness and biological-preservation research telemetry. DAK owns service composition, evidence storage, access policy and the MORA board. Reaper owns declarative policy/workflow contracts; Pytyliki supplies bounded measurement kernels; OPlague provides read-only sensor/device evidence; Kaskad is the scientific theory and claim-status source.

LCO is an observability and research system. It is not a medical system, cryogenic control system, civil registry, population-enrollment service or means of enforcing preservation decisions.

## Service topology

sensor/log input → bounded ingestion gateway → schema validation → event-time synchronizer → evidence ledger → derived metrics/risk assessment → MORA information board

| Component | Ownership | Initial behavior |
|---|---|---|
| Observation Gateway | DAK service boundary | Accept explicit local records; validate schema and enforce size/rate limits |
| Time Synchronizer | Reaper policy + bounded native utility | Preserve event time, ingest time, clock uncertainty and late-arrival state |
| Evidence Ledger | DAK local storage | Append versioned, hash-linked records; corrections are new records |
| Measurement Adapter | Pytyliki | Provide deterministic numeric summaries; never actuate sensors |
| Device Evidence Adapter | OPlague | Provide read-only inventory and package provenance |
| Risk/Alert Evaluator | Reaper | Apply versioned thresholds and human-review routing |
| Information Board | MORA desktop/web surface | Display status, sources, confidence, unknowns and last update |
| Research Claim Catalogue | Kaskad reference | Distinguish established science, experiments, hypotheses and speculation |

## Information board

The LCO stand is a dedicated MORA view with six panels:

1. **Climate readiness:** heat, fire, flood, drought, water stress, energy/logistics continuity and forecast horizon.
2. **Thermal and equipment state:** time-series, gradients, thermal cycles, sensor condition, vacuum/pressure telemetry when supplied, overdue calibration.
3. **Water laboratory status:** collection-to-analysis timeline, pH, conductivity, turbidity, dissolved oxygen, salinity/ions, relevant contaminants, uncertainty and sample freshness.
4. **Biological observations:** separate cell-culture, organism and ecological-population series with counting method and confidence interval.
5. **Preservation research:** maturity by biological scale (cell, tissue, organ, whole organism); structural preservation and functional recovery are separate metrics.
6. **Evidence and governance:** provenance, data quality, model version, open hypotheses, consent-policy status and unresolved warnings.

Every tile labels its epistemic mode: MEASURED, DERIVED, FORECAST, EXPERIMENTAL, HYPOTHESIS, UNKNOWN or NOT_APPLICABLE. A forecast is never rendered as a sensor reading. Unknown or stale data is never shown as healthy.

## Canonical observation envelope

The machine-readable contract is [LCO Observation v1](../schemas/lco-observation.v1.schema.json). It stores non-identifying environmental observations. Personal data, medical records, direct identity and exact residential coordinates are excluded from the default schema. Human consent and advance directives belong in a separately governed and access-controlled legal/clinical system; they are never inferred from environmental telemetry.

## Durable archive layer

The existing LCO Observation v1 remains the canonical payload envelope for each non-identifying observation. The companion [DAK Continuity Archive v1](../schemas/dak.continuity-archive.v1.schema.json) records how a digital object containing observations, evidence or derived artifacts is ingested, hashed, replicated, audited, restored and migrated. It is a storage/lifecycle envelope, not a replacement observation schema. An object marked accepted requires at least two copies in independently declared failure domains. The hash proves byte identity only; validity of scientific content remains governed by its source record and evidence review.

## Domain semantics

### Cryogenic capsule and materials

The interface may show a research specification for a layered preservation vessel: qualified primary cryogenic containment, secondary insulation, internal support and independent monitoring. Polypropylene (PP) and polyurethane (PU/PUR) are candidate auxiliary materials only. PUR foam research as cryogenic insulation does not establish that PP/PU can be used as the primary vessel. No material is shown as certified without a traceable standard, grade, test report and independent approval.

### Water and ice

The system reserves ICE for the solid phase of H₂O. Water assays are synchronized by sample ID and collection/analysis time; quality parameters inform contamination and phase behavior, not an invented rule that water is ineligible to freeze. Plant-derived phase-change candidates receive distinct material IDs and explicit EXPERIMENTAL status.

### Environmental and biological signals

“Thermation” remains a provisional label for measured thermal exposure/transfer. Night sensing distinguishes visible-light, infrared, radar and acoustic modalities. Cell growth, organism counts and human population statistics are separate datasets with different safeguards.

## Climate-first preparedness, not compulsory preservation

DAK may prioritize climate adaptation in its preparedness dashboard. It must not claim that all displacement is climate-caused or that climate is empirically always more important than conflict or other disasters. IDMC records 29.9 million disaster-triggered internal movements in 2025; this is a movement count, not a count of unique people or direct attribution of each event to anthropogenic climate change ([IDMC GRID 2026](https://www.internal-displacement.org/publications/2026-global-report-on-internal-displacement-grid/)).

Climate warnings may support voluntary evacuation, cooling centres, clean-water distribution, medical logistics and continuity planning. They never trigger compulsory cryopreservation. Human biopreservation remains opt-in, informed, revocable where legally possible and independently reviewed. Age alone is never an enrollment trigger.

## Backend invariants

- Local-first storage and operation; network replication is opt-in and authenticated.
- Bounded payload sizes, queue lengths, retention windows and computation time.
- Authenticated service-to-service messages and least-privilege capabilities.
- Append-only corrections with provenance; no silent mutation of historical measurements.
- Explicit data freshness, clock uncertainty, sensor calibration and model version.
- Separation of public environmental data from sensitive personal/clinical records.
- No device actuation, cryogen transfer, heater/valve control, automated medical triage or person-enrollment logic in v1.
- Fail closed on schema, authorization and provenance errors; display UNKNOWN on unavailable telemetry.

## Implementation stages

1. Validate LCO Observation v1 schema and storage lifecycle.
2. Add a Reaper-backed service contract with read-only ingest/query operations.
3. Connect Pytyliki summaries and OPlague device evidence through explicit adapters.
4. Add MORA board panels backed only by real or clearly labelled fixture data.
5. Add alert acknowledgement and human review with an audit trail.
6. Add optional offline VentuSample sonification of selected non-identifying time-series.

## Acceptance gates

A panel is IMPLEMENTED only when it uses the production data path, records provenance and uncertainty, handles stale/contradictory values, enforces access policy, has UI and service tests, and passes DAK security/release checks. Static mock data must be labelled as demo data. This document does not claim the service or board is implemented.
