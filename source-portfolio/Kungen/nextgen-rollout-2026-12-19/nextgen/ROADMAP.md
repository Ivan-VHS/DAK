# Kungen — NextGen roadmap

**Repository:** Ivan-VHS/Kungen  
**Domain:** Authored modern Shotokan learning curriculum, practice notes, technique references and progression  
**Release train:** nextgen-2026.12

## Step 1 — Foundation and contract hardening

Unify technique and curriculum cards around stable IDs, canonical terminology, purpose, prerequisites, common errors, coaching cues, practice format and safety scope. Separate documented sources, established practice and authored interpretation; maintain a review trail for every new technique entry.

Deliverables: immutable project identity; provided/consumed contract IDs; canonical exchange envelope; domain receipt; standard-library validator; negative tests; isolated CI gate.

## Step 2 — Domain adapters and integration readiness

Create a progression map connecting kihon, kata, bunkai, kumite, renkei and training-log evidence. Add practice receipts distinguishing solo work from supervised partner work, consent, intensity and reflective notes. Do not claim formal grading standards until separately reviewed.

Exit gate: consumer-side schema validation, source provenance, least-privilege boundaries and reproducible fixtures must exist before runtime adapters are enabled. This overlay prepares contracts; it does not claim a runtime adapter is shipped.

## Non-negotiable boundaries

Kungen remains an authored learning system, not a claim of ancient lineage or official federation affiliation. Partner practice requires consent, control and appropriate supervision. Solo instruction must not imply that throws, locks or high-risk contact are safe to learn unsupervised.

## Definition of done

- Stable project and capability identifiers.
- Emitted artifacts use declared provided contracts.
- Consumed contracts are version-pinned and validated.
- Negative tests reject foreign producers, undeclared contracts and payload tampering.
- CI validates this additive layer and does not replace native project CI.
- Existing behavior remains unchanged until a separately reviewed implementation PR adds runtime adapters.
