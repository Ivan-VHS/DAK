# DAK Component Fabric v1

## Purpose

DAK Component Fabric (DCF) is the repository-level composition catalogue for frameworks, subsystems, services, adapters, applications and developer tools. It gives the repository one explicit place to answer:

- which components exist and which source paths own them;
- what kind of component each entry represents;
- which versioned contracts it exposes or consumes;
- what other components must be present before it can be integrated;
- whether the source is implemented, partial, specified or only pinned externally.

DCF does not replace the owning frameworks, kernel modules, service implementations, application manifests or the repository federation registry. It links those existing sources into one dependency model.

## Architecture

The subsystem has four parts:

| Part | Location | Responsibility |
|---|---|---|
| Canonical catalogue | `catalogs/dak-component-fabric.v1.json` | Component identities, paths, maturity, contracts and dependencies |
| Machine-readable contract | `schemas/dak-component-fabric.v1.schema.json` | Registry structure and fixed safety flags |
| Python coordinator | `dak/component_fabric/` | Registry loading, validation, filtering and dependency planning |
| Bounded C planner | `foundation/component_fabric.c`, `include/dak/component_fabric.h` | Allocation-free topological planning for native callers |

The seven layers are contracts, foundation, policy, services, surfaces, integration and tooling. A component has one primary layer and one explicit kind. Cross-layer composition happens only through declared dependencies and versioned contracts.

## Dependency and authority rules

1. A component ID is stable, lowercase and unique.
2. Every dependency must name another registered component.
3. Dependency cycles, self-dependencies and duplicate edges are invalid.
4. A dependency plan places prerequisites before their consumers and is deterministic for a fixed registry.
5. A plan is descriptive. It does not initialise services, load libraries, build source trees, execute applications or perform privileged actions.
6. External repositories remain independently versioned. Their source pins, licenses and runtime boundaries remain owned by the federation records.
7. Reaper owns its language and toolchain; DAK owns DAK-specific OS policy; Pytyliki supplies bounded native mechanisms; OPlague remains read-only inspection; VentuSample retains audio and DSP ownership.
8. Kernel mechanisms, hosted applications, mobile PWA surfaces and policy specifications remain distinct maturity domains.

Both the registry and every component set `automatic_build=false` and `automatic_execution=false`. Runtime loading is globally disabled. The C API is fixed-capacity and allocation-free; it accepts at most 64 descriptors and eight dependencies per descriptor. The Python registry accepts at most 128 entries.

## Maturity labels

- **implemented** — the DCF implementation and its focused tests exist. This label does not certify every component listed by the catalogue.
- **partial** — real code or a versioned contract exists, but the subsystem is not a complete production capability.
- **specified** — contracts or policy are present, while a complete runtime implementation is not established.
- **source-pinned** — an external repository is pinned as source; DCF does not build or execute it.

These labels are deliberately conservative. A schema, policy file, workbench or imported source tree is not evidence that a service is running in the DAK kernel.

## Commands

From the repository root:

```sh
python -m dak.component_fabric validate
python -m dak.component_fabric validate --check-paths
python -m dak.component_fabric list
python -m dak.component_fabric list --kind subsystem
python -m dak.component_fabric plan desktop-framework
python -m dak.component_fabric plan --json
dak-component-fabric validate
```

The `--check-paths` option checks local source paths. External-project entries are excluded because a Git submodule may be intentionally uninitialised in a source-only checkout.

A targeted plan includes the requested component and the transitive closure of its declared dependencies. With no component IDs, `plan` returns the full registry in stable dependency order.

## Native API

`dak_component_fabric_build_plan` accepts a caller-owned descriptor array and output buffer. It checks identifier syntax, duplicate IDs, invalid dependency references, duplicate/self dependencies, fixed limits and graph cycles. On success, `ordered_indices` refers to entries in the caller's original array.

The API performs no allocation or I/O and has no relationship to kernel module loading. It can be used by a host coordinator or a separately reviewed native integration without granting component code new authority.

## Verification

```sh
python -m unittest tests.test_component_fabric -v
python -m dak.component_fabric validate --check-paths
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The Python tests cover catalogue integrity, local path references, dependency closure, stable ordering, filtering, unknown IDs, cycles, path traversal and disabled auto-execution. The native test covers deterministic ordering, missing dependencies, cycles, duplicate identifiers, malformed IDs and fixed-capacity limits.
