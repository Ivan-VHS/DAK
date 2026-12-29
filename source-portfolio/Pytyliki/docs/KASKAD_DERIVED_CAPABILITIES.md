# Kaskad-derived mathematical capabilities for Pytyliki

**Status:** the bounded K3 integer slice is implemented in `src/k3.c` and `pytyliki-k3`; the remaining evidence-engine capabilities below are still roadmap items until separately implemented and tested.

## Product goal

Turn Kaskad's exactness, boundary analysis and evidence provenance into practical C11 numerical and systems diagnostics. Pytyliki remains a bounded local measurement and inspection toolkit.

## Proposed capabilities

### 1. Exact reference arithmetic

**Implemented subset:** a standalone C11 K3 module parses and formats strict canonical radix-1000 integers and performs checked signed addition, subtraction and multiplication in the `int64` domain. Syntax, overflow and output-capacity failures have explicit statuses; there is no heap allocation or arbitrary-precision claim. See [K3 bounded native engine v1](KASKAD_K3_BOUNDED_NATIVE_V1.md). **Pending:** bounded rational operations, denominator normalization and division-by-zero contracts.

### 2. Domain-aware numerical reports

Every metric declares its input domain, units, valid range, algorithm, precision assumptions and failure/unknown states. Separate exact values, floating-point estimates and measured observations.

### 3. Boundary and counterexample suite

Extend tests with zero, sign changes, minimum/maximum values, near-overflow inputs, degenerate vectors/matrices, singular forms and invalid dimensions. Each fixture identifies the property it challenges.

### 4. Benchmark evidence envelope

Attach CPU/topology context, compiler/build flags, workload parameters, run count, warm-up policy, summary statistics and source revision to benchmark output. Comparisons must disclose non-equivalent machines and conditions.

### 5. Dependency-aware validation

Connect schemas, C ABI records, source diagnostics, tests and documentation through stable IDs. Detect stale ABI evidence and missing negative tests when a public contract changes.

## Engineering constraints

- Keep C11 core, caller-owned buffers and explicit capacity checks.
- Avoid undefined behavior, signed overflow and unchecked pointer arithmetic.
- Do not turn benchmark results into universal rankings or mathematical proofs.
- Keep hardware discovery read-only; no CPU tuning, firmware writes, driver installation or implicit tool execution.
- No hidden network access or unbounded allocation.

## Delivery slices

1. **Completed for strict K3 integers:** signed-int64 domain and status codes; arbitrary-precision and rational profiles remain out of scope.
2. **Implemented and under CI verification:** checked K3 parse/format/add/subtract/multiply, canonical grammar negatives, overflow and round-trip tests.
3. Pending: domain/unit metadata for one numerical report family.
4. Pending: benchmark provenance extensions.
5. Pending: ABI/schema dependency validation in CI.

## Acceptance

All arithmetic has explicit bounds and error behavior; sanitizer and CTest coverage includes negative cases; benchmark output is reproducible enough to interpret; exact, estimated and measured values remain distinct.
