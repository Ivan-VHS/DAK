# Mora desktop shell and native system integration

## Role in DuckOS

DuckOS is the operating-system project; Mora is its unified desktop shell. All first-party applications and system tools use the same visual tokens, window behaviour, dock and workspace preferences. Mora is not a separate operating system and the HTML shell is not a native compositor.

The default Mora Amber profile uses warm vertical drapery with a repeating fold rhythm, a deep radial workspace centre, walnut/graphite panels, muted olive support surfaces and one restrained red critical marker. Material depth comes from soft light, edge highlights and tonal separation rather than neon fills. The compact dock and existing app IDs remain stable; Dark and Light remain selectable alternatives.

## Shell components

| Surface | Responsibility | Current boundary |
|---|---|---|
| Desktop | Clock, status bar, app launcher, widgets and dock | Browser-hosted |
| App windows | Focus, move, close, running state and Escape handling | DOM window manager |
| Mora AI | Parse safe local intents, preview plan, request approval | Allowlisted rules, no model or shell |
| Sentinel | Show and store capability preferences | No native process enforcement |
| Restore | Save/restore shell settings and preview an update sequence | No OS image update/rollback |
| Bridge | Inspect PE/ELF file headers and architecture | No executable loading; static diagnostics only |
| Compatibility | Build bounded Wine/Proton/DOSBox, Winetricks, manager and ReactOS QEMU CLI commands | Commands are copied for explicit terminal use; no browser process execution |
| Control | Persist focus, motion and resource-profile choices | No kernel/device scheduler |
| Proof | Calculate local SHA-256 | No signer or C2PA verification |
| Mora Boost | Link to OPlague gaming performance workbench | Browser catalog only; host telemetry and reversible power sessions run in OPlague, not in the page |

The seven original apps remain: Cockos, Kavun, Ka-bon, Gloverty, Po, Illidia and Unify. Mora Boost is an additional system tool that opens the native OPlague gaming workbench; it does not make the browser a privileged driver or telemetry service.

Mora also contains 13 extended first-party app concepts: Sestem, SetupUP, Orriganize, Abriganza, Olaab, Concrete Thump, Seu-Beu, Love-IL, Poi, Poi-2, Po-2, GameCharager and EXEdotEXE. Their initial roles are working interpretations because the names were supplied without briefs. The panels provide bounded local browser interactions, share the existing window manager and profile storage, and do not claim native service implementations.

## Run and validate

Open **mora/index.html** directly in a modern browser. The desktop itself requires no network request. Some browser APIs such as Web Crypto may require a secure context.

Run **npm test** with Node.js 18 or newer. Contract tests check the static shell, registry and local policy helpers. They do not certify native OS operation or interaction with actual hardware.

## Intent actions and approval

Mora AI accepts only a bounded allowlist of local operations: open a built-in Mora panel, change the shell focus flag, select one of three shell resource profiles, or enable reduced motion. The proposed plan is rendered as text and is not executed until the user presses **Подтвердить план**.

Unsupported text is rejected. The agent cannot run a command line, interpolate a manifest entry point, install packages, edit arbitrary files, change system permissions or make network requests. The current rule engine is not a neural model.

A future agent service must return a typed action plan with versioned schemas, target identities, required capabilities, impact summaries, reversible operations, expiration and an audit record. A native approval broker must reject unrecognized actions and enforce confirmation at the process boundary.

## Permission and isolation model

Sentinel stores only six shell preferences: microphone, camera, location, personal files, network and clipboard. All begin denied. A switch changes the local Mora preference object; it does not grant or revoke permission in the browser, kernel or another process.

The native design must use deny-by-default capabilities, short-lived grants, per-app identity, path and device scoping, revocation, resource limits and audit events. Apps must run inside an actual sandbox before this UI can be represented as an enforcement surface.

## Recovery and atomic updates

Restore can save and restore the normalized Mora preference object using a versioned local snapshot. It does not back up user files, packages, boot metadata or OS partitions.

The future updater should download signed metadata, verify the complete payload, stage an inactive system slot, check capacity and compatibility, run health tests, switch boot selection atomically and preserve the previous slot until first boot is accepted. Recovery must work when an update is interrupted. This flow is currently displayed as an architecture preview only.

## Executable compatibility and host process manager

Bridge keeps its local PE/ELF header inspection and also pairs with the optional Python host service through a loopback-only authenticated API. The host agent imports PE/DOS executables and ZIP game packages into a private application store, records a per-file SHA-256 manifest, detects installed runtimes, creates processes with an argv vector and shell disabled, lists managed process IDs and supports termination.

The separate Compatibility panel prepares bounded commands for the Linux host CLI. The CLI can use separately installed Wine, Steam Proton and DOSBox; manage Wine prefixes; install a small Winetricks allowlist; open installed CrossOver/Bottles/Lutris/Heroic/PortProton/PlayOnLinux managers; and start a user-supplied ReactOS disk as a QEMU guest. Mora only copies these commands. The user runs them in a terminal.

This host integration is not a native DuckOS NT/Win32 process runtime. Wine/Proton applications inherit the current user's permissions and are not sandboxed by this subsystem. macOS-only tools remain outside the Linux build. Kernel-driver loading and anti-cheat bypass are not part of this design.

A native compatibility environment still needs PE loading, Win32/NT services, process and memory mapping, API translation, DirectX/Vulkan/OpenGL support, audio, input, a capability-enforced sandbox and per-game compatibility validation.

## Provenance

Proof computes SHA-256 through Web Crypto when available. A digest can identify a file for comparison; it does not establish authorship, signer trust, edit history or C2PA provenance. Those require manifest parsing, signature verification, trusted certificate policy and explicit failure reporting.

## Installable web shell

The Mora shell publishes a web manifest for installation in supported browsers. Its service worker is limited to the `mora/` directory, precaches only the shell HTML, CSS, JavaScript, catalogue, policy and icon files, and removes only obsolete caches with the `mora-shell-` prefix. It does not clear other applications' caches or cache cross-origin requests.

The shared palette and design constraints are defined by [Mora Design System](../MORA_DESIGN_SYSTEM.md) and [mora/theme.json](../mora/theme.json). The browser shell provides a persisted light/dark preference; native toolkit adapters must implement the same semantic tokens independently.

## Responsive workspace and accessibility

Mora supports a responsive browser layout and a reduced-motion preference. Its focus and power-profile controls affect only the shell presentation. Native display migration, XR, voice, gesture input, high-contrast profiles, VRR and hardware resource scheduling require dedicated services and accessibility testing.

## Data handling

All legacy photo, budget, game, compass, device and audio content remains clearly identified as fictional demo content. New settings are stored in the browser's local storage. Selected executable and provenance files are read locally by the page; the shell does not transmit them.

The local browser profile can be removed by clearing site data. The snapshot is a copy of Mora preferences only and should not be called a system restore point.

## External application integration

External projects may publish **integrations/mora/manifest.json** using **mora/app-manifest.schema.json**. The manifest describes an entry point; it does not install the app, confer trust or grant capabilities.

A native launcher must discover manifests only in trusted installation roots, validate the full schema, resolve paths without traversal, launch with an argument vector rather than a shell, show publisher and requested capabilities, require first-run approval and log failures. The current shell does not launch external processes.

## Katyuhen ecosystem entry point

Katyuhen is the project federation directory defined by [the central registry](../ecosystem/katyuhen.v1.json). Mora exposes a local hub panel for DuckOS, Reaper, OPlague, Pytyliki and VentuSample. It opens repository links and documents their declared contracts; it does not install, launch or grant permissions to external applications. See [Katyuhen architecture](KATYUHEN_ECOSYSTEM.md).

## Maturity vocabulary

- **Implemented:** exercised by this repository's code within the browser shell.
- **Partial:** a bounded part works, but the complete service is absent.
- **Specified:** the contract and policy are documented but not enforced.
- **Planned:** implementation is not present.
- **Verified:** reserved for a feature with repeatable tests and evidence at the layer being claimed.

Never promote a feature to native/verified status because its UI panel exists.


## Hardware Studio integration

Mora exposes **Hardware Studio** as a first-party system workspace. It contains fifteen focused tools for device inventory, Driver Store capture, official driver discovery, INF inspection, exact-ID compatibility mapping, restore preparation, BIOS/UEFI inventory, platform security signals, PCIe, GPU, CPU, memory, storage, thermal telemetry and gaming frame pacing.

The shell registry points the app to `mora/hardware/index.html`; the dedicated workspace uses the same Mora palette and is included in the scoped offline cache. The 15-module machine-readable catalogue and its schema live in `catalogs/hardware-performance-suite.v1.json` and `schemas/hardware-performance-suite.v1.schema.json`.

The native Python agent is a separate local process. Windows inventory uses CIM/PnP, and Linux inventory uses sysfs/procfs/DMI/EFI where readable. Windows driver support is limited to Driver Store export, Windows Update discovery and one explicit update after a backup, recovery checkpoint, exact-ID confirmation and user-accepted EULA. It is not a signed system service and there is no authenticated IPC bridge to the browser shell yet.

BIOS/UEFI and platform security inventory are read-only. No generic firmware flashing, kernel driver binary patching, voltage/clock writes or arbitrary hardware-register writes are provided. Browser frame pacing and local profiles are not evidence of native game FPS or a system-level performance change. See [Hardware Performance Suite](HARDWARE_PERFORMANCE_SUITE.md) for agent commands, evidence rules and platform limitations.
