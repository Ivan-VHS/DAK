# DAK dependencies and direct source portfolio

DAK materializes the eleven other repositories currently visible in the connected `Ivan-VHS` GitHub account under `source-portfolio/`. These are pinned user-space source snapshots and workbench inputs, not kernel dependencies.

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
| DIND | source-portfolio/DIND | SHA-256 | Apache-2.0 (`LICENSE.rpr`) |
| Noi | source-portfolio/Noi | SHA-256 | MIT |
| Kungen | source-portfolio/Kungen | SHA-256 | Apache-2.0 |
| Builder-UPT | source-portfolio/Builder-UPT | SHA-256 | MIT |

The authoritative immutable pins, origin URLs, inventory counts and license declarations are recorded in `federation/repositories.v5.json`. Each upstream archive preserves tracked paths, dotfiles, workflows, tests, documentation, assets and its native license file. Upstream `.git` metadata is intentionally not copied.

The source materializer rejects a changed origin, wrong commit, wrong Git object format, nested submodule, inventory mismatch, missing license, or dirty existing snapshot. A v4 materialization marker is accepted only as a migration guard for existing clean source paths; all new status and provenance records use v5.

## Materialize or refresh

~~~sh
python3 tools/federate_repositories.py validate --json
python3 tools/federate_repositories.py sync --json
python3 tools/federate_repositories.py status --json
python3 -m unittest tests.test_repository_federation -v
~~~

After the v5 manifest is merged, the GitHub Actions materialization workflow exports the eleven exact source revisions, runs the federation tests, and opens a separate pull request containing `source-portfolio/` plus `federation/source-materialization.v5.json`. The generated source tree is reviewed and merged normally; the workflow does not write directly to protected `main`.

## Build and runtime boundaries

| Project | Host-side build requirements | Runtime boundary |
|---|---|---|
| Pytyliki | CMake / C11 | Read-only processor and host systems evidence |
| Reaper | CMake / C17 and Python reference runtime | User-space language and developer tooling |
| OPlague | Python 3.10+ / Tkinter; Rust workspace | Read-only device and driver-package inspection by default |
| VentuSample | CMake / C++20; optional Qt 6 and .NET 10 | Offline-first audio and DSP; sole audio-domain owner |
| Kaskad | Python 3.11+ / CMake / C11 / C++ | Mathematical research and exact computation |
| SAM | .NET 10 | Host-side GitHub PR and merge automation |
| Potreby | C++20 / CMake / Win32 or X11 | Unprivileged game process |
| DIND | Reaper runtime and approved host adapters | User-space production plans; rendering requires an external provider |
| Noi | Python 3.10+ / FFmpeg; optional C++20 helpers | Offline media playback, review and look-development |
| Kungen | Python 3.11+ / MkDocs Material | Educational handbook and documentation site |
| Builder-UPT | Python 3.11+; optional PyInstaller | Manifest-driven build planning and user-confirmed local execution |

These host runtimes are not part of the DAK kernel ABI. Do not embed Python, Node.js, Qt or .NET into the kernel to accommodate a workbench. No imported repository is automatically built, launched, loaded, installed or executed during synchronization.

VentuSample remains the only audio/DSP owner. DIND and Noi exchange media references, review records and exported artifacts; they do not create parallel audio engines. Reaper remains the one canonical language. SAM owns merge eligibility and the GitHub auto-merge request boundary; Builder-UPT owns local build planning and explicit command confirmation.

Build-Apt remains the expected shared build-system integration, but its repository was not visible in this connected GitHub inventory. Builder-UPT is a separate product and is not a substitute for Build-Apt.

## Pinned boot inputs

| Input | Pin | Integrity / provenance | Use |
|---|---|---|---|
| Limine binary release | v12.11.1 | SHA-256 493312624a0a7a3afadcf8e9993f5418a87258d6b54f9d7ebb914037fe089220 | BIOS/UEFI image bootloader and installer |
| Limine protocol source | Commit 877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157 | Header blob 7fc9df9f358cf98f5f5a97e7c6daa5a9054df015 | Vendored protocol declaration in third_party/limine-protocol/ |

The authoritative boot input lock is `boot/limine-toolchain.lock`. Keep the boot chain, upstream notices and image verification separate from the source workbench portfolio.
