# Reaper + Pytyliki migration boundary for computational support

**Migration workstream:** `RPR-PYT-MIGRATION-2026` · **Slice:** `MIG-07`  
**Status:** scoped boundary; the mathematical corpus is explicitly not being rewritten as a software product.

## Permanent project identity

Kaskad remains a mathematical research corpus and documentation-first theory repository. Its primary research objects are definitions, axioms, claims, theorems, proofs, counterexamples, mathematical notation, bibliographic sources and reproducible research records. It is not an OS, IDE, programming language, application or general-purpose software product.

The migration applies only to optional executable support tools used for exact arithmetic, finite verification, reference-vector processing, source indexing, evidence validation and reproducible experiment support.

## Language boundary

- Reaper may own optional workflow orchestration, typed research-record validation, domain-specific input adapters and deterministic report assembly.
- Pytyliki may own optional native exact arithmetic, bounded finite enumeration, numerical kernels and reproducible data processing.
- Mathematical notation and domain-specific formal languages remain mathematical source material. They are not to be flattened into a single Reaper surface grammar or rewritten merely to satisfy a source-extension policy.
- Markdown, LaTeX, BibTeX, citation records, JSON schemas/data and scientific figures are not executable application-language implementations.
- Python and JavaScript/MJS validators/generators in the research tooling tree are migration candidates only after their behavior has an exact Reaper/Pytyliki replacement and verified output parity.

## Baseline source inventory

The 2026-11-29 recursive `main` tree contains 231 entries: 133 `.md`, 32 `.json`, 10 `.py`, 10 `.mjs`, one `.sh`, citation metadata, schemas, figures and the research corpus. The repository's `project-contract.json` explicitly classifies the primary language as `mathematical-documentation-first` and executable tools as optional supporting instruments.

Relevant computational support includes the `src/kaskad_k3/` modules, `research/nijenhuis/symbolic.py`, its tests, scripts for claim/dependency validation, crosswalk generation and foundation checks, and schema/claim registries.

## Migration table

| Current support area | Target owner | Required transition |
|---|---|---|
| Exact arithmetic and finite numeric kernels | Pytyliki | Preserve integer/rational semantics, overflow rules, exact vectors and deterministic outputs |
| Symbolic/domain-aware workflow orchestration | Reaper | Preserve domain-specific notation and typed input boundaries; do not introduce a universal notation |
| Claim registries and research-record contracts | Reaper | Typed validation of status, assumptions, dependencies, sources and proof/evidence links |
| Finite verification and reference-vector computation | Pytyliki + Reaper | Pytyliki computes bounded exact results; Reaper records context, scope and epistemic status |
| Python symbolic prototypes and Python tests | Reaper/Pytyliki | Port only supporting algorithms with differential/reference tests; retain mathematical examples as source data |
| MJS validators and graph generators | Reaper | Reaper-native validation/reporting and deterministic graph data; preserve generated graph meaning and provenance |
| Markdown, LaTeX, BibTeX, citation files and research prose | No language migration | Preserve the scientific corpus, authored terminology, notation, proofs, citations and source provenance |

## Non-negotiable mathematical safeguards

- Never rewrite a theorem, proof, axiom, definition or research claim as part of a programming-language migration.
- Computation and finite verification do not replace proofs. An automated validator cannot establish mathematical truth.
- Keep epistemic statuses orthogonal: axiom, definition, assumption, lemma, theorem, corollary, conjecture, counterexample, finite exhaustive verification, computational observation, empirical observation, numerical estimate, heuristic, rejected, conditional result, research program and speculative model remain distinct.
- Preserve exact arithmetic for discrete core statements; floating-point computations must be explicitly labelled as approximations, with units, rounding mode and error bounds.
- Require deterministic seeds, PRNG identifiers, dataset checksums, source revision identifiers and machine-readable evidence for experiments.
- Preserve independent axiomatics and theories. A domain-specific notation or grammar may remain heterogeneous; do not impose a shared surface language when only shared semantics or data interchange are needed.
- Preserve author attribution, citations, licenses and provenance. Third-party classical results remain attributed to their original sources.

## Acceptance gates

1. Each executable support file is classified as Reaper, Pytyliki, generated data or retired; scientific prose and mathematical source artifacts are excluded from code deletion.
2. Every ported calculator has exact integer/rational reference vectors and boundary/overflow tests.
3. Every generator/validator produces byte-stable or semantically identical output against pinned examples before the previous implementation is retired.
4. Research claim, dependency and crosswalk validators preserve all IDs, dependencies, source links and epistemic labels.
5. Tests distinguish computation from proof and never upgrade a conjecture or finite observation to a theorem.
6. Reaper/Pytyliki support tooling runs from a clean checkout without Python/MJS/Node/shell program dependencies.
7. Documentation explicitly says which support tools are implemented and which proof obligations remain open.

**Completion statement:** MIG-07 protects Kaskad's mathematical identity. Only optional executable support tools are in scope; the scientific corpus remains unchanged.