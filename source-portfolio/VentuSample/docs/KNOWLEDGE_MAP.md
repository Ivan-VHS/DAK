# VentuSample — knowledge map

This is the reader-facing index for the VentuSample living textbook. It connects the audio engine, production workflow, deterministic render contracts and release evidence.

## Reading routes

- Newcomer: project overview → first build → architecture → creative session and rendering → this map.
- Contributor: DSP/audio architecture → creative session contract → documentation rules → engineering acceptance.
- Maintainer: determinism and native audio evidence → release checks → changelog.

The [document graph](../.knowledge/graph.json), [learning paths](../.knowledge/curriculum.yaml) and [glossary](../.knowledge/glossary.toml) are machine-readable and locally verifiable.

## Canonical material

- [Project overview](../README.md)
- [Getting started](../GETTING_STARTED.md)
- [Architecture](../ARCHITECTURE.md)
- [Creative session specification](VENTUSAMPLE_CREATIVE_SESSION_V1.md)
- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Engineering completeness profile](REPOSITORY_ENGINEERING_COMPLETENESS_V1.md)
- [Change history](../CHANGELOG.md)

## Local knowledge CLI

~~~sh
python tools/repository_knowledge.py verify
python tools/repository_knowledge.py paths
python tools/repository_knowledge.py map
python tools/repository_knowledge.py search "render session"
~~~

The verifier checks document nodes, relationships, learning paths and glossary entries. Search works locally over Markdown documentation. Python 3.11 or newer is required for the standard-library TOML reader.

## Maintenance rule

A repeatability claim must identify the seed or deterministic input contract, settings, implementation version and any platform-dependent tolerance. Preserve original sample provenance and licensing information; a style profile is a parameter set, not a promise to clone a specific artist or recording.
