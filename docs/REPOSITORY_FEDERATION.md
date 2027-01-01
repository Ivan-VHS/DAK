# DAK repository federation

DAK keeps the four specialist repositories as pinned Git submodules. This gives the OS workspace a real checkout of every source project while preserving each project's own Git history, release cadence, build system, contributors and licence notices.

~~~text
source-portfolio/
  Pytyliki/
  Reaper/
  OPlague/
  VentuSample/
  Kaskad/
  SAM/
  Potreby/
  DIND/
  Noi/
  Builder-UPT/
  Kungen/
~~~

When materialized successfully, this is a file-level source import, not a Git submodule. Each project keeps its original internal directory layout, including hidden files, dotfiles, CI workflows, tests, documentation, source code, assets, manifests, and committed archive files. Same-named files never collide because each repository has its own namespace. A registry entry or an existing project directory elsewhere in the tree is not a materialization receipt.

## Source versions and scope

The authoritative v4 registry is federation/repositories.v4.json. It records exact upstream commit IDs, hash format, license, original license-file name, responsibility, runtime boundary, and recursive Git-tree inventory. A materialization receipt is written to federation/source-materialization.v4.json after a successful export.

| Project | Source directory | Git objects | License |
|---|---|---|---|
| Pytyliki | source-portfolio/Pytyliki | SHA-1 | MIT |
| Reaper | source-portfolio/Reaper | SHA-1 | Apache-2.0 |
| OPlague | source-portfolio/OPlague | SHA-1 | Apache-2.0 |
| VentuSample | source-portfolio/VentuSample | SHA-1 | Apache-2.0 |
| Kaskad | source-portfolio/Kaskad | SHA-1 | Apache-2.0 |
| SAM | source-portfolio/SAM | SHA-256 | Apache-2.0 |
| Potreby | source-portfolio/Potreby | SHA-256 | Apache-2.0 |
| DIND | source-portfolio/DIND | SHA-256 | Apache-2.0 (LICENSE.rpr) |
| Noi | source-portfolio/Noi | SHA-256 | MIT |
| Builder-UPT | source-portfolio/Builder-UPT | SHA-256 | MIT |
| Kungen | source-portfolio/Kungen | SHA-256 | Apache-2.0 |

DAK itself is the fifth repository and remains the superproject. It must not add itself as a submodule.

## Upstream repositories

```sh
git clone --recurse-submodules https://github.com/Ivan-VHS/DAK.git
cd DAK
python tools/federate_repositories.py status
~~~

For an existing DAK clone:

~~~sh
python tools/federate_repositories.py validate
python tools/federate_repositories.py status --json
python tools/federate_repositories.py sync
python -m unittest tests.test_repository_federation -v
~~~

The synchronizer:
1. Clones each canonical upstream repository into a temporary workspace.
2. Verifies the repository object format, canonical origin, and exact pinned commit.
3. Exports the complete tracked tree, including dotfiles and hidden directories.
4. Checks file count, total tracked bytes, and hidden-file count against the source inventory.
5. Places the files under the dedicated source-portfolio directory.
6. Writes the source materialization receipt.
7. Verifies that the resulting tracked inventory and receipt agree with the registry before the import can be treated as complete.

The sync command runs \`git submodule sync --recursive\` and \`git submodule update --init --recursive\` without \`--remote\`. It does not copy, replace or reset files under \`projects/\` or \`federation/\`. Before syncing it refuses to proceed when an initialized upstream checkout has local modifications or untracked files.

The Qt host-native Mora shell provides explicit, per-launch entry points for the four federated workbenches. It uses a fixed ID allowlist and fixed relative executable/script locations beneath the validated DAK checkout. It does not execute manifest strings, build missing projects, use a shell command line or elevate privileges.

The Qt host-native Mora shell has explicit per-launch entry points for the four federated workbenches. It uses a fixed ID allowlist and fixed relative executable/script locations beneath the validated Duck checkout. It does not execute manifest strings, build missing projects, use a shell command line or elevate privileges.

Each launch is an explicit user action with a confirmation prompt. The bridge is a development/host integration only. It does not replace the missing DAK process model, syscall ABI, capability enforcement, service supervisor, native filesystem or compositor. Never use a successful host launch as evidence that a project runs inside the DAK kernel session.

Each launch is an explicit user action with a confirmation prompt. This is a development/host integration only; it does not replace the missing Duck process model, syscall ABI, capability enforcement, service supervisor, native filesystem or compositor. A successful host launch is not evidence that a project runs inside the Duck kernel session.

- **Pytyliki** provides processor inventory and bounded benchmark/profile evidence. DAK should call narrow versioned interfaces or consume JSON reports; it must not silently change clocks, voltage, affinity, fan curves or firmware.
- **Reaper** is the user-space language and toolchain. Its federation status is `native-workbench`: DAK Desktop and the `DAK reaper` CLI can launch Studio or request static checks through a bounded subprocess bridge. It can implement system policy and developer tools, but imported interpreters, plugins and programs never become kernel code.
- **OPlague** provides read-only device, package and driver evidence. Device matches are candidates, not permission to install a driver.
- **VentuSample** owns audio generation and offline DSP. Its CMake project supports an optional local Reaper source path; this is recorded as an optional dependency, not a mandatory boot dependency. Real-time audio and device access need a separate service design.

Preferred integration order is versioned JSON first, narrow C ABI second, and IPC only after DAK has a process model, capabilities, resource quotas, cancellation and audit. Keep the upstream projects separate; use adapters under DAK rather than copying source files into kernel or Mora directories.

## Reproducibility and safety

Every superproject commit pins exact submodule commits. Update pins intentionally in a reviewed change after upstream tests and license/provenance checks. Do not use branch heads as build inputs.

Before syncing, the tool refuses to proceed if an initialized top-level submodule has local modifications or untracked files. Commit or move local work first. Recursive submodules are included if an upstream project adds any later.

Submodule initialization only downloads source. The federation tool never compiles or runs imported content. All entries have `auto_build=false` and `auto_execute=false`. A cloned repository is not thereby a DAK app, kernel driver, trusted package or bootable OS feature.

Each upstream LICENSE and its notices remain in the original checkout. Pytyliki is MIT; Reaper, OPlague and VentuSample are Apache-2.0. Preserve both the top-level notices and any third-party attribution shipped by each project.

## Optional local VentuSample + Reaper CMake integration

VentuSample can be configured against the pinned Reaper checkout when that optional native integration is needed:

```sh
cmake -S projects/ventusample -B build/ventusample \
  -DREAPER_SOURCE_DIR="$PWD/projects/reaper"
cmake --build build/ventusample --parallel
```

This is a developer build of those user-space projects; it is not part of DAK's boot chain and is not automatically invoked by the OS build.

## Cross-repository interface graph

`federation/integration-graph.v1.json` is the source of truth for cross-repository artifacts, schema versions, exact pins, licenses, transports and maturity. Validate after recursive checkout:

```sh
npm run validate:ecosystem
npm run test:ecosystem
npm test
```

The graph distinguishes working Pytyliki ABI v1 and OPlague device-snapshot v1 interop, DAK hardware-inventory v1 read-only audit, a GPU policy adapter that still needs trusted ingest, and the specified-only VentuSample pack-v1 metadata edge.

Do not flatten submodules into the kernel tree. Preserve provenance, pins and licenses. Do not upgrade maturity labels until consumer code, tests and runtime boundaries are verified.
