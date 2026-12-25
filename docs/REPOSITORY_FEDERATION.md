# Duck repository federation

Duck federates specialist repositories through three deliberately separate source layers. Each upstream repository keeps its own Git history, release cadence, build system, contributors and license notices.

## The three layers

| Layer | Path | Authority | Mutation rule |
|---|---|---|---|
| Upstream source | \`ecosystem/<Repository>\` | Exact pinned Git submodules for Pytyliki, Reaper, OPlague and VentuSample | Advance only by reviewed commit-pin update; never use \`--remote\` |
| Federation contracts | \`federation/\` | Duck-owned manifests, schemas, source references, relationship graph and integration evidence | Normal Duck commits; no duplicate upstream source checkouts |
| Duck-owned overlays | \`projects/<id>\` | Local adapters, compatibility patches, integration code, app code and tests | Preserve local changes; upstream sync must never overwrite these trees |

The canonical machine-readable authority is \`federation/repositories.v2.json\`, validated by \`schemas/repository-federation.v2.schema.json\` and \`tools/federate_repositories.py\`. The old \`repositories.v1.json\` is retained as a historical migration record only; it is not loaded by current tooling.

## Upstream repositories

| Upstream checkout | Duck-owned overlay | Project | Domain | License |
|---|---|---|---|---|
| \`ecosystem/Pytyliki\` | \`projects/pytyliki\` | [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | C11 processor and host systems workstation | MIT |
| \`ecosystem/Reaper\` | \`projects/reaper\` | [Reaper](https://github.com/Ivan-VHS/Reaper) | Language, reference runtime, IDE and toolchain | Apache-2.0 |
| \`ecosystem/OPlague\` | \`projects/oplague\` | [OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only device and driver evidence workstation | Apache-2.0 |
| \`ecosystem/VentuSample\` | \`projects/ventusample\` | [VentuSample](https://github.com/Ivan-VHS/VentuSample) | C++20 procedural audio and offline DSP | Apache-2.0 |

Kaskad is an independent mathematics-first repository, not a Duck source submodule. \`projects/kaskad\` remains a Duck-owned local integration tree; its upstream history stays in [Kaskad](https://github.com/Ivan-VHS/Kaskad).

## Checkout and validation

First checkout:

~~~sh
git clone --recurse-submodules https://github.com/Ivan-VHS/DAK.git
cd DAK
python tools/federate_repositories.py status
~~~

Existing checkout:

~~~sh
python tools/federate_repositories.py validate
python tools/federate_repositories.py status --json
python tools/federate_repositories.py sync
python -m unittest tests.test_repository_federation -v
~~~

The validator checks:
- v2 schema invariants, exact source IDs, canonical URLs, 40-character pins, licenses and dependency graph;
- a one-to-one mapping between \`.gitmodules\` and the four \`ecosystem/*\` registry entries;
- each Gitlink SHA against the v2 manifest;
- the absence of Gitlinks under \`federation/\` and anywhere outside \`ecosystem/\`;
- the presence of each \`projects/*\` overlay as a normal Git tree, not a submodule.

The sync command runs \`git submodule sync --recursive\` and \`git submodule update --init --recursive\` without \`--remote\`. It does not copy, replace or reset files under \`projects/\` or \`federation/\`. Before syncing it refuses to proceed when an initialized upstream checkout has local modifications or untracked files.

## Host workbench launch boundary

The Qt host-native Mora shell has explicit per-launch entry points for the four federated workbenches. It uses a fixed ID allowlist and fixed relative executable/script locations beneath the validated Duck checkout. It does not execute manifest strings, build missing projects, use a shell command line or elevate privileges.

- Reaper Studio and OPlague use an already installed host Python runtime to open their upstream user-space applications.
- Pytyliki is launched only when its Windows GUI target exists; the portable C11 command-line utility is not represented as a GUI.
- VentuSample is launched only when an existing Qt desktop executable is found; the workbench stays offline-first.

Each launch is an explicit user action with a confirmation prompt. This is a development/host integration only; it does not replace the missing Duck process model, syscall ABI, capability enforcement, service supervisor, native filesystem or compositor. A successful host launch is not evidence that a project runs inside the Duck kernel session.

## Ownership and safety boundaries

- **Pytyliki** owns processor mechanisms and bounded benchmark/profile evidence. Duck calls narrow versioned interfaces or consumes JSON reports; no implicit clocks, voltage, affinity, fan-curve or firmware writes.
- **Reaper** owns language semantics and user-space tooling. Its native-workbench status does not make imported interpreters or programs kernel code.
- **OPlague** owns read-only device, package and driver evidence. Device matches are candidates, not permission to install a driver.
- **VentuSample** owns audio generation and offline DSP. Its optional Reaper integration is not a boot dependency. Real-time audio and device access require a separate reviewed service contract.
- **Kaskad** owns mathematical definitions, proofs, claims and epistemic status. Reaper may coordinate typed exchange metadata; it does not become the owner of mathematical truth.

Every upstream \`LICENSE\` and its notices remain in the original checkout. Validate licensing and per-asset provenance before redistribution. The Potreby upstream license remains \`NOASSERTION\` until its own provenance record establishes otherwise.

## Cross-repository interfaces

\`federation/integration-graph.v1.json\` remains the source of truth for cross-repository artifacts, schema versions, exact pins, licenses, transports and maturity. A specified or metadata-only edge is not proof of runtime interoperability.

Preferred integration order is versioned JSON first, narrow C ABI second, and IPC only after Duck has a process model, capabilities, resource quotas, cancellation and audit. Never flatten submodules into the kernel tree or copy upstream implementation code into Duck-owned overlays without a reviewed provenance and compatibility decision.
