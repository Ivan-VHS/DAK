# DuckOS Native Desktop

**Desktop runtime:** Qt 6 Widgets / C++20  
**UI technology:** native operating-system widgets and windows; no browser engine, WebView, HTML renderer or remote UI.  
**Shell maturity:** first native host desktop milestone.  
**Kernel boundary:** the native host desktop is not yet started by the DuckOS Stage 1 kernel.

## What is native now
### Current default shell

The default `dak-desktop` entry point now opens the native **Duck Blackline** shell. It is built directly into the Qt 6 / C++20 executable; it is not a WebView or a browser wrapper. The earlier compact Mora desktop remains available with `--classic-desktop`.

The native shell contains ten connected pages: Command, Applications, Files, Terminal, System, Settings, Store, Workspaces, Notifications and Control. Ten validated visual profiles define typography, density, accent, layout, sidebar and dock behavior. The application grid reflows between two, three and four columns as the window changes size; keyboard navigation, full-screen mode and local preferences remain available.

Settings include contrast, reduced motion, UI scale and local wallpaper palettes. The Dynamic wallpaper mode changes its dark ambient background by local time; these are shell-local visual preferences, not kernel display-driver settings. The account panel reports the current host user and home directory. It does not create Duck OS users or replace the host login manager.

The System page opens the Beelzebub security centre when the local scanner JAR and Java runtime are present. A user-selected directory can be scanned on demand through the existing Beelzebub engine. This remains a user-space scan: it does not provide on-access interception, process blocking or kernel enforcement.

Smoke testing now validates the ten-page native shell contract through `dak-desktop --smoke-test`. Use `dak-desktop --classic-desktop` only for the earlier compact surface.


The desktop-native target builds duckos-desktop, a standalone Qt Widgets desktop process. It provides a live application grid, text search, categories, a clock/status panel, dock, fullscreen toggle (F11), keyboard quit (Ctrl+Q), native dialogs and persistent per-user settings.

The native desktop currently has 31 built-in modules/tools: Files, Notes, Calculator, Clock, SetupUP settings, Sestem/Control status, basic file metadata, SHA-256 verification, read-only PE/ELF header inspection, rhythm profiles, task lists, journals, quick capture, knowledge cards, manual route notes, album/media labels, text expense records, game-library metadata, sharing checklists and automation-rule drafts. Local collection modules store per-app JSON in the host user's application-data directory with atomic save and limits of 500 entries, 2,000 characters per entry and 1 MiB per collection. These are bounded native local tools, not claims that corresponding cloud, audio, payment, device-pairing or automation engines are complete.

The native catalog imports all existing Mora application identities and the four versioned ecosystem workbenches. It does not load Mora HTML or JavaScript. Historical identities remain visible in the catalogue. Cockos recording/audio, Po browser and Mora AI remain NOT PORTED. Illidia and GameCharager currently manage local game metadata only; Unify is a local transfer checklist; Gloverty stores automation drafts without executing them; Kavun stores album/media labels rather than editing images; Ka-bon stores text records without payment integrations. The native file inspector reads PE/ELF headers but never executes inspected binaries.

## Launching federated applications

catalogs/native-launchers.v1.json is the allowlist for Reaper, Pytyliki, OPlague and VentuSample user-space tools. A launch requires a direct click in the desktop. The process is started with QProcess using a fixed program, argument list and working directory; no shell interpreter is involved.

Before launch, program and working directory must resolve to files/directories inside the DuckOS package root. Path traversal and package-external symlink resolution are rejected. The shell does not request administrator rights or install drivers.

- **Reaper Studio:** launches the actual Tk desktop IDE from `projects/reaper/reaper_desktop.py` using the local Python reference runtime. It provides the project explorer, editable source tabs, editor tooling, static checks, execution output and debugger services implemented by Reaper. Python 3.10–3.12 with Tkinter is required. The experimental native C17 `reaper-c` executable remains a separate CLI tool and is not yet feature-equivalent to the reference runtime.
- **Pytyliki:** launches the Windows native GUI when present; on Unix it opens the native C11 CLI profile report in an output window.
- **OPlague:** opens the existing read-only Python/Tk workbench with the host Python runtime.
- **VentuSample:** opens its native Qt 6 desktop application.

These applications remain independent host processes. Dock/compositor integration, IPC, system-wide permissions and native DuckOS ABI services are not claimed yet.

## Virtualization Lab

The native catalog exposes a **Virtualization Lab** panel backed by the separately built `dak-vmctl` controller. It can launch QEMU x86-64 and ARM64 system guests, create or attach QCOW2 disks, and start Android AVDs through an installed Android Emulator runtime. The controller uses fixed argument vectors and does not invoke a shell interpreter.

Build output includes both `duckos-desktop` and `dak-vmctl`. The controller is placed beside the desktop executable in the Windows portable tree. QEMU, QEMU image utilities, Android SDK and Android system images are not bundled; install them separately. See [Virtualization Lab v1](VIRTUALIZATION_LAB_V1.md) for installation and test-mode details.

## Build on Linux

Requirements: CMake 3.21+, C++20 compiler and Qt 6.4+ Widgets.

~~~bash
cmake -S desktop-native -B build/desktop -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/desktop --parallel 2
ctest --test-dir build/desktop --output-on-failure
./build/desktop/duckos-desktop --root "$PWD"
~~~

In a packaged release tree:

~~~bash
./scripts/run-duck-desktop.sh
~~~

## Build on Windows 11

Use Visual Studio 2022 x64, CMake 3.21+ and Qt 6.4+ Widgets.

~~~powershell
cmake -S desktop-native -B build/desktop -A x64 -DBUILD_TESTING=ON
cmake --build build/desktop --config Release --parallel
ctest --test-dir build/desktop -C Release --output-on-failure
.\build\desktop\Release\duckos-desktop.exe --root $PWD
~~~

The Windows Native Desktop workflow publishes a portable bundle containing the shell, deployed Qt runtime, supported host app binaries and pinned project payload. Run scripts/run-duck-desktop.ps1 from the extracted package root. Python 3.10–3.12 with Tk/Tcl is required for Reaper Studio and OPlague.

## Catalog maturity

The app registries contain 30 named Mora identities and 20 DAK base-suite specifications. These are not all separate repositories or executable programs. The currently accessible GitHub source projects are DuckOS, Reaper, Pytyliki, OPlague and VentuSample. The four project launchers are real; the remaining catalog items need their own native implementations, service contracts and tests before they can be marked launchable.

## What is still required for a native DuckOS boot session

The current kernel halts after the Stage 1 boot marker. It has no userspace ELF loader, address spaces, process creation, syscall ABI, service supervisor, filesystem-backed package layout, native input/display runtime or compositor. As a result, duckos-desktop currently runs as a normal native application on Linux/Windows host systems; it is not launched from the kernel after boot.

The next kernel milestones are page tables and memory manager, exception/interrupt/timer runtime, scheduler/context switching, process and syscall ABI, filesystem/init/service manager, framebuffer/input/compositor, and only then a native desktop session started by DuckOS itself.


## Native settings interchange

SetupUP now exports and imports the native appearance/accessibility settings using the versioned `dak.native.preferences.v1` JSON contract. Imports are limited to 64 KiB, parsed as an object, checked for the supported contract/version and validated by the C11 preferences core before the dialog controls change. Import only stages values in the form; the user must still select Save. Export uses QSaveFile so an interrupted write does not replace the destination with a partial file.

This slice ports the existing accent and reduced-motion settings only. It does not claim that the browser-only command palette, pinned-app actions, newsroom, Mora app services or mobile shell have all been ported.


The native desktop also exposes a searchable command palette on Ctrl+K and from the toolbar. It searches the same native application catalog as the desktop grid and dispatches only through `openApplication`; unavailable historical entries remain informational and cannot execute a browser action or arbitrary command. The saved accent is applied to the native desktop on restart, and reduced-motion preferences disable Qt menu, combo-box and tooltip effects at startup.
