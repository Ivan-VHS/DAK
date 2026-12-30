# OPL Language v1

**OPL (OPlague Language)** is the declarative inspection language of OPlague. Source extension: .opl. Current language version: 1.

## Program shape

    oplague 1;

    workspace "system-audit" {
        root ".";
        max_files 64;
        max_file_bytes 536870912;
    }

    policy "read-only-review" {
        mode read_only;
        allowed_architectures ["x86_64", "arm64"];
        require_signature false;
    }

    inspect dll "bin/helper.dll" as helper;
    inspect driver "drivers/net.sys" as network_driver;
    inspect inf "drivers/net.inf" as install_metadata;
    inspect udrv "packages/net.udrv" as package;
    inspect config "profiles/network.json" as profile;

    require helper.is_dll == true;
    require package.files_verified > 0;
    report json;

## Declarations

- workspace "name" { ... }: optional. root is resolved relative to the .opl file. Defaults: current program directory, 128 files and 512 MiB per file.
- policy "name" { ... }: optional. mode read_only is the only supported mode. allowed_architectures is an optional string array. require_signature defaults to false.
- inspect <kind> "relative/path" as <alias>;: kinds are inf, udrv, pe, driver, dll and config. Aliases are unique identifiers.
- require <boolean-expression> ["message"];: evaluates only after all inspections have produced evidence. False fails the program.
- report json;: optional, at most once; JSON is the only v1 report format.

## Types and expressions

Values: boolean, signed 64-bit integer, string and string array. Null is reserved for unavailable evidence and is not a source literal.

Operators, from lower to higher precedence:

1. or
2. and
3. not
4. ==, !=, <, <=, >, >=, in
5. parentheses and literals (including negative integers)/field access/arrays/typed config accessors

Comparisons require compatible types. require must have boolean type. Artifact field access is one level only: alias.field. Config artifacts additionally expose exactly three typed scalar accessors: alias.string("dotted.key"), alias.integer("dotted.key") and alias.boolean("dotted.key"). They read one scalar value, fail when the key is missing or has the wrong type, and never expose arbitrary object traversal or dynamic method calls. JSON values retain native types. INI values remain strings except that integer accepts a strict decimal integer and boolean accepts only true or false. Config scalar values are used for checks but are never copied into reports.

## Artifact fields

Common to every inspection: path, kind, size_bytes, sha256.

- inf: provider, class, class_guid, driver_version, catalog_file, hardware_ids, architectures.
- udrv: package_id, version, files_verified, total_bytes, container, manifest_sha256.
- pe, driver, dll: machine, architecture, subsystem, pe_format, section_count, is_dll, is_executable_image, driver_candidate, warnings, import_libraries, imports and exports. These symbol names are read from PE metadata; no DLL is loaded.
- config: format, flattened dotted key paths, section_count, value_count.

machine, architecture and compatibility evidence are observations, not driver support guarantees. driver_candidate is a static heuristic, not a verdict.

## Safety and limits

OPL cannot install, load, unload, start, stop, execute, patch or mutate a driver or DLL. It does not write the registry, services, firmware, devices or hardware registers. A DLL is a PE artifact that is statically inspected, never a module loaded into the process.

The runtime resolves input paths within the declared workspace and rejects absolute paths, traversal, symbolic links and non-regular files. It enforces source, file-count, per-file and aggregate byte limits. Configuration input is limited to JSON and INI and 1 MiB. JSON duplicate keys are rejected; INI interpolation is disabled.

### Normative v1 resource ceilings

The workspace declaration may lower its file-count and per-file limits, but it cannot raise the runtime ceilings below.

| Boundary | v1 limit | Enforcement |
|---|---:|---|
| OPL source | 1 MiB | Source reader and lexer |
| Tokens per source | 100,000 | Lexer |
| One token | 65,536 characters | Lexer |
| Statements | 1,024 | Parser |
| Expression nesting | 128 levels | Parser |
| Inspect instructions | 1–128; default 128 | Workspace declaration and runtime |
| One regular artifact | 1–512 MiB; default 512 MiB | Workspace declaration and runtime |
| Aggregate regular-file bytes per program | 2 GiB | Runtime, including declared UDRV member bytes |
| JSON/INI configuration | 1 MiB | Config adapter |
| INF metadata input | 2 MiB | INF adapter |

The separate INF/ZIP package-inspection adapter has its own ceilings: 512 MiB per package, 10,000 archive entries, 2 GiB total expanded size, a 2 MiB INF member and a maximum per-entry compression ratio of 200:1. These are adapter limits, not additional workspace permissions.

The runtime checks the running aggregate after each regular-file size and after adding the declared UDRV member total. For a UDRV archive file, the container bytes and declared member bytes may both contribute conservatively to the same budget. A workspace setting is a narrowing control, never an override for a hard parser or adapter cap.

The report is emitted to stdout. A report file is created only when the CLI is given an explicit --output argument. This option writes the report only; it does not authorize mutations to inspected artifacts.

require_signature true uses the Windows Authenticode inspection adapter for PE images. It fails closed on unsupported platforms and reports only Windows signature evidence. A valid signature does not establish that the file is safe, compatible or appropriate for a device.

## CLI

    python -m oplague.lang check audit.opl
    python -m oplague.lang run audit.opl
    python -m oplague.lang run audit.opl --output audit-report.json

check parses, type-checks and lowers source without opening referenced artifacts. run performs the read-only inspections and evaluates requirements.

## Diagnostics

Diagnostics use stable OPL-Exxx codes, a message and source line/column when the error originates in the program. Runtime artifact failures retain the artifact alias and a stable failure category; raw absolute paths are not included in report output.
