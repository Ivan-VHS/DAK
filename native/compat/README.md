# DAK Windows compatibility workbench

**Owner:** DAK host-side compatibility track.  
**Status:** userspace foundation; not a native Win32 subsystem in the DAK kernel.

The compatibility workbench inspects Windows PE applications and, on a suitable POSIX host, can launch supported x86/x86_64 applications through an external Wine backend. It starts with an inspectable PE front end rather than claiming that the Stage 1 kernel implements the Win32 ABI.

## Implemented behavior

- Bounded PE32 / PE32+ inspection: DOS and PE signatures, machine type, bitness, subsystem, section table, entry point, relocation presence, imported DLL names, and import-by-name / import-by-ordinal symbols with module and thunk indices; duplicate IAT slots remain distinct.
- Bounded PE import-table inspection now enumerates import-by-name and import-by-ordinal thunks (up to 8,192 symbols); the CLI exposes a Win32 L0 intent preview with explicit unmapped imports.
- The current seed catalog covers 47 named exports across the shared 24-intent L0 vocabulary. It shares stable IDs 1–24 with Reaper. This is a bounded preview catalog, not the full Windows SDK export inventory. It is planning/diagnostic output only: no signed IGG executor, native thunk provider or DAK kernel sandbox is wired yet.
- Architecture checks for x86, x86_64 and ARM64 PE headers. The Wine runner currently launches x86 and x86_64 applications only.
- Per-application prefix layout under the user's data directory, with versioned `prefix.toml`, Wine prefix and log directory.
- `os-run` CLI for inspection, runtime diagnostics, prefix creation and launching a PE executable through Wine.
- Argument-safe process startup: arguments are passed directly to `execvp`; no shell is involved.
- Live stdout/stderr forwarding and a persistent session log.
- Utility, retro and modern profiles. These set a bounded set of Wine runtime defaults; they are not per-game compatibility fixes.
- Parser tests for valid PE32/PE32+, named imports in PE32 and PE32+, ordinal imports, duplicate IAT slots, invalid signatures and architecture/bitness mismatches.

## Build

Requirements: CMake 3.20+, a C++20 compiler and a POSIX host for the Wine launch backend.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The `os-run` executable is produced in `build/`.

## Usage

Inspect an executable before trying to run it:

```sh
./build/os-run inspect ./setup.exe

# Preview Win32 imports against the shared Reaper L0 intent catalog
./build/os-run plan ./setup.exe
```

Check available host-side components:

```sh
./build/os-run doctor
```

Create a dedicated 64-bit Wine prefix:

```sh
./build/os-run prefix create my-game --arch win64 --profile modern
```

Launch an application (the prefix is created on first use when needed):

```sh
./build/os-run run ./game.exe --prefix my-game --profile modern -- -windowed
```

The current implementation retains the historical `duckos/compat` user-data directory for compatibility. It is a host-side data path, not a kernel namespace.

## Limitations and trust boundary

This is a userspace foundation, **not a native PE loader in the DAK kernel**. The repository currently has no kernel process ABI, graphics compositor, audio server or device-input API to connect to; the runner therefore requires Wine on a POSIX host.

- DirectX 9/10/11 translation requires a correctly installed DXVK setup. DirectX 12 generally requires VKD3D-Proton. Neither is bundled or installed automatically.
- OpenGL/Vulkan availability is host- and driver-dependent. `os-run doctor` checks diagnostic utilities; it does not certify a graphics path.
- Proton is not currently selected as a backend by `os-run`.
- Wine prefixes separate Wine registry and Windows user-space state, but are **not a security sandbox**. Wine can expose host files and applications retain the current user's permissions.
- Kernel-mode anti-cheat drivers are unsupported. User-mode anti-cheat compatibility is title-, service- and configuration-dependent.
- Automatic runtime installers, launcher-specific profiles, controller remapping, fullscreen recovery, process-tree supervision, save rollback and shader-cache management are not implemented.

See [the DAK Windows compatibility architecture](../../docs/WINDOWS_COMPATIBILITY.md) for detailed status and dependencies.
