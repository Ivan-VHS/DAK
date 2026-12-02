# DuckOS · Mora desktop

DuckOS is the operating-system project. **Mora** is its unified desktop: one home screen, one application catalogue, one visual language and one window workspace for browser content, system tools and native project applications.

## One desktop, three content types

The canonical shell is [mora/index.html](mora/index.html), styled by [mora/styles.css](mora/styles.css) and powered by [mora/app.js](mora/app.js). Its catalogue contains 17 entries:

**Seven first-party web workspaces** — Cockos, Kavun, Ka-bon, Gloverty, Po, Illidia and Unify. They open inside Mora windows using the maintained local browser module runtime in [prototype/mora-home.html](prototype/mora-home.html). They use browser-local data and supported browser APIs. Microphone, camera, screen-capture and clipboard access remain subject to browser permissions. These modules are not native OS services.

**Six Mora system tools** — Mora AI, Sentinel, Restore, Bridge, Control and Proof. They provide the current browser-shell functions: allowlisted intent planning with explicit approval, local permission preferences, shell-settings recovery, PE/ELF header inspection, workspace preferences and SHA-256 hashing. They do not claim to be kernel services, a native capability broker, atomic OS updater or executable loader.

Mora Amber is the default visual profile: walnut surfaces, amber-sand highlights, muted olive glass and a controlled vertical fold rhythm around a deep radial centre. Dark and Light remain available alternatives. The [Mora Design System](MORA_DESIGN_SYSTEM.md) supplies shared semantic tokens; the shell adds an installable web manifest, persistent Amber/Dark/Light theme and a scoped offline cache. It brings the seven application identities and seven system tools into one workspace. The browser shell includes draggable windows, live clock, dashboard widgets, responsive layout, local preferences and keyboard navigation.

## The 1,000-program ecosystem contract

- **Mora AI:** allowlisted local intent planning, readable action preview and explicit approval. No free-form shell execution or connected LLM is claimed.
- **Sentinel:** deny-by-default capability preferences for microphone, camera, location, files, network and clipboard. A native capability broker is still needed for process enforcement.
- **Restore:** versioned backup and restore of Mora preferences, with an A/B update workflow preview. This is not an OS-image updater or boot rollback.
- **Bridge:** local PE/ELF header inspection. It does not load or launch executables.
- **Control:** persistent shell preferences for focus, reduced motion and a selectable resource profile. These do not change kernel scheduling or hardware power.
- **Proof:** local SHA-256 calculation. It does not verify C2PA manifests or signer identity.
- **Compatibility:** Windows/DOS compatibility centre. Mora builds explicit CLI commands; the Linux host backend detects Wine/Proton/DOSBox and external launchers, manages Wine prefixes, installs selected Winetricks components, launches chosen executables and opens ReactOS QEMU guests after a terminal command is run.

| Repository | Assigned entries | Responsibility |
|---|---:|---|
| Pytyliki | 200 | CPU/host inventory, bounded benchmarks and system evidence |
| Reaper | 250 | Language/runtime, compiler, IDE and developer tooling |
| OPlague | 200 | Device/driver inspection, package and provenance evidence |
| VentuSample | 350 | DSP, audio analysis, sampling, synthesis and offline rendering |
| DuckOS | 0 catalogue IDs | OS integration, IPC, system services and packaging |

The versioned ownership allocation is in [manifests/ivan-vhs-program-adoption.v1.json](manifests/ivan-vhs-program-adoption.v1.json). Its interfaces, safety rules and adoption order are described in [PROGRAM_CATALOGUE_INTEGRATION.md](docs/PROGRAM_CATALOGUE_INTEGRATION.md). These are integration contracts, not proof that every listed capability is implemented. Hardware inspection stays read-only, Reaper runs in user space, OPlague never installs inspected packages, and VentuSample remains an offline DSP owner unless a separately reviewed audio service exists.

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

Python 3.10 or newer is required for the local launcher. Place the four application repositories beside DuckOS or configure their local paths in the user-level Mora workspace settings. Each project retains its own compiler, toolkit, platform and build requirements.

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
| Windows/Linux compatibility | PE/ELF inspection in Mora plus Linux host CLI for Wine/Proton/DOSBox, Wine prefixes and allowlisted Winetricks components | browser-to-host IPC, sandboxing, Windows NT kernel services, kernel drivers, complete audio/input integration and per-game verification |
| Declarative configuration | Versioned shell preference object | system-wide desired-state and package manager |
| Energy awareness | UI profile preference | CPU/GPU/NPU scheduler, thermal policy and VRR |
| Hardware inventory | Read-only PCI/USB (Linux) and PnP (Windows) snapshot | PCI/USB/ACPI enumeration in kernel, signed driver installation and device recovery |

A card is not marked ready merely because a repository is listed. Mora checks the local checkout and expected executable target. Unbuilt targets remain disabled with an explanatory status.

## Windows application compatibility

DuckOS now includes a read-only PE32/PE32+ inspection engine, isolated prefix scaffolding and dry-run launch diagnostics. This is the first compatibility layer, not yet a Wine replacement; native Windows process execution remains blocked until the NT/Win32 runtime and graphics/audio backends exist. See [Windows compatibility](docs/WINDOWS_COMPATIBILITY.md) for commands, scope and the 66-point implementation map.

## Katyuhen ecosystem

**Katyuhen** unifies the project directory and cross-repository contracts for DuckOS/Mora, Reaper, OPlague, Pytyliki and VentuSample. Open the [Katyuhen hub in Mora](mora/index.html) or read the [ecosystem architecture](docs/KATYUHEN_ECOSYSTEM.md) and [versioned registry](ecosystem/katyuhen.v1.json).

## Documentation

The authoritative visual and semantic tokens are [MORA_DESIGN_SYSTEM.md](MORA_DESIGN_SYSTEM.md) and [mora/theme.json](mora/theme.json). The PWA, embedded web modules and native adapters use the same dark/light palette, typography hierarchy, spacing, focus, motion and surface roles. The local host passes MORA_THEME_MODE=dark or light to newly started native processes. Existing native windows retain their current appearance until restarted.

- [Preinstalled application suite](docs/PREINSTALLED_APPLICATIONS.md)
- [Mora shell and native integration](docs/MORA_INTEGRATION.md)
- [Windows compatibility runtime](docs/WINDOWS_COMPATIBILITY.md)
- [Mora machine-readable system policy](mora/system-policy.json)

Implementation maturity, supported platforms and subsystem behavior must be stated from the current source, build configuration and tests.

## Validate

    npm test
    python -m pip install jsonschema
    python -m unittest discover -s tests -v
    python tools/validate_app_catalog.py
    python tools/validate_program_adoption.py

Maintained by Ivan-VHS. Preserve the authorship, contributions and license notices of existing contributors and dependencies.
