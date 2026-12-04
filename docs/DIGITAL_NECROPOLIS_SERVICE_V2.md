# Digital Necropolis — DAK Service and MORA Information Board v2.0

**Status:** proposed service architecture · **Date:** 2026-12-05  
**Parent:** LCO / Crystalline Pact · **Canonical theory:** [Kaskad Digital Necropolis v2](https://github.com/Ivan-VHS/Kaskad/blob/feat/life-continuity-observatory-v1/docs/DIGITAL_NECROPOLIS_POST_MORTEM_INTEGRATION_V2.md).

## Purpose and boundary

DAK owns the local-first Digital Necropolis backend composition, digital estate registry, consent/directive enforcement, archive ledger, agent sandbox boundary and MORA information board. Reaper owns typed workflows; Pytyliki supplies bounded integrity/measurement kernels; OPlague contributes read-only device evidence; VentuSample handles offline audio derivatives; Kaskad defines scientific claims and ontology.

The platform preserves authorized digital artifacts and may host disclosed AI memorial approximations. It does not upload consciousness, prove the survival of a deceased person, or convert an AI agent into a legal or biological person.

## Backend topology

`directive registry → rights/consent gate → bounded ingest gateway → media/type validation → content hashing → encrypted object store → replica/fixity ledger → search/index service → authorized dashboard`

The persona path is isolated:

`approved source subset → derivative model manifest → evaluation/disclosure gate → sandboxed agent runtime → scoped capability broker → audit/review → suspension/expiry`

The persona path cannot bypass the archive permissions layer. An agent cannot broaden its own source set or privileges.

## Core services

| Service | Responsibility |
|---|---|
| Digital Estate Registry | Pseudonymous archive identity, steward/executor references and lifecycle state |
| Directive/Consent Service | Purpose scope, source-asset authorization, restrictions, expiry, revocation and dispute holds |
| Ingest Gateway | Bounded, typed media upload and import with rights/provenance metadata |
| Integrity/Manifest Service | Content hashes, format IDs, metadata validation and source/derivative links |
| Object Archive | Encrypted versioned storage and multiple independent replicas |
| Fixity & Migration Worker | Scheduled hash verification, media migration, recovery tests and append-only event records |
| Search/Index Service | Permission-filtered search, OCR/HTR index and provenance-aware retrieval |
| Persona Model Registry | Derivative model manifests, source coverage, evaluations, disclosures and lineage |
| Agent Sandbox | Isolated execution with least privilege, scoped network egress, quotas and kill/suspend control |
| Capability Broker | Short-lived task-scoped grants; no persona root/admin authority |
| Facility Observability | Storage, power, cooling, network, transceiver and robotics telemetry |
| Audit/Erasure Service | Immutable audit events and tracked deletion/suspension across replicas and derivatives |

## Canonical state machine

Archive lifecycle states:

`PROPOSED → DIRECTIVE_VERIFIED → INGESTING → PRESERVED → ACTIVE_READ_ONLY → RESTRICTED / DISPUTED → SUSPENDED → ERASED`

A dispute or invalid/absent directive moves to HOLD/DISPUTED. Erasure must account for source objects, indexes, caches, derivatives, replicas and model checkpoints, while documenting any legally mandated retention exception. A soft-delete flag alone is not a complete erasure.

Persona lifecycle:

`DRAFT → SOURCE_AUTHORIZED → EVALUATED → DISCLOSED → ACTIVE_SANDBOXED → SUSPENDED / EXPIRED / ERASED`

No persona becomes active merely because source data exist. The directive must explicitly permit the model purpose and modalities.

## MORA Digital Necropolis stand

The MORA view contains eight panels:

1. **Archive Registry:** pseudonymous IDs, artifact counts, data quality and lifecycle state.
2. **Digital Estate & Directives:** permitted purposes, steward, restrictions, expiry, dispute and revocation status.
3. **Asset Preservation:** checksums, replicas, storage media, fixity checks, migration and restore evidence.
4. **Persona Catalogue:** model version, source coverage, synthetic disclosure, lineage and claim boundary.
5. **Agent Operations:** task scope, network allowlists, capabilities, resource quotas and audit events.
6. **Necropolis Infrastructure:** rack power, inlet/outlet temperature, cooling state, network/fiber link health and recovery readiness.
7. **Citadel Robotics:** device inventory, zone, task lease, emergency-stop state, localization confidence and human escalation.
8. **Media & Knowledge Stack:** paper digitization queue, OCR confidence, audio/tape preservation, removable solid-state modules and source/derivative relationships.

Every persona view must display a persistent disclosure: "AI-generated memorial representation; not the verified continuation of the deceased person's consciousness." Users must be able to access the source archive without interacting with a persona.

## Security and authorization invariants

- No global/root/admin capability is granted to an archive persona.
- Administrator access is separated from persona identity and requires privileged, audited operator authentication.
- Default persona access is read-only and archive-scoped; internet access defaults to none.
- Network egress is allowlisted; no credential harvesting, arbitrary account access or undisclosed external posting.
- Financial, legal, medical, civic, employment and physical-infrastructure actions require a living authorized human and separate approval.
- Agent cloning is versioned, enumerated and bounded; recursive self-spawning is denied.
- Every task and output carries instance ID, model version, source-set version and audit correlation ID.
- Third-party records, sensitive data and private correspondence are blocked unless independently authorized.
- Disputed directives and consent uncertainty fail closed.
- Suspension/revocation must terminate runtime credentials and scheduled jobs promptly.

## Infrastructure design requirements

### Vertical stack / data hall

The architecture uses modular floor/rack zones and separately protected fault domains. The site plan must address seismic, flooding, wildfire, extreme heat, water availability, grid access, fire compartmentation, physical security and safe egress. A vertical building shape is an optional architectural form, not a safety guarantee.

### Cooling

Support monitored hot/cold aisle containment, climate-dependent economization, dry/waterside cooling and liquid-assisted cooling for appropriate rack densities. Porous ceilings or passive airflow alone are not accepted as a complete server cooling design. Heat loads and redundancy must be calculated against actual hardware and local climate.

### Citadel robotics

The first release exposes robot inventory and read-only telemetry only. Simulation precedes physical trials. Any later movement/maintenance capability requires a separate safety case, task zoning, collision controls, authenticated communications, emergency stop, maintenance isolation and human review.

### Connectors and cabling

Use standards-based optical fiber for high-bandwidth data paths and copper where suitable for power/short electrical links. Active cables and intelligent connector modules may provide diagnostics, but not 100% signal guarantees. Contact cleaning/replacement occurs only after safe equipment isolation. PP cable jackets require material/fire/ageing qualification.

### Floors, ceilings and structural support

Recycled polyurethane flooring is a material candidate subject to fire, slip, abrasion, VOC, static and ageing tests. Step-energy harvesting is at most a low-power auxiliary source until an energy budget demonstrates otherwise. Structural slabs and ceilings use engineered concrete/steel load paths; PP fibers are not a substitute for structural reinforcement. EMI shielding requires a conductive and grounded design.

## Storage and media preservation

The logical workflow is paper source → digitized preservation master → indexed derivatives → verified tape/other offline replicas → removable solid-state access modules. Books are not physically converted into cassettes. Original paper/audio/video sources are retained when rights and conservation policy require them.

No storage medium is assumed permanent or capable of retaining all human knowledge for centuries without maintenance. Use open formats, content hashes, multiple media/failure domains, periodic fixity checks, media migration and tested restoration. SSD is not an unpowered everlasting archive; magnetic tape also requires controlled conditions and migration.

## Data schema ownership

- `digital-necropolis-archive.v1.schema.json`: archive identity, directive reference, asset provenance, replicas and lifecycle.
- `digital-necropolis-agent.v1.schema.json`: model derivative, source scope, disclosure, capabilities and sandbox restrictions.

These schemas are not clinical, identity-proofing or brain-state formats. They must not store unrestricted personal information in an environmental telemetry envelope.

## Implementation plan

1. Validate schemas and rights/consent policy.
2. Implement bounded ingest and object-hash manifests.
3. Implement encrypted storage, independent replicas and restore tests.
4. Build archive registry, directive dashboard and audit/erasure worker.
5. Add provenance-aware search and media retrieval.
6. Add a sandboxed memorial agent only after consent and capability enforcement pass.
7. Add facility telemetry, robot inventory and cable/storage health.
8. Implement optional audio derivatives through VentuSample.

## Acceptance criteria

The feature is not IMPLEMENTED until rights/consent checks, manifest validation, fixity/restore, replica recovery, revocation/erasure, agent privilege tests, network egress tests, UI disclosure, facility telemetry provenance and end-to-end security tests pass. Static UI mockups and fixture data must be labelled as such.
