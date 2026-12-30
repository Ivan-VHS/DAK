# Reaper Native Host API v1

**Implementation language:** C17  
**Library:** `reaper_host`  
**ABI version:** `1`  
**Status:** native C implementation connected to `reaper-c`; source-language call lowering is a separate compiler milestone.

## Why this layer exists

The Reaper system boundary belongs in the native runtime, not in application-specific scripts. Illidia and other Reaper applications need common machine services without reimplementing PE/ELF parsing, hashing, file operations, or process control in every project.

The Host API is a platform adapter. It does not own application policy, game compatibility decisions, UI state, or the GameWeave graph. Those remain in Reaper application modules.

## Build and verify

~~~sh
cmake -S projects/reaper -B build/reaper -DREAPER_BUILD_TESTS=ON
cmake --build build/reaper --config Release --target reaper-c reaper-host-tests
ctest --test-dir build/reaper --build-config Release --output-on-failure -R native-host-api-v1
~~~

The native host workflow builds the same target on Linux, Windows and macOS.

## C ABI

The public declarations are in `include/reaper/host.h`.

| Group | C functions | Contract |
|---|---|---|
| Version/status | `reaper_host_api_version`, `reaper_host_status_name` | Stable v1 identity and status names |
| Paths | `reaper_host_path_info` | File, directory, symlink, executable and size metadata |
| Binary reads | `reaper_host_read_bytes` | Explicit offset, caller-owned output buffer, 16 MiB per-call ceiling |
| Atomic output | `reaper_host_write_atomic` | Same-directory temporary file, flush, replace |
| Hashing | `reaper_host_sha256_bytes`, `reaper_host_sha256_file` | Dependency-free SHA-256 |
| Executable formats | `reaper_host_inspect_executable` | PE32/PE32+ and ELF32/ELF64 headers; machine and architecture |
| Runtime lookup | `reaper_host_find_program` | Bare program name resolved from PATH/PATHEXT |
| Processes | `reaper_host_process_spawn`, `reaper_host_process_poll`, `reaper_host_process_wait`, `reaper_host_process_close` | Literal argv, no shell, explicit working directory |

### Process boundary

Process creation is a privileged host capability. The embedding runtime must not expose it to an untrusted program until the user or caller has granted the process effect.

The process API accepts a vector of NUL-terminated UTF-8 arguments; it does not accept a shell command. The current v1 process contract inherits the parent environment and does not yet expose environment overrides, redirected stdio, job objects, or process-tree termination. Closing a handle releases the host handle; it does not imply killing the child.

### File boundary

Binary reads require a regular file, reject a final symbolic-link/reparse-point input, and are bounded. Atomic writes stage the data in the destination directory and replace the destination only after a successful flush. This API is not a security sandbox; a caller must still apply an application-owned root policy and appropriate OS permissions.

### Executable inspection

The inspector reads file headers only. It reports the file format, machine identifier, architecture, size, executable bit and SHA-256. It does not load the binary, resolve imports, inspect anti-cheat, validate graphics, or claim that a game will run.

## Native CLI

`reaper-c` exposes the native operations for direct diagnostics:

~~~sh
reaper-c --host-api-version
reaper-c --path-info ./program.exe
reaper-c --sha256 ./program.exe
reaper-c --inspect-executable ./program.exe
reaper-c --find-program wine
~~~

The CLI and the public C ABI use the same implementation.

## Reaper source integration status

The C Host API is implemented and linked into the native executable. It is not yet callable from arbitrary `.rpr` source: the current native parser/lowerer still accepts only a limited expression subset. The next compiler milestone is a typed host-call IR with explicit effects and ABI-version checking, followed by source-language conformance tests.

Do not add Python wrappers around this API or silently fall back to a foreign-language application runtime. Keep the platform operations in C17, and expose them to Reaper source only through a checked native call contract.
