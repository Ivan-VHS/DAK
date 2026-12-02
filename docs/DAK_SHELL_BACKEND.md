# DAK Native Shell Backend v1

**Status:** host-native backend implemented as a reusable C++17 module; Qt shell integration is opt-in with the existing Qt 6 Widgets desktop target.

This implementation turns the design screens in `stitch_next_gen_os_interface_2026.zip` into bounded, local host functions. It does not change the x86-64 Stage 1 kernel and does not claim a kernel-owned desktop session.

## Runtime topology

```text
Qt 6 host-native DAK Desktop
  ├── File explorer / bounded semantic text search
  ├── Native process and host-resource monitor
  ├── Snapshot manager / confirmed restore / rollback sibling
  ├── Privacy preferences / manual clipboard vault
  ├── Local notification centre
  ├── Allowlisted local assistant and terminal
  ├── PE32 / PE32+ and imported-DLL inspector
  ├── Explicitly confirmed host executable launch
  ├── Game telemetry CSV importer
  ├── Audio / gamepad / workspace preference profiles
  ├── Native window tiler
  └── Allowlisted quick-action macros
          │
          ▼
C++17 `dak_shell_backend`
  ├── bounded filesystem operations
  ├── host diagnostics and process enumeration
  ├── PE/COFF parser
  ├── atomic local stores
  ├── snapshot copy and rollback transaction
  └── CSV telemetry aggregation
```

The backend is independent of Qt and can be built and tested without the desktop UI. Persistent state defaults to `%LOCALAPPDATA%/DAK/shell-state` on Windows and `$XDG_STATE_HOME/dak` (or `~/.local/state/dak`) on Linux. Tests inject a temporary directory.

## Implemented function map

| Design surface | Native function | Data / effect |
|---|---|---|
| File intelligence | `listFiles`, `searchFiles` | Bounded directory listing and lexical filename/content search in selected text files; symlinks skipped |
| Task manager | `systemSnapshot`, `listProcesses` | Host OS, architecture, core count, RAM, root-volume capacity, process names/PIDs/resident memory |
| Snapshot & rollback | `createSnapshot`, `listSnapshots`, `restoreSnapshot` | Bounded copy, staged commit, explicit restore confirmation, previous target preserved beside target |
| EXE/DLL analysis | `inspectPortableExecutable` | MZ/PE signatures, architecture, subsystem, section count and imported DLLs; no code loading |
| EXE runner | `launchExecutable` | User-selected file, explicit confirmation, direct process creation without shell interpretation |
| Privacy | `setPreference`, `preference` | Schema-allowlisted local settings |
| Clipboard vault | `saveClipboardText`, `listClipboardEntries`, `clearClipboardVault` | Manual capture only; capture disabled until user preference is enabled |
| Notification centre | `postNotification`, `listNotifications`, `markNotificationRead` | Local bounded notification log |
| AI/terminal panels | `runSafeCommand` | Local deterministic diagnostic commands; arbitrary commands and shell chaining rejected |
| Quick macros | `saveMacro`, `listMacros`, `macroActions` | Persisted macros limited to a fixed action allowlist |
| Game HUD | `readFrameTelemetryCsv` | FPS/frame-time/CPU/GPU values imported from user-provided CSV, not invented live telemetry |
| Window tiler | Qt host adapter | Tiles or cascades DAK-owned top-level host windows |
| Audio/gamepad/control profiles | `setPreference`, `preference` | Persists sample rate, buffer, deadzones and user profiles; does not alter drivers or device state |

## Safety and bounds

- No `system()`, `popen`, PowerShell, `cmd.exe`, `/bin/sh`, or shell-command concatenation.
- Executable launch is separate from PE inspection and requires an explicit UI confirmation. An inspected binary is not thereby declared trusted or safe.
- File traversal skips symbolic links. File search caps traversal at 20,000 entries, text reads at 256 KiB per file and results at 256.
- Snapshot creation caps copied content at 4 GiB and 100,000 files. It stages a complete copy before publishing it. Restore builds a staging directory first, then moves the old directory to a sibling `.dak-rollback-*` path before committing.
- Clipboard storage is manual, opt-in, local, and bounded to 20 entries / 1 MiB per entry.
- Macro actions are checked against a fixed allowlist before persistence and again when loaded.
- User preferences are checked against enumerated keys and bounded value sets.

## Explicit non-claims / follow-up integration gates

The following designs are not represented as already implemented: AI inference or cloud copilots, live GPU/NPU counters, kernel scheduling, live gamepad input or controller remapping, VRR/trigger driver control, system-wide notification delivery, real-time audio routing, process termination, firewall control, camera/microphone hardware blocking, executable reputation scanning, and OS-level permission enforcement.

The current desktop is a Qt 6 application running on the host OS. A DAK kernel-owned compositor, user process model, syscall boundary, DABI64 IPC transport, capability broker and kernel enforcement remain separate milestones described by `docs/NATIVE_DESKTOP_BRIDGE.md`.

## Build and test

The C++17 backend target is built even when Qt 6 Widgets is unavailable. Run:

```sh
cmake -S . -B build/dak-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_DESKTOP=ON
cmake --build build/dak-native --parallel
ctest --test-dir build/dak-native --output-on-failure
```

When Qt 6.4+ Widgets is available, the native desktop and its offscreen smoke test are also built. On Windows, the backend links `Psapi` for process working-set queries.