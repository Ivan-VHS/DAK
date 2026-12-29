# Repository Engineering Completeness Profile — Kungen

**Repository:** [Ivan-VHS/Kungen](https://github.com/Ivan-VHS/Kungen)  
**Profile status:** baseline adopted on an integration branch; merge and green CI are required before treating it as part of `main`.  
**Project scope:** KUNGEN Karate-dō: an authorial neo-modern Okinawan Shotokan school with a digital handbook, method, education, practice and safety materials.

This profile turns the repository-wide 0→100 engineering standard into a local, inspectable acceptance map. It is an index and control document, not a replacement for the architecture, implementation, safety, research or release specifications owned by this project.

## Canonical entry points

- [Project overview](https://github.com/Ivan-VHS/Kungen/blob/main/README.md)
- [Architecture](https://github.com/Ivan-VHS/Kungen/blob/main/ARCHITECTURE.md)
- [Getting started and build instructions](https://github.com/Ivan-VHS/Kungen/blob/main/GETTING_STARTED.md)
- [Version history](https://github.com/Ivan-VHS/Kungen/blob/main/CHANGELOG.md)
- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Machine-readable completeness contract](https://github.com/Ivan-VHS/Kungen/blob/main/repository-completeness.v1.json)
- [Executable profile validator](https://github.com/Ivan-VHS/Kungen/blob/main/tools/verify_repository_completeness.py)

Build and test commands remain owned by the project getting-started guide and native CI workflows. This profile deliberately does not invent replacement commands or claim that a command was run locally.

## Living knowledge engine

Документация школы дополнена локальной картой знаний:

- [Карта знаний](KNOWLEDGE_MAP.md) — маршруты по доктрине, методике, учебной программе и безопасности.
- [Граф документов](https://github.com/Ivan-VHS/Kungen/blob/main/.knowledge/graph.json), [учебные маршруты](https://github.com/Ivan-VHS/Kungen/blob/main/.knowledge/curriculum.yaml) и [глоссарий](https://github.com/Ivan-VHS/Kungen/blob/main/.knowledge/glossary.toml).
- [Knowledge CLI](https://github.com/Ivan-VHS/Kungen/blob/main/tools/repository_knowledge.py) — автономная проверка карты и поиск по учебнику.

Проверка: `python tools/repository_knowledge.py verify`. Учебная программа записана в формате YAML 1.2 (JSON-подмножество), поэтому отдельная YAML-библиотека не требуется. Интерактивные упражнения и прогресс обучения добавляются только там, где они поддерживают реальные образовательные и безопасностные требования школы.

## Project map

The directories below are the current architectural landmarks, not a mandate to flatten or rename the codebase:

- [`docs/`](../docs/)
- [`data/`](../data/)
- [`templates/`](../templates/)
- [`tools/`](../tools/)

Project boundary and evidence rule: The handbook must distinguish documented historical facts, traditional terminology and the school's authorial developments. Do not claim an ancient genealogy or formal affiliation that the project does not establish; training and partner-work materials remain governed by their explicit safety requirements.

## Operational standard

### 1. Living handbook and source of truth

Documentation is versioned with code. The README is the portal; the architecture and getting-started guides describe the actual project; the local documentation standard delegates common editorial and maturity rules. Examples must be extracted from or tested against real implementations before being labelled executable. A proposed design, roadmap item or specification is not evidence of implementation.

### 2. Navigation and information architecture

Every new subsystem must be reachable from the project documentation index or the owning subsystem document. Keep one canonical explanation per contract and link to it rather than copying it into multiple files. Update links and navigation in the same change that moves or renames a document.

### 3. Branches, review and integration

Use one focused branch per coherent change (`feat/*`, `fix/*`, `refactor/*`, `docs/*`, `chore/*`). A change is integration-ready only after its relevant project checks, documentation checks and review requirements pass. Merge automation may request auto-merge; GitHub repository rules and required checks remain authoritative. This profile does not assert that branch protection has been configured.

### 4. Strengthening existing implementation

Before changing a behavior, identify its owner and current tests. Preserve public contracts, bounds, error behavior, data formats and project-specific safety boundaries. Prefer a small compatible change with regression coverage over a broad rewrite. Consolidate duplicate logic only when ownership and semantics are equivalent.

### 5. Verifiability

Use the existing project-native CI, static analysis, unit/integration tests, conformance checks and domain-specific evidence. Documentation links and this profile's required paths are checked by the new lightweight validator. That validator checks repository structure only; it does not replace product tests, security review, reproducibility evidence or domain-specific qualification.

### 6. Stage closure: what “100%” means

100% is scoped to a named development stage, not to the lifetime of the project. Close a stage only when:
- every feature promised for that stage has an implementation owner and acceptance evidence;
- applicable tests, static checks and reproducibility checks pass;
- documentation, navigation and examples match the current implementation;
- version and release notes identify the delivered state;
- temporary files, dead links and unexplained stubs are removed or explicitly tracked;
- remaining work is recorded as future scope rather than hidden inside a “complete” claim.

### 7. Versioning and releases

Maintain the changelog with user-visible and contract-level changes. Use the version/tag policy already enforced by the project release workflow. Breaking changes, migrations, compatibility boundaries and build artifacts must be described in the owning release documentation. A tag or successful publication job does not by itself prove functional completeness.

### 8. Additional materials, graphics and design

Keep schemas, fixtures, research records, ADRs, reference data, diagrams and templates beside their owning documentation area. Prefer source-controlled diagrams where they improve reviewability. Interfaces and visual assets must follow the project's existing design and accessibility contracts; this profile introduces no competing palette or component library.

### 9. Micro-tools and local automation

Small tools belong in the existing `tools/` area (and `scripts/` where present). Each tool must have a bounded responsibility, deterministic output where practical, explicit read/write behavior, useful exit codes and a documented invocation. Avoid adding a dependency-heavy tool for a check that can be done with the standard library or an existing project tool.

## Existing automated gates

The following workflows are the current project-owned checks. Their presence is structurally verified; their latest run result must be checked in GitHub Actions for the branch or commit being accepted.

### Verification
- [`.github/workflows/validate-docs.yml`](https://github.com/Ivan-VHS/Kungen/blob/main/.github/workflows/validate-docs.yml)

### Publication and releases
- [`.github/workflows/publish-handbook.yml`](https://github.com/Ivan-VHS/Kungen/blob/main/.github/workflows/publish-handbook.yml)

### Governance and merge control
- [`.github/workflows/merge-conveyor.yml`](https://github.com/Ivan-VHS/Kungen/blob/main/.github/workflows/merge-conveyor.yml)

## Acceptance procedure

1. Read the project-specific entry points above before changing architecture or public behavior.
2. Update the owning specification, implementation and tests together.
3. Run the relevant project-native commands from `GETTING_STARTED.md` and the matching CI workflows.
4. Run `python tools/verify_repository_completeness.py` to validate this map, its path references and its local handbook links.
5. Review the diff for scope, security, licensing, compatibility, naming and documentation drift.
6. Merge only when the pull request's required checks and review policy are satisfied; record the shipped change in `CHANGELOG.md`.

## Scope and limits

A passing profile check proves only that the declared entry points, directories, workflows and handbook links exist. It does **not** prove that every subsystem is complete, that every test passes, that all publications are reproducible or that external repository settings are configured. Those claims require current, commit-specific evidence from the relevant gates.

The machine-readable contract is [`repository-completeness.v1.json`](https://github.com/Ivan-VHS/Kungen/blob/main/repository-completeness.v1.json); the validator is [`verify_repository_completeness.py`](https://github.com/Ivan-VHS/Kungen/blob/main/tools/verify_repository_completeness.py). Update this profile and the manifest whenever a canonical path or workflow changes.
