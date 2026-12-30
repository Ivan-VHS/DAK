# OPL — OPlague Language Design

**Status:** design baseline for OPL v1  
**Date:** 2026-12-02  
**Scope:** declarative inspection programs for Windows driver artifacts, PE/DLL images and local configuration files.

## Intent

OPL (OPlague Language) is a small, domain-specific language for expressing repeatable, auditable inspection workflows. It replaces ad-hoc command sequences with a versioned source format, explicit artifact declarations, typed evidence fields and executable requirements.

The language is not a general-purpose scripting language. Its value is domain precision: a program says which local artifacts to inspect, which evidence to collect, which conditions must hold, and which report to produce.

## Goals

- A real language pipeline: source text → tokens → AST → semantic validation → typed OPL IR → bounded runtime.
- A readable source format with the .opl extension and an explicit language version.
- First-class artifact kinds: INF, UDRV, PE, SYS driver, DLL and configuration files.
- Typed artifact fields, alias resolution, boolean requirements and useful source-positioned diagnostics.
- Reuse existing OPlague inspectors instead of cloning PE, INF, UDRV and Authenticode logic.
- A deterministic JSON evidence report with explicit unknowns and read-only provenance.
- Python 3.10+ host compatibility without new runtime dependencies, preserving the current workbench and CLI.

## Non-goals and anti-goals

- No driver installation, removal, start/stop, service control or device reconfiguration.
- No registry, firmware, hardware-register or inspected-file mutation.
- No execution, loading, mapping or dynamic linking of inspected SYS/DLL/EXE payloads.
- No arbitrary Python, shell, PowerShell, native-code, eval or exec escape hatch.
- No automatic driver safety or compatibility verdict from a hash, architecture match, heuristic or signature status.
- No replacement of the existing OPlague GUI or current public inspection APIs in v1.

## Approaches

| Approach | Strength | Cost / risk |
|---|---|---|
| Python-hosted DSL that delegates source evaluation to Python objects | Fastest prototype | The language becomes an unstable Python wrapper; semantics and security depend on host implementation details |
| Fully native Rust compiler/runtime immediately | Strong native boundary | Duplicates mature Python inspectors and expands the first delivery into a cross-language migration |
| Independent OPL front-end and typed IR, bounded host runtime over existing inspectors | Preserves semantics, ships a true language boundary, allows a later native backend | Requires an explicit IR and adapter contracts before migration |

**Selected:** the third approach. OPL owns its grammar, AST, static checks and typed IR. The v1 runtime is a narrow, explicit Python host adapter to existing read-only inspectors. The IR is deliberately independent from Python implementation objects so a future Rust/Pytyliki backend can consume the same contract.

## Language v1

A source file begins with oplague 1;. Optional workspace and policy blocks set bounded execution settings. inspect declares an artifact and binds it to an alias. require asserts a typed expression. report json; selects the output contract.

Example:

    oplague 1;

    workspace "display-audit" {
        root ".";
        max_files 32;
        max_file_bytes 536870912;
    }

    policy "review" {
        mode read_only;
        allowed_architectures ["x86_64", "arm64"];
        require_signature false;
    }

    inspect dll "bin/helper.dll" as helper;
    inspect driver "drivers/display.sys" as display;
    inspect inf "drivers/display.inf" as install_metadata;
    inspect udrv "packages/display.udrv" as package;
    inspect config "profiles/workstation.json" as profile;

    require helper.is_dll == true;
    require display.driver_candidate == true;
    require package.files_verified > 0;
    require profile.format == "json";
    report json;

The initial grammar supports string and integer literals, booleans, arrays, field references, parentheses, not, and, or, equality/order comparisons and in. The only call-like syntax is the closed config accessor set alias.string("key"), alias.integer("key") and alias.boolean("key"); there are no arbitrary function calls, loops, imports, user-defined functions, interpolation or arbitrary property traversal.

## Execution model

1. The CLI reads a bounded UTF-8 .opl source file.
2. The lexer emits source-positioned tokens.
3. The parser builds immutable AST nodes and rejects malformed declarations.
4. The compiler resolves aliases, validates artifact-specific fields and enforces expression types.
5. Lowering produces a versioned, immutable typed IR.
6. The runtime resolves every artifact path beneath the declared workspace root, rejects absolute paths, traversal, symlinks and non-regular files, and enforces per-file, count and aggregate bounds.
7. Existing read-only inspectors produce evidence records. No artifact bytes are passed to an execution or dynamic-loading API.
8. require expressions evaluate over the collected evidence. A failed requirement fails the program with a source diagnostic.
9. A deterministic report is written to stdout; a report file is written only when the CLI receives an explicit output path.

## Types and field ownership

OPL v1 has bool, int, string, string[] and null values. Comparisons are type-checked. Artifact aliases expose only fields defined for their declared inspection kind. Common evidence fields are path, kind, size_bytes and sha256.

- inf: provider, class, class GUID, driver version, catalog file, hardware IDs and declared architectures.
- udrv: package ID, version, verified file count, total payload bytes, container kind and manifest digest.
- pe, driver, dll: machine/architecture, subsystem, PE format, section count, image flags, driver-candidate evidence and warnings.
- config: format, flattened dotted key paths, section count and value count. Typed scalar accessors read JSON scalar values without exporting them to reports; INI values remain strings except strict integer/boolean conversion through their matching accessor.

The compiler rejects unknown aliases, unknown fields, duplicate aliases, unsupported artifact kinds and non-boolean require expressions.

## Safety and resource contract

- Source: 1 MiB maximum; at most 100,000 tokens, 1,024 statements and 128 nested expression levels.
- Runtime: at most 128 inspected files; each file at most 512 MiB; total inspected bytes at most 2 GiB.
- Configuration files: JSON and INI only in v1, at most 1 MiB. JSON duplicate keys are rejected. INI interpolation is disabled.
- UDRV retains the inspector's own v1 resource contract and integrity checks.
- PE/DLL/SYS analysis reads static PE metadata only. Certificate-table presence is not a signature verdict.
- require_signature true requests the existing Windows Authenticode evidence adapter for selected PE images; it fails closed on unsupported platforms. A Windows Valid status is reported as signature evidence, not a safety certification.
- Report output contains workspace-relative artifact paths, not absolute local paths.
- Runtime operations are limited to the capability set compiled into OPL. There is no dynamic host function resolution.

## Compatibility

OPL is additive. Existing OPlague entry points, report schemas, inspectors and transaction semantics remain unchanged. .udrv, .rpr, existing JSON contracts and the Rust/Pytyliki diagnostics ABI are not renamed or repurposed.

## Acceptance criteria for v1

- A .opl source can be lexed, parsed, type-checked and lowered to a typed IR.
- check validates source without touching referenced artifacts.
- run executes at least one end-to-end workflow over synthetic JSON/INI and existing INF/UDRV/PE inspectors.
- Invalid syntax, types, aliases, fields, paths, symlinks, resource bounds and failed requirements produce deterministic diagnostics.
- Tests prove that no inspected binary is loaded or executed and that no device/system mutation is performed.
- Existing OPlague tests and contracts remain compatible.
