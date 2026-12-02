# DuckOS · Mora desktop

DuckOS is the operating-system project. **Mora** is its unified desktop: one home screen, one application catalogue, one visual language and one window workspace for browser content, system tools and native project applications.

## One desktop, three content types

The product catalog now defines **20 first-party application concepts**: the original seven (Cockos, Kavun, Ka-bon, Gloverty, Po, Illidia and Unify) plus 13 additions (Sestem, SetupUP, Orriganize, Abriganza, Olaab, Concrete Thump, Seu-Beu, Love-IL, Poi, Poi-2, Po-2, GameCharager and EXEdotEXE). The new names were supplied without role descriptions, so their first-scope meanings are documented as working product interpretations. Their Mora panels are partial browser-local tools, not native system services. Product boundaries and proposed integrations remain in the [preinstalled application specification](docs/PREINSTALLED_APPLICATIONS.md) and [versioned application catalog](catalogs/preinstalled-applications.v1.json). A product specification is not evidence that an app ships in a bootable image.

The separate DAK foundational package proposal contains the existing 15 system and everyday apps plus these 13 additions. It remains a design catalog: proposed API and capability identifiers must be registered before production packaging ([DAK base application catalog](catalogs/dak-base-applications.v1.yaml)).

**Seven first-party web workspaces** — Cockos, Kavun, Ka-bon, Gloverty, Po, Illidia and Unify. They open inside Mora windows using the maintained local browser module runtime in [prototype/mora-home.html](prototype/mora-home.html). They use browser-local data and supported browser APIs. Microphone, camera, screen-capture and clipboard access remain subject to browser permissions. These modules are not native OS services.

**Six Mora system tools** — Mora AI, Sentinel, Restore, Bridge, Control and Proof. They provide the current browser-shell functions: allowlisted intent planning with explicit approval, local permission preferences, shell-settings recovery, PE/ELF header inspection, workspace preferences and SHA-256 hashing. They do not claim to be kernel services, a native capability broker, atomic OS updater or executable loader.

Clone the complete source workspace with `git clone --recurse-submodules https://github.com/Ivan-VHS/DuckOS.git`. For an existing checkout, run `python tools/federate_repositories.py sync`; it initializes only the commits pinned by DuckOS and refuses to overwrite local submodule changes. Imported projects are source checkouts, not automatically built, launched, loaded as drivers or claimed as boot-ready OS services. Reaper is the explicit exception for user-approved source checking and Studio launch through the [native Reaper workbench](docs/REAPER_INTEGRATION.md); this does not grant kernel or device privileges. See [Repository federation](docs/REPOSITORY_FEDERATION.md).
## Mora desktop

**Start here:** [Mora desktop shell](mora/index.html).

Mora uses the fixed DuckOS Soft Glass profile: quiet graphite surfaces, warm-white content and a muted duck-yellow accent, with original low-contrast folds and a centred application launcher. Amber, Dark and Light are not separate modes. The [Mora Design System](MORA_DESIGN_SYSTEM.md) supplies the canonical semantic tokens; the shell adds an installable web manifest, persistent single-palette preferences and a scoped offline cache. It includes twenty first-party applications, the Mora Commons catalogue, nine system tools and the native Duck Desktop optimizer integration. The browser shell includes a centred icon launcher, draggable Soft Glass windows, compact widgets, responsive layout, local preferences, reduced-motion support and keyboard navigation.

The optional [Mora Blade Hub](docs/MORA_BLADE_HUB.md) adds four console-inspired navigation blades, three saved workspaces, RU/UA/RU-UA labels, bilingual semantic paths, a 20-vector index, app registry audit and optional Gamepad API controls. It sits above the existing 29-panel catalogue and does not replace the default desktop.

The system tools are:

- **Mora AI:** allowlisted local intent planning, readable action preview and explicit approval. No free-form shell execution or connected LLM is claimed.
- **Sentinel:** deny-by-default capability preferences for microphone, camera, location, files, network and clipboard. A native capability broker is still needed for process enforcement.
- **Restore:** versioned backup and restore of Mora preferences, with an A/B update workflow preview. This is not an OS-image updater or boot rollback.
- **Bridge:** local PE/ELF inspection in Mora; the native DuckBridge CLI discovers runtimes and prepares reviewable plans. Its Illidia game launcher can start registered native games or invoke installed Wine-compatible runtimes.
- **Control:** persistent shell preferences for focus, reduced motion and a selectable resource profile. These do not change kernel scheduling or hardware power.
- **Proof:** local SHA-256 calculation. It does not verify C2PA manifests or signer identity.
- **Illidia:** local game library and CLI launcher with per-game Wine/Proton data, optional GameMode/MangoHud and structured process results. The Mora browser shell cannot launch host executables directly.
- **Mora Boost:** a single entry point to OPlague's Windows gaming lab for hardware snapshots, NVIDIA telemetry, Windows reliability events, reversible power sessions, frametime benchmarking and validated per-device profiles. It does not claim browser-side driver or kernel control.

### Bilingual and deep-time platform layer

Mora starts in Russian and includes a persistent Ukrainian interface option across the desktop shell, common system panels and core application screens. The reviewed dictionary covers the primary navigation, application catalogue, local workspace tools, accessibility labels and demo panels. The local intent parser accepts Ukrainian forms for its existing allowlisted actions. App IDs, file paths and user-authored notes remain unchanged.

The Sestem panel displays the separate epoch `86 452 654 432 564 423 644` years using bounded JavaScript `BigInt` values. This speculative chronology never replaces the host civil clock. Restore stores local Mora preference snapshots in versioned UTF-8 envelopes with CRC32 corruption detection and bounded parent-linked settings branches. CRC32 is not cryptographic authentication. The update screen builds a gated A/B plan; it does not install a system image, write a boot slot or perform a native rollback.

The Mora command palette opens with `Ctrl+K`, Control with `Ctrl+,`, and the top Mora window closes with `Ctrl+W`. These are browser-shell shortcuts, not global native desktop hotkeys. See [Mora language, chronology and recovery contracts](docs/MORA_LANGUAGE_AND_CHRONOLOGY.md).

The previous one-file [Mora seven-app prototype](prototype/mora-home.html) is retained as a reference implementation while the unified shell evolves.

## Native Reaper workbench

Reaper is integrated into the native **Duck Desktop** maintenance workspace as a first-class developer tool. It discovers the pinned `projects/reaper` checkout, opens Reaper Studio in its own process and delegates static checks to Reaper's own CLI. It does not embed a second language runtime into DuckOS.

Initialize the specialist checkout and inspect the integration:

```sh
git submodule update --init projects/reaper
duckos reaper status
duckos reaper studio
duckos reaper check ./examples/program.rpr
duckos reaper typecheck ./examples/program.rpr
```

The same controls are available in the **Reaper** tab of the native Duck Desktop window (`duckos desktop gui`). The browser-based Mora shell does not launch host processes; native launch is handled by Duck Desktop and the DuckOS CLI. See [Native Reaper integration](docs/REAPER_INTEGRATION.md).

## Visual system and offline support

## Start the combined workspace

## Hardware inventory and driver audit

Collect a bounded, read-only snapshot of PCI/USB devices on Linux or present Plug-and-Play devices on Windows:

```sh
duckos hardware-inventory --output hardware-inventory.json
```

The versioned [hardware inventory contract](schemas/hardware-inventory.v1.schema.json) records detected bus IDs, driver binding state and privacy-preserving per-snapshot identity hashes. It does not install, update, enable or unload drivers. Use Reaper's read-only audit command to validate the snapshot and produce a diagnostic report; actual device support, signed driver packages and kernel enforcement remain native DuckOS work.

## Run and validate

    python mora_host.py

The local host listens only on 127.0.0.1:43860 and opens the canonical desktop at http://127.0.0.1:43860/mora/. It serves the PWA assets, the seven embedded web modules and the local application-discovery/launch API.

For a browser-only preview without native launching:

    python -m http.server 8000

Open http://localhost:8000/mora/. The web modules and Mora system tools remain available, while native applications correctly report that the local launcher is not connected.

The tests cover the browser-shell contracts, runtime package/integrity policy, argument-vector process creation and a real Windows-host PE process in the Windows CI job. They do not prove native DuckOS kernel, driver, compositor or boot-image behavior.

## Host executable runtime

The current real launcher is a host service, not a pretend browser execution button and not yet a kernel PE loader. Install the project in an editable Python environment:

```powershell
py -3 -m pip install -e .
duckos runtime list
duckos runtime bridge
```

The Reaper policy source files are syntax-checked and exercised by the separate Reaper contract workflow. The browser shell modules can also be syntax-checked directly:

```sh
node --check mora/app.js
node --check mora/shell.js
```

The existing Python validation remains available:

```sh
python -m pip install jsonschema
python -m unittest discover -s tests -v
python tools/validate_app_catalog.py
python tools/validate_system_apps.py
```

Open `http://localhost:8000/mora/`. Select an EXE or ZIP game package in Bridge, import it, select its runtime and approve the launch. The pairing token stays only in the current Mora window's memory.

## Release packaging and deployment planning

The native Python toolchain now provides deterministic, optionally Ed25519-signed component bundles, SHA-256 inventory and verification, plus non-destructive GPT A/B/recovery/data layout planning for USB, PXE, UEFI HTTP Boot/iPXE and cloud deployment targets.

See [Release and deployment tooling](docs/DEPLOYMENT.md). These commands produce a verified component archive or deployment plan; they do not yet build a bootable ISO/USB image, install to a physical disk, convert cloud images, or implement firmware Secure Boot and boot rollback.

## System architecture and maturity

The 2026 OS design directions are tracked as service contracts in [Mora system policy](mora/system-policy.json) and in the [Mora integration guide](docs/MORA_INTEGRATION.md). The coordinated architecture, shared interfaces, dependency gates and acceptance criteria for all eleven native-transition workstreams are defined in the [Mora-to-DuckOS native transition architecture](docs/NATIVE_TRANSITION_ARCHITECTURE.md).

On Windows, PE applications are created as real host processes through the Windows process API via Python's argument-vector process creation. They run with the current user's Windows permissions; this is not an AppContainer or DuckOS kernel sandbox. The first launch requires explicit approval for an unisolated host process.

On Linux/macOS/POSIX hosts, Windows PE requires an installed Wine runtime. On Linux, optional bubblewrap isolation restricts the filesystem view and can isolate the network namespace. DOS MZ/COM programs require DOSBox or DOSBox-X. QEMU can boot an existing registered guest disk; it does not run an arbitrary host EXE by itself. The guest disk defaults to snapshot mode and its virtual network adapter is disabled.

```sh
duckos runtime list
duckos runtime import ~/Games/game.zip --entrypoint "Game/game.exe"
duckos runtime launch APP_ID --adapter wine --allow-unisolated
duckos runtime vm-register windows-guest ~/VMs/windows.qcow2 --memory 8192 --cpus 4
duckos runtime vm-launch windows-guest --allow-unisolated
```

Install host dependencies using the package manager for the selected distribution. Wine is not bundled. DOSBox and QEMU are separate optional packages; unavailable runtimes are shown as unavailable rather than simulated.

DXVK can be installed into one managed Wine prefix only from an archive supplied by the user with its expected SHA-256 digest:

```sh
duckos runtime dxvk-install APP_ID dxvk.tar.gz --sha256 YOUR_64_CHARACTER_SHA256
```

DXVK covers Direct3D 9/10/11 to Vulkan. Direct3D 12 is **not** implemented by DXVK and currently has no vkd3d-proton adapter in this launcher. QEMU uses virtual VGA; GPU passthrough and gaming-grade 3D acceleration are not configured.

The host bridge binds only to `127.0.0.1`, uses a random bearer token, accepts local browser origins, and never accepts shell command strings. Imported packages are stored privately, checked against their per-file SHA-256 manifest before launch, and treated as untrusted. No Windows network sandbox is claimed; host-native Windows applications retain the current user's normal network permissions.

## Native launch readiness

| Application | Existing entry point | Availability requirement |
|---|---|---|
| Intent UI and approvals | Limited allowlisted local actions with review | privileged action broker, audit and rollback |
| Local models and AI-native scheduling | Not connected | local inference runtime, NPU discovery and kernel scheduler |
| Immutable atomic updates | Local settings snapshot only | signed images, A/B slots, boot verification and recovery |
| Sandboxing and zero trust | Preferences only | per-process isolation, capability checks and device broker |
| Provenance | SHA-256 only | C2PA parsing, signer trust and signature validation |
| Adaptive workspace | Responsive browser layout, reduced motion | native compositor, display migration and XR runtime |
| Multimodal input | Keyboard, pointer and touch | speech, gesture and accessibility services |
| Windows/Linux compatibility | PE inspection and prefix metadata; Linux host CLI for installed Wine/Proton/DOSBox, managed Wine prefixes, allowlisted Winetricks components, external manager launch and isolated ReactOS QEMU guest | native in-DuckOS NT/Win32 process runtime, host sandbox, kernel drivers, anti-cheat compatibility, complete graphics/audio/input integration and per-game verification |
| Declarative configuration | Versioned shell preference object | system-wide desired-state and package manager |
| Energy awareness | UI profile preference | CPU/GPU/NPU scheduler, thermal policy and VRR |
| Hardware inventory | Read-only PCI/USB (Linux) and PnP (Windows) snapshot | PCI/USB/ACPI enumeration in kernel, signed driver installation and device recovery |

A card is not marked ready merely because a repository is listed. Mora checks the local checkout and expected executable target. Unbuilt targets remain disabled with an explanatory status.

## DuckOS Extended Terminal

The separate user-space extended terminal is available through `duckos terminal`. It provides an allowlisted command registry for existing hardware, desktop, DuckBridge, compatibility and module diagnostics, plus local aliases, bounded history, prompt settings and an explicit extension API. It does not launch a host shell, execute arbitrary commands or load third-party extensions automatically. See [Extended Terminal](docs/EXTENDED_TERMINAL.md) for commands, state handling, security boundaries and tests.

~~~sh
duckos terminal
duckos terminal run "hardware inventory"
duckos terminal run "bridge runtimes"
~~~

## DuckOS Extended Terminal

The separate user-space extended terminal is available through `duckos terminal`. It provides an allowlisted command registry for existing hardware, desktop, DuckBridge, compatibility and module diagnostics, plus local aliases, bounded history, prompt settings and an explicit extension API. It does not launch a host shell, execute arbitrary commands or load third-party extensions automatically. See [Extended Terminal](docs/EXTENDED_TERMINAL.md) for commands, state handling, security boundaries and tests.

~~~sh
duckos terminal
duckos terminal run "hardware inventory"
duckos terminal run "bridge runtimes"
~~~

## Native Duck Desktop optimizer

The native user-space maintenance utility complements the Mora browser shell. It provides a read-only desktop and resource audit, confirmed move-to-Inbox file organization, reversible current-user startup management and a Tk maintenance window.

~~~sh
duckos desktop audit
duckos desktop gui
duckos desktop startup list
~~~

It does not claim to be the native compositor or manage machine-wide services. See [Duck Desktop optimization](docs/DESKTOP_OPTIMIZATION.md) for commands, safety boundaries and implementation status.

## Fifteen system utilities and hardware bench contracts

The additional system utility catalogue is kept separate from the twenty first-party Mora application identities: [catalogue](catalogs/system-applications.v1.json), [JSON Schema](schemas/system-applications.v1.schema.json) and [runtime guide](docs/DESKTOP_RUNTIME.md). Mora exposes a System Apps entry with all fifteen identities. The host-side `duckos.desktop` package provides numbered launcher slots, exact-hash unsigned approvals, A/B image state transitions, board-profile interlocks and hash-chained audit/serial records.

Useful commands:

```sh
duckos desktop catalog
duckos desktop slots --state ~/.local/state/duckos/launcher.json list
duckos desktop package-verify ./candidate.pkg --trust-store ~/.local/state/duckos/trust.json
duckos desktop bench-profile ./bench/board-rev-a.json
```

The launcher currently creates structured requests rather than processes. Image activation and bench operation require explicit native adapters; the repository does not yet provide physical power switching, PCIe/NPU register access, probe sampling or UART device drivers.

## Windows application compatibility

DuckOS includes a read-only PE32/PE32+ inspection engine, isolated prefix scaffolding and structured runtime planning. **Illidia** adds a real local game library and can launch native matching-architecture ELF games or start installed Wine/Proton/CrossOver/Bottles runtimes for Windows games. It is not a Wine replacement: native NT/Win32 process execution, graphics/audio translation inside DuckOS and kernel-enforced sandboxing remain future work. See [Windows compatibility](docs/WINDOWS_COMPATIBILITY.md), [DuckBridge](docs/DUCKBRIDGE.md) and [Illidia](docs/ILLIDIA.md) for supported workflows and boundaries.

## Documentation

Start with the [DuckOS documentation index](docs/README.md). The [unified documentation and semantics standard](docs/UNIFIED_DOCUMENTATION_STANDARD.md) defines terminology, maturity states, runtime claims and evidence requirements. The [repository-wide Markdown and Roadmap Execution Plan](docs/MARKDOWN_AND_ROADMAP_EXECUTION_PLAN.md) governs all 32 maintained Markdown files, technical plans, documentation ownership, evidence gates and coordinated updates.

- [Mora Commons unified application catalogue](docs/MORA_COMMONS.md)
- [Preinstalled application suite](docs/PREINSTALLED_APPLICATIONS.md)
- [Mora shell and native integration](docs/MORA_INTEGRATION.md)
- [Mora language, chronology and recovery contracts](docs/MORA_LANGUAGE_AND_CHRONOLOGY.md)
- [DuckBridge runtime discovery and launch planning](docs/DUCKBRIDGE.md)
- [Illidia game library and launcher](docs/ILLIDIA.md)
- [Mora Boost and OPlague gaming integration](docs/GAMING_PERFORMANCE_INTEGRATION.md)
- [Mora machine-readable system policy](mora/system-policy.json)
- [Fifteen system utilities and bench runtime](docs/DESKTOP_RUNTIME.md)
- [System utility catalogue](catalogs/system-applications.v1.json)

Implementation maturity, supported platforms and subsystem behavior must be stated from the current source, build configuration and tests.

## Validate

Project author/developer: **Ivan-VHS**. Preserve the authorship, contributions and license notices of existing contributors and dependencies.

Mora's launcher, Blade Hub and window treatment use project-authored glyphs, CSS and SVG, plus general category-navigation and motion ideas. No Apple or Xbox/Microsoft proprietary logos, screenshots, fonts, sounds, artwork or source code are bundled. The Blade Hub is an independent DuckOS concept and is not affiliated with Microsoft.
