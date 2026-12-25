# Duck OS native system adapter v1

This backend exposes a real, bounded POSIX implementation behind the DAK Reaper system ABI. It is hosted user-space code: it does not run in ring 0, does not boot Duck, and is not a hardware driver.

## Implemented program IDs

| ID | Operation | Required rights |
|---|---|---|
| `sysinfo-snapshot` | Current/parent PID and monotonic/realtime clock snapshot | `DAK_SYSTEM_CAP_PROCESS_INSPECT`, `DAK_SYSTEM_CAP_CLOCK` |
| `clock-jitter` | 2–1024 monotonic clock samples and min/max/average delta | `DAK_SYSTEM_CAP_CLOCK` |
| `file-magic-db` | Read at most 16 bytes from a regular sandbox file; identify common binary signatures | `DAK_SYSTEM_CAP_FS_HANDLE`, `DAK_SYSTEM_CAP_FS_READ` |
| `atomic-write` | Atomically create one new file, max 4096 bytes; never replace an existing file | `DAK_SYSTEM_CAP_FS_WRITE` and per-call trusted create-only approval |

The allowlist is deliberately closed. The other 559 catalogue programs return `DAK_SYSTEM_UNKNOWN_OPERATION`; there is no generic command or syscall escape hatch.

## Integration API

Include `dak/native/system_adapter.h` and link `dak_native_system_adapter`.

1. The trusted DAK service broker obtains a principal from the live kernel task object. Never accept task ID/generation values supplied by an application.
2. The broker configures a sandbox directory, exact capability mask, optional effect-approval bits and a write ceiling.
3. The broker calls `dak_native_system_adapter_init`.
4. It forwards only the already-admitted Reaper program ID and bounded request payload to `dak_native_system_program_execute`. For mutating plans, it maps the plan's one-call approval into `request_approved_effects`; read-only plans pass zero.
5. It serializes access to the adapter instance and destroys it during service shutdown.

The API re-checks the adapter owner/principal match for every call. The process and clock operations flow through `dak_system_invoke`, so the existing Reaper ABI applies capability checks and host-output limits. Filesystem operations use a directory file descriptor, independently check the granted filesystem rights and apply the sandbox constraints below.

## Filesystem security

- Only one-component relative names are accepted. Absolute paths, slashes, backslashes, dot names, colon and control characters are rejected.
- The sandbox root is opened once as a directory with `O_NOFOLLOW`.
- Reads use `openat`, `O_NOFOLLOW`, non-blocking mode and an explicit regular-file check.
- Atomic creation uses a randomised temporary name opened with `O_CREAT | O_EXCL | O_NOFOLLOW`, writes a bounded payload, `fsync`, then publishes via `linkat` (no clobber). The temporary name is removed and the directory is synchronised.
- Existing files, symbolic links and unsupported program IDs are never followed or overwritten.

## Build and test

From the repository root:

```sh
cmake -S native/system_adapters -B build/native-system-adapters -DCMAKE_BUILD_TYPE=Release
cmake --build build/native-system-adapters --parallel 2
ctest --test-dir build/native-system-adapters --output-on-failure
python tools/validate_system_programs_563.py
```

The root CMake build also adds this target, linking the repository's existing `dak_reaper_system_abi`.

## Execution status

The C implementation and tests cover four actual host operations. This is a first native-adapter slice, not the completed 563-program implementation. Full end-to-end Duck execution still needs the privileged system service to instantiate this API with live task identity, the Reaper runtime to route admitted plans to that service, and freestanding Duck kernel/syscall/driver providers for operations that are not host POSIX operations.
