# Windows compatibility on DuckOS

**Status:** PE inspection foundation plus a partial Linux host-runtime integration; not a Wine replacement  
**Updated:** 2026-11-23  
**Project author/developer:** Ivan-VHS

The compatibility centre combines the native host-side CLI with Mora's command builder. The browser shell does not execute host processes, inspect arbitrary host paths or grant itself filesystem access. Mora builds a bounded command and copies it to the user's terminal; the DuckOS CLI performs the operation after the user runs it.

The current backend targets Linux hosts. It detects installed tools, maintains user-owned Wine prefixes, installs a small allowlist of Winetricks components and launches an explicitly selected executable through Wine, Proton or DOSBox. The backend uses argument arrays and never invokes a command shell.

- Bounded PE32 and PE32+ parsing: DOS/NT signatures, COFF and optional headers, machine type, subsystem, image properties and section records.
- Static import-directory parsing with bounded descriptor and DLL-name reads.
- Local SHA-256 reporting during PE inspection.
- Isolated prefix directory creation, versioned prefix.json metadata and symlink-aware layout validation.
- Static DLL search-path checks and a dry-run launch report with explicit blockers.
- JSON output through the DuckOS CLI and static inspection in the Bridge panel in Mora.
- A separate Linux host adapter for installed Wine, Steam Proton and DOSBox; managed Wine prefixes; an allowlisted Winetricks component installer; safe external-manager launch; and a QEMU path for a user-supplied ReactOS guest.

No PE image is mapped by the native DuckOS compatibility foundation, no Windows API is implemented by this milestone, and the native DuckOS loader does not launch an EXE or DLL. Separately, Illidia can invoke an already-installed external Wine/Proton runtime to run a registered Windows game; this is delegated execution, not native Win32 support. Prefix scaffolding does not download DLLs, install redistributables, populate the registry or grant host administrator rights.

The Mora catalogue distinguishes an executable backend from an external manager, an installable graphics component, a macOS-only project and a separate guest operating system. A detection result means only that a command was found on the host.

## Install host packages

Install Wine, Winetricks, DOSBox or Steam/Proton using the package source supported by the target Linux distribution. DuckOS does not silently install host packages or download third-party runtime binaries. CrossOver, Bottles, Lutris, Heroic, PortProton and PlayOnLinux remain separately maintained applications.

After installation, inspect the host:

~~~sh
duckos compatibility status
duckos compatibility prefixes
~~~

The status output includes host architecture, detected runtime/launcher commands, Vulkan loader presence and the managed prefix root. It does not certify that a particular graphics driver, game or anti-cheat is compatible. The six external manager frontends can be opened by DuckOS without taking over their own library or prefix formats:

~~~sh
duckos compatibility open-manager --name bottles
duckos compatibility open-manager --name lutris
~~~

## Create and use a Wine prefix

~~~sh
duckos compatibility create-prefix --name games --arch win64
duckos compatibility prefixes
duckos compatibility launch --engine wine --prefix games -- /home/user/Games/setup.exe
~~~

Use **--arch win32** for a 32-bit prefix. Prefixes are stored under:

~~~text
$XDG_DATA_HOME/duckos/compatibility/prefixes/
~~~

When **XDG_DATA_HOME** is not set, the default is **~/.local/share/duckos/compatibility/prefixes/**. Each managed prefix includes versioned DuckOS metadata. Prefix names are restricted to safe ASCII identifiers and symbolic-link escapes are rejected.

## Proton and DOSBox

Proton needs an existing Steam compatdata directory for the selected title:

~~~sh
duckos compatibility launch --engine proton --compat-data /home/user/.local/share/Steam/steamapps/compatdata/APPID -- /home/user/Games/game.exe
~~~

DOSBox direct launch supports **.exe**, **.com** and **.bat** files with an 8.3-compatible ASCII filename:

## Linux host runtime integration

The additional **compatibility** command group does not replace the PE inspection commands above. It delegates to upstream runtimes already installed on a supported Linux host. Inspect what is present first:

~~~sh
duckos compatibility status
duckos compatibility prefixes
~~~

The host CLI reports discovered executable paths, Linux architecture, Vulkan loader presence and the managed prefix root. Detection only confirms that a command was found; it does not prove that a particular game, driver, Vulkan feature or anti-cheat works.

Create an actual Wine prefix, then install a dependency only when the application requires it:

~~~sh
duckos compatibility create-prefix --name games --arch win64
duckos compatibility install-component --prefix games --component dxvk
duckos compatibility install-component --prefix games --component vcrun2022
duckos compatibility launch --engine wine --prefix games -- /home/user/Games/setup.exe
~~~

Wine prefixes are stored in **$XDG_DATA_HOME/duckos/compatibility/prefixes/** or **~/.local/share/duckos/compatibility/prefixes/** when XDG_DATA_HOME is unset. Separate prefixes are recommended for unrelated titles. The allowlist is intentionally bounded to **corefonts**, **d3dcompiler_47**, **dotnet48**, **dxvk**, **vcrun2019**, **vcrun2022** and **vkd3d**. Winetricks may fetch third-party redistributables after you explicitly request an install.

For a Steam title, specify an existing Steam compatdata directory and an executable:

~~~sh
duckos compatibility launch --engine proton --compat-data /home/user/.local/share/Steam/steamapps/compatdata/APPID -- /home/user/Games/game.exe
~~~

DOSBox direct launch is limited to DOS **.exe**, **.com** and **.bat** files with an 8.3-compatible ASCII filename:

~~~sh
duckos compatibility launch --engine dosbox -- /home/user/DOS/GAME.EXE
~~~

For complex DOS installations, configure mounts and drives using DOSBox's own configuration workflow.

### External managers and macOS-only projects

| Project | DuckOS integration |
|---|---|
| CrossOver | Detect and open an installed manager; its bottles and compatibility recipes remain managed by CrossOver |
| Bottles | Detect and open the installed prefix manager; its own bottle state remains external |
| Lutris | Detect and open the launcher; game scripts and runner versions remain managed by Lutris |
| Heroic Games Launcher | Detect and open the launcher; account/store integration remains managed by Heroic |
| PortProton | Detect and open the installed launcher; its own configuration remains external |
| PlayOnLinux | Detect and open the installed Linux manager |
| PlayOnMac | macOS-only variant; not part of a Linux DuckOS build |
| Whisky | macOS-only Wine frontend; not part of a Linux DuckOS build |
| Kegworks / Wineskin | macOS wrapper tooling; not part of a Linux DuckOS build |
| Apple Game Porting Toolkit | macOS and Metal-specific; not a Linux DirectX translation backend |
| DXVK | Winetricks may install DXVK in a selected Wine prefix (Direct3D 8–11 over Vulkan) |
| vkd3d | Winetricks verb installs upstream vkd3d; this is not the same thing as vkd3d-proton |
| vkd3d-proton | Normally supplied by Proton's runtime; the Winetricks vkd3d verb must not be described as vkd3d-proton |
| DOSBox / DOSBox Staging | Direct DOS executable launch from the host CLI |
| ReactOS | A separately installed guest OS, not a Wine layer or DLL pack |

To open an installed Linux manager:

~~~sh
duckos compatibility open-manager --name bottles
duckos compatibility open-manager --name lutris
~~~

The recognised manager names are **crossover**, **bottles**, **lutris**, **heroic**, **portproton** and **playonlinux**. The command starts the existing application; it does not import libraries, migrate prefixes or silently change its runtime configuration.

### ReactOS as a separate QEMU guest

ReactOS is handled as a guest operating system. DuckOS can create a qcow2 virtual disk and start a user-supplied installation ISO:

~~~sh
duckos compatibility create-reactos-disk --path /home/user/VM/reactos.qcow2 --size-gib 16
duckos compatibility launch-reactos --disk /home/user/VM/reactos.qcow2 --iso /home/user/Downloads/ReactOS.iso --memory-mib 2048 --cpus 2
~~~

The destination directory must already exist. The default VM configuration disables networking with **-nic none**. After installation, start the guest using the disk without the **--iso** option. This is a QEMU launch path; it does not certify ReactOS driver or application compatibility. QEMU and qemu-img must be installed separately.

### Host security and support limits

- The host adapter requires Linux. macOS-only applications and Apple's Metal translation stack are not presented as Linux features.
- Wine and Proton processes run with the current user's host permissions. This integration is not a security sandbox; do not run untrusted EXE files.
- Mora does not invoke host processes. It prepares and copies a command; the user explicitly runs it in a terminal.
- DXVK/vkd3d need a working Vulkan driver and compatible hardware features. A Vulkan loader library alone is not sufficient validation.
- Anti-cheat bypass, arbitrary Windows kernel-driver loading, kernel-mode Windows emulation, automatic driver patching and universal game compatibility are not provided.
- The host package manager and game-specific runtime dependencies are not modified automatically. Install trusted distro packages for Wine, Winetricks, DOSBox, QEMU and Proton through the relevant distribution or Steam installation.

## Prefix layout

For complex DOS installs, use DOSBox's own configuration and mount workflow. The simple DuckOS launcher is deliberately narrower.

## ReactOS as a separate QEMU guest

ReactOS is not a Wine prefix or a Win32 translation library. DuckOS can create a qcow2 virtual disk and start a separately supplied guest installation through QEMU:

~~~sh
duckos compatibility create-reactos-disk --path /home/user/VM/reactos.qcow2 --size-gib 16
duckos compatibility launch-reactos --disk /home/user/VM/reactos.qcow2 --iso /home/user/Downloads/ReactOS.iso --memory-mib 2048 --cpus 2
~~~

The disk's parent directory must already exist. The VM has networking disabled by default, and the installer ISO must be supplied by the user. Once installed, start the guest without the `--iso` option. This provides a QEMU launch path, not a promise that every ReactOS driver or Windows application will work.

## Install graphics/runtime components

The following Winetricks verbs are accepted by the CLI: **dxvk**, **vkd3d**, **vcrun2019**, **vcrun2022**, **corefonts**, **d3dcompiler_47** and **dotnet48**.

| Rule(s) | Current state |
|---|---|
| 1 | **Partial:** validates PE32/PE32+ headers, sections and imported DLL names; no image loader or relocations |
| 2–12 | **Planned:** Win32 ABI, WoW64, TLS/SEH, NT handles, synchronization, timers, API DLLs, DLL overrides, virtual memory and IPC are not implemented |
| 13 | **Partial:** each prefix has its own directory tree and manifest |
| 14–24 | **Planned:** overlay layers, Windows path semantics, case-insensitive filesystem, registry, runtime installation, sandbox enforcement, MSI/installer support and snapshots are not implemented |
| 25–36 | **Planned:** DirectX/Vulkan translation, legacy APIs, shader cache, scaling, frame pacing, HDR, multi-monitor, GDI/DirectWrite, VRAM budgeting and video decode are not implemented |
| 37–46 | **Planned:** audio, surround/HRTF, MIDI/EAX, device switching, gamepad/input, cursor capture, scan-code mapping, pointer devices, clipboard bridge and USB passthrough are not implemented |
| 47–55 | **Planned:** Winsock2/IOCP, TLS integration, IPX/LAN, browser runtimes, anti-cheat diagnostics, network policy, DNS fallback and URI handlers are not implemented |
| 56 | **Partial:** the prefix uses a versioned JSON manifest; a full per-game launch manifest is not implemented |
| 57 | **Planned:** no recipe database or automatic dependency download |
| 58 | **Partial:** reports missing imported DLL files in inspected search paths; does not resolve missing functions or diagnose crashes |
| 59 | **Partial:** CLI emits structured JSON; subsystem trace logs are not implemented |
| 60–62 | **Planned:** process-tree termination, background resource policy and portable prefix export are not implemented |
| 63 | **Partial:** Bridge provides PE inspection and a separate Compatibility panel copies Linux host CLI commands; Mora is not a native runtime manager |
| 64–66 | **Partial/Planned:** the host CLI can delegate launch to installed Wine/Proton/DOSBox; native DuckOS runtime pinning, built-in one-click process launch, A/B compatibility benchmark and per-game verification remain unimplemented |

## Verification

The focused Python tests cover valid and malformed PE metadata, import enumeration, prefix creation and validation, DLL search diagnostics, non-executing launch plans and CLI status output. They do not prove native ABI compatibility, graphics performance, anti-cheat support or game execution.


## Upstream Linux runtime adapters — 2026-11-23

The read-only PE diagnostics above remain separate from the Linux host adapters. DuckOS now has a dedicated upstream adapter module at duckos/compat/upstream.py for discovering and coordinating Proton, Lutris, Bottles, CrossOver and Wine.

Use duckos runtime-status and duckos runtime-recommend <scenario> to inspect and select available tools. Explicit launch commands use duckos runtime-launch; new environments are created with duckos runtime-create. See [Upstream Windows compatibility engines](UPSTREAM_COMPATIBILITY_ENGINES.md) for command syntax, per-engine behavior and security boundaries.

This host integration delegates execution to upstream programs. It does not change the existing compat-plan guarantee: DuckOS's own PE/Win32 process runtime remains unavailable and its native launch report continues to be non-executing.
