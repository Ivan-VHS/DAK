# Source federation registry and materialization contract

The v4 registry records eight pinned upstream repositories and their intended locations. At the reviewed main baseline, the Git tree contained no tracked files under source-portfolio/. The registry is therefore a source-pin and provenance contract, not proof that all eight snapshots are present in the checkout. Run the validator and status command before relying on any materialization claim. The intended layout after a successful sync is:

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
| Kungen | source-portfolio/Kungen | SHA-256 | Apache-2.0 |
| Noi | source-portfolio/Noi | SHA-256 | MIT |
| Builder-UPT | source-portfolio/Builder-UPT | SHA-256 | MIT |

Kungen, Noi and Builder-UPT are included. DAK itself is the integration host and is not re-imported into itself.

## Upstream repositories

A Git submodule stores only a commit pointer; it does not put the source files in the DAK tree. The intended materializer exports the exact tracked files from each pinned upstream commit using Git archive. The upstream .git directory is not copied, so the DAK tree has the files themselves rather than nested repositories. The origin URL and immutable source commit are preserved in the v4 registry and materialization receipt.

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

The synchronizer:
1. Clones each canonical upstream repository into a temporary workspace.
2. Verifies the repository object format, canonical origin, and exact pinned commit.
3. Exports the complete tracked tree, including dotfiles and hidden directories.
4. Checks file count, total tracked bytes, and hidden-file count against the source inventory.
5. Places the files under the dedicated source-portfolio directory.
6. Writes the source materialization receipt.
7. Verifies that the resulting tracked inventory and receipt agree with the registry before the import can be treated as complete.

The sync command runs \`git submodule sync --recursive\` and \`git submodule update --init --recursive\` without \`--remote\`. It does not copy, replace or reset files under \`projects/\` or \`federation/\`. Before syncing it refuses to proceed when an initialized upstream checkout has local modifications or untracked files.

## Host workbench launch boundary

The Qt host-native Mora shell has explicit per-launch entry points for the four federated workbenches. It uses a fixed ID allowlist and fixed relative executable/script locations beneath the validated Duck checkout. It does not execute manifest strings, build missing projects, use a shell command line or elevate privileges.

The GitHub Actions workflow at .github/workflows/materialize-source-portfolio.yml is the automated materialization path. A workflow file existing in the repository does not prove that the job completed successfully or that its output was committed. Treat the export as complete only when the source-portfolio paths and the versioned materialization receipt are present and their inventories validate.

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

After a successful, inventory-verified export, the tracked upstream files are available inside DAK. This still does not prove that a program has been compiled, launched, ported to the native Duck ABI, integrated into Mora, or made part of the kernel.
