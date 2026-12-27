# Kaskad — application consolidation standard v1

**Status:** repository-specific integration contract and implementation gate. This file records the current application shape and defines how existing working parts become one coherent product without inventing backend parity.

## Product boundary

Kaskad is a mathematics-first research workbench for the K3 positional system, formal claims, proofs, counterexamples, finite computations and explanatory publications.

Consolidation means one user journey, shared contracts and clear module ownership. It does not mean merging unrelated repositories, rewriting working subsystems, or creating a generic `utils` layer.

## Unified application model

- **Canonical research corpus:** Definitions, assumptions, claims, proof records, counterexamples, citations and source documents are authoritative.
- **Exact computation:** The Python K3 reference package and finite exact arithmetic own declared finite operations.
- **Native utilities:** C11 search and bounded function-access tools are supporting adapters, not competing sources of mathematical truth.
- **Workbench:** The desktop presents navigation, exact K3 parsing/arithmetic and explicit-file search over canonical local records.
- **Publication:** The static research site and book are read-only views derived from canonical research records.

## Canonical user workflows

1. Select a mathematical object, claim or K3 value from the canonical corpus.
2. Resolve linked definitions, assumptions, dependencies, proof status and counterexamples.
3. Run exact finite operations or a declared computational experiment with inputs and algorithm version fixed.
4. Display proof evidence and computational evidence in visibly separate channels.
5. Publish a reader-facing page from reviewed source records without upgrading the epistemic status.

## Shared contracts

- Preserve the distinction between definition, assumption, theorem with proof, conjecture, independent review and finite computation.
- K3 parsing/formatting uses exact positional groups and preserves required zero groups.
- Exact integer/rational results remain exact; every approximation must state precision, units, rounding and error bounds.
- Every computational result records inputs, algorithm/version, seed where applicable and source revision.
- A software test, finite search or passing build is never promoted to a proof.

## Entry points

- `python -m pip install -e .` — Python reference package.
- `python desktop/kaskad_desktop.py` — Kaskad Workbench.
- `python -m http.server 8080 --directory site` — static research site.
- Root CMake build and CTest — native research utilities.
- `build/native/native/research_workbench/Release/kaskad_research_workbench` — native Windows research workbench target.

## State and lifecycle

Research records are versioned source artifacts. Workbench filters and search state are ephemeral. Computation artifacts bind to immutable input/source revisions. Publication output is a projection and must never overwrite canonical claims.

## Error and diagnostic contract

Use typed outcomes for malformed notation, unsupported operation, overflow/bounds, missing source, unavailable proof tool and timeout. `UNKNOWN` remains distinct from `REFUTED` and `PROVEN`.

## Security and side-effect boundary

Search and workbench operations are read-only over explicit files. Do not recursively index or rewrite the research corpus by default. Preserve attribution, citations, license and proof status. No automatic modification of axioms, theorems or proofs.

## Verification baseline

- `python -m pip install -e .`
- Run exact K3 package tests and boundary/reference vectors.
- `cmake -S . -B build && cmake --build build --parallel`
- `ctest --test-dir build --output-on-failure`
- Build/test the native Win32 workbench separately.
- Review claim/proof status transitions and publication links.

## Explicit non-goals and unqualified capabilities

- A generic productivity app or programming-language product.
- A theorem prover claim beyond the implemented proof tools.
- Treating finite enumeration as a proof of an unbounded theorem.
- Treating the website as the source of mathematical truth.

## Implementation sequence

1. Build one canonical record index that links definitions, claims, proof obligations, counterexamples, computations and publications.
2. Normalize workbench search/navigation around stable record IDs and source citations.
3. Connect exact K3 operations to the workbench through versioned requests/results without duplicating arithmetic.
4. Add provenance and status checks to every generated report/page.
5. Add end-to-end trace tests from a published statement back to its canonical research record and evidence.

## Acceptance gate

The application is consolidated only when every advertised operation has one owner, one versioned request/result contract, deterministic error behavior, an explicit state/side-effect policy, tests at module and end-to-end workflow boundaries, and documentation tied to actual supported entry points. A manifest or architecture document alone is not evidence that a runtime feature has been implemented.
