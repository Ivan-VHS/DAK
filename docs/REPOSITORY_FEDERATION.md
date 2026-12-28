# DAK direct source portfolio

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

This is a file-level source import, not a Git submodule. Each project keeps its original internal directory layout, including hidden files, dotfiles, CI workflows, tests, documentation, source code, assets, manifests, and committed archive files. Same-named files never collide because each repository has its own namespace.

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

## Why ordinary files

A Git submodule stores only a commit pointer; it does not put the source files in the DAK tree. This integration instead exports the exact tracked files from each pinned upstream commit using Git archive. The upstream .git directory is not copied, so the DAK tree has the files themselves rather than nested repositories. The origin URL and immutable source commit are preserved in the v4 registry and materialization receipt.

Five upstream projects use SHA-1 and six use SHA-256. Direct file export works with both object formats and avoids pretending that SHA-256 commit IDs are valid SHA-1 gitlinks.

## Synchronize and verify

~~~sh
python tools/federate_repositories.py validate --json
python tools/federate_repositories.py sync --json
python tools/federate_repositories.py status --json
python -m unittest tests.test_repository_federation -v
~~~

The synchronizer:
1. Clones each canonical upstream repository into a temporary workspace.
2. Verifies the repository object format, canonical origin, and exact pinned commit.
3. Exports the complete tracked tree, including dotfiles and hidden directories.
4. Checks file count, total tracked bytes, and hidden-file count against the source inventory.
5. Places the files under the dedicated source-portfolio directory.
6. Writes the source materialization receipt.

It never copies upstream .git metadata, never overwrites DAK-owned files outside source-portfolio, and never builds or executes imported code. If a materialized source tree has local edits, the synchronizer refuses to replace it.

## Automatic GitHub materialization

The GitHub Actions workflow at .github/workflows/materialize-source-portfolio.yml runs from the DAK branch/PR and writes the ordinary source files into that same DAK branch. It commits only the generated source-portfolio tree and provenance receipt. The resulting files are normal, browsable GitHub files; the workflow is not a submodule checkout-only action.

## Runtime integration boundaries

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
