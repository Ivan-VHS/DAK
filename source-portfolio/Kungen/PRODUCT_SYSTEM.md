# Product System

## Product boundary

**Kungen** is an authorial Okinawan New-School Shotokan curriculum and its digital handbook. The primary digital product is the **Kungen Handbook** built from the repository's MkDocs content. It is the canonical reading and reference centre; a native training application is a separate deliverable and must not be implied by the documentation site.

## Canonical application stack

```text
Kungen Handbook — school identity, curriculum, reference and learning paths
  ├─ Curriculum Navigator
  ├─ Kihon Technique Atlas
  ├─ Kata and Bunkai Library
  ├─ Renkei Combination Catalogue
  ├─ Idō / Footwork Reference
  ├─ Safety and Partner-Practice Guide
  └─ Shinsa Assessment Reference
Learning services — lesson sequence, prerequisites and progress criteria
Curriculum framework — Kihon → Kata → Bunkai → Kumite → Review
Knowledge layer — technique records, terminology, sources and revisions
Practice tools — training planner, session log, timer and assessment sheets
Publication layer — MkDocs build, navigation, search and versioned releases
Visual system — shared page templates, diagrams, icons and accessible components
```

## Main product and small tools

- **Kungen Handbook** is the single authoritative digital reference.
- **Curriculum Navigator** connects prerequisites, lessons and skill progression.
- **Technique Atlas** provides searchable entries with purpose, phases, mechanics, errors and safety notes.
- **Kata / Bunkai Library** links formal sequences to contextual analysis and uncertainty notes.
- **Renkei Catalogue** stores authored combinations as references to already defined techniques.
- **Practice Planner and Session Log** are small optional tools for scheduling and recording practice.
- **Shinsa Sheets** present transparent assessment criteria; they do not replace instructor judgment.

The handbook remains the source of truth. A future GUI or mobile client must consume the same structured curriculum data rather than maintain a second technique database.

## Method and safety architecture

Shotokan kihon, kata and body mechanics remain the technical and educational base. Okinawan context is described carefully and does not imply an unverified lineage. Supplementary mechanics from other disciplines may appear only as clearly labelled comparative references or when adapted to a specific karate learning objective. They never create an independent non-karate curriculum or displace the Shotokan core. General Japanese terminology retains its accepted meaning; Kungen-authored names are marked as original school terminology.

Every technique record includes purpose, prerequisites, movement phases, key mechanics, common errors, safety notes, partner intensity and assessment criteria. Partner practice progresses by consent, control and instructor supervision. Historical sources, accepted terminology and authored interpretations remain visibly distinct.

## Visual and interaction system

Use the existing `docs/uiux/` design specification and the Ivan-VHS black / white / yellow identity. Use clear diagrams, high-contrast annotations, consistent technique cards, accessible typography and restrained motion. Movement graphics must identify stance, direction, support leg and training context; decorative artwork must never obscure mechanics or safety instructions. Provide print-friendly lesson sheets and mobile-readable tables.

## Frameworks and completion gates

The curriculum framework owns progression and prerequisites. The technique catalogue owns canonical technique records. The publication framework builds the handbook from reviewed source pages. Practice tools may record training but cannot change official curriculum content. Every new item requires terminology review, safety review, source/provenance notes and conformance with the curriculum. The digital product reaches release-ready status only when links, search, navigation, diagrams, accessibility, print output and MkDocs builds pass.

## Application access and writable learning state

Kungen's digital learning product is not globally read-only. The handbook remains the canonical reference, while its user-facing experience and companion practice tools MUST allow users to save bookmarks, private annotations, learning progress, practice plans, session logs, timer presets and assessment preparation notes. User-owned learning state must be kept separate from the approved canonical curriculum and instructor-controlled assessment records. A reference page can be immutable while the application around it remains writable.

Normative access rule: [Universal Application Access Policy v1](https://github.com/Ivan-VHS/DAK/blob/main/docs/APPLICATION_ACCESS_POLICY_V1.md) applies to this product and every application across the Ivan-VHS ecosystem. Every application must have meaningful writable application-owned state; `read-only` is operation-level only.