# Mora System Fabric v1

## Purpose

System Fabric is the composition view inside Mora's existing MoonTreach System Intelligence Center. It brings three independently maintained catalogues into one inspectable surface:

- `federation/repositories.v4.json` — pinned source repositories, provenance, licenses, build systems, runtime boundaries and tracked-tree inventories.
- `.architecture/system-capabilities.v1.json` — evidence-graded system readiness controls, verification references and explicit limitations.
- `desktop/system-apps.json` — the browser-desktop app catalogue and declared maturity of each panel.

The page is a read-only projection. It does not replace any of those catalogues or introduce a fourth registry that would need to be kept in sync.

## User experience

Open Mora → System Intelligence → **System Fabric**.

The view presents one composition root followed by three connected layers:

1. **Source portfolio** — each project shows its domain, responsibility, pinned source commit, license, build system, inventory and runtime boundary. The commit link opens the exact upstream revision.
2. **Mora experience** — each registered application shows its category, panel entry and maturity. The catalogue currently declares browser-desktop panels; native process launch remains explicitly not implemented.
3. **Readiness ledger** — each capability control shows its authoritative status, assessment, first stated limitation and links to evidence and verification paths.

A single search field filters the cards across all three layers. The refresh action reloads the source catalogues without reloading or changing the MoonTreach Host snapshot.

## Contracts and validation

`desktop/system-fabric.mjs` owns only the projection and its boundary validation. It rejects:

- unsupported schema versions or missing catalogues;
- duplicate or malformed stable IDs;
- repository URLs that do not match the declared canonical GitHub repository;
- commit identifiers whose length does not match the declared SHA-1 or SHA-256 object format;
- unsafe or non-portfolio source paths;
- non-boolean or enabled automatic build/execute flags;
- inconsistent source inventory counts;
- unknown readiness statuses or dangling source-group references;
- evidence paths containing traversal segments;
- app catalogues that claim native process launch is implemented.

All displayed text is escaped before entering the DOM. Catalogue fetches are same-origin, read-only GET requests with `no-store`; project source files are never imported as executable modules.

## Interpretation rules

A pinned source tree is not a claim that the project has been built, installed, ported to the DAK ABI or integrated into the kernel. A Mora panel is not a native process. A capability status is read from the readiness ledger, not inferred from file presence. Missing evidence remains visible as missing rather than being converted into a success state.

Runtime telemetry, forecasts, update staging and rollback remain in the existing MoonTreach Host contract and retain their independent capability checks. System Fabric does not expose privileged actions.

## Verification

The focused contract suite is `tests/system-fabric.test.mjs`. The normal repository Node test command includes it automatically:

```sh
npm test
```

The tests cover source schema validation, stable IDs, SHA/object-format matching, safe paths, explicit no-auto-execution policy, same-origin catalogue loading, failed fetch behavior, HTML escaping and the retry state.
