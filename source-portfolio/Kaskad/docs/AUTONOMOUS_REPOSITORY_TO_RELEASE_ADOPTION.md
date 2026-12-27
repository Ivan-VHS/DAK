# Zero-Touch Repository-to-Release Adoption — Kaskad

**Canonical policy:** [Ivan‑VHS Autonomous Repository-to-Release Standard](https://github.com/Ivan-VHS/DAK/blob/main/docs/AUTONOMOUS_REPOSITORY_TO_RELEASE_V1.md)

## Product lane: research-evidence release

Kaskad is a documentation-first mathematical research repository for the Vyunenko Theory of K3 and its rigorous extensions. Its current project contract defines mathematics as the permanent primary scope, explicitly excludes an OS/programming language/IDE/driver/general application product scope, and states that no mathematical runtime is claimed as implemented.

Accordingly, the generic backend-service lane is **not applicable** unless a separately reviewed project decision changes that boundary. Zero-touch automation here means automatic research validation, reproducibility, evidence collation, documentation checks and packaging of a traceable research snapshot—not inventing a backend.

## Authoritative gates

The existing `project-contract.json` defines the research release gates. Automation must preserve at least:
- mathematical semantics review and proof status, including explicit open obligations;
- exact reference vectors and independent tests;
- numerical error contracts and reproducible computational artifacts;
- documentation, attribution and migration review;
- cross-domain typing and provenance;
- preservation of canonical K3 invariants and the separation of proof, computation, experiment, implementation and recognition statuses.

## Existing automation to reuse

- `.github/workflows/ci.yml` — Python compilation, reference vectors and property tests.
- `.github/workflows/foundation-validation.yml` and the theorem/model-specific validation workflows.
- `.github/workflows/scientific-review-gate.yml` — independent scientific review.
- `.github/workflows/project-contract.yml`, repository-quality and structure workflows.
- `.github/workflows/verified-auto-merge.yml` — protected mainline policy; it is not a substitute for scientific proof review.

## Research integrity boundary

A numerical experiment cannot prove a universal theorem. A finite fixture cannot justify an unbounded mathematical claim. An open proof obligation must remain open. External scientific recognition is a separate status and cannot be inferred from repository CI. The release package must retain exact source revision, reference vectors, test data, computational environment, limitations, proof status and provenance.

## Zero-touch blocker policy

The system may automatically assemble and validate a research candidate when its declared gates pass. It must stop for unresolved semantics, missing exact vectors, failed independent tests, unreviewed attribution or an approval required by the scientific policy. It must not create a software backend to satisfy a generic template.
