# Mora System Atlas v1

## Purpose

System Atlas is the single visual map of the DAK component landscape inside Mora. It projects the existing DAK Component Fabric registry into one navigable surface instead of maintaining a second component catalogue.

It answers five practical questions:

1. Which system components are registered?
2. Which architectural layer owns each component?
3. Which prerequisites and consumers connect it to the rest of the system?
4. What maturity does the authoritative catalogue claim?
5. What dependency order is required for a selected component?

## Source of truth and data flow

The canonical source remains \`catalogs/dak-component-fabric.v1.json\` and its schema. System Atlas fetches that file read-only, validates the schema version, layer and component identities, dependency references, maturity values and fixed safety switches, then derives a display model in memory.

The view contains seven ordered layers:

- contracts;
- foundation;
- policy;
- services;
- surfaces;
- integration;
- tooling.

A component appears once, in its declared layer. Its inspector lists prerequisites, dependents, provided capabilities, contracts and source paths. Dependency planning computes the transitive prerequisite closure and emits a deterministic topological order.

No new source ownership is introduced. Component Fabric remains the catalogue and dependency planner; Mora remains the presentation shell.

## Interaction model

- Search across names, IDs, descriptions, source paths, contracts and provided capabilities.
- Filter by architectural layer and catalogue maturity.
- Select a component to open its inspector.
- Follow dependency and dependent chips to navigate the graph.
- Build a prerequisite plan for the selected component.
- Reset filters and selection to the desktop composition entry point.

The view is read-only. It does not edit registry entries, create dependency edges or write to source files.

## Maturity and evidence vocabulary

The UI displays the registry value verbatim: \`implemented\`, \`partial\`, \`specified\` or \`source-pinned\`.

These are catalogue maturity labels, not live process states. In particular, \`implemented\` describes the state of the Component Fabric subsystem as a whole; it does not mean every component in the registry is implemented, started, loaded by the kernel or qualified on hardware.

System Atlas does not poll CPU, memory, processes, services, drivers, kernel state or hardware sensors. Missing runtime telemetry is not turned into a green indicator. A future live adapter must use versioned, provenance-aware evidence and show unknown separately from healthy.

## Safety and execution boundary

The registry policy is fail-closed: runtime loading, automatic builds and automatic execution must all remain false. Atlas validation rejects a registry that relaxes those switches, contains duplicate IDs, has unknown dependencies or contains a dependency cycle.

The dependency plan is informational only. The panel never builds, imports, loads, launches, installs, grants capabilities or performs privileged operations. External workbenches remain independently owned user-space projects and keep their existing native confirmation path.

## Implementation

- Browser preview: \`mora/system-atlas.js\`
- Mora window and registration: \`mora/app.js\`, \`mora/index.html\`, \`mora/apps.json\`
- Shared visual rules: \`mora/styles.css\`
- Offline shell cache: \`mora/service-worker.js\`
- Automated contract tests: \`tests/system_atlas.test.mjs\`

Run the tests from the repository root:

~~~sh
npm test
~~~

Validate the underlying component catalogue and local source paths:

~~~sh
python -m dak.component_fabric validate --check-paths
~~~

## Acceptance criteria

- The Atlas reads the canonical Component Fabric registry; it does not maintain a duplicate catalogue.
- Every registered component is represented exactly once under its declared layer.
- Dependency links are navigable in both directions.
- Search and layer/maturity filters update the visible graph.
- A selected component produces a stable prerequisite order with dependencies before consumers.
- Unknown dependencies, cycles, duplicate IDs and relaxed execution policy fail closed.
- The panel makes no claim that a catalogue entry is a running kernel service or hardware-qualified feature.
- The Mora service worker caches the Atlas module and releases the previous scoped shell cache.
