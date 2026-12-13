# DAK repository layout and governance v1

**Repository:** `Ivan-VHS/DAK`  
**System:** DAK (DAK foundation repository)  
**Status:** current layout and governance contract  
**Normative companion:** [Ivan-VHS Repository Structure Standard](REPOSITORY_STRUCTURE_STANDARD.md)

This document describes the repository that exists today. It does not require a conventional `src/arch/`, `include/`, `lib/` or `drivers/` tree when those paths would duplicate the current Reaper-first architecture or create empty placeholders.

## 1. Repository identity and source of truth

The Git repository is named **DAK**. It contains the DAK system foundation, Reaper policy sources, the host-native Mora desktop, boot tooling and peer-repository federation. Use `Ivan-VHS/DAK` as the canonical repository identity in contracts, badges, workflows and federation records; DAK remains the system/product identity.

Authority is claim-specific:

1. Native source defines behavior currently implemented on the target.
2. CTest, Reaper tests, Node tests and CI logs define which behavior was exercised and on which revision.
3. Schemas, Reaper contracts, boot protocol definitions and versioned registries define external or machine-readable boundaries.
4. CMake, boot scripts, toolchain locks and release workflows define the build and packaging procedure.
5. Documentation records ownership, limits, failure behavior and reproducible commands.
6. Catalogues, HTML previews, manifests and roadmaps express organization or intent; they do not prove kernel enforcement.

The machine-readable source of truth for the physical layout is [`repository-layout.v1.json`](../.architecture/repository-layout.v1.json), validated by [`validate_repository_layout.mjs`](../tools/validate_repository_layout.mjs).

## 2. Physical layout: current canonical paths

| Logical layer | Canonical paths | Owner and responsibility | Current boundary |
|---|---|---|---|
| Project identity | `README*.md`, `CONTRIBUTING.md`, `SECURITY.md`, `DEPENDENCIES.md` | Project scope, contribution rules, disclosure and pinned build inputs | Repository policy and documentation |
| GitHub governance | `.github/CODEOWNERS`, `.github/PULL_REQUEST_TEMPLATE.md`, `.github/ISSUE_TEMPLATE/`, `.github/workflows/` | Review ownership, structured intake and CI | Remote branch-protection settings remain separate from tracked files |
| Architecture and status | `docs/README.md`, `docs/ARCHITECTURE.md`, `docs/FOUNDATION_ARCHITECTURE.md`, `docs/IMPLEMENTATION_STATUS.md`, `docs/IMPLEMENTATION_ROADMAP.md` | System layering, maturity, dependencies and implementation sequencing | Normative descriptions must match source and CI evidence |
| Reaper policy and system semantics | `duckos/**/*.rpr`, `contract_tests.rpr`, `core_mvp_tests.rpr`, `system_platform_tests.rpr` | Canonical policy, admission rules, system contracts and deterministic reference tests | Reference-runtime execution is not native privilege or kernel enforcement |
| Native boot and kernel boundary | `kernel/boot/`, `kernel/arch/x86_64/`, `kernel/linker.ld` | Freestanding x86_64 entry, descriptor/interrupt setup, linker layout and privileged instructions | Experimental Stage 1; no process/session OS yet |
| Boot foundation and host-testable primitives | `foundation/` | Boot Info v1, frame allocator, IDT/GDT descriptors and shared C11 invariants | C11 is a narrow freestanding bridge, not a second general application language |
| Desktop and host applications | `mora/native/`, `mora/apps.json`, `mora/theme.json`, `mora/apps/`, `desktop/demo/` | Qt host shell, application catalogue, standalone user-space app packages and browser reference | Host applications are separate user-space processes; they are not kernel services or a kernel-launched DAK session |
| Ecosystem federation | `projects/`, `.gitmodules`, `federation/` | Exact Git submodules, license/provenance records and versioned peer interfaces | Peer projects are independent user-space/host tools; they are not kernel modules |
| Build and release | `CMakeLists.txt`, `boot/`, `tools/`, `package.json` | Host contracts, freestanding ISO, QEMU checks, ecosystem validators and release packaging | Build-time tools are not kernel runtime dependencies |
| Verification and machine contracts | `tests/`, `schemas/`, `.architecture/`, `engineering-evolution.v1.json` | Unit/contract/integration fixtures, JSON schemas and maturity/capability metadata | Validators prove only the declared structural or finite test domain |
| Third-party inputs | `third_party/limine-protocol/` | Pinned Limine protocol header with retained upstream notice | External source; not DAK-owned implementation |

## 3. Why the layout is not a generic UNIX kernel template

DAK deliberately does not duplicate its system source under a second `src/` hierarchy:

- `duckos/` is the Reaper policy and system-contract tree.
- `kernel/` and `foundation/` own the current privileged x86_64 bridge and native boot primitives.
- `mora/` is the host desktop/application surface; `desktop/demo/` remains a browser reference.
- `projects/` contains Git submodules, not copied or flattened peer source.
- `boot/`, `tests/`, `schemas/`, `federation/` and `tools/` have explicit build, verification and contract responsibilities.

Do not add empty `src/arch/aarch64`, `src/drivers/`, `lib/libc`, `include/duckos` or POSIX compatibility trees merely to match a sample repository drawing. Add a path only when an owned implementation, contract, test or vendored input requires it.

## 4. Runtime and language ownership

- **Reaper** owns DAK system policy, service descriptions, declarative contracts and Reaper-native source under `duckos/`.
- **Native boot/architecture bridge** is currently freestanding C11 plus x86_64 assembly where the firmware ABI, linker and CPU instruction boundary requires it. It is deliberately narrow.
- **Host tooling** validates schemas, federation and release artifacts. Host scripts are not privileged DAK executables.
- **Mora** is a host-native Qt application plus a browser reference. Neither is launched by the Stage 1 kernel.
- **Peer workbenches** remain independent submodules with explicit user-space/offline/read-only boundaries.

Pytyliki has a future native mechanism/toolchain role in the wider architecture, but the currently pinned peer applications are not to be relabelled as kernel services or drivers. Implementation ownership changes require a source migration, ABI evidence and matching tests.

## 5. Build and verification pipeline

The current pipeline has distinct levels:

1. **Host contracts:** CMake builds the Boot Info, early frame allocator, GDT/IDT descriptor and invariant libraries; CTest exercises their bounded behavior.
2. **Freestanding image:** `boot/build-iso.sh` compiles the kernel entry and architecture bridge with freestanding flags, links through `kernel/linker.ld`, checks the ELF and builds a BIOS/UEFI image from pinned Limine inputs.
3. **QEMU integration:** `boot/test-qemu.sh` boots BIOS and optionally UEFI, checks the IDT marker and `DUCKOS_BOOT_OK stage=1`, and preserves serial evidence.
4. **Host desktop:** CMake optionally builds the Qt 6 Widgets Mora shell and runs its offscreen smoke test.
5. **Ecosystem release:** `boot/build-release-iso.sh` verifies peer pins and licenses, runs their host-side tests, packages sources/notices and host tools, then creates a release ISO.

A green host contract suite is not a boot test. A boot marker is not evidence of a scheduler, process model, syscall ABI, filesystem, driver runtime, user session or physical-hardware qualification.

## 6. Repository governance

- `main` is the integration branch. Changes arrive through focused pull requests using Conventional Commits.
- `.github/CODEOWNERS` defines the current repository owner. Add specialist path owners only when maintainers with real review responsibility exist.
- Pull requests must state affected layers, ABI/schema compatibility, resource limits, failure behavior and exact validation results.
- Boot/kernel changes require CTest plus BIOS/UEFI QEMU evidence where the affected path is exercised.
- Submodule changes must record exact commits, preserve upstream licenses and pass federation checks. Never silently advance a peer to its default branch head.
- Security concerns are reported privately through the route in [`SECURITY.md`](../SECURITY.md), not through public issues.
- Branch protection, required approvals, signed-commit enforcement and required-check selection are GitHub repository settings. Tracked policy documents do not prove those remote settings are enabled; verify them separately in repository settings.

See [GitHub governance requirements](GITHUB_GOVERNANCE.md) for the requested main-branch rules and the settings that still require remote verification.

## 7. Planned subsystem map

The registry records planned capabilities separately from physical paths. In particular, the following are not currently shipped merely because the architecture has a place for them:

- virtual-memory/page-table manager and reusable physical-page reclamation;
- Ring 3 process model, syscall ABI, context switching and scheduler execution;
- VFS, persistent filesystem, init/service supervisor and package transaction engine;
- PCI/ACPI/USB enumeration, DMA and isolated driver loading;
- network stack, user session, kernel-owned compositor and GPU submission.

Each planned item must name its dependencies and acceptance evidence before implementation. Do not create empty directories as a substitute for those gates.

## 8. Known repository-level gaps

- The repository currently has no root `LICENSE` file. The peer projects and Limine inputs have their own notices, but these do not select a license for DAK itself. A maintainer must choose and add the root project license before external redistribution.
- GitHub branch protection and signed-commit rules are not verifiable from this tracked source profile. The desired settings are documented separately and must be checked in GitHub repository settings.

## 9. Change acceptance

A repository-structure change is complete only when:

- the physical layout registry and JSON Schema remain valid;
- the Node validator finds every required path and rejects path traversal/duplicate identity;
- the documentation profile and index are updated;
- build, test, image assembly, workflow filters and federation references are updated for any moved path;
- native/host/boot maturity is not overstated;
- third-party provenance and licensing remain intact.
