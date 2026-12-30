# Processor Engineering Workbench v1

**Contract:** `pytyliki.processor-engineering-workbench.v1`  
**Status:** product and architecture specification; not a claim that the workflows below are already shipped  
**Core language:** C11, with C17 conformance where a selected toolchain supports it  
**Product direction:** an open-ended processor and Embedded C engineering workstation

## 1. Product definition

Pytyliki is to evolve from a host CPU diagnostics window into a local-first engineering workstation for understanding, developing, validating and servicing processor-based systems.

The product must cover the complete path from a target description to a verified firmware artifact:

1. identify and describe a processor, SoC, MCU, MPU, DSP or programmable compute target;
2. bind that processor to an exact board or device revision;
3. create and maintain an Embedded C project;
4. configure a native or cross toolchain;
5. compile, link and inspect the resulting binary;
6. validate ABI, memory layout, linker sections and resource budgets;
7. test against a simulator or deterministic virtual device;
8. connect an explicitly selected debugger/programmer provider;
9. run an authorized debug, program or verification session;
10. preserve the exact inputs, tool versions, commands, outputs and evidence.

There must be no closed product-level list of processor families. A target is added through a versioned descriptor and the providers required by its workflow. A processor family can be catalogued before a compiler exists; compilation can be supported before a physical debugger exists; and a board can be debugged without claiming that every operation on it is supported.

"Open-ended" does not mean unbounded memory, invented device support or bypassing operating-system permissions. Runtime capacities remain explicit and checked. Hardware operations remain target-specific, provider-mediated and user-authorized.

## 2. Verified baseline and actual gap

The current repository already contains substantial foundations:

| Existing area | Verified source surface | Actual boundary |
|---|---|---|
| Host CPU profile and measurement | C11 processor scan; bounded CPU, memory and matrix suite; versioned report | The published desktop only exposes profile inspection and the bounded suite |
| Processor topology | Read-only topology snapshot with logical processors, caches, NUMA and ISA evidence | Platform collectors may return partial/unknown fields; fixed capacities are explicit |
| Processor Fabric | Typed processor/resource graph and deterministic placement/planning contracts | Advisory/reference planning; it does not launch or mutate host processes |
| Embedded C target catalogue | Seven built-in target descriptors, including AVR, Cortex-M, RISC-V, MSP430, Xtensa and WASI profiles | A small built-in catalogue, not universal target support |
| Embedded memory profiles | Three reference memory profiles and FLASH/SRAM/stack budget evaluation | Reference maps require exact board/datasheet confirmation |
| Register model | Masked register bank and typed low-level RAM/MMIO contracts | The reference path uses a fake/test backend; no general physical backend is shipped |
| Silicon runtime | C11 runtime and architecture-specific primitives for selected Cortex-M, RISC-V and x86 paths | HAL/board configuration is explicit; host tests are not physical silicon qualification |
| Virtual programmer | Caller-owned Flash model with page/sector rules, protection and read-back verification | In-memory simulation only; no USB, SWD, JTAG or production programmer transport |
| KREMNIY/ABI | Target-aware layout contracts, bounded source subset and deterministic ELF64 probe | Not a complete multi-architecture compiler or object emitter |
| Desktop UI | Python/Tkinter Workbench over a focused native CLI | The current window has only processor inspection and measurement actions |

The current desktop CLI exposes only the host profile and bounded measurement suite. The existing embedded target/profile APIs and other low-level modules are not yet presented as a coherent Embedded C project workflow.

The implementation must build on these modules rather than create duplicate processor catalogues, memory models, MMIO policies or ABI calculators.

## 3. Canonical product model

Keep four identities distinct:

### 3.1 Processor target

A processor target describes the silicon architecture independently of a board:

- stable target ID and descriptor version;
- vendor, family, core and microarchitecture names;
- ISA, extensions, privilege model and supported execution modes;
- address width, data model, endianness and word width;
- ABI, calling convention and object formats;
- supported compiler/toolchain profiles;
- architecture-specific memory and instruction constraints;
- provenance, source URLs, document revisions and descriptor digest.

Target examples include x86/x86-64, ARM Cortex-M and Cortex-A/R, AArch64, RISC-V 32/64, AVR, MSP430, 8051, Xtensa, PowerPC, MIPS, SPARC, E2K, DSP families and custom/soft-core ISAs. This list is illustrative, not a hard-coded allowlist.

### 3.2 Board or device

A board descriptor binds a processor to a concrete physical design:

- manufacturer, board ID and revision;
- exact SoC/MCU part number and silicon revision;
- Flash, SRAM, ROM, external RAM and device memory regions;
- clock tree and declared operating envelope;
- peripheral/register descriptions and address-domain metadata;
- boot source, startup files, vector table and linker-script candidates;
- debug/programming transports and connector identity;
- datasheet, reference-manual and errata provenance.

A generic Cortex-M4 target must never silently inherit one board's GPIO, clock-controller or Flash addresses. Processor identity and board memory map are different entities.

### 3.3 Project

A project is a reproducible Embedded C workspace. The versioned project manifest records:

- project ID and manifest version;
- selected processor target and optional board revision;
- compiler, linker, build system and provider IDs;
- C language mode (C11 by default; C17 when selected and supported);
- source files, include paths, defines and generated files;
- compile and link options as argument arrays, never shell fragments;
- linker script, startup sources, runtime and library choices;
- memory and stack budgets;
- build profiles such as Debug, Release, Size, Speed and Freestanding;
- output formats and artifact destinations;
- simulator, debugger and programmer configuration references.

The project is portable. Machine-local executable paths and credentials belong in a local settings file and must not be committed by default.

### 3.4 Evidence record

Every meaningful operation produces a record bound to:

- project, target, board and descriptor versions;
- input and output digests;
- provider ID/version and executable identity;
- exact command argument vector and working directory;
- start/end time, exit status and bounded stdout/stderr;
- resource and safety checks;
- artifact digest and verification result.

A result from a simulator, fake HAL or reference target must be labelled as such. It must never be promoted to physical-hardware evidence.

## 4. Capability maturity is per operation

Do not use one boolean named supported. Each target/provider pair has independent capability states:

| State | Meaning |
|---|---|
| catalogued | Target metadata exists and passes schema validation |
| analyzable | Architecture, ABI or memory contracts can be inspected |
| buildable | A configured compiler/linker provider produced a verified artifact |
| simulatable | A named simulator or virtual backend executed the declared test |
| debuggable | A qualified debug provider completed a real session |
| programmable | A qualified programmer provider completed an authorized write |
| hardware_verified | A board-specific verification procedure passed on the exact revision |

A capability record must also carry implemented, partial, external-required, planned, unsupported or failed maturity. The UI must show the reason and missing dependency instead of hiding it.

## 5. Provider architecture

The native C11 core owns target validation, checked arithmetic, ABI/layout rules, memory budgets, evidence records, diagnostics and reusable hardware contracts. The desktop shell orchestrates user-selected providers and renders their results. Device-specific behavior is not placed in UI callbacks.

The provider boundary is versioned and capability-oriented:

| Provider kind | Responsibility |
|---|---|
| Compiler | Compile C translation units and emit structured diagnostics |
| Linker | Link objects/startup/runtime with an explicit script and produce map output |
| Binary tools | Inspect ELF, COFF, HEX, BIN and S-record artifacts; report sections, symbols and relocations |
| Disassembler | Decode only declared target ISA/extension combinations |
| Simulator | Execute a declared target model and report simulation evidence |
| Debugger | Breakpoints, stepping, registers, memory, watchpoints and target state |
| Programmer | Read, erase, program and verify explicitly selected address ranges |
| Monitor/trace | UART, RTT, SWO, trace buffers, cycle counters and target logs |
| Board support | Supply exact board identity, memory/peripheral map, startup and reset behavior |

Provider manifests declare ABI version, host platform, executable, supported targets, operations, argument schema, output parser, timeouts and required capabilities. Paths and options are configured by the user. Providers are not silently downloaded or executed.

### Process execution contract

- Invoke tools with an argument vector and shell=false; never concatenate user input into a shell command.
- Resolve the executable to an explicit configured path or a user-approved PATH lookup.
- Use a project working directory, bounded environment allowlist, output limits, timeout and cancellation.
- Record the exact command and provider version in the build/debug/program evidence.
- Validate output paths and reject writes outside the selected project/output directory unless the user explicitly chooses another destination.
- Treat project files, imported descriptors, scripts and tool output as untrusted data.
- Never elevate privileges automatically.

This provider model permits GCC/Clang cross toolchains and vendor toolchains to coexist without pretending they share identical flags or linker behavior. OpenOCD, pyOCD, probe-rs, J-Link, ST-LINK, avrdude, esptool and vendor utilities are possible provider integrations, not claims of current bundled support.

## 6. Application workspaces

The desktop application should become a single processor engineering workspace rather than a two-action report window.

### 6.1 Home and project hub

Recent projects, detected host processor, selected target/board, available toolchains, last build, last device session and unresolved diagnostics. Create, open, clone template and archive a project without remote account requirements.

### 6.2 Processor and target explorer

Search/filter processor families, compare target descriptors, inspect ISA extensions, ABI, address domains, caches, topology, memory and provenance. Distinguish host-observed facts from imported reference data and user-authored assumptions.

### 6.3 Embedded C editor

A real source workspace with project tree, multi-file editing, syntax-aware diagnostics, include/define management, target-aware code navigation, build profiles and generated-file separation. The editor must never silently rewrite source code or change the selected target.

### 6.4 Build and toolchain center

Select compiler/linker providers, validate tool versions, inspect the exact command plan, build one file or the complete project, cancel a running build, review diagnostics and preserve successful/failed build evidence. A missing toolchain is a visible blocker, not a simulated success.

### 6.5 Binary and memory inspector

Inspect ELF headers, machine IDs, sections, segments, symbols, relocations, entrypoint and alignment; parse linker maps and show FLASH/RAM/stack use against the selected board memory map. Show overflow, overlap, W+X and out-of-region findings as actionable diagnostics.

HEX/BIN/S-record import must preserve the original file and show address ranges, gaps, checksums and target compatibility before any programming step.

### 6.6 Hardware model and register workbench

Inspect address domains, memory regions, register widths, reset values, access modes, masks, reserved bits and side effects. Show whether a value comes from a datasheet, board descriptor, user input or simulator. Never infer a physical address from an architecture name alone.

### 6.7 Simulator and virtual device lab

Run unit tests and peripheral logic against deterministic fake backends, virtual Flash and supported simulators. Capture test seeds, simulated target revision and device-model version. Simulation is useful but is never represented as a physical-device pass.

### 6.8 Debug and trace center

Connect only a selected provider and selected device. Expose GDB-style source stepping, breakpoints, register/memory view, watchpoints, call stack, disassembly, RTT/SWO/UART and trace timeline when the provider actually supports them. Unsupported controls are disabled with an explanation.

### 6.9 Program and verify

Show the exact target identity, transport, image digest, address ranges, erase plan, protected regions and operation sequence before programming. Require explicit user confirmation for every physical write session. Verify by read-back where the provider and device allow it; otherwise report the limitation clearly. Fuse/option-byte changes and bootloader replacement require a separate, high-friction confirmation.

### 6.10 Evidence and diagnostics

A unified timeline for configure, build, test, connect, debug, program and verify. Filter by project, target, provider and severity. Export a reproducible evidence bundle without credentials or private local paths.

## 7. Folder Command Deck and screen composition

Each major workspace follows one consistent three-zone layout:

- **Left — Explorer & Capability Index:** project tree, targets, source files, toolchains, devices, generated artifacts and capability state.
- **Center — Context Workbench:** editor, target inspector, build console, register view, disassembly or debug surface selected for the current entity.
- **Right — Live State, Schema & Execution Log:** selected target identity, provider connection, build state, memory budget, evidence status, active capabilities and recent operation log.

A stable context bar always shows project, processor target, board revision, compiler/build profile and connection state. Navigation distinguishes the selected project from the currently connected physical device.

Use the existing IVHS Triad 22 system and the established black/white/yellow visual direction. Reserve the yellow accent for the active target, primary action and meaningful warnings. Keep source, memory and register data dense and aligned; avoid decorative dashboards that hide exact values.

## 8. Embedded C lifecycle

The canonical workflow is:

1. Create/open a project and choose an exact target.
2. Choose a board descriptor only when board-level facts are known.
3. Validate target ABI, compiler and memory map before generating build files.
4. Add C sources, headers, startup code and linker script.
5. Run static diagnostics and compile each translation unit.
6. Link the image and parse the linker map.
7. Evaluate Flash, static RAM, stack reserve, alignment and section constraints.
8. Run native unit tests and supported simulator/virtual-device tests.
9. Review the complete command, diagnostic and evidence record.
10. Connect a physical device only through a selected qualified provider.
11. Debug and program only after target/board/provider identity matches.
12. Read back and verify the written image, then archive the evidence.

C11 is the baseline for Pytyliki's own native code. Embedded projects may select C11 or C17 per toolchain. Compiler extensions must be explicit target settings, not silently assumed. No project should be forced into hosted libc, heap allocation, threads or a specific RTOS; freestanding and hosted profiles are separate.

## 9. Hardware access and trust boundary

"Without restrictions" applies to the range of processor architectures and project types the product can describe and extend. It does not remove hardware permissions or erase differences between chips.

- Inventory, metadata analysis and binary inspection are read-only.
- Build and simulation operate on project-owned files or virtual devices.
- A physical connection is initiated explicitly; no background device scan is required.
- Physical register, memory, clock, power, DMA, interrupt, firmware and fuse operations require a provider that declares the operation and a capability granted by the host environment.
- Every write is bounded by a board-specific address map, allowed operation, alignment, width, writable mask and protected range.
- Side-effect registers (W1C, read-to-clear, FIFO, key sequence) require device-specific operations; generic read-modify-write is forbidden.
- DMA requires buffer ownership, direction, alignment, mapping, cache-coherency and completion evidence; descriptor validation alone is not DMA execution.
- A failed or interrupted physical programming session must report the exact verified/unknown ranges. Never report success when completion or read-back is uncertain.

The app must not bundle a universal privileged driver or bypass OS isolation. A separately installed, trusted hardware service may expose a provider API, but its authority remains visible and revocable.

## 10. Delivery sequence

### W0 — Product shell and contracts

- Add the versioned project, target, board and provider manifest schemas.
- Add capability maturity records and shared diagnostics/evidence formats.
- Rework the desktop shell into the three-zone Folder Command Deck.
- Expose the already implemented processor topology, target catalogue, memory profiles and budget APIs through a focused Workbench CLI.
- Keep existing host profile and measurement flows working.

**Exit gate:** desktop can open a project, select a target descriptor, show real catalogue data and export a versioned evidence report. No placeholder controls.

### W1 — Embedded C project and toolchains

- Project creation/open/save and multi-file source management.
- Configurable compiler/linker providers with tool discovery and version capture.
- Compile commands, cancellation, normalized diagnostics and build logs.
- Debug/Release/Size/Speed/Freestanding configurations.
- Unit-test runner for host builds and target-specific build fixtures.

**Exit gate:** a clean project can compile with at least one verified cross-toolchain in CI; a missing compiler fails visibly; the recorded command can reproduce the same artifact inputs.

### W2 — Artifact and memory analysis

- ELF/COFF/HEX/BIN/S-record readers with bounded parsing.
- Linker-map parsing, section/symbol/relocation tables and memory-budget visualization.
- Target compatibility and address-range checks before deployment.

**Exit gate:** malformed and oversized artifacts are rejected safely; test fixtures cover each accepted format; memory reports match known linker fixtures.

### W3 — Simulation and board models

- Versioned board descriptors and datasheet/errata provenance.
- Reusable fake HAL and peripheral models with deterministic tests.
- Simulator provider adapters and trace/evidence import.

**Exit gate:** every simulator result identifies its model and never sets physical verification state.

### W4 — Debug and programming providers

- First qualified transport/debugger provider selected by actual hardware availability.
- Explicit connect/disconnect lifecycle, device identity check and bounded debug commands.
- Separate program/erase/read-back/verify operations with protected ranges and per-session approval.

**Exit gate:** fake-provider contract tests plus a documented hardware qualification matrix for exact boards, revisions, transports and operations.

### W5 — Multi-target expansion

- Additional processor families are added through descriptors and providers, not UI rewrites.
- CI target matrix grows only where compiler, linker, simulator or hardware evidence exists.
- Custom user targets remain importable even when no built-in provider exists.

**Exit gate:** adding a new catalog-only target requires no changes to central UI enums; adding a buildable target requires only its descriptor/provider and conformance fixtures.

## 11. Engineering and quality gates

- Preserve C11 ABI stability and existing public status values; version new contracts instead of repurposing old fields.
- Use checked integer/address arithmetic, explicit ownership, caller-provided capacity or bounded allocation policies, and cleanup on every failure path.
- No hidden allocations in ISR/hot paths; no blocking, logging or heap activity in declared interrupt-safe callbacks.
- Keep hardware providers outside pure analysis and target-validation code.
- Test every provider against a fake backend, including unsupported capability, timeout, cancellation, partial transfer, stale identity and read-back mismatch.
- Build with GCC, Clang and MSVC where supported; run CTest, sanitizers and static analysis.
- Keep platform-specific claims tied to platform CI and hardware claims tied to a reproducible board qualification record.
- Preserve unknown values as unknown. Never turn unavailable evidence into a guessed register address, ISA feature or successful operation.
- Every user-facing action has a precise name, a previewable effect and a recoverable error state.

## 12. Product focus

Pytyliki owns processor discovery, architecture/ABI/memory contracts, Embedded C toolchain orchestration, binary inspection, hardware models, debugger/programmer provider integration and processor evidence.

It is not an audio production application, a general-purpose operating system, a driver installer or a second general-purpose programming language. Audio/DSP product workflows belong in the dedicated audio application; Pytyliki may inspect processor behavior relevant to performance, but must not grow an unrelated audio workstation surface.

The source and feature matrix remain authoritative. A roadmap item becomes implemented only after source, tests, build configuration and the relevant provider evidence exist.
