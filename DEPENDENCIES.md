# DAK dependencies and source portfolio

**Scope:** repository-owned boot foundation, host tests, native host desktop, and the eight-project source federation. Peer projects remain independently versioned user-space or host-side workbenches; this file is not permission to load their code into the kernel.

## Pinned boot inputs

| Input | Pin | Integrity / provenance | Use |
|---|---|---|---|
| Limine binary release | v12.11.1 | SHA-256 493312624a0a7a3afadcf8e9993f5418a87258d6b54f9d7ebb914037fe089220 | BIOS/UEFI image bootloader and installer |
| Limine protocol source | Commit 877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157 | Header blob 7fc9df9f358cf98f5f5a97e7c6daa5a9054df015 | Vendored protocol declaration in third_party/limine-protocol/ |

The authoritative machine-readable pin file is boot/limine-toolchain.lock. The boot script verifies the Limine archive hash before extraction and retains upstream COPYING text in the generated ISO. The vendored protocol header retains its upstream 0BSD notice. Update the lock, attribution, boot-image tests and this table together.

## Federated source repositories

| Peer | Source checkout | Git object format | License | Domain |
|---|---|---|---|---|
| Pytyliki | ecosystem/Pytyliki | SHA-1 submodule | MIT | C11 processor and host systems tooling |
| Reaper | ecosystem/Reaper | SHA-1 submodule | Apache-2.0 | Language, compiler and workbench |
| OPlague | ecosystem/OPlague | SHA-1 submodule | Apache-2.0 | Read-only device and driver evidence |
| VentuSample | ecosystem/VentuSample | SHA-1 submodule | Apache-2.0 | Audio generation and offline DSP |
| Kaskad | ecosystem/Kaskad | SHA-1 submodule | Apache-2.0 | Mathematical research and K3 |
| SAM | build/federation/SAM | SHA-256 standalone clone | Apache-2.0 | Safe GitHub auto-merge controller |
| Potreby | build/federation/Potreby | SHA-256 standalone clone | Apache-2.0 | Fighting game and content library |
| DIND | build/federation/DIND | SHA-256 standalone clone | Apache-2.0 (LICENSE.rpr) | AI animation/film work orders |

The canonical pins, origins, object formats, checkout paths and license filenames are in federation/repositories.v3.json. Five SHA-1 sources are tracked as gitlinks. Three SHA-256 sources are full independent clones under ignored build/federation/; a SHA-1 superproject cannot encode a SHA-256 commit as a normal gitlink. Do not manufacture shortened hashes or convert source repositories to a different object format.

Initialize/verify all eight exact commits with:

~~~sh
python tools/federate_repositories.py sync
python tools/federate_repositories.py status --json
python -m unittest tests.test_repository_federation -v
~~~

Never use git submodule update --remote for reproducible builds. The portfolio synchronizer refuses to overwrite dirty or untracked source checkouts. It downloads source only: it does not build, launch, load or execute a peer project.

## Host build requirements

| Workflow | Required tools | Notes |
|---|---|---|
| C11 host contracts | CMake 3.21+, C11 compiler, CTest | Boot Info, allocator, descriptor and invariant test targets |
| Freestanding x86_64 Stage 1 ISO | Linux x86_64, GCC, GNU ld/binutils, readelf, curl, tar, sha256sum, xorriso, find, make | Uses the pinned Limine binary release; kernel bridge is freestanding C11 plus owned x86_64 assembly |
| BIOS/UEFI QEMU verification | qemu-system-x86_64, timeout; OVMF code and vars for UEFI | Runs the built image headlessly and checks serial boot markers |
| Mora native host shell (optional) | C++17 compiler, CMake, Qt 6 Widgets 6.4+ | Host-native application; not a kernel compositor or native Duck user process |
| Repository and Mora validation | Node.js 18+ (CI currently uses Node 22) | Runs tracked Node tests and contract tooling |
| Portfolio checkout | Git with SHA-256 repository support, Python 3.10+ | Five SHA-1 submodules plus three SHA-256 standalone clones |
| Peer workbenches | Per-project toolchains | .NET 10 for SAM; C++20/CMake/X11 for Potreby; Reaper runtime for DIND; see each upstream README |

Peer runtimes are not part of the Duck kernel ABI or boot runtime. The kernel does not embed Python, Node.js, Qt, .NET, or peer-repository runtimes.

## Reproducibility and privilege boundaries

1. Start from a clean DAK checkout and run the portfolio synchronizer.
2. Verify all eight exact commits with python tools/federate_repositories.py status --json.
3. Verify the Limine archive against the SHA-256 in boot/limine-toolchain.lock.
4. Build into build/; publish generated images into an explicit output path such as dist/.
5. Record the DAK revision, all eight peer revisions, tool versions, ISO checksum and BIOS/UEFI serial logs for a release.
6. Keep package installation and network downloads out of the kernel runtime. Downloads to acquire pinned source/build inputs must be explicit and integrity-checked.
7. Preserve upstream LICENSE files and notices when source or binaries are included in a release image.
8. Keep imported programs in user space. Hardware evidence remains read-only, audio remains offline by default, and external provider actions require explicit host approval.

A checksum establishes content identity, not publisher authenticity. Publisher signatures, a trusted key store and verified build provenance remain separate work.
