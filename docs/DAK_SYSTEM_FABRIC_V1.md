# DAK System Fabric v1

## Purpose

System Fabric is the federation view inside Mora's existing MoonTreach System Intelligence Center. It makes the DAK modular monolith legible: canonical OS components, imported first-party workbenches, source provenance, ownership, runtime boundaries and intended integration routes appear in one workspace without pretending they are one executable or one privilege domain.

## Placement

Open **MoonTreach → Экосистема**. The view is a sixth tab alongside the overview, 13-component OS map, failure forecast, improvements queue and update control. It does not create a second desktop shell or a competing control centre.

## Sources of truth

- \`federation/repositories.v4.json\` remains the only authority for upstream repository identity, pinned commit, source path, license, responsibility, build system and runtime boundary.
- \`desktop/federation-catalog.v1.json\` adds only DAK-owned routing metadata: which existing system component a workbench is intended to cooperate with, the purpose of that route, the adapter maturity and execution policy.
- The versioned JSON Schema in \`schemas/dak-system-fabric-catalog.v1.schema.json\` defines the catalog contract.

Pinned commits are never copied into the routing catalog. The view resolves the source facts from the v4 registry at runtime and validates both documents before rendering. Every repository link targets its pinned source commit.

## Module routing

| Workbench | Intended DAK surfaces | Boundary |
|---|---|---|
| Pytyliki | Drivers, CI / Evidence | Read-only host and device evidence; bounded benchmarks |
| Reaper | ABI, Runtime, Toolchain | User-space language/compiler and developer tools |
| OPlague | Drivers, Security | Read-only device, package, SBOM and signature inspection |
| VentuSample | Runtime, Mora Desktop | User-space audio/DSP workbench; no kernel audio driver |
| Kaskad | Runtime, Toolchain | User-space mathematical research and exact computation |
| SAM | Delivery, CI / Evidence | Permission-bounded GitHub delivery orchestration |
| Potreby | Mora Desktop | Unprivileged game, explicitly launched through the approved app path |
| DIND | Toolchain, Mora Desktop | Production work orders; execution requires a separately approved host adapter |

The routes describe intended composition points, not active IPC links. A route becomes a verified integration only after its adapter contract, native Host registration and health evidence are delivered.

## State semantics

- **SOURCE · PRESENT** means the pinned source project is represented in the v4 source portfolio. It says nothing about successful build or runtime launch.
- **Нативная связь не подтверждена** is the current adapter state for all eight modules. No native adapter or live service handshake is inferred from the imported source tree.
- Future adapter states are \`contract-verified\`, \`host-connected\` and \`health-checked\`. The catalogue may report them only when matching versioned evidence exists; a manual label change alone is not an implementation.
- A project is never shown as healthy because a source directory exists. Runtime health remains owned by the native Host snapshot and module lifecycle service.

## Trust and execution policy

All module entries use \`execution_policy = explicit-user-action\` and \`auto_execute = false\`. Opening the view reads static JSON metadata only. It does not build, execute, install, load, grant capabilities to, or contact an imported workbench.

Any future launch integration must:
1. resolve the approved executable under the trusted DAK root;
2. bind launch requests to a manifest version and source provenance;
3. request only the capabilities registered for that app;
4. require a user action and native Host authorization;
5. keep user-space projects outside kernel/driver authority;
6. report lifecycle and health from the real Host, including unavailable and blocked states.

The catalog validator rejects unknown project IDs, missing/duplicate modules, non-canonical source URLs, malformed pinned SHAs, unknown DAK component references, unverified adapter status changes and automatic execution flags. UI text is escaped before rendering.

## Verification

The Mora contract test suite includes:
- exactly eight mappings to the v4 pinned source registry;
- rejection of unknown component routes;
- rejection of duplicate and missing modules;
- rejection of any implicit/automatic execution policy;
- a render test asserting source presence is distinct from runtime connection;
- HTML escaping for registry-derived content.

The existing CI job \`moontreach-mora-center\` already runs \`node --check desktop/moontreach-center.mjs\` and \`node --test tests/moontreach-center.test.mjs\`, so the new contract tests join the existing gate.

## Current maturity

**Implemented in this branch:** catalog/schema, validated registry joining, interactive module cards and detail view, pinned source links, responsive Signal Modern styling and contract tests.

**Not implemented by this change:** native service adapters for the eight projects, inter-process transport, runtime lifecycle management or live per-workbench health telemetry. These require separate bounded integrations and must not be inferred from the UI.
