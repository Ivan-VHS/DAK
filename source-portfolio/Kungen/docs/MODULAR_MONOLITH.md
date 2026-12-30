# Modular Monolith Architecture — Kungen

**Status:** Proposed integration baseline  
**Scope:** Kungen curriculum, handbook and learning tools  
**Relationship:** Complements `ARCHITECTURE.md` and `CONFORMANCE.md`; the authored curriculum remains the canonical product.

## Target shape

Kungen is one coherent curriculum and learning product. Technique records, progression rules, safety guidance and assessment criteria are the domain core. The handbook, website, mobile surfaces and instructor tools are projections and adapters over that core.

```text
Technique Records → Kihon / Kata / Bunkai / Kumite
                  → Renkei + Idō + Ukemi/Nage
                  → Shinsa Progression
                  → Handbook / Site / Learning Views
```

A modular monolith here means one curriculum model and one releaseable learning system, not one giant document or one UI application.

## Canonical module ownership

| Module | Owns | Must not own |
|---|---|---|
| Technique Registry | Canonical technique records, terminology, mechanics and provenance | Repeated independent technique definitions |
| Kihon / Kata | Foundational drills, forms and learning objectives | Assessment state duplicated outside the curriculum model |
| Bunkai | Contextual movement interpretation and stated uncertainty | Claims that an interpretation is the only historical meaning |
| Kumite | Partner practice, consent and progressive intensity | Unbounded or unsupervised contact instructions |
| Renkei / Idō | Original combinations, footwork and transitions referencing techniques | New copies of source technique records |
| Ukemi / Nage | Supervised falling/throwing progression and prerequisites | Automatic progression without instructor review |
| Shinsa | Criteria, readiness evidence and instructor decisions | Claims of guaranteed rank or external affiliation |
| Handbook / Site / Apps | Search, teaching views, localization and exports | An independent curriculum database |

Kungen's authored identity must remain explicit: it does not claim ancient lineage, official JKA/Goju-ryu affiliation or direct succession from a named Okinawan school.

## Monolith rules

1. A technique is authored once as a structured record: term, plain name, purpose, prerequisites, context, phases, mechanics, common errors, safety, intensity, assessment and provenance.
2. Combinations and lesson plans reference canonical techniques by stable ID; they do not paste a second source definition.
3. Learning surfaces consume the same curriculum and progression services. Generated handbooks and localized pages are derived artifacts with traceable inputs.
4. Safety and instructor-review gates are domain rules, not optional UI decorations. User interfaces cannot silently bypass them.
5. Keep curriculum semantics independent from presentation frameworks. Mobile, website, print and instructor tools are adapters.
6. Use one aggregate validation path for schemas, terminology, cross-references, progression rules, localization completeness and tests.
7. Preserve historical versions and source provenance. Merge or retire content only after references and learning impact are reviewed.

## Migration gates

- **Inventory:** enumerate technique records, duplicate prose, lesson sequences, generated pages, localization and validation scripts.
- **Canonicalize:** select one structured record per technique and one source for each progression rule.
- **Integrate:** regenerate all surfaces from the canonical curriculum model and route searches through the same index.
- **Prove:** check referential integrity, prerequisites, safety fields, instructor-review states and deterministic exports.
- **Release:** version curriculum data and application code together, with change notes for instructors and learners.

A clean layout is not evidence of curriculum correctness. Content changes require domain review as well as build and schema checks.
