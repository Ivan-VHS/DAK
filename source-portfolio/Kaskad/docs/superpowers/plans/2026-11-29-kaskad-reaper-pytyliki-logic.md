# Kaskad → Reaper + Pytyliki Logic Bridge Implementation Plan

> **For agentic workers:** Use the executing-plans workflow. Steps use checkbox syntax for tracking.

**Goal:** Formalize the complete Kaskad corpus as typed, traceable logic and implement its canonical computational kernel in Reaper and Pytyliki without changing K3 semantics.

**Architecture:** Kaskad remains the mathematical source of truth and owns the corpus manifest, semantic contract, claim statuses, and source-to-backend traceability. Reaper receives a pure, expression-oriented symbolic layer for K3 objects and proof/evidence structures. Pytyliki receives a deterministic caller-buffer C11 kernel for exact radix-1000 arithmetic and validation. Shared vectors and contract metadata prevent drift.

**Tech Stack:** Reaper .rpr; Pytyliki C11, CMake, CTest; versioned JSON contracts and schemas; Markdown specifications.

**Spec:** docs/KASKAD_REAPER_PYTYLIKI_FORMALIZATION.md

## Global Constraints

- K3 radix is exactly B=1000; coefficients are integers in [0,999].
- Text is most-significant group first; in-memory coefficient vectors are least-significant group first.
- k is a lexical group separator, never the radix, multiplier, or generic structure delimiter.
- A final k represents exactly one implicit least-significant zero group.
- Canonical zero is the one-element vector [0]; positive canonical vectors have a non-zero most-significant group.
- Keep canonical vectors, raw coefficient vectors, lexical words, ordered expression trees, and evaluated integer values as distinct types and levels.
- Preserve operand order and expression provenance even when numeric evaluation is commutative.
- Do not promote conjectures, proposed extensions, simulations, or computational checks into proved theorems.
- Reaper modules must be native .rpr logic; Pytyliki modules must be C11. Do not add Python production implementations or Python test runners.
- Pytyliki APIs use caller-owned buffers, explicit capacities, deterministic behavior, no hidden allocation, and unchanged outputs on validation or capacity failure.
- Preserve source provenance, licensing, historical artifacts, and editorial/book traceability; do not pretend non-mathematical assets are executable mathematics.
- Changes land through separate reviewable PRs for Kaskad, Reaper, and Pytyliki; do not commit directly to main.

## Review Focus

- Non-canonical words: reject leading-zero groups, empty groups, repeated separators, and explicit final zero groups without terminal-separator form.
- Positional zeros: never drop internal or low-order zero groups; interpret terminal k as exactly one low-order zero.
- Arithmetic boundaries: carry, borrow, multiplication carries greater than one, zero, and insufficient output capacity.
- Structure/value distinction: equal numeric values must not erase distinct ordered expression trees or source traces.
- Epistemic boundaries: a validator or successful computation must not claim to prove an unproved mathematical statement.

---

### Task 1: Canonical corpus inventory and bridge contract

**Files:**
- Create: docs/KASKAD_REAPER_PYTYLIKI_FORMALIZATION.md
- Create: docs/KASKAD_CORPUS_TRANSFER_MANIFEST.v1.json
- Create: formal/kaskad-language-bridge.v1.json
- Create: formal/kaskad-language-bridge.v1.schema.json
- Modify: formal/README.md, docs/INDEX.md, README.md

**Interfaces:**
- Consumes: every path in the Kaskad default-branch recursive Git tree, pinned to its source commit.
- Produces: one versioned bridge contract and one manifest entry for every inventoried file, each with source role, target logic domains, and honest transfer status.

- [ ] Enumerate the complete Kaskad Git tree and pin the source commit.
- [ ] Classify every path as mathematical source, claim/evidence register, schema/vector, implementation/test, automation, book/editorial, provenance, or visual asset.
- [ ] Define the bridge contract and JSON Schema.
- [ ] Validate that every inventoried path appears exactly once and every target domain is known.
- [ ] Link the formalization entry point from repository navigation.

### Task 2: Reaper-native K3 symbolic kernel

**Files:**
- Create: selfhost/kaskad/k3_core.rpr
- Create: selfhost/kaskad/k3_arithmetic.rpr
- Create: examples/kaskad_k3.rpr
- Create: native regression coverage under the repository's existing Reaper test conventions

**Interfaces:**
- Consumes: the canonical bridge contract and K3 definitions.
- Produces: low-to-high array-based K3 operations with explicit OK/ERR results, plus structural operations that do not conflate value equality and ordered-tree equality.

- [ ] Define canonical/raw vector predicates and normalization.
- [ ] Implement compare, add, subtraction with explicit underflow policy, multiplication by convolution and carry, and radix shift.
- [ ] Implement strict word parsing/formatting only after the runtime's string primitives have been confirmed.
- [ ] Add runnable Reaper examples and regression vectors.
- [ ] Verify using the Reaper runtime/CI; do not mark runtime behavior tested without an execution result.

### Task 3: Pytyliki C11 K3 arithmetic kernel

**Files:**
- Create: src/kaskad_k3.h
- Create: src/kaskad_k3.c
- Create: tests/test_kaskad_k3.c
- Modify: CMakeLists.txt

**Interfaces:**
- Consumes: shared bridge contract and K3 reference vectors.
- Produces: public pl_k3_* APIs over caller-owned group buffers; no heap allocation and no mutation on invalid input/capacity errors.

- [ ] Write tests first for canonical vectors, comparison, carry, borrow, convolution/carry, shift, parse, format, aliasing, and insufficient capacity.
- [ ] Implement the smallest API that satisfies the tests.
- [ ] Register source, header installation, and CTest target in CMake.
- [ ] Run focused K3 tests and the full Pytyliki CTest suite; record actual output.

### Task 4: Cross-language conformance and expansion gates

**Files:**
- Create: shared K3 conformance vectors and Reaper/Pytyliki conformance notes.
- Modify: Kaskad bridge contract and manifest as capabilities are completed.
- Create: follow-up plans for Ω logic, proof/evidence logic, graphs/geometry, integral operators, combinatorics, and research-specific extensions.

**Interfaces:**
- Consumes: both backend kernels and the Kaskad source manifest.
- Produces: a machine-checkable list of parity cases and per-domain maturity states.

- [ ] Compare both implementations against the same vectors.
- [ ] Add property-level tests for value preservation, normalization idempotence, arithmetic laws, and structural non-equivalence.
- [ ] Formalize remaining corpus domains one bounded module at a time.
- [ ] Keep unsupported or conjectural items explicitly pending rather than filling gaps with guessed semantics.

## Coverage and handoff

A file appearing in the manifest means it is inventoried and assigned a formalization route; it does not mean its complete contents have already been translated into executable logic. A domain advances to implemented only after its definitions, invariants, proof/evidence status, backend code, and conformance tests are present.