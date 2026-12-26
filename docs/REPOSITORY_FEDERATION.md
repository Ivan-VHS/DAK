# DAK source portfolio federation

DAK now defines one eight-repository source portfolio. The upstream repositories remain independent Git repositories: their histories, default branches, licenses, hidden tracked files, tests, workflows, assets and build systems are preserved. DAK owns the integration contracts and adapters; it does not flatten peer source into kernel or desktop directories.

## Complete source set

| Source | Responsibility | License | Pinned checkout |
|---|---|---|---|
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | C11 host/processor inventory, profiling, benchmarks and systems utilities | MIT | ecosystem/Pytyliki |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Language, compiler/runtime, CLI, Studio, LSP/DAP and toolchain | Apache-2.0 | ecosystem/Reaper |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only device, driver-package and GPU evidence | Apache-2.0 | ecosystem/OPlague |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | C++20 audio/sample generation and offline DSP | Apache-2.0 | ecosystem/VentuSample |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | Mathematical research corpus, exact computation and K3 positional system | Apache-2.0 | ecosystem/Kaskad |
| [SAM](https://github.com/Ivan-VHS/SAM) | Safe GitHub auto-merge policy, queue and audit control plane | Apache-2.0 | build/federation/SAM |
| [Potreby](https://github.com/Ivan-VHS/Potreby) | Native fighting game, source snapshots, assets and content libraries | Apache-2.0 | build/federation/Potreby |
| [DIND](https://github.com/Ivan-VHS/DIND) | Reaper-native AI animation and film production work orders | Apache-2.0 | build/federation/DIND |

Kungen is not included. DAK itself is the integration host, not a peer repository.

## Why the checkout strategy is hybrid

Five upstream repositories use SHA-1 object IDs and are represented as normal Git submodules in DAK's SHA-1 superproject: Pytyliki, Reaper, OPlague, VentuSample and Kaskad.

SAM, Potreby and DIND use SHA-256 object IDs (64 hexadecimal characters). A SHA-1 superproject cannot encode those IDs as valid Git submodule gitlinks. These three sources are therefore cloned as independent, full Git repositories into the ignored local workspace build/federation/. The checkout tool verifies their SHA-256 object format, canonical origin and exact commit before reporting them ready. Their histories remain independent; the DAK tree does not invent a truncated or synthetic gitlink.

The machine-readable authority is federation/repositories.v3.json, validated by schemas/repository-federation.v3.schema.json. It records all eight exact source commits, hash formats, clone locations, licenses, upstream license filenames, responsibilities, runtime boundaries and source-tree inventory counts. The older v1/v2 registries are retained as historical migration artifacts; v3 is authoritative for the complete portfolio.

## Full checkout

For a new clone:

~~~sh
git clone --recurse-submodules https://github.com/Ivan-VHS/DAK.git
cd DAK
python tools/federate_repositories.py sync
python tools/federate_repositories.py status --json
~~~

For an existing checkout:

~~~sh
python tools/federate_repositories.py sync
python tools/federate_repositories.py status --json
python -m unittest tests.test_repository_federation -v
~~~

sync initializes the five pinned submodules and obtains the three SHA-256 repositories at their exact pinned commits. It does not use git submodule update --remote, advance to a moving branch head, build imported code or execute project entry points. It refuses to overwrite dirty or untracked work in an initialized checkout. The complete external clones are local build inputs and remain under the already ignored build/ directory.

A source checkout includes all files tracked by the upstream Git tree, including dotfiles, hidden configuration, CI workflows, tests, documentation, source, assets and history. Git does not transport untracked files that were never committed upstream. The inventory counts are a snapshot of each pinned recursive Git tree, not a claim that every feature is operational.

## Integration boundaries

- **Reaper** remains the language/compiler and developer workbench in user space. It does not become kernel code or a privileged execution environment.
- **Pytyliki** and **OPlague** provide bounded, read-only host/device evidence. A device match is not driver authorization; no clocks, voltage, firmware, device or driver writes are implied.
- **VentuSample** remains offline-first user-space audio/DSP. Real-time hardware access requires a separate reviewed service contract.
- **Kaskad** provides mathematical research, proof/counterexample records and K3 tooling; numerical experiments do not become proofs automatically.
- **SAM** remains a host-side GitHub actuator. GitHub continues to enforce approvals, rulesets and required checks; SAM does not bypass them.
- **Potreby** remains an unprivileged game application. It is not a kernel service and must be launched through the approved application path.
- **DIND** produces deterministic production work orders. A work order is not a rendered film; provider execution requires a separately installed, permissioned host adapter and media/QC evidence.

Existing DAK-owned adapters and compatibility snapshots under projects/ are not overwritten by upstream checkouts. ecosystem/ is the canonical location for source submodules; federation/ contains registries, schemas and integration evidence.

## Verification and maturity

Run:

~~~sh
python tools/federate_repositories.py validate --json
python tools/federate_repositories.py status --json
python -m unittest tests.test_repository_federation -v
~~~

The federation test validates the eight-source registry, exact hash-format policy, source locations, license declarations and .gitmodules consistency. The workflow also verifies that every local checkout is at its immutable pin.

A pinned source checkout means **source available** only. It does not claim that every program has been built, launched, integrated into Mora, tested on hardware, rendered through an AI provider, or linked into Duck's kernel. Such maturity changes require project-specific builds, tests, interfaces and runtime evidence.
