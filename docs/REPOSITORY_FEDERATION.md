# Duck repository federation

All eleven non-DAK upstream repositories are materialized as ordinary files directly inside the DAK Git tree, under a dedicated root directory:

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
  Kungen/
  Noi/
  Builder-UPT/
~~~

| Layer | Path | Authority | Mutation rule |
|---|---|---|---|
| Pytyliki | source-portfolio/Pytyliki | SHA-1 | MIT |
| Reaper | source-portfolio/Reaper | SHA-1 | Apache-2.0 |
| OPlague | source-portfolio/OPlague | SHA-1 | Apache-2.0 |
| VentuSample | source-portfolio/VentuSample | SHA-1 | Apache-2.0 |
| Kaskad | source-portfolio/Kaskad | SHA-1 | Apache-2.0 |
| SAM | source-portfolio/SAM | SHA-256 | Apache-2.0 |
| Potreby | source-portfolio/Potreby | SHA-256 | Apache-2.0 |
| DIND | source-portfolio/DIND | SHA-256 | Apache-2.0 (LICENSE.rpr) |
| Kungen | source-portfolio/Kungen | SHA-256 | Apache-2.0 |
| Noi | source-portfolio/Noi | SHA-256 | MIT |
| Builder-UPT | source-portfolio/Builder-UPT | SHA-256 | MIT |

Kungen, Noi and Builder-UPT are included. DAK itself is the integration host and is not re-imported into itself.

## Upstream repositories

| Upstream checkout | Duck-owned overlay | Project | Domain | License |
|---|---|---|---|---|
| \`ecosystem/Pytyliki\` | \`projects/pytyliki\` | [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | C11 processor and host systems workstation | MIT |
| \`ecosystem/Reaper\` | \`projects/reaper\` | [Reaper](https://github.com/Ivan-VHS/Reaper) | Language, reference runtime, IDE and toolchain | Apache-2.0 |
| \`ecosystem/OPlague\` | \`projects/oplague\` | [OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only device and driver evidence workstation | Apache-2.0 |
| \`ecosystem/VentuSample\` | \`projects/ventusample\` | [VentuSample](https://github.com/Ivan-VHS/VentuSample) | C++20 procedural audio and offline DSP | Apache-2.0 |

Five upstream projects use SHA-1 and six use SHA-256. Direct file export works with both object formats and avoids pretending that SHA-256 commit IDs are valid SHA-1 gitlinks.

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

The GitHub Actions workflow at .github/workflows/materialize-source-portfolio.yml runs from the DAK branch/PR and writes the ordinary source files into that same DAK branch. It commits only the generated source-portfolio tree and provenance receipt. The resulting files are normal, browsable GitHub files; the workflow is not a submodule checkout-only action.

Each launch is an explicit user action with a confirmation prompt. This is a development/host integration only; it does not replace the missing Duck process model, syscall ABI, capability enforcement, service supervisor, native filesystem or compositor. A successful host launch is not evidence that a project runs inside the Duck kernel session.

- **Reaper** remains a user-space language/compiler and developer toolchain, not privileged kernel code.
- **Pytyliki** and **OPlague** provide bounded, read-only host/device evidence; no driver installation or hardware mutation is implied.
- **VentuSample** remains offline-first user-space audio/DSP.
- **Kaskad** remains a mathematical research and exact-computation workbench.
- **SAM** remains a host-side GitHub automation tool under GitHub's permission and branch-protection rules.
- **Potreby** remains an unprivileged game application launched through the approved app path.
- **DIND** produces production work orders; actual rendering still requires a separately installed and approved host adapter plus artifact/QC evidence.
- **Kungen** supplies a structured karate learning and handbook library; educational content is not an accreditation service.
- **Noi** supplies offline-first video playback and picture workspaces; it does not replace VentuSample as the sole audio/DSP production owner.
- **Builder-UPT** plans and executes local builds only after explicit approval and toolchain checks.

The source import makes every tracked upstream file available inside the single DAK repository. Mora exposes these projects as one set of in-app workspaces; source materialization does not claim that every backend is already runnable. It does not by itself prove that a program has been compiled, launched, ported to the native Duck ABI, integrated into Mora, or made part of the kernel.
