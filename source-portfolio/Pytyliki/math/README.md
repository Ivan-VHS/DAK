# Pytyliki mathematical and measurement specifications

Pytyliki's mathematical layer defines numerical and measurement contracts used by the C11 workstation. It is not a second programming language and it does not authorize hardware operations.

## Canonical sources

- [Architecture](../docs/ARCHITECTURE.md) — module ownership and observation flow.
- [PFL Dependency Language v1](../docs/PFL_DEPENDENCY_LANGUAGE_V1.md) — typed dependency graph, provenance and pure derivation.
- [Benchmark Statistics](../docs/BENCHMARK_STATISTICS.md) — statistical method and repeatability.
- [Memory Arena](../docs/MEMORY_ARENA.md) — bounded memory ownership and allocation contracts.

## Selective algorithm references

Use `@math-ref MATH-PYTYLIKI-<DOMAIN>-<NNN>` for non-trivial numerical, graph, memory or benchmark algorithms. A reference records input domain, assumptions, exact/approximate arithmetic, units, overflow behavior, resource bounds, owning C11 API and reference vectors. Simple getters, CLI output and UI callbacks do not need theorem IDs.

For an observation graph (G=(V,E)), edge identity and the input/output types must be explicit. A pure derived node consumes validated TRACE records and caller-supplied constants; it must not poll hardware during graph evaluation. Deterministic topological evaluation requires cycle rejection and a stable ordering rule.

Benchmark summaries must keep sample count, units, estimator and run conditions explicit. Statistical output is descriptive evidence for that workload and machine; it is not a universal processor ranking. SIMD and optimized paths must be compared with a scalar/reference path within the documented numeric error budget.

- [Capacitor energy recovery v1](capacitor-recovery-v1.md) — energy conservation, units, limits and regenerative recovery assumptions.

## Verification boundary

C11 tests and sanitizers verify executable cases. A finite property-style loop can exercise ranges, overflow, determinism and graph invariants but does not establish a universal theorem. Physical hardware access remains capability-gated and read-only under the current product contract.
