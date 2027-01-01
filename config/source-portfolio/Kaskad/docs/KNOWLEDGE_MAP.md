# Kaskad — knowledge map

This is the reader-facing index for the Kaskad living research textbook. It connects definitions, algebraic foundations, proofs, counterexamples, computational experiments and published explanations without conflating their evidentiary status.

## Reading routes

- Newcomer: project overview → first build → architecture → K3 canonical foundations → this map.
- Research contributor: definitions → proof obligations → counterexamples → formal and computational checks → review process.
- Maintainer: claim registry → evidence status → reproducibility and scientific review → release history.

The [document graph](../.knowledge/graph.json), [learning paths](../.knowledge/curriculum.yaml) and [glossary](../.knowledge/glossary.toml) are locally verifiable.

## Canonical material

- [Project overview](../README.md)
- [Getting started](../GETTING_STARTED.md)
- [Architecture](../ARCHITECTURE.md)
- [K3 canonical foundations and algebra](K3_CANONICAL_FOUNDATIONS_AND_ALGEBRA.md)
- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Engineering completeness profile](REPOSITORY_ENGINEERING_COMPLETENESS_V1.md)
- [Change history](../CHANGELOG.md)

## Local knowledge CLI

~~~sh
python tools/repository_knowledge.py verify
python tools/repository_knowledge.py paths
python tools/repository_knowledge.py map
python tools/repository_knowledge.py search "counterexample"
~~~

The verifier checks source paths, graph edges, learning routes and glossary entries. Search works offline over Markdown. Python 3.11 or newer is required for the standard-library TOML reader.

## Research integrity rule

A definition, conjecture, theorem, counterexample, finite experiment and explanatory analogy are different artifact types. A finite search may discover evidence or a counterexample; it does not establish an unrestricted theorem. Every proof claim must remain connected to its formal statement and review status.
