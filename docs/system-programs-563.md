# Duck OS — Reaper System Programs 563

The v2 catalogue records all **563 stable Reaper entrypoints**. Four entries currently have POSIX-hosted native adapters; the other 559 remain policy-only and fail closed at the native broker boundary.

## Native adapter coverage

| Reaper program ID | Native operation |
|---|---|
| `sysinfo-snapshot` | Process ID/parent ID and monotonic/realtime clock snapshot |
| `clock-jitter` | Bounded monotonic-clock interval sampling |
| `file-magic-db` | Read up to 16 bytes in the sandbox and identify ELF, PE, PNG, GIF, PDF, ZIP or GZIP signatures |
| `atomic-write` | Create-only atomic file publication beneath the sandbox root; no replacement |

The historical v1 catalogue is retained. The current execution/maturity contract is `catalogs/system-programs-563.v2.json`.

## Native API

- `native/system_adapters/include/dak/native/system_adapter.h`
- `native/system_adapters/src/system_adapter_posix.c`
- `native/system_adapters/tests/test_native_system_adapter.c`

The host adapter plugs into Reaper's existing `DakSystemHost` ABI. Its owning service initializes a sandbox directory, grants a bounded capability mask, supplies a kernel-owned principal and serializes calls to one adapter instance. Caller identity must come from the live kernel task object; never forward a user-supplied PID or task ID.

## Safety boundary

- Relative paths are walked beneath the opened sandbox root. Parent components use `O_NOFOLLOW | O_DIRECTORY`; final file opens use `O_NOFOLLOW`.
- Reads are bounded by the Reaper ABI buffer limit and program-specific output structures.
- File publication uses a temporary file, `fsync`, and `linkat` no-clobber publication. Existing files are not overwritten.
- `atomic-write` requires the trusted `DAK_NATIVE_SYSTEM_APPROVE_CREATE_ONLY_FILE` policy bit and `DAK_SYSTEM_CAP_FS_WRITE`.
- Unknown catalogue IDs and unsupported platform operations fail closed.
- This is hosted user-space code, not a freestanding Duck kernel driver. It does not implement process spawning, arbitrary command execution, firmware writes, device control, mount operations, network changes or power transitions.

## Build and tests

```sh
cmake -S native/system_adapters -B build/native-system-adapters -DCMAKE_BUILD_TYPE=Release
cmake --build build/native-system-adapters --parallel
ctest --test-dir build/native-system-adapters --output-on-failure
python tools/validate_system_programs_563.py
```

The root `CMakeLists.txt` includes the adapter target so trusted DAK native services can link it.
