# KUNGEN — THE QUIET FORM Training Atlas 2026

> **Status:** design/content proposal dated 2026-12-13. This document does not claim the proposed capabilities are already implemented or released.

![KUNGEN — THE QUIET FORM Training Atlas 2026](EVOLUTION_ATLAS_2026-12-13.svg)

## Purpose and decision

KUNGEN Okinawan New-School Shotokan remains an authorial modern synthesis, not a claim of ancient lineage or official affiliation. THE QUIET FORM is the neutral method standard: minimum unnecessary motion, clear structure, efficient effort, controlled distance and repeatable teaching. Traditional terms, historical facts and Kungen-authored terminology remain visibly distinct.

**Design thesis:** Build skill through precise kihon, thoughtful kata study, contextual bunkai and controlled kumite.

## Proposed capability package

### 1. Canonical Kihon Catalogue

Give each technique one record: accepted term where established, plain-language name, purpose, prerequisites, starting structure, movement phases, key mechanics, common errors, safety notes and assessment criteria. Mark authored names as Kungen coinages.

**Acceptance direction:** Do not publish an unverified Japanese term or imply a school-specific method is historical Okinawan terminology.

### 2. Kata-to-Bunkai Evidence Cards

Link each studied movement to kata source, observable mechanics, possible contexts, alternative interpretations and uncertainty. Distinguish formal kata performance from partner application practice.

**Acceptance direction:** A bunkai card is an educational interpretation, not proof of one exclusive historical application.

### 3. Renkei Combination Grammar

Build combinations only from catalogued techniques. Each Renkei declares entry condition, 4–7 action sequence, distance/angle change, exit/reset, partner role, supervision level and controlled intensity.

**Acceptance direction:** A longer sequence is not automatically better. Favor clean transitions, economy and repeatability over spectacle.

### 4. Idō and Movement Visualizer

Illustrate foot placement, short diagonal position changes, stance transitions, weight transfer and line of movement. Use top-down paths and phase diagrams to compare intended movement with observed execution.

**Acceptance direction:** Keep the model specific to the exercise; do not turn every lesson into a universal fighting script.

### 5. Progression, Safety and Shinsa

Define prerequisite checks, intensity bands, partner consent, stop signal, protective equipment where relevant, recovery intervals and instructor sign-off. Assess balance, control, distance, timing and understanding rather than memorized volume.

**Acceptance direction:** Throwing, falling and partner-contact material follows a separately supervised progression.

## Versioned contracts to define

- `kungen.kihon.v1` stores technique identity, term provenance, prerequisites, phases, safety and assessment.
- `kungen.kata-study.v1` links kata movement to structural observations and source references.
- `kungen.bunkai-card.v1` records context, interpretations, uncertainty and safe practice conditions.
- `kungen.renkei.v1` references only known technique IDs and declares sequence length, entry/exit, role and intensity.
- `kungen.shinsa.v1` records rubric, observable evidence, instructor review and progression decision.

## Verification and quality gates

1. Terminology review distinguishes established Japanese terms from school-authored coinages.
2. Catalogue integrity ensures every combination references valid technique IDs.
3. Curriculum dependency tests validate prerequisites and safe progression.
4. Diagram review checks foot orientation, left/right labels, angle and movement phase.
5. Assessment rubric tests enforce observable, repeatable criteria and instructor attribution.
6. Accessibility review checks readable diagrams, contrast and text alternatives.
7. Partner-practice safety review occurs before publishing any new contact sequence.

## Non-negotiable boundaries

- Keep the declared Okinawan New-School Shotokan identity and historical disclaimers intact.
- THE QUIET FORM is impersonal; public materials do not revive the former Cripple label.
- Boxing and Muay Thai are supporting sources only; Shotokan kihon, kata and body mechanics remain the curriculum base.

**Cross-repository ownership:** Kungen owns its curriculum, technique catalogue, partner-safety standards and instructional visuals. Do not import unrelated software, audio or repository-specific branding into the dojo methodology.

## Visual and product surfaces

The companion SVG is an architectural map for documentation, release notes and review discussion. It is deliberately labeled as a proposal. Before publishing product screenshots or feature claims, replace conceptual elements with captures from a verified build. Keep diagrams accessible, version-controlled and consistent with source contracts.

Recommended follow-on visual set:
- component map showing ownership and data flow;
- state-machine view for the primary lifecycle;
- diagnostic/evidence example with realistic values;
- storyboard for the main desktop/CLI workflow;
- verification map showing which claims are actually covered.

## Delivery sequence

1. Normalize technique and terminology catalogue.
2. Build Renkei/Idō visuals from approved source records.
3. Publish staged assessments with instructor and safety review.

## Release readiness checklist

- [ ] Each proposed feature has an owner and bounded acceptance criterion.
- [ ] Existing canonical contracts and project terminology are reused where possible.
- [ ] No unsupported capability is described as shipped, stable or production-ready.
- [ ] Negative tests cover missing, stale, malformed and ambiguous inputs.
- [ ] The diagram matches the implementation boundary and has accessible text.
- [ ] CI, independent review, rights/licensing and release evidence are checked before public release.
- [ ] The default branch remains unchanged until review and required checks pass.

## Change policy

This atlas is additive. It does not silently replace existing architecture, licenses, API contracts, release workflows or safety policy. If an existing normative document conflicts with a proposal here, resolve the conflict explicitly and update the canonical source first.

---
*Prepared for the Kungen repository by the Ivan-VHS ecosystem content pass.*
