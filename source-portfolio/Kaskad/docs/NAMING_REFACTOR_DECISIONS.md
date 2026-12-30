# Naming Refactor Decisions

**Scope:** focused naming batch for the Kaskad reference-support layer and repository automation.  
**Standard:** [Infernal Style naming standard](INFERNAL_NAMING_STANDARD.md).  
**Compatibility rule:** no public package path, persisted identifier, script entry point, or serialized field is removed in this batch.

This record documents the A/B/C alternatives actually considered for each changed name. Infernal vocabulary is rejected where it would claim stronger behavior than the implementation provides.

## 1. Claim review planner

| Field | Decision |
|---|---|
| Existing name | `build_proof_frontier` |
| A — Minimalist | `build_review_frontier` |
| B — Infernal | `adjudicate_claim_review` |
| C — Domain | `plan_claim_review_frontier` |
| Selected | `build_review_frontier` |
| Rationale | The function computes an ordered frontier for review tasks from declared dependency and evidence-status metadata. It does not adjudicate a claim, validate a proof, or establish theoremhood. The selected name states the produced review structure without overstating its authority. |
| Risk / invariant | Reject malformed registries, repeated or self dependencies, unknown IDs and cycles; preserve each input evidence status and do not mutate the input. A closed prerequisite means only a definition is available or a catalogue-integrity check has passed. |
| Compatibility | Keep `build_proof_frontier` as an identity alias. Keep the package import and result identifier `kaskad.proof-frontier.v1`. |

## 2. Private K3 magnitude formatter

| Field | Decision |
|---|---|
| Existing name | `_format_positive_groups` |
| A — Minimalist | `_format_magnitude_groups` |
| B — Infernal | `_seal_magnitude_groups` |
| C — Domain | `_format_radix_magnitude_groups` |
| Selected | `_format_magnitude_groups` |
| Rationale | The helper formats a magnitude representation and handles zero as well as positive values. “Positive” excludes zero; “seal” would imply a finality or integrity guarantee it does not provide. The fixed radix is already supplied by the module context. |
| Risk / invariant | Keep the same validation of integer groups, group range, trimming of high zero groups, and canonical zero rendering. |
| Compatibility | Private identifier only; all local call sites are updated. No public API or textual K3 representation changes. |

## 3. Ecosystem documentation synchronizer

| Field | Decision |
|---|---|
| Existing path | `scripts/sync_vyunenko_docs.mjs` |
| A — Minimalist | `scripts/sync-docs.mjs` |
| B — Infernal | `scripts/bind-vyunenko-docs.mjs` |
| C — Domain | `scripts/sync-vyunenko-docs.mjs` |
| Selected | `scripts/sync-vyunenko-docs.mjs` |
| Rationale | The script prepares and opens documentation-sync pull requests for dependent repositories. “sync-docs” is too broad; “bind” does not describe the externally visible operation. |
| Risk / invariant | The synchronizer is write-capable only when its explicit Actions token is present. The documented repositories, paths, markers and pull-request behavior remain unchanged. |
| Compatibility | Keep the former underscore path as a forwarding entry point; update the workflow to the canonical path. |

## 4. Book edition validator and assembler

| Field | Decision |
|---|---|
| Existing path | `scripts/validate_book_edition.mjs` |
| A — Minimalist | `scripts/check-edition.mjs` |
| B — Infernal | `scripts/seal-book-edition.mjs` |
| C — Domain | `scripts/validate-book-edition.mjs` |
| Selected | `scripts/validate-book-edition.mjs` |
| Rationale | The script validates the edition passport, sources, rights metadata and inclusion modes; in build mode it also assembles a review manuscript and provenance manifest. It does not cryptographically seal or publish an edition. |
| Risk / invariant | Preserve path traversal prevention, source hashes, identity checks, edition status, output containment under `book/build/` and read-only `--check` behavior. |
| Compatibility | Keep the previous underscore path as a forwarding entry point; update the book workflow. |

## 5. Repository structure validator

| Field | Decision |
|---|---|
| Existing path | `scripts/verify_repository_structure.sh` |
| A — Minimalist | `scripts/check-layout.sh` |
| B — Infernal | `scripts/seal-repository-layout.sh` |
| C — Domain | `scripts/verify-repository-structure.sh` |
| Selected | `scripts/verify-repository-structure.sh` |
| Rationale | The script checks required repository files, directories and index links. It does not seal a repository or prove its mathematical correctness. “check-layout” is less explicit about scope. |
| Risk / invariant | Keep repository-specific required paths and link checks unchanged. The validator remains read-only and exits nonzero on missing requirements. |
| Compatibility | Keep the old shell path as an exec wrapper; update the repository-structure workflow and structure profile. |

## 6. Review-frontier test module

| Field | Decision |
|---|---|
| Existing path | `tests/test_proof_frontier.py` |
| A — Minimalist | `tests/test_review_frontier.py` |
| B — Infernal | `tests/test_adjudication_frontier.py` |
| C — Domain | `tests/test_claim_review_frontier.py` |
| Selected | `tests/test_review_frontier.py` |
| Rationale | The tests exercise review queue ordering, blocked prerequisites and preservation of status metadata, not proof construction. The selected name matches the new function while retaining Python's `snake_case` convention. |
| Risk / invariant | This is a path-only rename of the existing legacy test module, not a new test runner or new implementation layer. Test cases continue to check the same behavior and add an identity-alias assertion. |
| Compatibility | Update the test inventory and architecture map. No production import path depends on the test filename. |

## 7. Names deliberately retained

| Existing name | A / B / C alternatives considered | Decision and rationale |
|---|---|---|
| `src/kaskad_k3/proof_frontier.py` | A `review_frontier.py`; B `adjudication_frontier.py`; C `claim_review_frontier.py` | **Retain existing path.** The module is already an import path in the legacy package. Rename the function additively and preserve the old function alias rather than breaking imports or introducing a second legacy Python module. |
| `kaskad_k3` / distribution `kaskad-k3` | A `k3`; B `infernal-k3`; C `vyunenko-k3` | **Retain.** Established import/distribution identity and package metadata; no meaningful clarity gain outweighs ecosystem and install compatibility. |
| `src/kaskad_k3/core.py` | A `integer_arithmetic.py`; B `radix-forge.py`; C `k3_arithmetic.py` | **Retain.** The module currently owns more than arithmetic: parsing profiles, normalization, serialization, divisibility and exact operations. A narrower name would misstate its current scope; split it only with a separately justified API migration. |

## 8. Verification requirements

- Search for old and new function/helper names across code, tests and documentation.
- Confirm legacy function aliases and script wrappers resolve to the canonical implementations.
- Confirm all three first-party workflows use the canonical kebab-case paths.
- Run the existing legacy conformance test suite and the repository's relevant GitHub Actions.
- Review JSON/schema/serialized outputs and mathematical source files for unintended changes.
- Do not claim proof validation from a passing software test or repository gate.
