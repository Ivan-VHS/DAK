# DAK dependencies and direct source portfolio

Peer repositories are stored as ordinary files inside DAK under source-portfolio/. They are independent user-space and host-side projects, not kernel dependencies.

## Directly included source repositories

| Project | Path in DAK | Pinned object format | License |
|---|---|---|---|
| Pytyliki | source-portfolio/Pytyliki | SHA-1 | MIT |
| Reaper | source-portfolio/Reaper | SHA-1 | Apache-2.0 |
| OPlague | source-portfolio/OPlague | SHA-1 | Apache-2.0 |
| VentuSample | source-portfolio/VentuSample | SHA-1 | Apache-2.0 |
| Kaskad | source-portfolio/Kaskad | SHA-1 | Apache-2.0 |
| SAM | source-portfolio/SAM | SHA-256 | Apache-2.0 |
| Potreby | source-portfolio/Potreby | SHA-256 | Apache-2.0 |
| DIND | source-portfolio/DIND | SHA-256 | Apache-2.0 (LICENSE.rpr) |

The immutable revisions, origin URLs, source inventories and license declarations are recorded in federation/repositories.v4.json. Source copies are created with Git archive from the exact pinned upstream commits. Hidden tracked files, CI workflows, tests, documentation, assets and native license files are included. Upstream .git metadata is intentionally not copied.

Kungen is excluded.

## Materialize or refresh

~~~sh
python tools/federate_repositories.py validate --json
python tools/federate_repositories.py sync --json
python tools/federate_repositories.py status --json
python -m unittest tests.test_repository_federation -v
~~~

The GitHub workflow materializes the files directly in the DAK branch and commits the generated source-portfolio tree plus federation/source-materialization.v4.json. No submodules are used for these eight projects.

The synchronizer validates source identity, Git object format, exact commit, origin URL, tracked file count, tracked bytes and hidden-file count. It refuses to overwrite local edits in an existing source directory.

## Build/runtime boundary

| Project | Host-side build requirements | Runtime boundary |
|---|---|---|
| Pytyliki | CMake / C11 | Read-only processor and host systems evidence |
| Reaper | CMake / C17 and reference runtime | User-space language and developer tooling |
| OPlague | Python 3.10+ / Tkinter | Read-only device and driver-package inspection |
| VentuSample | CMake / C++20; optional Qt 6 | Offline-first audio and DSP |
| Kaskad | CMake / C11 / C++ | Mathematical research and exact computation |
| SAM | .NET 10 | Host-side GitHub PR and merge automation |
| Potreby | C++20 / CMake / X11 | Unprivileged game process |
| DIND | Reaper runtime and approved host adapters | User-space production plans; rendering is host/provider work |

These host runtimes are not part of the Duck kernel ABI. Do not embed Python, Node.js, Qt or .NET into the kernel to accommodate a workbench. No imported repository is automatically built, launched or executed during synchronization.

## Pinned boot inputs

| Input | Pin | Integrity / provenance | Use |
|---|---|---|---|
| Limine binary release | v12.11.1 | SHA-256 493312624a0a7a3afadcf8e9993f5418a87258d6b54f9d7ebb914037fe089220 | BIOS/UEFI image bootloader and installer |
| Limine protocol source | Commit 877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157 | Header blob 7fc9df9f358cf98f5f5a97e7c6daa5a9054df015 | Vendored protocol declaration in third_party/limine-protocol/ |

The authoritative machine-readable pin file is boot/limine-toolchain.lock. Keep the boot chain, upstream notices, and image verification separate from the source workbench portfolio.
