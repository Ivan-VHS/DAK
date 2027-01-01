# Kungen — Unified Modular Monolith Target

**Status:** architecture migration proposal, v1  
**Baseline:** current `ARCHITECTURE.md`, canonical technique records and curriculum flow  
**Product boundary:** the authored KUNGEN Okinawan New-School Shotokan curriculum and its digital/print handbook.

## Target shape

One curriculum knowledge model feeds every learner, instructor and publication view:

```text
Curriculum Principles
        |
Canonical Technique + Terminology Records
        |
Kihon → Kata → Bunkai → Kumite → Renkei / Idō
        |
Prerequisites + Safety + Assessment
        |
Shinsa Progression + Instructor Review
        |
Handbook / Workbench / Mobile / Print
```

All surfaces read the same versioned curriculum records. The site, mobile view and printed sheets are projections, not separate curriculum databases.

## Module ownership

- **Curriculum Core:** principles, progression and domain relationships.
- **Technique Registry:** canonical technique records and stable IDs.
- **Terminology:** accepted Japanese terms, plain-language names and authored Kungen terms with provenance.
- **Kihon / Kata / Bunkai / Kumite:** learning-domain views over shared records.
- **Renkei / Idō:** authored combinations and movement/footwork progressions referencing canonical techniques.
- **Safety & Assessment:** prerequisites, supervision, intensity, consent and review criteria.
- **Shinsa:** progression and instructor decision records.
- **Publication Press:** handbook, diagrams, mobile and print projections.

## Monolithization rules

1. One canonical curriculum record per technique and concept.
2. Renkei entries reference technique IDs; they do not copy definitions.
3. Terminology includes provenance; accepted terms and original Kungen terms stay distinct.
4. All surfaces use the same progression, safety and assessment rules.
5. Every diagram references the same technique record and revision.
6. Publication generation is deterministic and traceable to reviewed source records.
7. No false lineage, affiliation or historical attribution is introduced.

## Repository consolidation sequence

1. Inventory duplicate technique descriptions, terms, diagrams and curriculum lists.
2. Select one canonical schema and ID registry for techniques and curriculum items.
3. Route handbook, web, mobile and print generation through one curriculum service.
4. Unify prerequisite, safety and assessment metadata.
5. Make diagrams and combinations reference canonical records.
6. Retire duplicated content only after terminology, cross-reference and output-parity checks pass.

## Acceptance gates

- Every technique has one canonical ID and revision history.
- Every new item records purpose, prerequisites, mechanics, common errors, safety, context and assessment.
- Original terms and accepted terminology are clearly distinguished.
- Kihon, kata and Shotokan mechanics remain the technical backbone.
- Partner-training material states consent, supervision and progressive intensity.
- Print and digital outputs trace to the same reviewed curriculum version.

## Safety of migration

Do not optimize for catalogue size at the expense of learning progression. Preserve uncertainty, context, source provenance and instructor review.
