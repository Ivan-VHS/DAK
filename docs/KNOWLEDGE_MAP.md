# DAK — knowledge map

This is the reader-facing index for the DAK living engineering handbook. It connects the OS architecture, boot path, kernel contracts and desktop/runtime surfaces while keeping their maturity boundaries explicit.

## Reading routes

- Newcomer: overview → build instructions → architecture → kernel and boot-stage contracts → this map.
- Kernel contributor: architecture → kernel specification → native contract evidence → test and review rules.
- Platform maintainer: capability ledger → boot evidence → ABI and compatibility records → release/change history.

The machine-readable [document graph](../.knowledge/graph.json), [learning paths](../.knowledge/curriculum.yaml) and [glossary](../.knowledge/glossary.toml) form the local knowledge index.

## Canonical material

- [Project overview](../README.md)
- [Getting started](../GETTING_STARTED.md)
- [Architecture](../ARCHITECTURE.md)
- [Kernel architecture](DAK_KERNEL_ARCHITECTURE_V2.md)
- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Engineering completeness profile](REPOSITORY_ENGINEERING_COMPLETENESS_V1.md)
- [Change history](../CHANGELOG.md)

## Local knowledge CLI

~~~sh
python tools/repository_knowledge.py verify
python tools/repository_knowledge.py paths
python tools/repository_knowledge.py map
python tools/repository_knowledge.py search "boot handoff"
~~~

The verifier checks local document paths, graph relationships, learning paths and glossary entries. Search runs offline over Markdown. Python 3.11 or newer is required for the standard-library TOML reader.

## Maintenance rule

Do not conflate a host desktop preview with a kernel-native desktop session, a declared capability with an implementation, or a compile result with a boot-tested platform feature. Preserve each stage's machine configuration, test output and maturity status as evidence.
