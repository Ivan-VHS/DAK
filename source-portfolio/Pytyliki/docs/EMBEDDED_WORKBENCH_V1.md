# Embedded C Workbench v1

**Contract:** `pytyliki.embedded-workbench.v1`  
**Status:** W0/W1 desktop project management, imported target profiles and external toolchain build workflow  
**Implementation:** Python standard-library desktop adapter over the existing C11 core and native diagnostics CLI

## What is implemented

The desktop Workbench now supports the following local Embedded C project workflow:

- create and open a Pytyliki project folder;
- edit a project's C source file in the Workbench editor;
- add additional C/C++/assembly source paths;
- persist a versioned `pytyliki-project.json` manifest;
- import and validate an open-ended processor target descriptor;
- configure a GCC-compatible compiler by executable path or PATH name;
- import a custom toolchain provider profile with explicit compiler/linker argument templates;
- select C11, C17, GNU11, GNU17 or no automatic language-standard switch;
- compile translation units and link an output artifact;
- cancel an active build or stop it on timeout;
- retain the exact command argument vectors and bounded process output;
- parse GNU-style linker map output and account selected sections against target memory regions;
- save a machine-readable `build/build-report.json`.

A project can describe a processor family that is not built into Pytyliki. The target ID and architecture name are validated strings, not a central enum. A target descriptor can therefore describe a custom instruction set, soft core, experimental VLIW processor or another user-defined architecture.

## Quick start

1. Choose **New project** and create a project directory.
2. Import a target profile JSON. A custom soft-core example is available at `examples/processor-targets/custom-softcore.json`.
3. Configure a compiler executable. For a GCC-compatible compiler, enter its path or name (for example, `arm-none-eabi-gcc`).
4. For a non-GCC command interface, import a toolchain provider JSON such as `examples/toolchains/argv-template-provider.example.json` and edit its compiler path/argument templates.
5. Edit source files in the Embedded C editor; add files from the Explorer.
6. Select the project C language mode (C11 is the default).
7. Add a linker script to the project and set its relative path in the project manifest when the selected target is freestanding.
8. Select **Build project**. Review compile/link diagnostics and the Memory analysis tab.

The portable project manifest stores the target profile path, source list, include directories, defines, language mode, linker script and provider ID. The actual local executable path and detected compiler version live in `.pytyliki/toolchain.local.json`, which is ignored by the generated project `.gitignore`.

## Processor target descriptor

The target descriptor is data-only JSON. Import validates the schema, ID, word/address widths, byte order, memory-region arithmetic, address-space limits, and overlapping regions. It does not execute scripts or grant physical-device access.

Example:

~~~json
{
  "schema": "pytyliki.processor-target.v1",
  "id": "experimental-vliw-32",
  "name": "Experimental VLIW-32",
  "vendor": "Independent Research",
  "family": "Custom VLIW",
  "architecture": "custom-vliw-32",
  "triple": "experimental-vliw-unknown-elf",
  "abi": "custom-eabi-v1",
  "word_bits": 32,
  "address_bits": 32,
  "byte_order": "little",
  "freestanding": true,
  "compiler_flags": [],
  "linker_flags": [],
  "linker_script": "",
  "memory_regions": [
    {
      "id": "flash",
      "name": "Program Flash",
      "kind": "flash",
      "origin": "0x00000000",
      "size_bytes": 524288,
      "section_patterns": [".text*", ".rodata*", ".init_array*", ".data*"]
    },
    {
      "id": "ram",
      "name": "Main SRAM",
      "kind": "ram",
      "origin": "0x20000000",
      "size_bytes": 131072,
      "reserved_bytes": 4096,
      "section_patterns": [".data*", ".bss*", ".noinit*", ".stack*"]
    }
  ],
  "provenance": {
    "kind": "user-authored",
    "revision": "prototype-1"
  }
}
~~~

A freestanding target must provide a project-relative linker script before a build can run. Do not treat example origins, capacities or ABI labels as real silicon data; the values must be replaced with the exact processor/board specification.

The section patterns are accounting rules for output sections in the linker map. A section such as `.data` may intentionally be counted in both Flash (load image) and SRAM (runtime placement) when the board's linker layout requires that. `reserved_bytes` can account for stack/heap reservations not otherwise represented by a mapped output section. Do not reserve the same bytes twice.

Memory accounting is considered configured only for regions that declare section patterns. Unmatched sections are shown separately; they are not silently charged to an arbitrary region. An unrecognized or absent linker map produces an unknown memory result, not a zero-usage claim. If some output sections are recognized but remain unmapped, the report is marked `partial` and the aggregate `all_regions_fit` value remains unknown.

## Project manifest

A minimal manifest resembles:

~~~json
{
  "schema": "pytyliki.embedded-project.v1",
  "version": 1,
  "id": "project-identity",
  "name": "Controller Firmware",
  "target_profile": "targets/experimental-vliw-32.json",
  "target_id": "experimental-vliw-32",
  "toolchain_id": "custom-cc",
  "sources": ["src/main.c", "src/board.c"],
  "include_dirs": ["include"],
  "defines": ["BOARD_REVISION=2"],
  "compile_flags": [],
  "link_flags": [],
  "language_standard": "c11",
  "linker_script": "linker/board.ld",
  "build_dir": "build",
  "output_name": "firmware.elf"
}
~~~

All source/include/linker paths are relative to the project root. Absolute paths, parent-directory traversal and symlink escapes are rejected. The compiler executable and its host-local installation path are not stored in the portable project manifest.

## Toolchain providers

### GCC-compatible provider

Use **Configure toolchain** to resolve an executable, run its version command and save a local provider profile. The adapter uses standard compile/link argument forms, passes the selected language mode (unless set to `none`), and requests a GNU linker map.

### Custom argv-template provider

Import a JSON profile with schema `pytyliki.toolchain-provider.v1`. Its commands are argument arrays, not shell strings. Supported placeholders include:

- `{source}`, `{object}`, `{objects}`, `{output}`;
- `{compile_flags}`, `{include_args}`, `{define_args}`, `{link_flags}`;
- `{target_args}` and `{target_triple}` for binding compiler/linker commands to the selected processor profile;
- `{linker_script}`, `{linker_script_args}`, `{map_args}`, `{map_file}`.

A list placeholder must occupy a complete argument so it expands to separate argv entries. Unknown placeholders are rejected. The `target_args` array can consume `{target_triple}` from the selected processor profile and is injected wherever `{target_args}` appears in compile/link templates (also included by the default command templates). Custom providers can change linker-script syntax and map-file arguments. The compiler command and linker command are selected by explicit executable paths; a blank linker reuses the compiler driver.

Example profile:

~~~json
{
  "schema": "pytyliki.toolchain-provider.v1",
  "id": "custom-cc",
  "name": "Experimental processor compiler",
  "driver": "argv-template",
  "compiler": "/absolute/path/to/custom-cc",
  "linker": "",
  "version_args": ["--version"],
  "target_args": ["--target", "{target_triple}"],
  "compile_args": [
    "{target_args}", "--compile", "{source}", "-o", "{object}",
    "{compile_flags}", "{include_args}", "{define_args}"
  ],
  "link_args": [
    "--link", "{target_args}", "{objects}", "{link_flags}",
    "{linker_script_args}", "{map_args}", "-o", "{output}"
  ],
  "linker_script_args": ["--script", "{linker_script}"],
  "map_args": ["--map", "{map_file}"],
  "language_standard_flag": "--std={standard}",
  "timeout_seconds": 180
}
~~~

The custom compiler's own argument semantics remain its responsibility. A successful process exit and output file are necessary, but not enough to certify that the compiler implements the target ISA or ABI correctly. Use compiler conformance tests, known-good object fixtures and hardware/simulator evidence for that claim.

## Build report and memory analysis

The build report identifies the project, target, selected language mode, toolchain and compiler version. It preserves each argv vector, phase status, elapsed time, bounded stdout/stderr, artifact size and SHA-256 digest.

For GCC-compatible providers, the adapter requests a GNU-style linker map. The current memory parser reads top-level GNU output-section rows, checks each section's VMA and optional `load address` (LMA) against the declared region, and applies the target's `section_patterns`. A section outside its declared region is reported as misplaced and makes that region fail its budget check. It reports:

- configured region capacity and origin;
- section bytes, reserved bytes, used bytes and remaining bytes;
- usage percentage and overflow state;
- section names accounted to each region;
- output sections that did not match any region.

The parser is deliberately explicit: a linker that emits another map dialect should use a custom provider adapter/conversion step rather than have its output guessed. Missing or unrecognized map data remains unknown.

## Current boundaries

This is the first functional Embedded C workflow, not the full end state:

- The editor is a lightweight source editor; it is not yet a complete LSP/IntelliSense IDE.
- The built-in configure dialog creates a GCC-compatible provider. Other command dialects are supported through imported argv-template provider JSON.
- The linker map analyzer currently supports GNU-style output-section rows; other map formats need dedicated parsers.
- The target descriptor is an extensible processor/memory profile. A separately versioned board descriptor with datasheet/errata provenance is a later step.
- ELF header/symbol/relocation browsing, HEX/S-record conversion, simulator integration, hardware debugger transports, physical programmers and device-side verification are not shipped by this W0/W1 change.
- A project build does not connect to a device, change clock/voltage state, write registers or program firmware.

## Quality contract

- Python standard library only; no mandatory pip runtime dependency is added.
- Build tools run with `shell=False`, a selected working directory, timeout, process cancellation and bounded captured output.
- Imported target/provider JSON is treated as untrusted data and validated before use.
- Project source, include and linker-script paths cannot escape the project root.
- Local toolchain executable paths are separated from the portable project manifest.
- Build failure, timeout, cancellation, missing artifact and missing memory map are distinct outcomes.
- A successful host-compiler smoke build is evidence for the local build pipeline only; it does not certify a cross compiler or physical target.
