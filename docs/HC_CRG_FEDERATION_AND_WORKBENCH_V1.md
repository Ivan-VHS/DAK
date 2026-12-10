# HC-CRG Federation and Workbench v1

**Owner:** DAK  
**Status:** federation contract and specification-only workbench manifest  
**Federation:** [contracts/hc-crg/federation.v1.json](../contracts/hc-crg/federation.v1.json)  
**Schema:** [hc-crg-federation.v1.schema.json](../schemas/hc-crg-federation.v1.schema.json)  
**Workbench manifest:** [apps/hc-crg-workbench/manifest.v1.json](../apps/hc-crg-workbench/manifest.v1.json)

## Purpose

DAK coordinates the HC-CRG repository federation and defines the safe desktop integration boundary. The present deliverable is a set of versioned contracts and a workbench manifest for local navigation of schemas, provenance, evidence maturity and research documents.

The workbench is explicitly specification-only: its entrypoint is null, catalogue registration is false and execution is disabled. It is not added to the Mora application catalogue because there is no implemented native panel, user-session service or verified evidence viewer to register. This prevents a catalogue entry from being mistaken for a shipped application.

## Repository ownership

| Repository | Responsibility | Deliverable |
|---|---|---|
| Reaper | Voluntary consent, participation lifecycle and evidence maturity | Participation schema and policy fixture |
| Pytyliki | Bounded, read-only facility measurements | Facility telemetry schema and contract |
| OPlague | Read-only device, firmware and driver evidence | Device evidence schema |
| VentuSample | Optional offline telemetry sonification | Offline sonification profile |
| Kaskad | Mathematical facility-service availability model | Reliability model definition |
| DAK | Federation, desktop boundary and evidence navigation | This contract and specification-only workbench |

Each repository remains authoritative for its own implementation and maturity. DAK does not duplicate their runtime logic or grant extra device capabilities.

## Human and scientific governance

Participation must be voluntary, informed, explicit and revocable. Coercive population management and discrimination by origin, genotype or social valuation are prohibited. Reproductive-material banking and related decisions require a separate opt-in and independent governance. Participant records do not enter the general facility telemetry stream.

The federation distinguishes:
- established use of specific cell, gamete or embryo banking methods;
- tissue and organ preservation whose maturity is method- and material-specific;
- reversible whole-body human biostasis, which remains speculative and not demonstrated;
- reliable human restoration after long-term cryopreservation, which is not demonstrated.

No success in one biological domain is a proxy for another.

## Capability invariants

The contract forbids remote actuation, cryogenic and perfusion control, thaw/rewarming control, clinical decision support, automatic medical action, driver/firmware mutation and default network export. Unknown telemetry remains unknown. A valid schema or evidence package does not certify a device, facility, clinical process or human preservation outcome.

## Data and desktop boundaries

Facility telemetry is non-personal and local-first. Participant records, where lawfully maintained, belong in a separate restricted system not implemented here. Export requires explicit human approval and data minimisation. The future workbench may browse local contracts and evidence references, but it must not silently fetch participant data, execute manifest strings, start hardware services or issue controls.

## Completion gates for a future runnable application

A native Mora application may be registered only after all of the following exist and pass review: an implemented native entrypoint; local-only read path; schema and provenance validation; capability checks; an accessible review UI; data minimisation and audit trail; deterministic tests; security review; and a rollback path. Clinical functions remain out of scope unless separately validated and authorized.
