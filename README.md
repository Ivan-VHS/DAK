# Duck

<p align="center"><strong>Duck is a native operating-system project with the Mora desktop shell and a federated system-tooling ecosystem.</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md)</p>

<p align="center"><img src="assets/screenshots/dak-desktop.png" alt="Duck desktop environment" width="100%"></p>

[Project Atlas](https://cdn.jsdelivr.net/gh/Ivan-VHS/DAK@main/PROJECT_ATLAS.html) · [Manifest](project-atlas/atlas.json) · [Atlas builder](tools/project_atlas.py)

## Platform overview

Duck is the operating system developed in the DAK repository. The repository brings together boot and kernel foundations, native system interfaces, user-space services, capability management, the Mora desktop shell, and project-federation tooling. The product name is Duck; DAK is the repository identifier. Mora is the unified graphical shell and the main entry point to the desktop experience.

## Core areas

- Boot, kernel, memory-management, and system-service foundations, with target maturity documented separately.
- Native interfaces and versioned platform contracts for user-space components.
- Mora desktop shell and application surfaces designed as one coherent environment.
- On-demand user-space capability completion with explicit authority checks and rollback boundaries.
- A source portfolio materialized under `source-portfolio/` as ordinary tracked files rather than Git submodule pointers.
- Repository federation metadata that records upstream revisions, object formats, licenses, and file inventories.

## Source portfolio

The current source portfolio contains eight upstream projects as ordinary files: Pytyliki, Reaper, OPlague, VentuSample, Kaskad, SAM, Potreby, and DIND. Kungen is excluded. The repository records the source commits and inventory in `federation/repositories.v4.json`. The presence of a source tree is not, by itself, proof that its entire application is a kernel feature or that every integration works at runtime.

## Architecture and separation of concerns

Duck is the OS platform; Mora is its desktop shell. Kernel responsibilities, privileged operations, user-space services, and desktop applications must remain separate. Versioned interfaces define how components communicate. Capability completion is performed on demand and must preserve explicit authority checks, bounded execution, and rollback. The federation tooling synchronizes upstream source trees into the repository without turning them into submodule pointers.

A safe platform workflow begins with a target profile and an explicit layer boundary. Kernel and privileged code require stricter review than ordinary user-space utilities. Desktop shell work should use stable versioned contracts rather than reaching directly into privileged internals. Federation updates should be reviewable and traceable to an upstream commit.

## Repository federation

The source trees are stored under `source-portfolio/` as ordinary tracked files, including hidden tracked modules, workflows, tests, documentation, and assets. The federation manifest records the source identity. Submodule conversion is not part of this documented workflow.

~~~sh
python tools/federate_repositories.py sync
python tools/federate_repositories.py status --json
python -m unittest tests.test_repository_federation -v
~~~

## Build and verify federation

- Record the target architecture, boot method, firmware mode, and toolchain.
- Run the relevant component tests before system-level tests.
- Distinguish emulator evidence from tests on physical hardware.
- Verify federation status and upstream revision metadata after synchronization.
- Review authority, error handling, and rollback for any operation that can alter system state.

## Maturity and hardware support

Duck is under active development. Boot, kernel, desktop, and host-run components have different maturity levels; supported hardware and completed boot paths are documented per target and are not implied by source presence. A successful host-side unit test is not evidence that the kernel boots on physical hardware. A federated source tree does not make its upstream project a native kernel subsystem. User-space capability completion does not authorize arbitrary privileged operations.

Duck is an evolving OS project. Boot support, hardware compatibility, and desktop behavior are target-specific; confirm them in the relevant documentation and test evidence before making deployment decisions.

## Reliability and evidence

Keep boot and hardware validation evidence tied to the exact target, firmware settings, toolchain, and image revision. Record emulator results separately from physical-machine results. For federation, compare the recorded upstream commit, object inventory, and license metadata; do not silently overwrite local changes or claim a sync succeeded without checking the resulting status. Treat a desktop screenshot as a presentation artifact, not proof of compositor or driver acceleration.

System-level operations can make a machine unbootable or expose data. Use disposable targets or backups for experimental boot paths. Do not run privileged changes merely because a desktop control is visible. Keep signing keys and firmware credentials outside the repository. Review third-party source licenses and preserve attribution when materializing upstream projects.

## Contributing

Preserve the separation between kernel, ABI, services, desktop, and source federation. Add tests for platform contracts and failure/rollback paths. Update target documentation whenever boot support or hardware assumptions change. Do not commit firmware blobs, private keys, machine-specific disk images, local build directories, or third-party material without the required license. Describe the tested target and distinguish emulated, host-side, and physical-device verification.

## Documentation

[Architecture](ARCHITECTURE.md) · [Repository federation](docs/REPOSITORY_FEDERATION.md) · [Runtime capability completion](docs/RUNTIME_CAPABILITY_COMPLETION_V1.md) · [Repository map](docs/REPO_MAP.md) · [Duck dual-boot installer](docs/DUCK_DUALBOOT_INSTALLER_V1.md) · [Documentation](docs/) · [Releases](https://github.com/Ivan-VHS/DAK/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

---

<p align="center"><sub>Duck OS · Mora desktop · Native platform contracts · Four-language documentation</sub></p>
