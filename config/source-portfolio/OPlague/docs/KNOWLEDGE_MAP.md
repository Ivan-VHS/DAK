# OPlague — knowledge map

This is the reader-facing index for OPlague's living inspection handbook. The project is a read-only hardware and driver-package inspection tool: it does not install, load, modify or remove drivers.

## Reading routes

- Newcomer: project overview → first run → architecture → device catalog and dry-run boundary → this map.
- Contributor: architecture → inspection and evidence contract → documentation rules → engineering acceptance.
- Maintainer: evidence provenance → security boundaries → verification and release records.

The machine-readable [document graph](../.knowledge/graph.json) links canonical pages. [Learning paths](../.knowledge/curriculum.yaml) define the reading order; [glossary.toml](../.knowledge/glossary.toml) defines inspection terminology.

## Canonical material

- [Project overview](../README.md)
- [Getting started](../GETTING_STARTED.md)
- [Architecture](../ARCHITECTURE.md)
- [Device catalog and dry-run](DEVICE_CATALOG_AND_DRY_RUN.md)
- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Engineering completeness profile](REPOSITORY_ENGINEERING_COMPLETENESS_V1.md)
- [Change history](../CHANGELOG.md)

## Local knowledge CLI

~~~sh
python tools/repository_knowledge.py verify
python tools/repository_knowledge.py paths
python tools/repository_knowledge.py map
python tools/repository_knowledge.py search "signature"
~~~

The verifier checks document paths, relationships, learning paths and glossary entries. Search runs locally over Markdown documentation. Python 3.11 or newer is required for the standard-library TOML reader.

## Maintenance rule

Treat inventory observations, package declarations, signature metadata and security conclusions as separate evidence classes. Do not infer a malware verdict from a single metadata field or signature status. Update this map when a canonical document or project boundary changes.
