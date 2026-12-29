# Kungen — application consolidation standard v1

**Status:** repository-specific integration contract and implementation gate. This file records the current application shape and defines how existing working parts become one coherent product without inventing backend parity.

## Product boundary

Kungen is an authorial karate school and teaching corpus. Its unified product should feel like one coherent dojo curriculum and learning publication while preserving the distinction between historical sources, school doctrine and original authored material.

Consolidation means one user journey, shared contracts and clear module ownership. It does not mean merging unrelated repositories, rewriting working subsystems, or creating a generic `utils` layer.

## Unified application model

- **Canonical school doctrine:** The Okinawan New-School Shotokan standard defines identity, technical core, terminology and maturity boundaries.
- **Curriculum model:** Kihon, kata, bunkai and kumite are the main learning pillars; Feathers is the authored combination library within that curriculum.
- **Technique data:** Technique records carry name, Japanese term where verified, purpose, mechanics, safety notes, prerequisites and source/authorship status.
- **Publication layer:** MkDocs pages, templates, diagrams, lesson cards and media assets are views of canonical curriculum records.
- **Teaching workflow:** Lesson progression, partner-work prerequisites and review criteria connect the corpus into a teachable programme.

## Canonical user workflows

1. Select curriculum pillar and learner stage.
2. Study a single technique or principle with its verified terminology and source status.
3. Move from kihon to kata/bunkai explanation and then to appropriately controlled partner practice.
4. Use Feathers as compact authored combinations, without replacing standalone technique training.
5. Review the lesson through explicit technical, safety and understanding criteria; publish only reviewed material.

## Shared contracts

- Separate historical Okinawan/Shotokan facts, general terminology and Kungen-authored techniques; never imply an unverified lineage or official affiliation.
- Japanese terms and kanji must be verified; katakana phonetic rendering of KUNGEN is not presented as a dictionary translation.
- Technique and combination records use stable IDs and explicit prerequisites, teaching intent and safety boundaries.
- The canonical doctrine outranks derivative templates, media cards and website copies.
- Curriculum sequence prioritizes single technique quality before a limited, well-selected combination catalogue.

## Entry points

- `mkdocs.yml` — learning-site configuration.
- `docs/` — canonical doctrine, methodology, technique library, kata/bunkai and Feathers material.
- `data/` — structured learning content.
- `templates/` and `tools/` — publishing assets and support tooling.

## State and lifecycle

Curriculum source records are versioned. Published pages and graphics are generated or reviewed projections. Learner progress, if later introduced, remains separate from the method corpus and never rewrites technique definitions.

## Error and diagnostic contract

Flag missing prerequisites, unverified Japanese text, duplicate technique IDs, conflicting doctrine, absent source attribution and incomplete safety notes. Block publication when an authorial technique is mislabelled as historical.

## Security and side-effect boundary

Teaching materials must distinguish controlled practice from unrestricted application. Do not add unsafe partner drills or present a technical description as medical/legal advice. Keep source rights and authorship clear.

## Verification baseline

- Validate MkDocs configuration and build the site.
- Run repository tools against structured technique/catalog records.
- Check unique IDs, terminology provenance, prerequisite references and curriculum ordering.
- Review historical statements and Japanese terms separately from authorial material.
- Review every partner-work lesson for progression, control and safety notes.

## Explicit non-goals and unqualified capabilities

- A claim of ancient lineage, official JKA affiliation or direct transmission without evidence.
- Replacing kihon/kata with large combination lists.
- Treating media templates as canonical doctrine.
- Publishing unverified kanji as the official translation of KUNGEN.

## Implementation sequence

1. Build one structured curriculum index that points to canonical doctrine and technique records.
2. Connect Kihon, Kata/Bunkai, Kumite and Feathers through prerequisites and progression links.
3. Generate navigation, lesson pages and visual templates from stable content IDs rather than copy-paste duplication.
4. Add a publishing validator for terminology, source status, duplicate IDs, links and safety notes.
5. Add lesson-level conformance reviews before publishing updates to the learning site.

## Acceptance gate

The application is consolidated only when every advertised operation has one owner, one versioned request/result contract, deterministic error behavior, an explicit state/side-effect policy, tests at module and end-to-end workflow boundaries, and documentation tied to actual supported entry points. A manifest or architecture document alone is not evidence that a runtime feature has been implemented.
