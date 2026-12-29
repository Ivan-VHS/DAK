# Kungen — Ivan-VHS repository architecture profile

**Portfolio:** Ivan-VHS  
**Product:** Kungen  
**Primary domain:** authored karate curriculum, technique catalogue, learning progression and educational publication  
**Architecture mode:** educational_system  
**Local centre:** Curriculum Atlas

This profile adapts the [Ivan-VHS System Architecture v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md) to this repository. It is an ownership and path map, not a completion claim. The machine-readable record is [.vhs/repository-architecture.v1.json](https://github.com/Ivan-VHS/Kungen/blob/main/.vhs/repository-architecture.v1.json). Naming follows the [Ivan-VHS Naming Standard v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_NAMING_STANDARD_V1.md).

## Local centre

Keep school identity, technique records, kata/bunkai relationships, lesson plans, progression and assessment in one coherent canonical handbook.

This repository remains authoritative for its domain. Peer contributions are reviewed and adapted; they do not create hidden runtime dependencies or transfer domain ownership.

## Layer map

| Layer | Fit / state | Existing path anchors | Responsibility |
|---|---|---|---|
| foundation | adapted / mapped | data/, docs/ | Canonical school identity, terminology, technique catalogue and teaching principles. |
| contracts | adapted / mapped | docs/method/, docs/school/ | Technique-entry format, curriculum records, safety notes and assessment criteria. |
| systems | adapted / mapped | docs/method/, data/ | Kihon, kata, bunkai, kumite, movement and progression knowledge systems. |
| frameworks | adapted / mapped | templates/, docs/ | Lesson, assessment, handbook and editorial templates. |
| subroutines | adapted / mapped | tools/ | Content validation, cross-reference and publication preparation. |
| applications | not_applicable / not_applicable | — | No general software application is required for the curriculum itself. |
| tools | adapted / mapped | tools/, requirements.txt | Handbook build, content quality and asset validation. |
| design | adapted / mapped | docs/design/, templates/ | School identity, diagrams, lesson cards, video and editorial assets. |
| coordination | adapted / mapped | mkdocs.yml, docs/ | Navigation, source references and handbook composition. |
| flagship | adapted / mapped | docs/, mkdocs.yml | Digital handbook as learner/instructor experience. |
| delivery | adapted / mapped | requirements.txt, mkdocs.yml, tools/ | Documentation build, validation, localization and release evidence. |

**Mapping semantics:** “mapped” means the listed path anchor exists in the repository tree. It does not certify implementation completeness, coverage or runtime behavior. “planned” and “not applicable” are deliberate decisions. No placeholder folders are created merely to imitate another repository.

## Peer contribution routes

- **Reaper — incoming, candidate:** Structured documentation/workflow generation patterns.
- **Pytyliki — incoming, not_applicable:** No direct native dependency; generic quality principles only.
- **OPlague — incoming, not_applicable:** No device/driver domain overlap.
- **VentuSample — incoming, reference_only:** Audio assets only when explicitly authored for a lesson.
- **DAK — incoming, not_applicable:** No OS dependency; record platform targets only.
- **Kaskad — incoming, candidate:** Claim/source/evidence discipline for factual teaching material.
- **Ynifed — incoming, candidate:** Versioned curriculum-change decisions and provenance.
- **MEMENTO — incoming, candidate:** Optional lesson schedule and instructor follow-up references.
- **SAM — incoming, candidate:** Reviewed documentation-release workflow patterns.

Every transfer requires source/owner inspection, provenance and license review, compatibility analysis, adaptation, tests and a recorded ownership decision. Existing federations and language boundaries remain authoritative until explicitly versioned.

## Local guardrails

- Kungen is an educational/method repository, not a forced software monolith.
- Distinguish established terminology, documented history and authored school material.
- Safety, consent and progressive intensity govern partner practice.
- A handbook build does not prove a teaching or grading process is implemented.

## Next implementation gate

1. Audit mapped paths against source, tests, workflows and current feature evidence.
2. Select one end-to-end domain vertical slice and make its canonical service/record the source of truth.
3. Validate contracts and dependency direction in CI.
4. Connect applications and tools to canonical services without duplicating domain behavior.
5. Accept peer contributions individually with provenance and conformance evidence.

“100%” is reserved for acceptance criteria verified against implementation, tests, build, packaging and supported-environment evidence.
