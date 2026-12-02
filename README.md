<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/readme/hero-banner-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="assets/readme/hero-banner-light.svg">
    <img src="assets/readme/hero-banner-light.svg" alt="DuckOS operating-system project and Mora desktop shell" width="880">
  </picture>
</p>

DuckOS is an operating-system engineering project that combines a Reaper-first system contract, native developer tools and Mora — a browser-based desktop shell for the current user-space experience.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="mora/icon.svg">
  <img src="mora/icon-light.svg" alt="Mora and DuckOS mark: a circular yellow and dark geometric emblem" width="112">
</picture>

The product catalog now defines **21 first-party application concepts**: the original seven (Cockos, Kavun, Ka-bon, Gloverty, Po, Illidia and Unify) plus 13 additions (Sestem, SetupUP, Orriganize, Abriganza, Olaab, Concrete Thump, Seu-Beu, Love-IL, Poi, Poi-2, Po-2, GameCharager and EXEdotEXE), plus Jora as a formula-driven application synthesis and local catalogue workbench. The new names were supplied without role descriptions, so their first-scope meanings are documented as working product interpretations. Their Mora panels are partial browser-local tools, not native system services. Product boundaries and proposed integrations remain in the [preinstalled application specification](docs/PREINSTALLED_APPLICATIONS.md) and [versioned application catalog](catalogs/preinstalled-applications.v1.json). A product specification is not evidence that an app ships in a bootable image.

The separate DAK foundational package proposal contains the existing 15 system and everyday apps plus these 13 additions. Separately, the Mora Commons store now has 13 foundational categories and 28 product listings; the first 13 are working browser-local modules, while the 15 specialist listings remain specifications. It remains a design catalog: proposed API and capability identifiers must be registered before production packaging ([DAK base application catalog](catalogs/dak-base-applications.v1.yaml)).

> **Status:** Active development. The browser-based Mora shell, Node.js shell tests, Python build/integration tools and a native C11 boot-contract library with CTest coverage are present. DuckOS is **not yet a bootable general-purpose operating-system image**; hardware enforcement and several native backend services remain future work.
>
> **Toolchain:** Node.js 18+ for Mora tests (CI uses Node 22); Python 3.10+ for the CLI and engineering tools; CMake 3.21+ and a C11 compiler for the native contract library. A modern browser is needed for Mora.

## Quick Start

Clone DuckOS with the four pinned specialist repositories:

~~~sh
git clone --recurse-submodules https://github.com/Ivan-VHS/DuckOS.git
cd DuckOS
npm test
~~~

Mora uses the single DuckOS black/white/yellow visual profile: near-black surfaces, white content and a shared duck-yellow accent, with restrained vertical folds around a deep radial centre. Amber, Dark and Light are not separate modes. The [Mora Design System](MORA_DESIGN_SYSTEM.md) supplies the canonical semantic tokens; the shell adds an installable web manifest, persistent single-palette preferences and a scoped offline cache. It includes 33 first-party product panels (20 existing concepts plus 13 new local-first Mora Commons modules), nine system tools and the native Duck Desktop optimizer integration. The browser shell includes draggable windows, live clock, dashboard widgets, responsive layout, local preferences and keyboard navigation. Mora Commons now presents 28 products across 13 foundational categories; its first 13 independent-brand applications launch local-first modules in the Mora browser shell. The remaining 15 specialist listings remain product specifications until their modules are implemented.

The dedicated **Gazette** browser app provides a skeuomorphic paper-style news reader with Ukrainian, world and technology RSS sources, local bookmarks and a bounded offline headline cache. It is separate from system notifications; full stories remain on publisher sites. See [News feed](docs/NEWS_FEED.md) for source, privacy and cache boundaries.

- **Mora AI:** allowlisted local intent planning, readable action preview and explicit approval. No free-form shell execution or connected LLM is claimed.
- **Sentinel:** deny-by-default capability preferences for microphone, camera, location, files, network and clipboard. A native capability broker is still needed for process enforcement.
- **Beelzebub AV:** separate Java 17+ user-space file scanner with streaming SHA-256, EICAR test-string detection, local indicators, bounded script heuristics, selected-folder WatchService and explicit quarantine. It is not a kernel minifilter or system-wide prevention layer.
- **Restore:** versioned backup and restore of Mora preferences, with an A/B update workflow preview. This is not an OS-image updater or boot rollback.
- **Bridge:** local PE/ELF inspection in Mora; the native DuckBridge CLI discovers compatibility runtimes and prepares reviewable launch plans. It still does not launch targets.
- **Control:** persistent shell preferences for focus, reduced motion and a selectable resource profile. These do not change kernel scheduling or hardware power.
- **Proof:** local SHA-256 calculation. It does not verify C2PA manifests or signer identity.
- **Mora Boost:** a single entry point to OPlague's Windows gaming lab for hardware snapshots, NVIDIA telemetry, Windows reliability events, reversible power sessions, frametime benchmarking and validated per-device profiles. It does not claim browser-side driver or kernel control.

Open [http://localhost:8000/mora/](http://localhost:8000/mora/) in a browser. The shell is a local browser application; it does not acquire native process, kernel or driver privileges.

Install the DuckOS CLI and run its validation tools:

See the [Газета news feed implementation note](docs/NEWS_FEED.md) for source, caching, privacy and native-service boundaries.

## Beelzebub AV

The native Beelzebub AV security application is implemented as a Java 17+ process with its own Mora-themed Swing interface. Duck Desktop builds and opens it in a separate process; Mora's browser panel does not access host files. The scanner provides selected-directory scans and JSON reports, local SHA-256 indicator import, EICAR test-string detection, conservative script heuristics, optional selected-folder monitoring and user-approved quarantine with safe restoration.

~~~sh
duckos beelzebub status
duckos beelzebub gui
duckos beelzebub scan "$HOME/Downloads"
duckos beelzebub ingest
~~~

The current implementation is a user-space scanner, not a complete kernel antivirus: no memory, network or boot scanning, process blocking, kernel filesystem filter, automatic disinfection, automatic deletion or bundled live malware feed is claimed. Build and verification details are in [Beelzebub AV](docs/BEELZEBUB_AV.md).

## Beelzebub AV · Go honeypot integration

The Java file scanner remains the endpoint-scanning component. An optional standard-library Go event bridge connects the upstream Beelzebub v3 deception runtime to a local behavioural-intelligence view inside the Java application. DuckOS starts it with:

~~~sh
duckos beelzebub ingest
~~~

The bridge binds only to loopback, uses a generated bearer token, stores redacted event metadata and hashes, and never receives authority to scan or quarantine host files. Upstream Beelzebub needs the separate patch-set under apps/beelzebub-av/upstream/beelzebub-v3; the DuckOS PR does not modify the third-party upstream repository directly. The patch is pinned to the upstream v3 commit in its README, and CI checks that it applies and runs the focused upstream Go tests.

## Jora application synthesis

Jora is available as a separate Mora application and through the native DuckOS CLI. Formula Studio previews component composition and graph integration; the native CLI generates a source-first package and verifies its manifest, checksums, helper syntax and Reaper source through the existing bounded Reaper workbench.

```sh
duckos jora status
duckos jora formula "текстовый редактор + аудиоредактор + переводчик"
duckos jora create --formula "текстовый редактор + аудиоредактор + переводчик" --output ./slovovolna.jora
duckos jora verify ./slovovolna.jora
duckos jora publish ./slovovolna.jora --channel experimental
duckos jora catalog
```

The catalogue is local to the current user. Jora does not provide a public marketplace, stable release channel, native installer or kernel service. Reaper source checking does not imply native compilation or execution. See [Jora integration](docs/JORA_INTEGRATION.md).

## Native Reaper workbench

Build and test the native C11 boot-contract library:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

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
duckos reaper typecheck ./examples/program.rpr
```

The same controls are available in the **Reaper** tab of the native Duck Desktop window (`duckos desktop gui`). The browser-based Mora shell does not launch host processes; native launch is handled by Duck Desktop and the DuckOS CLI. See [Native Reaper integration](docs/REAPER_INTEGRATION.md).

## Visual system and offline support

The portable palette and geometry tokens are maintained in [mora/theme.json](mora/theme.json). The service worker is scoped to the Mora directory, caches only Mora shell assets and removes only older caches named with the `mora-shell-` prefix.

## Hardware inventory and driver audit

Collect a bounded, read-only snapshot of PCI/USB devices on Linux or present Plug-and-Play devices on Windows:

```sh
duckos hardware-inventory --output hardware-inventory.json
```

The versioned [hardware inventory contract](schemas/hardware-inventory.v1.schema.json) records detected bus IDs, driver binding state and privacy-preserving per-snapshot identity hashes. It does not install, update, enable or unload drivers. Use Reaper's read-only audit command to validate the snapshot and produce a diagnostic report; actual device support, signed driver packages and kernel enforcement remain native DuckOS work.

## Run and validate

Open **mora/index.html** in a modern browser. The shell has no external runtime dependencies. A secure browser context may be needed for Web Crypto file hashing.

Run the JavaScript contract tests with Node.js 18 or newer:

```sh
npm test
```

The existing Python validation remains available:

```sh
python -m pip install jsonschema
python -m unittest discover -s tests -v
python tools/validate_app_catalog.py
```

The tests cover the browser-shell contracts and local helper logic; they do not prove kernel, driver, compositor or boot-image behavior.

## Release packaging and deployment planning

The native Python toolchain now provides deterministic, optionally Ed25519-signed component bundles, SHA-256 inventory and verification, plus non-destructive GPT A/B/recovery/data layout planning for USB, PXE, UEFI HTTP Boot/iPXE and cloud deployment targets.

See [Release and deployment tooling](docs/DEPLOYMENT.md). These commands produce a verified component archive or deployment plan; they do not yet build a bootable ISO/USB image, install to a physical disk, convert cloud images, or implement firmware Secure Boot and boot rollback.

## Predictive security stack

DuckOS includes a compiled C11 security foundation, Reaper system-policy contracts and a bounded Python user-space analysis service for predictive security. The service accepts versioned telemetry batches, correlates process/file/network/identity/integrity events, builds causal chains, scores supplied indicators, produces explainable advisory recommendations and exports redacted forensic context. It also provides an explicit managed-root file snapshot API, read-only SHA-256 manifest verification, HMAC-authenticated mesh-alert envelopes and workload-aware scan hints.

Native CLI entry points:

- duckos security status — exact subsystem maturity and enforcement boundaries;
- duckos security analyze EVENTS.json — offline analysis of caller-supplied events;
- duckos security snapshot create ROOT RELATIVE_PATH — explicit pre-change snapshot;
- duckos security snapshot restore ROOT SNAPSHOT_ID — verified restore;
- duckos security integrity ROOT MANIFEST.json — read-only integrity verification.

The analysis and snapshot APIs run in user space; Reaper contracts are wired into the OS service, trust, IPC, telemetry and driver-policy layers. This is not yet a live kernel antivirus. Process, memory, filesystem, browser-token and network sensors; native pre-operation interception; hardware memory isolation; actual sandbox execution; protected driver loading; autonomous repair and mesh networking remain native OS bring-up work. See [Predictive security architecture](docs/SECURITY_ARCHITECTURE.md) and [versioned event schema](schemas/security-events.v1.schema.json).

## System architecture and maturity

The 2026 OS design directions are tracked as service contracts in [Mora system policy](mora/system-policy.json) and in the [Mora integration guide](docs/MORA_INTEGRATION.md).

| Area | Current Mora shell | Native DuckOS work still required |
|---|---|---|
| Intent UI and approvals | Limited allowlisted local actions with review | privileged action broker, audit and rollback |
| Local models and AI-native scheduling | Not connected | local inference runtime, NPU discovery and kernel scheduler |
| Immutable atomic updates | Local settings snapshot only | signed images, A/B slots, boot verification and recovery |
| Sandboxing and zero trust | Preferences only | per-process isolation, capability checks and device broker |
| Provenance | SHA-256 only | C2PA parsing, signer trust and signature validation |
| Adaptive workspace | Responsive browser layout, reduced motion | native compositor, display migration and XR runtime |
| Multimodal input | Keyboard, pointer and touch | speech, gesture and accessibility services |
| Windows/Linux compatibility | PE32/PE32+ header, section and import inspection; prefix scaffolding and CLI diagnostics | native executable loader, Win32/NT APIs, graphics/audio translation and launcher integration |
| Declarative configuration | Versioned shell preference object | system-wide desired-state and package manager |
| Energy awareness | UI profile preference | CPU/GPU/NPU scheduler, thermal policy and VRR |
| Hardware inventory | Read-only PCI/USB (Linux) and PnP (Windows) snapshot | PCI/USB/ACPI enumeration in kernel, signed driver installation and device recovery |

No browser control is described as a native kernel, driver, sandbox, updater or hardware implementation. In particular, PE inspection is not Windows program execution, settings snapshots are not atomic OS rollback, and SHA-256 does not authenticate a file's author.

## DuckOS Extended Terminal

The separate user-space extended terminal is available through `duckos terminal`. It provides an allowlisted command registry for existing hardware, desktop, DuckBridge, compatibility and module diagnostics, plus local aliases, bounded history, prompt settings and an explicit extension API. It does not launch a host shell, execute arbitrary commands or load third-party extensions automatically. See [Extended Terminal](docs/EXTENDED_TERMINAL.md) for commands, state handling, security boundaries and tests.

~~~sh
duckos terminal
duckos terminal run "hardware inventory"
duckos terminal run "bridge runtimes"
~~~

These commands belong to the installed DuckOS CLI/native Duck Desktop workflow. The browser-only Mora shell does not launch host processes. See [Native Reaper integration](docs/REAPER_INTEGRATION.md).

## Architecture

~~~mermaid
flowchart TB
    A[Browser] --> B[Mora shell]
    B --> C[Local UI state and shell cache]
    D[DuckOS CLI and native Duck Desktop] --> E[User-space tools]
    E --> F[Reaper / OPlague / Pytyliki integrations]
    G[C11 foundation library] --> H[Boot contract tests]
~~~

| Path | Responsibility |
|---|---|
| mora/ | Browser shell, CSS, modules, manifest, service worker and local theme tokens |
| duckos/ | Python CLI and user-space engineering tools |
| foundation/ | Native C11 boot information and contract library |
| projects/ | Commit-pinned Git submodules for the four specialist repositories |
| catalogs/ and schemas/ | Versioned product, integration and data contracts |
| tools/ and tests/ | Federation, validation, inventory and regression tests |
| docs/ | Architecture, application boundaries and integration contracts |

## Compatibility and safety

| Layer | Requirement / current scope |
|---|---|
| Mora shell | Modern browser; serve repository root over HTTP for service-worker behavior |
| Mora shell tests | Node.js 18+; CI uses Node.js 22 |
| DuckOS CLI and tools | Python 3.10+ |
| Native boot-contract library | CMake 3.21+ and C11 compiler |
| Live hardware inventory | Linux PCI/USB or Windows Plug and Play paths as implemented |
| Bootable OS image / native kernel | Not yet supplied by the current repository build |

## Jora application synthesis

Jora is a separate Mora application and native DuckOS source-synthesis tool. Formula Studio previews component composition and integration graphs; the native CLI creates source-first Reaper packages, checks their hashes and validates Reaper source through the bounded Reaper workbench.

    duckos jora status
    duckos jora formula "текстовый редактор + аудиоредактор + переводчик"
    duckos jora create --formula "текстовый редактор + аудиоредактор + переводчик" --output ./slovovolna.jora
    duckos jora verify ./slovovolna.jora
    duckos jora publish ./slovovolna.jora --channel experimental
    duckos jora catalog

The catalogue is local to the current user. There is no public marketplace, stable release channel, native installer or kernel service. Reaper source checking does not imply native compilation or program execution. See [Jora integration](docs/JORA_INTEGRATION.md).

## Documentation

## Revival highlights

- [Mora Commons unified application catalogue](docs/MORA_COMMONS.md)
- [Preinstalled application suite](docs/PREINSTALLED_APPLICATIONS.md)
- [Jora formula-driven application synthesis](docs/JORA_INTEGRATION.md)
- [Mora shell and native integration](docs/MORA_INTEGRATION.md)
- [DuckBridge runtime discovery and launch planning](docs/DUCKBRIDGE.md)
- [Mora Boost and OPlague gaming integration](docs/GAMING_PERFORMANCE_INTEGRATION.md)
- [Mora machine-readable system policy](mora/system-policy.json)
- [Beelzebub AV implementation and report contract](docs/BEELZEBUB_AV.md)

| Previous README flow | Updated README flow |
|---|---|
| OS, desktop and product catalogue mixed together | Browser shell, native tools and OS foundation separated |
| Roadmap concepts could read like shipped apps | Catalogue maturity is explicit |
| Long descriptions before a runnable entry | Clone, preview and tests at the top |
| Screenshot/license status unclear | Missing artifacts called out honestly |

## Roadmap

- [x] Mora browser shell and local user-space interaction model.
- [x] Node.js Mora test suite and Python engineering/validation CLI.
- [x] Native C11 boot-contract library and CTest target.
- [x] Four specialist repositories pinned as independent submodules.
- [x] Native Reaper launcher and static-check delegation through Duck Desktop/CLI.
- [ ] Add a reproducible current Mora desktop screenshot to assets/screenshots/.
- [ ] Implement privileged capability enforcement and native system-service backends.
- [ ] Add a verifiable bootloader/kernel image pipeline before describing DuckOS as bootable.

## Contributing and project policy

Before opening a pull request, run the Mora tests, Python unit tests, catalogue/evolution validators and native CTest commands shown above. Changes to a versioned catalogue must update its schema/validator and must preserve the rule that submodules are pinned source dependencies, not automatically executed components.

Useful entry points: [documentation index](docs/README.md), [architecture](docs/ARCHITECTURE.md), [Mora design system](MORA_DESIGN_SYSTEM.md), [repository federation](docs/REPOSITORY_FEDERATION.md), [issues](https://github.com/Ivan-VHS/DuckOS/issues) and [commit history](https://github.com/Ivan-VHS/DuckOS/commits/main).

**License:** no LICENSE file is currently present in this repository. Redistribution terms are therefore not specified here; add and review a license before publishing reusable packages or binaries.
