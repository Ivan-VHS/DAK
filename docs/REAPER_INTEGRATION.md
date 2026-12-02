# Native Reaper integration

**Project:** DuckOS  
**Language and toolchain:** Reaper  
**Project maintainer:** Ivan-VHS  
**Integration state:** native user-space workbench with bounded CLI bridge and stdio protocol hand-off

## Ownership and architecture

DuckOS integrates Reaper as its first-party systems-language workbench while keeping both repositories independently versioned. The upstream source remains a commit-pinned Git submodule at `projects/reaper`. DuckOS owns repository discovery, host policy, native desktop entry points, command-line routing and process supervision. Reaper owns the language grammar, Python reference runtime, type checker, compiler, Studio, LSP, DAP and language-specific tools.

The integration is deliberately process-based:

```text
Duck Desktop / duckos CLI / external IDE
                  |
                  v
       duckos.desktop.reaper
     validated source and output paths
       fixed argv, shell=False
        time and output bounds
                  |
                  v
         projects/reaper
      Python reference runtime
      static type checker / CLI
      native Studio / LSP / DAP
      experimental scalar C17 AOT
```

DuckOS does not import Reaper's interpreter, AST, compiler or Python modules into its own process. It does not translate Reaper programs into kernel modules and does not grant device, driver, administrator or kernel privileges.

## Initialize the pinned source

For a new checkout:

```sh
git clone --recurse-submodules https://github.com/Ivan-VHS/DuckOS.git
cd DuckOS
python -m pip install -e .
python tools/federate_repositories.py validate
```

For an existing checkout:

```sh
git submodule update --init projects/reaper
python -m pip install -e .
duckos reaper status
```

The federation registry records the exact reviewed Reaper commit. Do not use `git submodule update --remote` in reproducible builds. To choose another checkout for local development, set `DUCKOS_REAPER_ROOT` or pass `--root` before the Reaper subcommand. An explicit invalid override is an error; DuckOS does not silently fall back to another checkout.

## Available workbench operations

The native Duck Desktop **Reaper** tab and the `duckos reaper` command share the same `ReaperWorkbench` adapter.

| Operation | Entry point | Scope and maturity |
|---|---|---|
| Checkout and capability status | `duckos reaper status` | Evidence-based discovery from the selected Reaper source |
| Syntax and static checks | `duckos reaper check FILE.rpr` | Parses and analyses without running the program |
| Type diagnostics | `duckos reaper typecheck FILE.rpr` | Reaper's conservative static type checker |
| Dependency graph | `duckos reaper modules FILE.rpr` | Read-only transitive module graph |
| Program execution | `duckos reaper run FILE.rpr` | Explicit user-space execution with bounded interpreter quotas |
| C17 generation | `duckos reaper emit-c FILE.rpr --output FILE.c` | Experimental scalar AOT subset |
| Native host build | `duckos reaper native FILE.rpr --output PROGRAM` | Experimental subset; invokes an installed host C compiler |
| Toolchain inventory | `duckos reaper toolchain` | PATH lookup only; discovered tools are not executed |
| Language Server Protocol | `duckos reaper lsp` | Reaper LSP over standard input/output |
| Debug Adapter Protocol | `duckos reaper dap` | Reaper DAP over standard input/output |
| Interactive prompt | `duckos reaper repl` | Interactive terminal session |
| Native IDE | `duckos reaper studio` | Starts Reaper Studio as a separate process |

Examples:

```sh
duckos reaper status
duckos reaper check projects/reaper/examples/flow.rpr
duckos reaper typecheck projects/reaper/examples/flow.rpr
duckos reaper modules projects/reaper/examples/flow.rpr
mkdir -p build
duckos reaper run projects/reaper/examples/flow.rpr --steps 1000000 --heap-bytes 67108864
duckos reaper emit-c projects/reaper/examples/flow.rpr --output ./build/flow.c
duckos reaper native projects/reaper/examples/flow.rpr --output ./build/flow
duckos reaper toolchain
duckos reaper studio
```

On Windows, give the native output an executable suffix such as `flow.exe`. The selected output directory must already exist. The bridge rejects source symlinks, output symlinks, an output path that overwrites the source file and source inputs larger than 4 MiB.

## Execution and native build policy

Running a `.rpr` or `.most` file is always an explicit command or user action in Duck Desktop. The bridge passes fixed argument vectors with `shell=False`, disables native FFI, applies interpreter quotas and enforces a 60-second wall-clock limit. Default limits and maximum accepted overrides are:

| Limit | Default | Maximum |
|---|---:|---:|
| Interpreter steps | 1,000,000 | 10,000,000 |
| Items per collection | 100,000 | 1,000,000 |
| Text length | 1,000,000 characters | 16,000,000 characters |
| Managed heap | 64 MiB | 512 MiB |
| Open managed resources | 64 | 256 |

These are Reaper interpreter guardrails, **not an operating-system sandbox**. They do not enforce OS-level CPU scheduling, filesystem isolation, process isolation or kernel capabilities. The bridge drains stdout and stderr concurrently and retains at most 1,000,000 bytes per stream; excess output is discarded and the UI reports truncation. The non-interactive DuckOS run bridge does not provide a stdin prompt channel; use `duckos reaper repl` or Reaper directly for interactive work. Unknown source files must not be run.

The native AOT path is experimental and only accepts the subset implemented by Reaper's current compiler. The bridge can emit C17 or invoke a selected/available GCC- or Clang-compatible host compiler to create a host executable. It does not run the resulting executable, install it, load it as a driver, or place it in the DuckOS boot chain. Native compilation does not establish full language parity or a general machine-code backend.

The toolchain inventory performs filesystem PATH lookup and reports discovered tool paths. It deliberately does not invoke compilers, debuggers, formatters, package managers or WASM runtimes. Actual build actions are separate, explicit operations.

## IDE integration: LSP and DAP

Reaper exposes stdio-based language and debug services. Start them through DuckOS so the external IDE uses the pinned Reaper checkout:

```sh
duckos reaper lsp
duckos reaper dap
```

Configure the IDE's Reaper language-server command as the DuckOS executable with arguments `reaper`, `lsp`; configure its debug adapter with arguments `reaper`, `dap`. The adapter preserves stdin, stdout and stderr because LSP/DAP framing must not be mixed with UI messages or JSON status output. Reaper's LSP also provides document formatting, completion, diagnostics, hover and source navigation according to the current upstream implementation.

DAP launches trusted local programs. LSP/DAP availability is not a remote service, cloud workspace or operating-system sandbox. Editor-specific configuration keys depend on the selected IDE extension and are not invented by DuckOS.

## Native Duck Desktop interaction

Open the maintenance workspace:

```sh
duckos desktop gui
```

The **Reaper** tab provides:

- checkout discovery and an evidence-based capability summary;
- opening the Reaper Studio desktop application as a separate process;
- selecting a local `.rpr` or `.most` file;
- running the normal parser and static-check command;
- running focused type diagnostics when the selected Reaper checkout contains that capability;
- selecting one of the 15 first-party Reaper applications, choosing a JSON input, optionally choosing a JSON result file, and running it through the Reaper CLI when the application-suite capability is available.

Long-running checks, execution and builds run on a worker thread. Output is capped before it is displayed. The Run confirmation explains the difference between interpreter quotas and OS sandboxing. The native build confirmation states that the produced executable is not launched automatically.

LSP and DAP are intended for an external editor or terminal client. The Mora browser shell does not launch host processes; native actions are handled by Duck Desktop and the DuckOS CLI.

## Trust and process boundaries

- Reaper remains user-space software. The integration uses fixed argv arrays, `shell=False`, bounded output, command-specific timeouts and validated local source/output paths.
- Static checking and module graph inspection do not execute source programs.
- Program execution uses Reaper's interpreter limits but does not gain kernel-level containment from DuckOS.
- The DuckOS bridge never passes `--allow-native-ffi`; loading a native C ABI library remains outside the workbench's default permission surface.
- Native compilation invokes a host C compiler only after an explicit user command/confirmation. The output is not executed by the workbench.
- Toolchain inventory does not execute discovered programs.
- LSP/DAP use standard streams and the upstream protocol implementations. The debug adapter is for trusted local programs.
- No operation maps physical MMIO, enables IRQ/DMA, flashes boards, installs drivers, changes firmware or enters kernel privilege.
- The browser-based Mora shell is not a host-process launcher or security boundary.

## Capabilities that remain partial or experimental

The machine-readable status payload follows [reaper-workbench.v1.schema.json](../schemas/reaper-workbench.v1.schema.json); it reports capability maturity and explicitly records that the integration is user-space, not an OS sandbox. The workbench exposes only the capabilities actually present in the selected Reaper checkout. Experimental scalar AOT is not a general native compiler. The C17 parser/IR/lowering, QCS hardware-description frontend, embedded linker tooling and hardware Studio are limited or staged features. The Python runtime remains the broad compatibility reference.

The Reaper application suite is exposed only when the located checkout contains its package, manifest, CLI entry point and top-level CLI dispatch. The DuckOS bridge provides:
- `apps list` and `apps describe <id>` for discovery;
- `apps run <id> --input <file.json>` for bounded execution;
- optional `--output <file.json>` for atomic JSON result persistence.

Application input must be a regular non-symlink JSON file no larger than 4 MiB. An output file must use the .json extension, its parent directory must already exist, and it cannot overwrite the input. The bridge starts a fixed argv with `shell=False`, caps the child process at 30 seconds and bounds captured output. The service response is JSON; an application error is returned with a non-zero exit status.

Examples:
```sh
duckos reaper apps list
duckos reaper apps describe telemetry_guard
duckos reaper apps run telemetry_guard --input ./telemetry.json
duckos reaper apps run latency_probe --input ./samples.json --output ./reports/latency.json
```

## Process and trust boundaries

- Every process is started with a fixed argument list and `shell=False`.
- The Reaper checkout is discovered from the DuckOS submodule path, `DUCKOS_REAPER_ROOT`, an explicit `--root`, or the current working directory.
- A selected source must be an existing regular `.rpr` or `.most` file. Symbolic-link sources are rejected by the bridge.
- Check and typecheck are static operations; they do not execute the selected source program.
- Application commands invoke only the exact first-party handler registered by Reaper. The DuckOS bridge does not import arbitrary modules or execute caller-selected task callbacks.
- Check commands have a 30-second timeout and captured output is limited to one million characters per stream.
- Opening Reaper Studio starts a separate user-space process. Studio's own Run/Debug actions remain explicit user actions.
- DuckOS does not silently grant Reaper FFI, device access, administrator rights, driver installation, kernel access or filesystem-wide permissions.
- The application suite is not a privileged OS API: Game Tuner recommends but does not apply scheduler/frame-rate settings; Driver Manifest is read-only; API Gateway plans routing but does not open a listener; DAG Runner plans dependencies but does not run commands; Secret Patrol scans only text supplied in its JSON request.
- The browser-based Mora shell is not used as a host-process launcher. The actual launch path is the native Duck Desktop panel or the `duckos reaper` command.

This is a native user-space integration surface, not a claim that the DuckOS kernel has already implemented process isolation, a privileged application broker or a hardware compositor.

## Verification

Run DuckOS-focused checks:

```sh
python -m compileall -q duckos tests
python -m unittest tests.test_reaper_integration tests.test_reaper_cli tests.test_repository_federation -v
python -m unittest discover -s tests -v
python tools/federate_repositories.py validate
```

The tests use temporary fake Reaper checkouts and mocked subprocess boundaries. They verify discovery, capability detection, argument-vector construction, JSON result handling, timeouts, source validation and the native Studio launch handoff. They do not run Reaper source or claim kernel-level process isolation.

## Source provenance and toolchain pin

The DuckOS submodule is pinned to the Reaper revision that introduces the shared source-span contract. Reaper's lexer tokens carry half-open UTF-8 byte offsets and 1-based line/column coordinates; the reference frontend preserves token provenance through AST and canonical IR, and the native C17 expression slice preserves byte ranges through AST and IR. DuckOS delegates parsing and diagnostics to the pinned Reaper CLI and does not implement a second parser or reinterpret source coordinates.

The native C17 frontend remains a deliberately limited expression parser/lowering slice. DuckOS policy programs and static checks use the Python reference CLI; the native test step verifies the C17 lexer, parser, IR, optimizer and lowering contracts but does not imply complete native language parity or kernel execution support.
