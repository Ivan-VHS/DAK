# Kungen — Modular Monolith Contract

**Status:** target architecture and migration gate; not a claim that every item is already implemented.

## Product boundary

Kungen is one coherent karate school, curriculum and digital handbook. Its canonical technique vocabulary, curriculum structure, training records and assessment criteria live in one authoritative content model. Handbook, website, training journal and instructor views are adapters over those records.

## Canonical modules

1. **Curriculum Core** — Kihon, Kata, Bunkai, Kumite, Renkei and progression relationships.
2. **Technique Registry** — one structured record per technique, with terminology, purpose, prerequisites, mechanics, errors and provenance.
3. **Learning Path** — level progression, prerequisites and learning objectives.
4. **Practice Journal** — dated practice records and instructor feedback.
5. **Assessment** — transparent criteria, evidence and Shinsa review.
6. **Safety and Provenance** — consent, partner intensity, supervision, uncertainty and attribution.
7. **Handbook Publisher** — reader-facing chapters and indexes generated from canonical records.
8. **Client Adapters** — website, handbook, instructor and learner surfaces.

These modules are one curriculum product, not separate competing technique databases or independent martial-arts programmes.

## Monolith rules

- Keep one canonical technique record and one curriculum dependency graph.
- Renkei entries reference existing technique records; they do not copy or replace Kihon and Kata.
- Distinguish established Japanese terminology, documented historical context and Kungen-authored terminology.
- Preserve the stated identity: Okinawan cultural context, Shotokan technical/educational backbone and Neo-modern method; do not invent lineage or institutional affiliation.
- Practice and assessment surfaces share the same criteria and safety rules.
- Keep partner work consensual, supervised and progressively controlled.
- Generate handbook and site projections from canonical curriculum records.

## Build and verification gate

Build the handbook, site and supported practice surfaces from one validated curriculum model. Required checks: terminology and identifier uniqueness, prerequisite graph validation, technique-reference integrity, curriculum progression tests, safety-field completeness, provenance checks and reproducible publication builds. Visual previews do not replace content or safety review.

## Migration sequence

1. Inventory technique lists, prose, catalogs, training records, illustrations and generated publications.
2. Select one canonical representation for each technique, curriculum concept and assessment criterion.
3. Convert duplicate lists into references or generated views.
4. Route learner/instructor surfaces through the same model.
5. Remove old copies only after terminology, image provenance and cross-reference parity are verified.

## Acceptance invariants

- One canonical curriculum and technique registry.
- No duplicate technique definitions with conflicting semantics.
- All historical and lineage claims retain explicit provenance.
- Safety and partner-control requirements survive every projection.
- Handbook and website remain reproducible views, not competing sources of truth.
