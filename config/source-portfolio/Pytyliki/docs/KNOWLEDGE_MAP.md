# Pytyliki — knowledge map

This is the reader-facing index for the repository's living textbook. Source code, contracts, examples and test results remain authoritative; the map connects the canonical material and makes its learning order explicit.

## Reading routes

- Newcomer: overview → first build → architecture → processor domain → this map.
- Contributor: architecture → processor domain → documentation rules → engineering acceptance → changelog.
- Maintainer: architecture → processor domain → documentation rules → stage acceptance → changelog.

The machine-readable document graph is [graph.json](../.knowledge/graph.json). Learning routes are defined in [curriculum.yaml](../.knowledge/curriculum.yaml), and domain terminology is recorded in [glossary.toml](../.knowledge/glossary.toml).

## Canonical material

- [Project overview](../README.md)
- [Getting started](../GETTING_STARTED.md)
- [Architecture](../ARCHITECTURE.md)
- [Processor engineering report](PROCESSOR_ENGINEERING_REPORT.md)
- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Repository engineering completeness profile](REPOSITORY_ENGINEERING_COMPLETENESS_V1.md)
- [Change history](../CHANGELOG.md)

## Local knowledge CLI

The repository includes a dependency-light command-line tool:

~~~sh
python tools/repository_knowledge.py verify
python tools/repository_knowledge.py paths
python tools/repository_knowledge.py map
python tools/repository_knowledge.py search "measurement"
~~~

The verifier checks that graph nodes point to real files, graph edges reference known nodes, every learning path uses known nodes, and every glossary term has a name and definition. Search runs locally over Markdown documentation. Python 3.11 or newer is needed for the standard-library TOML reader.

## Maintenance rule

When a canonical document moves, update this map and the graph in the same change. A specification or planned feature must not be described as an implemented capability without implementation and verification evidence.
