# Native Reaper integration

**Project:** DAK  
**Specialist runtime:** Reaper  
**Maintainer:** Ivan-VHS  
**Status:** implemented user-space launcher, source-check bridge and native DAK Desktop panel

## Ownership and architecture

DAK treats Reaper as its canonical systems-language and policy implementation while keeping the two repositories independently versioned. The Reaper source remains the pinned Git submodule at `projects/reaper`; the federation registry records the reviewed integration commit and the native-workbench status.

The integration is intentionally a process boundary:

```text
DAK Desktop native window / DAK CLI
                 |
                 v
       DAK.desktop.reaper
       ReaperWorkbench
                 |
       explicit argument vector
       shell=False, bounded timeout
                 |
                 v
      projects/reaper Python package
       ├── Reaper CLI / static checker
       └── Reaper Studio (separate process)
```

DAK does not import the Reaper interpreter, AST or Python modules into its own process. Reaper owns its language grammar, runtime, compiler and diagnostics. DAK provides discovery, native UI entry points and a bounded host process bridge.

## Initialize the source checkout

From an existing DAK clone:

```sh
git submodule update --init projects/reaper
python -m pip install -e .
dak reaper status
```

The DAK package installs the `DAK` command. The Reaper submodule is an independent Python project and keeps its own editable install and dependency contract.

When the source checkout is outside the standard `projects/reaper` location, set `DAK_REAPER_ROOT` to its absolute path or pass `--root` to the CLI.

## Native shell entry points

Open the native DAK Desktop window:

```sh
DAK desktop gui
```

The **Reaper** tab offers:

- checkout discovery and an evidence-based capability summary;
- opening the Reaper Studio desktop application as a separate process;
- selecting a local `.rpr` or `.most` file;
- running the normal parser and static-check command;
- running focused type diagnostics when the selected Reaper checkout contains that capability.

The panel's source-check operations run on a worker thread, so a large local source file does not block the native window. The result is returned to the UI as bounded text/JSON diagnostics.

## Command shell

```sh
DAK reaper status
DAK reaper studio
DAK reaper check ./examples/program.rpr
DAK reaper typecheck ./examples/program.rpr
```

- `check` invokes the static parser/type-check path; it does not execute the selected program.
- `typecheck` invokes the focused type diagnostics when the pinned checkout supports them.
- `build` asks Reaper's experimental AOT subset to produce a host executable. It does not run that executable, and it does not claim to generate a DAK kernel image.
- `target-check` runs the fixed, repository-owned boot-contract conformance program in the Reaper reference runtime and AOT backend, then checks both outputs against the expected fixture stream. It never accepts an arbitrary source path.

The native DAK Desktop Reaper panel continues to use the same process boundary. The browser Mora shell does not launch host processes.

## Reaper boot-info v1 target

The Reaper repository contains `targets/dak/boot_contract_v1.rpr`. It models split-u64 range arithmetic, individual memory-region validation, ordering, framebuffer extent calculation and the current C handoff status codes for a two-region conformance matrix.

The DAK native CMake test adds a small C fixture runner linked to `dak_boot_contract`. CTest compares the exact status stream from:

1. the Reaper reference runtime;
2. Reaper's experimental native AOT executable;
3. the current DAK C implementation.

Run the complete native contract check after initializing the Reaper submodule:

```sh
DAK reaper --root /path/to/Reaper status
DAK reaper --root /path/to/Reaper check ./program.rpr
```

Or run the bridge directly after building the conformance harness:

```sh
python tools/check_reaper_boot_contract.py \
  --reaper-root projects/reaper \
  --c-harness build/dak_boot_info_conformance
```

## Process and trust boundaries

- Every process is started with a fixed argument list and `shell=False`.
- The Reaper checkout is discovered from the DAK submodule path, `DAK_REAPER_ROOT`, an explicit `--root`, or the current working directory.
- A selected source must be an existing regular `.rpr` or `.most` file. Symbolic-link sources are rejected by the bridge.
- Check and typecheck are static operations; they do not execute the selected source program.
- Check commands have a 30-second timeout and captured output is limited to one million characters per stream.
- Opening Reaper Studio starts a separate user-space process. Studio's own Run/Debug actions remain explicit user actions.
- DAK does not silently grant Reaper FFI, device access, administrator rights, driver installation, kernel access or filesystem-wide permissions.
- The browser-based Mora shell is not used as a host-process launcher. The actual launch path is the native DAK Desktop panel or the `DAK reaper` command.

This is a native user-space integration surface, not a claim that the DAK kernel has already implemented process isolation, a privileged application broker or a hardware compositor.

The current Reaper AOT backend emits hosted C17 for a limited scalar language subset. It does not yet emit freestanding object files, define a bootloader calling convention, link a kernel image, provide records or general collections, implement complete unsigned integer types, or cover arbitrary memory-map arrays in the source-level fixture validator. The Reaper model currently covers two memory regions; DAK C remains authoritative for maps of up to 256 entries.

Run the focused tests:

```sh
python -m unittest tests.test_reaper_integration tests.test_reaper_cli -v
```

The tests use temporary fake Reaper checkouts and mocked subprocess boundaries. They verify discovery, capability detection, argument-vector construction, JSON result handling, timeouts, source validation and the native Studio launch handoff. They do not run Reaper source or claim kernel-level process isolation.


## Reaper System Runtime policy module

The DAK-owned integration consumes the Reaper-side policy contracts documented in [DAK_SYSTEM_SERVICES.md](https://github.com/Ivan-VHS/Reaper/blob/main/docs/DAK_SYSTEM_SERVICES.md) and registered in [dak_system_services.v1.json](https://github.com/Ivan-VHS/Reaper/blob/main/language/dak_system_services.v1.json). It maps the proposed system-service operation IDs 111–130 to stable capability names and validates bounded request envelopes, lifecycle transitions, restart delays, log records and device-event descriptors. Firmware, package and container helpers are admission decisions only.

The module does not issue syscalls, map physical memory, load firmware, install packages, spawn containers or implement a privileged provider. Those effects remain owned by the DuckOS kernel, HAL and dedicated user-mode services. The operation registry and Reaper source policy are not a substitute for the separate System Runtime ABI and end-to-end implementation gates. Contract assertions are included in `contract_tests.rpr` and run through the existing Reaper tree-walk and VM contract workflow.


## Application Forge requirement-gap workbench

The host bridge exposes the Reaper first-party `application_forge` service through the existing user-space process boundary:

```sh
dakos reaper forge --input ./application-forge-request.json
dakos reaper forge --input ./application-forge-request.json --workspace-root ./workspace
dakos reaper forge --input ./application-forge-request.json --workspace-root ./workspace --write-to ./generated --workspace-name visual-suite --approve-write
```

The request selects `catalog`, `decompose`, `analyze`, `plan` or `scaffold`. Use `--workspace-root` with `analyze`, `plan` or `scaffold` to replace the request's inventory with a read-only local scan. DAK validates that the request is a regular, non-symlink JSON file within the 4 MiB input limit, then sends the decoded JSON to the pinned Reaper CLI over stdin with a fixed argument vector, `shell=False`, a 30-second timeout and bounded output. The application ID must be present in the checked-out Reaper application manifest; an older Reaper submodule fails explicitly rather than silently substituting a different implementation.

The bridge returns the versioned Reaper application-result envelope. By default, scaffold contents and hashes are returned as data only. Materialization is a separate, explicit operation: the caller must provide both `--write-to` (an existing parent directory) and `--approve-write`. DAK rechecks the result schema, safe relative paths, duplicate paths, per-file and aggregate size limits, and every SHA-256 digest. It builds the complete tree in a private staging directory and atomically publishes it as a new uniquely named child directory; existing workspaces are never replaced. The name is the supplied `--workspace-name` (or project ID) plus a generated unique suffix. The result follows `dakos.application-forge.materialization.v1`, documented in `schemas/application-forge-materialization.v1.schema.json`. Materialization does not execute generated code, launch third-party applications, install packages, run builds/tests or grant new OS capabilities.

Initialize/update the Reaper submodule to a revision that includes Application Forge before using this command. The DAK kernel does not host this service; it runs in the DAK host user space.


### Local evidence scanning

Every Application Forge scaffold includes `.reaper/application-forge-evidence.json`, initially empty. After implementing features, add entries that map actual workspace files to stable requirement IDs and classify each file as `contract`, `source`, `test`, `docs`, `ci`, `build` or `package`. Add check records with a unique ID, check kind, outcome, exact 40-character Git commit SHA, every applicable target and the linked requirement IDs. The file follows `schemas/application-forge-evidence.v1.schema.json`.

With `--workspace-root`, DAK obtains the local Git HEAD, reads only that evidence map, refuses symlinks and unsafe paths, and recomputes each listed artifact's SHA-256 from disk before sending the inventory to Reaper. Any caller-supplied `inventory` is replaced by the scan result. The scanner is bounded to 8192 artifacts/checks, 64 MiB per artifact and 256 MiB total hashed content.

The file hashes are locally verified, but check outcomes remain caller-reported and are not cryptographically attested. A trusted GitHub Actions provenance/attestation verifier is not yet implemented; the analysis must continue to label checks as unattested. If the evidence map is absent, the scanner returns an empty inventory instead of guessing that files imply completed functionality.


### Native Mora workspace

Open **Application Forge** from Mora's native application catalog. Choose a JSON request, optionally select an existing workspace to scan, then run the analysis/generation step. The optional output parent is separate from the input workspace. To materialize a scaffold, select the output parent, tick the explicit approval box and confirm the second dialog; DAK creates a new unique child directory and does not overwrite an existing project.

A starter Visual requirements request is available at `examples/application-forge/visual-suite-decompose.json`. It expands the visual source-tool profiles into feature-level requirements. The returned `follow_on_request` can be saved as the next JSON request with `task: "analyze"`, then `plan` and `scaffold` can be run as separate, reviewable stages.

The native panel requires the `dakos` command to be installed and available in `PATH`. It passes fixed arguments to `QProcess`, never invokes a shell, shows the CLI result in the panel and stops the process after 60 seconds. This is a DAK desktop-host feature; it does not add new kernel privileges.
