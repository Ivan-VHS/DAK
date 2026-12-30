# Native language policy: Reaper and Pytyliki

**Status:** migration required; native-only target adopted, legacy implementation not yet removed.  
**Policy version:** 1.0.0  
**Scope:** all executable source, computation, validation, test, generation, synchronization and review logic in Kaskad.

## 1. Normative rule

The only permitted native implementation languages for Kaskad are:

- **Reaper** — canonical mathematical and domain implementation language.
- **Pytyliki** — native verification, bounded tooling and systems-support language, using its canonical upstream language/toolchain contract.

Python and JavaScript are prohibited for new or retained Kaskad-owned implementation logic. The prohibition covers production modules, mathematical kernels, test code, test runners, CI validators, generators, synchronization tools, review gates, examples, prototypes, build scripts and mandatory development tools.

The policy also excludes TypeScript and alternate JavaScript module formats. A file rename, generated wrapper or indirect invocation does not make prohibited implementation logic native.

Markdown, mathematical notation, JSON data, JSON Schema and declarative GitHub Actions YAML are repository/document formats, not native implementation languages. Workflow steps may invoke the native Reaper/Pytyliki toolchains and ordinary version-control commands, but must not embed substantive project logic in another scripting language. External platform actions are not Kaskad-owned source; they must not become a substitute for Kaskad domain logic.

## 2. Canonical responsibility split

| Area | Target owner | Required boundary |
|---|---|---|
| K3 exact arithmetic, parsing, normalization and mathematical operators | Reaper | Exact integer/rational semantics, explicit domains and typed errors |
| Mathematical model execution and formal examples | Reaper | Canonical source and reproducible inputs |
| Claim/dependency graph, registry and contract validation | Pytyliki, with Reaper-owned mathematical semantics | Native validator; preserve stable JSON contracts and error identities |
| Reference vectors and conformance suite | Reaper + Pytyliki | Shared versioned data; independent implementations where meaningful |
| Exact symbolic research | Reaper, with a Pytyliki native verification substrate | No hidden dependency on a foreign symbolic runtime |
| CI and repository checks | Reaper/Pytyliki native executables | CI orchestrates binaries; it does not carry project algorithms |
| GitHub review/synchronization integrations | Native implementation only after explicit network/effect contracts exist | Least privilege, fail-closed behavior, auditable evidence |

This split does not authorize a second implementation to silently redefine the mathematics. Reaper owns canonical mathematical semantics; Pytyliki may independently verify contracts and results against stable vectors.

## 3. Existing migration inventory on the inspected baseline

The current `main` tree contains **27 prohibited-language source files**: 12 Python files and 15 JavaScript module files.

### Python (12)

- `src/kaskad_k3/__init__.py`
- `src/kaskad_k3/core.py`
- `src/kaskad_k3/right_zero_words.py`
- `src/kaskad_k3/terminal.py`
- `scripts/validate_k3_claim_graph.py`
- `tests/test_core.py`
- `tests/test_k3_claim_graph.py`
- `tests/test_right_zero_words.py`
- `tests/test_terminal.py`
- `tests/test_vectors.py`
- `research/nijenhuis/symbolic.py`
- `research/nijenhuis/tests/test_symbolic.py`

### JavaScript modules (15)

- `.github/scripts/pno-independent-review.mjs`
- `.github/scripts/pno-independent-review.test.mjs`
- `scripts/generate-k3-claim-dependency-graph.mjs`
- `scripts/sync_vyunenko_docs.mjs`
- `scripts/validate-foundation.mjs`
- `scripts/validate-framework-mathematics.mjs`
- `scripts/validate-gauss-sea.mjs`
- `scripts/validate-integer-multiplicity-evidence.mjs`
- `scripts/validate-k3-contract.mjs`
- `scripts/validate-kaskad-konyaev-crosswalk.mjs`
- `scripts/validate-leibniz-kaskad-crosswalk.mjs`
- `scripts/validate-omega-framework.mjs`
- `scripts/validate-scientific-review-gate.mjs`
- `scripts/validate_book_edition.mjs`
- `tests/framework-mathematics.test.mjs`

### Legacy manifests and runtime wiring

- `pyproject.toml`
- `research/nijenhuis/requirements.txt`
- GitHub Actions workflows currently invoke the legacy runtimes and scripts. They must be migrated together with the source they call.

The inventory is a baseline record, not a claim that these files have already been removed.

## 4. Migration gates

A legacy file may be deleted only after its replacement passes all applicable gates:

1. **Semantic parity:** the Reaper/Pytyliki implementation preserves the existing contract, exact arithmetic, error behavior, validation scope and output format.
2. **Evidence parity:** existing reference vectors, claim IDs, diagnostics, proof-status distinctions and negative cases remain available.
3. **Independent verification:** native tests do not merely call the implementation under test; independent checks compare both implementations against the canonical mathematical contract during migration.
4. **CI parity:** every workflow calling the legacy file has been moved to the native executable or removed with an explicit rationale and replacement control.
5. **Dependency closure:** no package manifest, lockfile, runtime setup or mandatory contributor instruction installs or invokes the prohibited runtimes.
6. **Reproducibility:** clean checkout builds and verifies using the documented Reaper/Pytyliki toolchain versions only.
7. **Removal audit:** a repository-wide tracked-file scan finds no prohibited source extensions or prohibited-language runtime manifests.

Deleting legacy code before these gates pass is not an acceptable migration: it would remove existing verification coverage rather than replace it.

## 5. Upstream toolchain prerequisites

The baseline documentation of Reaper states that its compatibility runtime is still implemented using Python and that native AOT currently covers only a restricted scalar subset. The documented unsupported areas include collection pipelines, modules, decimals, dynamic dispatch and other constructs used by broader tooling. Kaskad therefore must not claim a fully native Reaper execution path until the required semantics are available without that compatibility runtime.

The inspected Pytyliki repository provides a C11 core and native CLI; the inspected tree does not yet expose a canonical standalone Pytyliki source-language file format for Kaskad programs. Its role and invocation contract must be specified by Pytyliki before Kaskad adopts it as a source-language runtime.

These are upstream readiness constraints, not permission to retain foreign-language Kaskad implementations indefinitely. They define the work required to complete the migration safely.

## 6. Migration order

1. Freeze introduction of new prohibited-language implementation files.
2. Close the Reaper native execution and exact-mathematics prerequisites.
3. Define the Pytyliki source/validator contract and native invocation interface.
4. Port K3 core, terminal operators and word operations; preserve exact conformance vectors.
5. Port claim graph, contract, foundation, framework, research and book validators.
6. Port document synchronization and independent-review behavior only after explicit native network/effect contracts and least-privilege tests exist.
7. Switch CI workflows and remove obsolete runtime setup.
8. Remove legacy source files, package manifests and tests only after parity gates pass.
9. Enable a repository-wide zero-legacy-file gate and update every README, contributor guide, project contract and quality record.

## 7. Completion criteria

The target state is reached only when all of the following are true:

- no Kaskad-owned Python or JavaScript source remains;
- no mandatory Python/JavaScript runtime or package dependency remains;
- all former responsibilities have native Reaper/Pytyliki replacements or an explicitly approved non-code platform capability;
- all migrated workflows pass on a clean checkout;
- the KVA verification architecture has native exact, symbolic, finite-enumeration and regression checks;
- the repository-wide language audit reports zero prohibited files and zero mandatory runtime references.

**Current status: NOT COMPLETE.** The baseline still contains the 27 legacy source files and their runtime wiring. This policy and the new-file guard establish the migration boundary; they do not represent completed removal.
