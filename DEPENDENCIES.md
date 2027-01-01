# DAK dependencies and build inputs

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

The authoritative machine-readable pin file is [`boot/limine-toolchain.lock`](boot/limine-toolchain.lock). The boot script verifies the Limine archive hash before extraction and retains the upstream COPYING text in the generated ISO. The vendored Limine protocol header retains its upstream 0BSD notice.

Do not update the binary URL, version, digest, protocol commit or header blob independently. Update the lock, attribution, boot-image tests and this table in one reviewed change.

## Federated repositories

Peer repositories are Git submodules. The exact commit recorded by the DAK superproject and the machine-readable [repository federation map](federation/repositories.v1.json) are the source of truth for the checked-out revision.

| Peer | Submodule path | Pinned commit in federation map | License |
|---|---|---|---|
| Reaper | `projects/reaper` | `188b6782c9b672624891a14fff08d337e78092ea` | Apache-2.0 |
| Pytyliki | `projects/pytyliki` | `fcf9843bea20c8b6a2708f49c399bd8dfef31fba` | MIT |
| OPlague | `projects/oplague` | `b04346240171b9bfe7e723ae08db040cc0174c64` | Apache-2.0 |
| VentuSample | `projects/ventusample` | `d2831b1481dcdee07cd1ab2c4e23055314a7bdfb` | Apache-2.0 |

Initialize the recorded revisions with:

~~~sh
git submodule sync --recursive
git submodule update --init --recursive
~~~

Do not use `git submodule update --remote` in a reproducible build. The `branch = main` values in `.gitmodules` are maintainer metadata; they do not replace the gitlink commit recorded by the superproject. A submodule checkout proves source availability, not kernel integration or permission to execute a peer binary.

## Host build requirements

| Workflow | Required tools | Notes |
|---|---|---|
| C11 host contracts | CMake 3.21+, C11 compiler, CTest | Builds the Boot Info, allocator, descriptor and invariant test targets |
| Freestanding x86_64 Stage 1 ISO | Linux x86_64, GCC, GNU ld/binutils, readelf, curl, tar, sha256sum, xorriso, find, make | Uses the pinned Limine binary release; the kernel bridge is freestanding C11 plus owned x86_64 assembly |
| BIOS/UEFI QEMU verification | `qemu-system-x86_64`, `timeout`; OVMF code and vars for UEFI | Runs the built image headlessly and checks serial boot markers |
| Mora native host shell (optional) | C++17 compiler, CMake, Qt 6 Widgets 6.4+ | Host-native application; not a kernel compositor or DAK user process |
| Repository and Mora validation | Node.js 18+ (CI currently uses Node 22) | Executes the tracked Node test and contract tooling |
| Ecosystem release orchestration | Git, CMake/CTest, GCC/G++, Node/npm and the tools required by the pinned peer projects | Builds and tests independent host workbenches before packaging source and notices |

Some release validators and pinned peer workbenches have their own host-runtime requirements. Those tools are not part of the DAK kernel ABI or boot runtime. The kernel does not embed Python, Node.js, Qt or peer-repository runtimes.

## Reproducibility rules

1. Start from a clean checkout and initialize submodules without advancing their pins.
2. Verify the exact gitlink revisions against `federation/repositories.v1.json`.
3. Verify the Limine archive against the SHA-256 in `boot/limine-toolchain.lock`.
4. Build into `build/`; publish generated images into an explicit output path such as `dist/`.
5. Record the superproject revision, all submodule revisions, tool versions, ISO checksum and BIOS/UEFI serial logs for release evidence.
6. Keep package installation and network downloads out of the kernel runtime. Network access used to acquire a pinned build input must be explicit and integrity-checked.
7. Preserve upstream license files and notices when source or binaries are included in an image.

A checksum establishes content identity, not publisher authenticity. Publisher signatures, a trusted key store and verified build provenance remain separate work.
