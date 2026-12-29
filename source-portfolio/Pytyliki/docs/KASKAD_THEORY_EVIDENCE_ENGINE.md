## Purpose

Define Pytyliki's bounded, native evidence-engine responsibility in the PytyRe/Kaskad automated theory-improvement system. This is an integration contract, not a claim that Kaskad-specific endpoints are implemented.

## Role

Pytyliki is the deterministic computational and corpus-evidence side of the system. Reaper owns semantic interpretation, theory transformations, proof-obligation generation, and orchestration. Pytyliki must not become an autonomous theorem authority.

## Native responsibilities

1. Read a frozen repository snapshot with explicit root and path allow-list.
2. Compute content identities and build an incremental index of source documents, claims, schemas, reference vectors, and cross-references.
3. Emit stable source spans and structural facts for Reaper's typed theory IR.
4. Verify versioned data envelopes and reject unknown fields when strict mode is enabled.
5. Run exact integer and rational checks, reference vectors, boundary cases, and bounded finite-model enumeration.
6. Compare candidate results with canonical vectors and produce explicit counterexample witnesses when a finite witness is found.
7. Measure cold/warm time, memory, work counts, cache hit rates, and deterministic worker allocation.
8. Serialize a versioned evidence envelope that Reaper can validate without trusting free-form output.

## Evidence API contract

The proposed interface family is versioned as `pytyliki.theory-evidence.v1`:

- `snapshot_open`: open an immutable revision snapshot; read-only capability only.
- `index_build`: build or incrementally update a content-addressed source/claim index.
- `source_scan`: return structural nodes, stable spans, and cross-reference records.
- `exact_check`: execute an explicitly typed exact arithmetic or algebraic check.
- `finite_check`: enumerate a declared finite carrier under explicit cardinality and step budgets.
- `vector_check`: run versioned canonical reference vectors and boundary fixtures.
- `benchmark`: measure a declared operation and return raw measurements, not a universal performance claim.
- `evidence_export`: emit the canonical evidence envelope and source checksums.

Every request must include interface version, request identity, snapshot identity, resource budgets, and an explicit operation. Every response must include input hash, implementation/build identity, result classification, limits consumed, exact witness or failure, and serialization version.

## Hard boundaries

- No source rewriting, Git mutation, branch creation, PR submission, or main-branch writes.
- No network access, automatic dependency installation, executable discovery, or implicit library loading.
- No unbounded parsing, enumeration, recursion, or allocation.
- No float-based substitution for an exact integer/rational obligation.
- No promotion of theorem or independent-review status from computational success.
- No interpretation of a finite-model pass as a universal proof.
- No change to K3 positional semantics: radix 1000, coefficients 0..999, separator `k`, position indices, and explicit zero groups remain exact data.

## Runtime and language boundary

Use the existing Pytyliki native codebase and its documented native ABI conventions. Reaper is the only source-level orchestration language for the theory pipeline. The interface may use versioned structured data as a wire format; structured data is not an executable extension language.

The integration must not depend on Python, JavaScript/Node, Rust, C++, Java, shell scripts, or another application/runtime language. Pytyliki's currently documented C11 core is its native implementation; this does not authorize a separate generic C application layer outside Pytyliki's repository and contracts.

## Performance model

- Hash once, reuse across fast/deep jobs, and invalidate by dependency.
- Keep structural scanning cheap and incremental.
- Run independent exact/finite checks in deterministic bounded partitions.
- Stop expensive work at the earliest failed prerequisite.
- Preserve enough raw measurements to compare versions without overstating speedups.
- Cache keys include snapshot hash, operation version, interface version, and Pytyliki build identity.

## Delivery gates

1. Publish the versioned request/response schema and ABI conformance vectors.
2. Implement read-only snapshot and source indexing.
3. Add exact-check and finite-check adapters with explicit bounds.
4. Add deterministic evidence serialization and cross-version rejection tests.
5. Connect to Reaper only after the Reaper-native client and runtime pass their own conformance suite.
6. Run end-to-end Kaskad cases against a frozen revision and compare every result with the current trusted reference vectors.
7. Retire legacy checks only after parity evidence exists.

## Acceptance

The integration is ready when identical inputs produce identical evidence bytes; path escapes and capability escalation are rejected; resource limits are enforced; exact/boundary/differential tests pass; every finite result declares its carrier; and Reaper can validate all evidence envelopes without using an external runtime.

## Status

**PARTIAL — first native snapshot-manifest slice implemented.**

The C11 module `src/theory_evidence.h` / `src/theory_evidence.c` now provides a bounded, read-only snapshot envelope for caller-supplied bytes: repository/revision identity, allow-listed relative paths, stable SHA-256 per source, canonical path ordering, a deterministic chained manifest digest, mutation detection, and deterministic JSON export. The ABI vectors are in `tests/test_theory_evidence.c`.

Important boundary: this module does not open files, resolve symlinks, enumerate a repository, access Git, or modify source. A trusted host adapter must obtain the bytes from an immutable revision using a root- and symlink-safe read-only capability. The broader source scanner/index, exact and finite check executors, measurement/worker model, Reaper client, and end-to-end Kaskad activation remain pending. A sealed snapshot is evidence of input identity, not a mathematical proof.
