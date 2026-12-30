# Native OPlague CLI and Reaper Web Runtime v1

**Contract:** `oplague.native-cli-web/v1`  
**Status:** architecture and acceptance contract only; implementation is not complete  
**Language authority:** Reaper Semantic Core and its versioned conformance corpus  
**Application owner:** OPlague  
**Runtime owner:** Reaper  
**Platform-effect owner:** reviewed native host adapter through DABI64 / System Runtime ABI  
**Compatibility:** OPL v1 inspection programs retain their existing semantics and safety boundaries

## 1. Required user-facing result

The intended production commands are native executable invocations:

```text
oplague web-check examples/web/hello.opl
oplague serve examples/web/hello.opl
```

The executable is `oplague` (or `oplague.exe` on Windows). Neither command may start Python, invoke `python -m`, source a shell script, spawn Bash/PowerShell, or delegate program parsing/execution to another application-language runtime.

A terminal may of course be used by a person to enter the command. That is not a runtime dependency. The command's argument parsing, source loading, diagnostics, validation, route execution and server lifecycle belong to the native executable and the Reaper runtime it embeds or links.

## 2. Keep OPL v1 intact

The existing OPL v1 language is a declarative, bounded, read-only device/package inspection DSL. Its implemented CLI surface is `check` and `run`; it does not currently define web declarations, `web-check`, `serve`, or `examples/web/hello.opl`.

Do not add a general-purpose scripting language to OPL v1 and do not change its read-only driver-inspection guarantees to obtain a web server. Web application configuration must be a separately versioned profile with explicit grammar, typed IR and capability rules. The profile may use the `.opl` extension, but it must carry an unambiguous version marker and must not be accepted by the OPL v1 parser by accident.

The illustrative profile shape is deliberately declarative:

- a named server profile;
- an explicit bind endpoint;
- a finite set of method/path routes;
- a fixed response status, content type and body or a separately specified static asset reference.

No arbitrary host-language callback, shell command, dynamic library, driver action, eval, or implicit filesystem/network authority is part of this profile.

## 3. Ownership and execution path

```text
OS argv / environment
        |
        v
native OPlague executable
        |
        +--> bounded source manager and diagnostics
        |
        v
Reaper frontend
lexer -> parser -> resolver -> type/effect checker
        |
        v
canonical verified Reaper IR
        |
        v
DABI64 lowering and owned execution frame
        |
        +--> pure web-profile validation (web-check)
        |
        +--> explicit NETWORK host grant (serve)
                       |
                       v
             native socket / HTTP adapter
                       |
                       v
               bounded response writer
```

### Reaper owns

- grammar and version negotiation for the web profile;
- name, method, path, response and route semantics;
- static validation, diagnostics and typed IR;
- effect inference and the requirement for a network capability;
- deterministic route selection and response-plan construction;
- program limits and the source-to-IR conformance contract.

### OPlague owns

- the native product executable and its command surface;
- mapping OS arguments to a versioned Reaper entry contract;
- startup/shutdown, structured diagnostics and exit codes;
- the web host adapter and its lifecycle;
- product-level limits and safe defaults.

### Native host adapter owns

- actual filesystem handles and socket handles;
- HTTP byte framing, partial reads/writes, timeouts and connection cleanup;
- enforcement of the capability grant at the host boundary;
- platform-specific socket implementation.

The adapter is not a second OPL/OPL-Web interpreter. It must not re-parse source or decide route semantics.

## 4. Command contracts

### `oplague web-check FILE`

1. Read one bounded, regular source file.
2. Parse and type-check the declared web profile with Reaper.
3. Validate route uniqueness, method/path syntax, response metadata, content lengths, asset references and declared effects.
4. Produce stable, source-mapped diagnostics.
5. Exit without opening a socket, resolving DNS, creating a listener or writing to the workspace.

A successful check means the profile is accepted by the selected compiler/runtime version. It does not mean that a port is available or that a remote client can reach it.

### `oplague serve FILE`

1. Perform the same validation as `web-check`.
2. Request the exact NETWORK capability from the native host. Denial is final; there is no fallback.
3. Bind only to the endpoint declared in the profile. Loopback is the default profile policy. Binding to a non-loopback interface requires an explicit profile-level declaration and a host policy that grants it.
4. Start the native listener and serve only the routes and assets admitted by the checked program.
5. Stop cleanly on the platform's normal termination signal; close every connection and listener and release the Reaper execution frame.

The command must not interpret a free-form string as a shell command, start a child process, or change host firewall/system configuration.

## 5. HTTP and resource-safety baseline

The first server profile is intentionally small and static. Its acceptance suite must cover:

- HTTP/1.1 request-line and header parsing with strict byte limits;
- GET and HEAD only unless another method is added by a separately versioned profile;
- exact deterministic route matching and explicit 404/405 behavior;
- rejection of malformed request lines, invalid header names, control bytes and ambiguous message framing;
- bounded header count/size, request-target length, response body size, open connections and total work;
- connect/read/write deadlines and zero-progress detection;
- correct partial-write handling and cleanup after peer disconnect;
- asset paths rooted in the declared workspace, with traversal, absolute paths and symlink escapes rejected;
- no directory listing, arbitrary file download or execution of asset contents;
- no wildcard/non-loopback bind without a matching explicit host capability;
- stable structured errors that do not leak absolute local paths.

The initial version should not add dynamic request-body handlers, templates with evaluation, arbitrary plugins, reverse proxying, outbound fetch, process spawning or live configuration mutation.

## 6. Reaper integration requirements

The existing Reaper repository contains useful foundations: a native C17 DABI64 value/runtime layer, a runtime-call program interpreter, a capability-gated System Runtime ABI catalogue and a bounded Reaper-authored compiler pipeline.

Those foundations are not yet an end-to-end OPlague language runtime. The current documented compiler release candidate does not support general functions/calls, imports/exports, collections or native text emission. The DABI64 program interpreter can represent strings, runtime calls and branches, but the canonical Reaper IR lowerer is still limited to a scalar integer slice. The System Runtime catalogue declares network operations, but declarations alone do not create source-level bindings or a real platform socket provider.

The native CLI cannot be described as Reaper-executed until all of the following are connected:

1. Reaper source grammar and semantic rules for the web profile.
2. Typed lowering from that source into the canonical verified IR.
3. Reaper IR lowering for text, route tables, calls, branches and explicit host effects.
4. DABI64 runtime-call bindings for the exact filesystem/network operations used by the profile.
5. A platform host adapter that enforces NETWORK and any filesystem capability on every operation.
6. Differential and native end-to-end tests for diagnostics, route behavior, byte framing, limits and cleanup.
7. A reproducible native bootstrap/build path that does not require Python to launch or execute the target program.

Do not replace a missing Reaper stage with an invisible Rust/Python parser and then label the result Reaper-native. Any bootstrap parser used temporarily must be an explicit migration tool, not the production execution path.

## 7. Acceptance gates

The feature is complete only when a clean checkout can build and run the native executable without Python or shell scripts on the production path, and the following tests pass:

- `web-check` valid/invalid golden corpus with stable diagnostic codes and source spans;
- Reaper frontend/IR/DABI64 conformance for every accepted profile construct;
- route ambiguity, duplicate method/path, invalid endpoint and unsupported-feature rejection;
- loopback start/stop integration test using a real local socket;
- HTTP malformed-input, slow-client, disconnect, partial-write and resource-exhaustion tests;
- path traversal, absolute path, symlink and workspace-escape tests for static assets;
- capability-denial test proving no socket is opened without NETWORK;
- deterministic output and clean runtime teardown on success and every error path;
- clean offline/native build and an executable smoke test on each supported OS.

Until these gates pass, keep the commands and feature marked **planned / not implemented**. Do not advertise the illustrative profile as runnable.

## 8. Migration rule

The existing Python OPL v1 implementation remains a compatibility oracle and migration input only. It must not be silently deleted before native parity exists. Once native OPL v1 and the separately versioned web profile pass their own conformance suites, switch release packages and documentation to the native executable, then remove the old production entry point in a separately reviewed change.

This document defines ownership and proof requirements. It does not certify that the native CLI, web parser, server or Reaper source bindings already exist.
