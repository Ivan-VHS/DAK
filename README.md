<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/readme/hero-banner-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="assets/readme/hero-banner-light.svg">
    <img src="assets/readme/hero-banner-light.svg" alt="DuckOS operating-system project and Mora desktop shell" width="880">
  </picture>
</p>

DuckOS is the operating-system project. **Mora** is its unified desktop shell and application workspace.

[Open Mora](mora/index.html) · [Architecture](docs/ARCHITECTURE.md) · [Implementation status](docs/IMPLEMENTATION_STATUS.md) · [Native roadmap](docs/IMPLEMENTATION_ROADMAP.md) · [Shared standards](docs/SHARED_STANDARDS.md)

## What is available

- **Mora shell:** browser-local desktop UI, application catalogue, system panels, local preferences and scoped offline assets.
- **Duck Desktop:** native user-space maintenance tools, read-only audit and reversible current-user startup controls.
- **Reaper workbench:** process-isolated Studio launch and delegated static checks through the DuckOS CLI.
- **Hardware and compatibility:** bounded read-only PCI/USB or Windows PnP inventory, PE inspection and dry-run runtime discovery.
- **Deployment tooling:** verified component bundles and non-destructive disk-layout plans.

An experimental x86_64 firmware-bootable Stage 1 image adds a native 4 KiB physical-frame bootstrap allocator; BIOS and UEFI verification passed in [GitHub Actions](https://github.com/Ivan-VHS/DuckOS/actions/runs/45527148367). See [Bootable image](docs/BOOTABLE_IMAGE.md). It uses pinned Limine media, a DuckOS-owned kernel entry, Boot Info v1 validation and a native monotonic 4 KiB physical-frame allocator that allocates only from validated usable RAM. The allocator is an early-boot primitive: it has no free/reclaim path or page-table manager. This is not yet a complete OS. Processes, scheduler execution, syscalls, reusable memory management, drivers, filesystem, service runtime and native Mora compositor remain unimplemented. The [implementation status](docs/IMPLEMENTATION_STATUS.md) and [roadmap](docs/IMPLEMENTATION_ROADMAP.md) separate delivered, partial and planned work.

## Workspace

Clone the repositories at the exact commits pinned by DuckOS:

```sh
git clone --recurse-submodules https://github.com/Ivan-VHS/DuckOS.git
```

Initialize the Reaper workbench when needed:

## What is implemented

| Component | Current behavior | Boundary |
|---|---|---|
| Mora shell | Browser desktop, application launcher, dock, draggable windows, dashboard, local preferences, keyboard navigation and service-worker cache | Browser-local UI; not a native compositor |
| Mora applications | Application catalogue and local panels for selected workflows | A catalogue entry or concept is not proof of a packaged/native service |
| Mora system tools | Local intent preview, capability preferences, settings backup, PE/ELF inspection, UI resource preferences and SHA-256 hashing | No connected LLM, OS-image rollback, target launch, kernel scheduling or C2PA signer verification |
| Mora Boost | Entry point to OPlague's Windows gaming lab and local evidence workflow | Does not tune a browser host's drivers or kernel |
| DuckOS CLI | Python 3.10+ command-line tools, repository federation, hardware inventory and Reaper integration commands | User-space tooling; no driver installation or privileged host changes |
| Reaper workbench | Discovers the pinned submodule, launches the native Studio process and delegates checks to Reaper | Process-isolated integration; does not embed the runtime into the browser shell |
| Native foundation | C11 startup/boot-info contract library with a CTest suite | No UEFI loader, kernel image, scheduler or hardware backend is produced by this CMake project |
| Hardware inventory | Bounded, read-only PCI/USB inventory and structured report | No install/update/enable/unload operations |

The source distinguishes executable behavior from contract-only or proposed system functions. See [Architecture](docs/ARCHITECTURE.md) for the current implementation boundary.

## Mora desktop preview

[Open the Mora shell source](mora/index.html) or follow the local preview steps above.

Mora currently uses one DuckOS black/white/yellow visual profile: near-black surfaces, white content and a shared duck-yellow accent. The adaptive logo in this README only adapts to GitHub's page theme; it does **not** imply that Mora has separate Light and Dark application modes.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="mora/icon.svg">
  <img src="mora/icon-light.svg" alt="Mora emblem used by the DuckOS desktop shell" width="160">
</picture>

> [!NOTE]
> The repository does not currently contain a captured Mora desktop screenshot. The logo above is branding, not a product screenshot. A real current-state capture should be added to the repository before the README claims visual screenshot coverage.

## Application catalogue

The versioned catalogue contains **20 first-party application concepts**. The Mora shell also exposes system tools and partial browser-local panels. The catalogue is a product/planning contract, not a boot-image manifest or evidence that every concept is a complete native application.

Current system-tool boundaries:

| Tool | Present behavior | Not claimed |
|---|---|---|
| Mora AI | Allowlisted local intent plan, action preview and explicit approval | No connected LLM or arbitrary host shell |
| Sentinel | Capability preference states | Native process enforcement still requires a broker |
| Restore | Backup/restore of Mora preferences | No OS image restore or boot rollback |
| Bridge | Local PE/ELF inspection and reviewable dry-run plans | Does not launch inspected targets |
| Control | Shell focus, reduced-motion and resource-profile preferences | Does not control kernel scheduling or hardware power |
| Proof | Local SHA-256 hashing | Does not verify C2PA manifests or signer identity |
| Mora Boost | OPlague Windows gaming-lab entry point | No browser-side driver or kernel tuning |

The canonical records are [Preinstalled applications](docs/PREINSTALLED_APPLICATIONS.md), the [versioned application catalogue](catalogs/preinstalled-applications.v1.json) and its [JSON Schema](schemas/preinstalled-applications.v1.schema.json). Proposed extensions in the [base application catalogue](catalogs/dak-base-applications.v1.yaml) remain specifications until registered and implemented.

**Requirements:** Git, Node.js 18+ for JavaScript contract tests, and Python 3 for validation tools.

DuckOS pins four specialist repositories as independent Git submodules under projects/:

| Project | Role in the workspace |
|---|---|
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Systems language, reference runtime and native developer workbench |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Processor inspection and bounded systems utilities |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only device and driver evidence workbench |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Procedural sample generation and offline DSP |

To initialize the exact commits pinned by DuckOS in an existing checkout:

~~~sh
python tools/federate_repositories.py sync
~~~

The federation tool validates repository identity, pin and checkout state. It refuses to overwrite local submodule changes. Imported projects are source checkouts, not automatically built, executed, loaded as drivers or promoted to OS services.

This initializes the commits recorded by DuckOS. It does not update the submodules to their latest upstream revisions or overwrite local submodule changes.

The Duck Desktop maintenance workspace discovers the pinned projects/reaper checkout, launches Reaper Studio as a separate process and delegates static checks to Reaper's own CLI:

~~~sh
git submodule update --init projects/reaper
duckos reaper status
duckos reaper studio
duckos reaper check ./examples/program.rpr
```

## Build the experimental boot image

On Linux x86_64, install GCC, binutils, curl, tar, xorriso and sha256sum, then run:

    boot/build-iso.sh --work-dir build/duckos-boot --output build/DuckOS-Stage1-x86_64.iso

The pinned Limine binary archive is SHA-256 checked before use. The ISO is intended for BIOS and UEFI x86_64 boot. QEMU verification with OVMF is documented in [Bootable image](docs/BOOTABLE_IMAGE.md); a successful build alone is not evidence that every physical machine is supported.

## Run and verify

Open `mora/index.html` in a modern browser. The shell has no external runtime dependencies. Run browser contract tests with Node.js 18+:

```sh
npm test
```

Collect a read-only hardware snapshot:

```sh
duckos hardware-inventory --output hardware-inventory.json
```

## Product and system specifications

- [Mora design system](MORA_DESIGN_SYSTEM.md) · [Mora integration](docs/MORA_INTEGRATION.md) · [Mora Commons](docs/MORA_COMMONS.md)
- [Preinstalled applications](docs/PREINSTALLED_APPLICATIONS.md) · [Versioned app catalogue](catalogs/preinstalled-applications.v1.json)
- [Repository federation](docs/REPOSITORY_FEDERATION.md) · [Native Reaper integration](docs/REAPER_INTEGRATION.md)
- [DuckBridge](docs/DUCKBRIDGE.md) · [Windows compatibility](docs/WINDOWS_COMPATIBILITY.md) · [Deployment](docs/DEPLOYMENT.md)

## Engineering rule

Describe behavior from current source, tests, schemas and CI. A catalogue or roadmap is not proof of implementation. Browser preferences are not kernel enforcement; PE inspection is not Windows process execution; SHA-256 is not proof of authorship.
