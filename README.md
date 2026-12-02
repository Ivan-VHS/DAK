# DuckOS · Mora desktop

DuckOS is the operating-system project. **Mora** is its unified desktop: one home screen, one application catalogue, one visual language and one window workspace for browser content, system tools and native project applications.

## One desktop, three content types

The product catalog now defines **20 first-party application concepts**: the original seven (Cockos, Kavun, Ka-bon, Gloverty, Po, Illidia and Unify) plus 13 additions (Sestem, SetupUP, Orriganize, Abriganza, Olaab, Concrete Thump, Seu-Beu, Love-IL, Poi, Poi-2, Po-2, GameCharager and EXEdotEXE). The new names were supplied without role descriptions, so their first-scope meanings are documented as working product interpretations. Their Mora panels are partial native catalogue views, not native system services. Product boundaries and proposed integrations remain in the [preinstalled application specification](docs/PREINSTALLED_APPLICATIONS.md) and [versioned application catalog](catalogs/preinstalled-applications.v1.json). A product specification is not evidence that an app ships in a bootable image.

The separate DAK foundational package proposal contains the existing 15 system and everyday apps plus these 13 additions. It remains a design catalog: proposed API and capability identifiers must be registered before production packaging ([DAK base application catalog](catalogs/dak-base-applications.v1.yaml)).

**Seven first-party web workspaces** — Cockos, Kavun, Ka-bon, Gloverty, Po, Illidia and Unify. They open inside Mora windows using the maintained local browser module runtime in [prototype/mora-home.html](prototype/mora-home.html). They use browser-local data and supported browser APIs. Microphone, camera, screen-capture and clipboard access remain subject to browser permissions. These modules are not native OS services.

**Six Mora system tools** — Mora AI, Sentinel, Restore, Bridge, Control and Proof. They provide the current browser-shell functions: allowlisted intent planning with explicit approval, local permission preferences, shell-settings recovery, PE/ELF header inspection, workspace preferences and SHA-256 hashing. They do not claim to be kernel services, a native capability broker, atomic OS updater or executable loader.

Clone the complete source workspace with `git clone --recurse-submodules https://github.com/Ivan-VHS/DuckOS.git`. For an existing checkout, run `python tools/federate_repositories.py sync`; it initializes only the commits pinned by DuckOS and refuses to overwrite local submodule changes. Imported projects are source checkouts, not automatically built, launched, loaded as drivers or claimed as boot-ready OS services. Reaper is the explicit exception for user-approved source checking and Studio launch through the [native Reaper workbench](docs/REAPER_INTEGRATION.md); this does not grant kernel or device privileges. See [Repository federation](docs/REPOSITORY_FEDERATION.md).
## Mora native desktop

**Start here:** the native Mora desktop is launched with:

```sh
duckos mora gui
# or
duckos-mora
```

Mora is now a native user-space desktop application built with PySide6 / Qt 6 Widgets. It does not load HTML, browser documents, browser JavaScript, a WebView, a service worker or an embedded browser runtime. The application registry and design tokens remain versioned JSON data and are packaged with the Python module.

The native shell provides the application launcher, search and category filtering, local preferences, a bounded intent preview, profile-only permission settings, settings backup and restore, local SHA-256 calculation, read-only PE/ELF inspection, Mora Commons browsing and entry points to Duck Desktop and Reaper Studio.

The native window is not yet the DuckOS compositor, boot shell, window manager or system service manager. It runs as a normal user-space process on the host operating system. Profile controls do not change kernel scheduling, device permissions, drivers, power limits or system services. Application catalogue entries remain distinct from shipped native services; each module's maturity is shown in its panel.

The canonical black/white/yellow tokens remain in [Mora Design System](MORA_DESIGN_SYSTEM.md) and [mora/theme.json](mora/theme.json). The earlier browser shell and single-file prototype have been removed rather than retained as an alternate runtime.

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

Reaper Studio is also available directly from the native Mora launcher and through `duckos reaper studio`. Native launch is handled by the DuckOS user-space integration. See [Native Reaper integration](docs/REAPER_INTEGRATION.md).

## Native specialist application launcher

The native Mora catalogue exposes the four federated projects as separate user-space applications. Reaper keeps its existing Studio workbench; Pytyliki opens its Windows GUI when built; OPlague opens its Python/Tk workbench; VentuSample opens its Qt 6 workstation when built. The launcher checks project paths, platform support and binary availability before enabling the Open action. It never runs a shell command or builds imported projects automatically.

```sh
duckos apps list
duckos apps open reaper
duckos apps open pytyliki
duckos apps open oplague
duckos apps open ventusample
```

Build and platform requirements are documented in [Native specialist applications](docs/NATIVE_PROJECT_APPLICATIONS.md).

## Visual system and offline support

The portable palette and geometry tokens are maintained in [mora/theme.json](mora/theme.json). The application registry and visual tokens are packaged as JSON resources; no web cache or browser runtime is part of the native application.

## Hardware inventory and driver audit

Collect a bounded, read-only snapshot of PCI/USB devices on Linux or present Plug-and-Play devices on Windows:

```sh
duckos hardware-inventory --output hardware-inventory.json
```

The versioned [hardware inventory contract](schemas/hardware-inventory.v1.schema.json) records detected bus IDs, driver binding state and privacy-preserving per-snapshot identity hashes. It does not install, update, enable or unload drivers. Use Reaper's read-only audit command to validate the snapshot and produce a diagnostic report; actual device support, signed driver packages and kernel enforcement remain native DuckOS work.

## Run and validate

Install and launch the native desktop (Python must include Tk support):

```sh
python -m pip install '.[native-ui]'
duckos mora gui
# or: duckos-mora
```

Run the Python validation suite:

```sh
python -m pip install jsonschema
python -m unittest discover -s tests -v
python tools/validate_app_catalog.py
python tools/validate_system_apps.py
```

The tests cover the native Qt user-space shell and local helper logic; they do not prove kernel, driver, compositor or boot-image behavior.


### Optional native UI toolkits

The primary desktop is PySide6. Install only the optional profiles that are needed:

```sh
python -m pip install '.[native-ui,terminal-ui,plots]'
duckos mora tui
duckos mora plot

python -m pip install '.[gpu-tools]'
duckos mora gpu

duckos mora scene

# Platform-only extras when needed:
python -m pip install '.[windows-native]'  # Windows
python -m pip install '.[macos-native]'    # macOS
duckos mora bridges
```

The complete 66-toolkit evaluation is recorded in [GUI framework architecture](docs/GUI_FRAMEWORK_ARCHITECTURE.md). The list is a compatibility matrix, not a bundle of mandatory dependencies. Textual, Dear PyGui, PyQtGraph and Qt Quick have separate entry points; web and WebView runtimes remain excluded.

## Release packaging and deployment planning

The native Python toolchain now provides deterministic, optionally Ed25519-signed component bundles, SHA-256 inventory and verification, plus non-destructive GPT A/B/recovery/data layout planning for USB, PXE, UEFI HTTP Boot/iPXE and cloud deployment targets.

See [Release and deployment tooling](docs/DEPLOYMENT.md). These commands produce a verified component archive or deployment plan; they do not yet build a bootable ISO/USB image, install to a physical disk, convert cloud images, or implement firmware Secure Boot and boot rollback.

## System architecture and maturity

The 2026 OS design directions are tracked as service contracts in [Mora system policy](mora/system-policy.json) and in the [Mora integration guide](docs/MORA_INTEGRATION.md). The coordinated architecture, shared interfaces, dependency gates and acceptance criteria for all eleven native-transition workstreams are defined in the [Mora-to-DuckOS native transition architecture](docs/NATIVE_TRANSITION_ARCHITECTURE.md).

| Area | Current native Mora shell | Native DuckOS work still required |
|---|---|---|
| Intent UI and approvals | Limited allowlisted local actions with review | privileged action broker, audit and rollback |
| Local models and AI-native scheduling | Not connected | local inference runtime, NPU discovery and kernel scheduler |
| Immutable atomic updates | Local settings snapshot only | signed images, A/B slots, boot verification and recovery |
| Sandboxing and zero trust | Preferences only | per-process isolation, capability checks and device broker |
| Provenance | SHA-256 only | C2PA parsing, signer trust and signature validation |
| Adaptive workspace | PySide6 Qt Widgets launcher, search, category filters and reduced-motion preference | native compositor, display migration, virtual workspaces and XR runtime |
| Multimodal input | Keyboard, pointer and touch | speech, gesture and accessibility services |
| Windows/Linux compatibility | PE inspection and prefix metadata; Linux host CLI for installed Wine/Proton/DOSBox, managed Wine prefixes, allowlisted Winetricks components, external manager launch and isolated ReactOS QEMU guest | native in-DuckOS NT/Win32 process runtime, host sandbox, kernel drivers, anti-cheat compatibility, complete graphics/audio/input integration and per-game verification |
| Declarative configuration | Versioned shell preference object | system-wide desired-state and package manager |
| Energy awareness | UI profile preference | CPU/GPU/NPU scheduler, thermal policy and VRR |
| Hardware inventory | Read-only PCI/USB (Linux) and PnP (Windows) snapshot | PCI/USB/ACPI enumeration in kernel, signed driver installation and device recovery |

No Mora user-space control is described as a native kernel, driver, sandbox, updater or hardware implementation. In particular, PE inspection is not Windows program execution, settings snapshots are not atomic OS rollback, and SHA-256 does not authenticate a file's author.

## DuckOS Extended Terminal

The separate user-space extended terminal is available through `duckos terminal`. It provides an allowlisted command registry for existing hardware, desktop, DuckBridge, compatibility and module diagnostics, plus local aliases, bounded history, prompt settings and an explicit extension API. It does not launch a host shell, execute arbitrary commands or load third-party extensions automatically. See [Extended Terminal](docs/EXTENDED_TERMINAL.md) for commands, state handling, security boundaries and tests.

~~~sh
duckos terminal
duckos terminal run "hardware inventory"
duckos terminal run "bridge runtimes"
~~~

## Native Duck Desktop optimizer

The native user-space maintenance utility complements the Mora launcher. It provides a read-only desktop and resource audit, confirmed move-to-Inbox file organization, reversible current-user startup management and a Tk maintenance window.

~~~sh
duckos desktop audit
duckos desktop gui
duckos desktop startup list
~~~

It does not claim to be the native compositor or manage machine-wide services. See [Duck Desktop optimization](docs/DESKTOP_OPTIMIZATION.md) for commands, safety boundaries and implementation status.

## Duck settings and built-in user-space tools

The native Duck Desktop window now includes a **Настройки** tab backed by a versioned user-scoped settings store. It provides independently editable network, power, appearance and security preferences; named profiles; field validation; draft/apply/cancel behavior; JSON import/export; a bounded event journal and snapshots. The settings panel is available through:

~~~sh
duckos desktop gui
duckos settings show
duckos settings profile list
duckos settings network-test example.com --port 443
~~~

Settings are stored as desired user preferences. They do not silently reconfigure the host's NIC, routes, power controller, display driver or kernel. See [Deep settings and user-space tools](docs/DEEP_SETTINGS_AND_USERLAND_TOOLS.md) for the full boundary and verification matrix.

DuckOS also provides bounded user-space utilities:

~~~sh
duckos tools secret --length 40
duckos tools text-stats ./notes.txt
duckos tools csv-inspect ./table.csv
duckos tools data-convert ./data.json --to xml
duckos tools units 1 km m
duckos tools tls-check example.com
duckos tools rss ./feed.xml
duckos tools sha256 ./release.tar.gz
duckos tools ports
~~~

These tools are explicit CLI operations, not arbitrary shell execution. They cover token generation, text metrics, CSV inspection, encoding and JSON/XML conversion, SI/data/time conversions, TLS verification, RSS/Atom parsing, SHA-256 and read-only listening-port inspection.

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
- Mora desktop includes a keyboard-accessible blade launcher with app channels, local favorites and live open-window count.
- Mora's responsive workspace targets 8K/5K, 4K/UHD, QHD, Full HD, laptops, tablets and phones, including 16:10 and narrow-height layouts.
- [Mora machine-readable system policy](mora/system-policy.json)
- [Native GUI framework architecture and 66-toolkit review](docs/GUI_FRAMEWORK_ARCHITECTURE.md)

Implementation maturity, supported platforms and subsystem behavior must be stated from the current source, build configuration and tests.

## Validate

Project author/developer: **Ivan-VHS**. Preserve the authorship, contributions and license notices of existing contributors and dependencies.

Mora's launcher, Blade Hub and window treatment use project-authored glyphs, CSS and SVG, plus general category-navigation and motion ideas. No Apple or Xbox/Microsoft proprietary logos, screenshots, fonts, sounds, artwork or source code are bundled. The Blade Hub is an independent DuckOS concept and is not affiliated with Microsoft.
