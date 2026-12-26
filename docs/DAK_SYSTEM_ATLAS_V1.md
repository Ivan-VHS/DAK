# DAK System Atlas v1

**Purpose:** one read-only integration view for the DAK source portfolio, interface contracts, and Mora workbench registries.

System Atlas is a companion surface for Mora System Control Center. It does not replace the existing native Qt Control Center and does not claim to be a live kernel or device monitor.

## What it composes

The page reads four existing registries from the DAK repository:

| Source | Responsibility |
|---|---|
| \`federation/repositories.v4.json\` | Canonical source portfolio, immutable pins, ownership, build systems, and runtime boundaries |
| \`federation/integration-graph.v1.json\` | Declared producer/consumer interfaces, transports, maturity and evidence artifacts |
| \`federation/mora-workbenches.v1.json\` | Local Mora workbench entries |
| \`federation/mora-external-workbenches.v1.json\` | External workbench references |

No new copy of these registries is created. The view joins them at read time.

## What the screen exposes

1. **Execution spine:** boot/platform → kernel → DABI64/contracts → user services → Mora → applications/workbenches.
2. **Source portfolio:** projects, paths, pins, domains, build systems and runtime boundaries.
3. **Interface ledger:** producer → consumer, contract identifier, transport, evidence references and declared maturity.
4. **Consistency audit:** source-pin divergence, projects without an interface edge, and differences between workbench catalogues.

Pin drift and registry coverage differences are reported, not silently repaired. A project without an interface edge is not automatically defective; it is simply not represented by that graph.

## Maturity and safety

- \`implemented_interop\` means the integration graph declares implemented interoperability; it is not a runtime health probe.
- \`policy_adapter_only\` and \`specified_only\` remain visibly distinct from implemented interop.
- \`external_reference_only\` is a reference, not proof of an installed or launchable application.
- A workbench registry entry is not proof that its binary is built, installed or executable.
- The page performs no builds, launches, driver installs, device mutations, telemetry polling or capability grants.
- The page is a registry snapshot. It does not sample kernel health, CPU load, memory pressure or hardware state.

Host tools, research environments, media workbenches and game applications remain user-space projects. The visual integration does not flatten privilege or ABI boundaries.

## Run locally

From the DAK repository root:

\`\`\`sh
python -m http.server 8080 --directory .
\`\`\`

Open:

\`\`\`text
http://localhost:8080/control-center/system-atlas.html
\`\`\`

The browser fetches the JSON registries over HTTP. Opening the HTML directly with \`file://\` is not supported because browser fetch policies may block local JSON requests.

The existing Control Center browser preview links to System Atlas. The native Qt Control Center remains available through Mora Native Desktop → **SYSTEM CONTROL**.

## Verify

With Node.js 22:

\`\`\`sh
node --test tests/system-atlas.test.mjs
\`\`\`

The test verifies registry composition, pin-drift detection, an unlinked project, workbench matching, maturity mapping and rejection of unknown schema versions.

## Deliberate next boundary

This first slice gives the ecosystem one inspectable product surface backed by its current registries. It does not yet add an RPC service, native Qt graph renderer, live CI connector or runtime service-health provider. Those additions should consume the same versioned contracts rather than introduce a competing registry.
