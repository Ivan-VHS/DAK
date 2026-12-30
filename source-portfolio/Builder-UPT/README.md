# Builder-UPT 1.0.0

**A local project foundry: inspect → plan → build → verify → package.**

Builder-UPT orchestrates installed compiler/build systems and creates portable project archives. It provides a native desktop workbench and a CLI, a deterministic dependency-aware build planner, a manifest contract, local build execution with explicit confirmation, structured receipts, declared-output verification and SHA-256 packaging manifests.

> Builder-UPT is a build orchestrator, not a compiler. It uses the toolchains you install. This release is a production-oriented foundation; do not interpret future package formats or signing integrations as already implemented.

## Included

- Native Python/Tk desktop GUI (no HTML/CSS frontend).
- CLI: `init`, `inspect`, `plan`, `build`, `package`, `doctor`.
- Project detection: CMake, Cargo, .NET, Go, Python, Node, Java and Make.
- Toolchain inventory and version probes.
- Deterministic build graph planner; catches duplicate IDs, missing dependencies and cycles.
- Local executor with command argument arrays, shell blocked by default, explicit confirmation, timeouts, cleaned environment and execution receipts.
- External per-user build cache; the source tree is not used for generated output.
- Portable ZIP package with a per-file SHA-256 manifest and a `SHA256SUMS.txt` file.
- Secret/private-key/cache exclusions and traversal protection.
- Unit tests and example CMake project.

## Requirements

- Python 3.11 or newer.
- Tk support for the desktop app (usually included with standard Windows Python; on Linux install the distribution's Tk package).
- Any project-specific compiler/build toolchain for the projects you intend to build.
- CMake 3.16+ for the included CMake example.

No third-party Python runtime dependencies are required. `pytest` is needed only to run the test suite.

## Install from source archive

Windows PowerShell:

```powershell
py -3 -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install --upgrade pip
python -m pip install .
builder-upt --version
```

Linux/macOS:

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install --upgrade pip
python -m pip install .
builder-upt --version
```

For a source checkout without installation, run commands with `python -m builder_upt.cli` from the package root.

## Launch the desktop workbench

```sh
python desktop/builder_upt.py
```

If the package is installed in an isolated environment, install the package first so the desktop entry can import `builder_upt`.

## First project

Inspect a project without running build commands:

```sh
builder-upt inspect ./path/to/project
```

Create the initial manifest:

```sh
builder-upt init ./path/to/project
```

Open `builder-upt.json` and review the target, maturity and every command. The generated manifest is a starting point, not automatic authorization.

Print and validate the deterministic plan:

```sh
builder-upt plan ./path/to/project
```

Execute only after review:

```sh
builder-upt build ./path/to/project --yes
```

The `--yes` flag is an explicit confirmation that local build commands may run. Output is written to the per-user cache outside the project directory. The successful run writes `builder-upt-receipt.json` with commands, exit codes, timings, output tails and SHA-256 receipts for declared expected artifacts.

## Build Windows executables and installer

The archive includes an optional PyInstaller + Inno Setup recipe for the Builder-UPT desktop and CLI applications. On Windows x64, install Python 3.11+, the project test dependency, and Inno Setup 6/7, then run:

```powershell
python -m pip install -e ".[freeze]" pytest
.\packaging\build_windows_exe.ps1
```

This first runs the tests, creates `Builder-UPT.exe` (GUI) and `builder-upt.exe` (CLI), then creates `Builder-UPT-Setup-1.0.0.exe`. Use `-SkipInstaller` to build just the executables when Inno Setup is not installed. This recipe is included but was not run or verified on a Windows host in this environment; do not treat it as a tested Windows binary release yet.

## Portable release archive

```sh
builder-upt package ./path/to/publishable-folder --output ./dist --name MyApp --version 1.2.0 --platform windows --arch x64
```

The command creates a portable ZIP and `SHA256SUMS.txt`. The archive includes `BUILDER-UPT-MANIFEST.json`, listing each included file with size and SHA-256. It excludes VCS metadata, common build caches, virtual environments, `node_modules`, `.env` files, credentials and private keys. Inspect the package contents before distribution; no generic packager can infer every project's proprietary or sensitive file convention.

## Diagnostics and tests

```sh
builder-upt doctor
python -m pytest
```

To run tests from the source archive:

```sh
python -m pip install pytest
python -m pytest
```

## Supported project adapters

| Project marker | Plan starter | Notes |
|---|---|---|
| `CMakeLists.txt` | configure + build | Requires local CMake and a selected native compiler/generator. |
| `Cargo.toml` | `cargo build --release` | Requires Rust/Cargo. |
| `.sln`, `.csproj` | `dotnet publish` | Requires .NET SDK. |
| `go.mod` | `go build ./...` | Requires Go. |
| `pyproject.toml` / `setup.py` | pytest starter | Packaging an actual Python app needs a project-specific PyInstaller/Nuitka manifest step. |
| `package.json` | npm test starter | Node build/test scripts must exist in the project manifest. |
| `pom.xml` / Gradle | Maven test starter | Requires Maven/Gradle; select the desired wrapper explicitly. |
| `Makefile` | make | Review make targets before execution. |

Adapters are deliberately manifest-driven. Detection does not assume every project exposes the same command names or output locations.

## Release maturity

**Implemented in this archive:** project detection, host inventory, manifest validation, build graph planning, local direct-command execution, timeouts, execution receipts, portable ZIP packaging and SHA-256 manifests, native GUI and CLI.

**Not yet implemented / requires per-project adapters and clean-host validation:** native `.exe` cross-language compiler, MSI/MSIX, Authenticode signing, macOS app bundle/notarization, Linux AppImage/DEB/RPM/Flatpak, Android/iOS, WASM, Docker image publication, remote build agents, automatic dependency downloading, auto-update service and package-manager publishing. A PyInstaller/Inno Setup recipe for packaging Builder-UPT itself is included, but is not yet host-verified. Those features must not be presented as completed.

## Security and trust

- Build plans are data until a local user explicitly confirms execution.
- Commands are invoked as argument arrays, not through a shell.
- Environment injection variables are removed from the child process environment.
- Per-step timeouts bound long-running processes.
- Build output is separated from the source directory.
- ZIP generation rejects path traversal and omits common secret/build directories.
- No credentials, signing keys or network publication permissions are embedded.

Use least-privilege OS accounts and inspect third-party project build scripts before running them. A build toolchain can execute arbitrary code from the project being built; Builder-UPT cannot make untrusted source code harmless.

## Layout

```text
builder_upt/       Core library, planner, executor, safety and packaging
 reaper-ops/       Preserved original Reaper planner and fixture
 desktop/          Native Tk workbench
 upstream-pr2/     Original open-PR GUI source, retained for provenance
 tests/            Unit and integration tests
 examples/         Small CMake sample project
 docs/              Architecture and release checklist
 packaging/         Release helper scripts
 builder-upt.example.json  Manifest example
```

## License

MIT. See `LICENSE`.
