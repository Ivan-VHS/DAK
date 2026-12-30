# OPlague mathematical and evidence contracts

The mathematical layer records the relations used by inspection, matching and report analysis. It must never turn evidence into a driver-installation decision or imply that a candidate edge certifies compatibility.

## Canonical sources

- [Architecture](../docs/ARCHITECTURE.md) — ordered read-only evidence flow.
- [Device compatibility graph](../docs/DEVICE_COMPATIBILITY_GRAPH.md) — exact normalized hardware-ID candidate semantics.
- [Metric-analysis implementation](../tools/metric_analysis.py) and [tests](../tests/test_metric_analysis.py) — normalized metric comparison over supplied records.
- [Inspection bundle](../docs/CONCATENATION_ARCHITECTURE.md) — deterministic report composition.

## Selective formula traceability

Use `@math-ref MATH-OPLAGUE-<DOMAIN>-<NNN>` for non-trivial matching or metric algorithms. Each record identifies the normalization procedure, accepted identifier domain, handling of unknown/missing values, implementation owner, versioned data contract and positive/negative fixtures.

Exact-ID matching is a candidate relation over normalized identifiers. It is not a proof of package authenticity, operating-system support, publisher trust, device functionality or safe installation. Metric similarity is likewise a review aid and must not silently become a pass/fail verdict.

## Evidence boundary

A report records observations, source provenance, missing data and derived candidate relationships. A digest identifies content; a signature and publisher trust require independent verification. Property-style tests should exercise malformed inputs, identifier normalization, duplicates, unknown fields, graph repeatability and resource bounds with synthetic identifiers only.

Computational output does not authorize system mutation. OPlague remains read-only.
