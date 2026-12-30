# Reaper Host API v1

**Status:** implemented in the Python reference runtime and Reaper tree-walk/VM builtin dispatch. Native C17 AOT parity is not implemented.

The Host API is the versioned boundary between a `.rpr` program and its machine. Illidia and other applications should use these Reaper builtins instead of maintaining separate Python application logic. Platform-specific behavior stays behind the host implementation; application policy stays in Reaper source.

## Design rules

- Pure collection/JSON operations are bounded by the interpreter's item and text limits.
- Host inspection is read-only and does not invoke external commands.
- File paths reject symbolic-link components for managed operations. File reads are bounded; writes use same-directory temporary files, `fsync` and atomic replace.
- Recursive deletion requires a separate explicit permission and an explicit allowed root.
- Child process creation requires a separate explicit permission, a literal argument vector, no shell, a bounded environment map and a validated process handle.
- These APIs are host capabilities, not a security sandbox. The user running a program is responsible for choosing trusted source and giving only the capabilities it needs.

## Core API

| Group | Reaper builtins |
|---|---|
| JSON | `json_parse(text)`, `json_encode(value)` |
| Maps | `map_new()`, `map_set(map,key,value)`, `map_get(map,key,fallback?)`, `map_has(map,key)`, `map_keys(map)` |
| Arguments/environment | `program_args()`, `env_get(name,fallback?)` |
| Host inventory | `host_info()`, `find_program(name)`, `utc_now()` |
| Paths | `path_info(path)`, `path_list(path)`, `path_read(path,max_bytes?)`, `path_mkdir(path)` |
| Binary input/hash | `file_read_bytes(path,offset?,count?)`, `sha256_file(path)`, `sha256_text(text)` |
| Atomic output | `path_write_atomic(path,text)` |
| Scoped cleanup | `path_remove_tree(target,allowed_root)` |
| Processes | `process_spawn(argv,cwd?,environment?)`, `process_poll(handle)`, `process_wait(handle,timeout_ms?)` |

`map_set` returns a new Map; assign its result with `change` when the variable is mutable. Maps use string keys and remain JSON-serializable when all nested values are JSON-compatible.

## Capability flags

Default execution does not allow child process creation or recursive directory deletion.

~~~sh
python -m reaper program.rpr
python -m reaper --allow-process program.rpr
python -m reaper --allow-destructive-fs program.rpr
python -m reaper --allow-process --allow-destructive-fs program.rpr
~~~

Pass arguments to the program with repeatable `--program-arg`:

~~~sh
python -m reaper --program-arg report.json examples/host_api_v1.rpr
~~~

In Reaper, inspect them with `program_args()`.

A process launch is performed only by `process_spawn` and only when `--allow-process` is present. It receives a list of strings (never a shell command string). The returned Map includes a PID and opaque handle. Pass the handle to `process_poll` or `process_wait`. Environment overrides affect only the child process.

Recursive deletion is performed only by `path_remove_tree` and only when `--allow-destructive-fs` is present. The target must be a strict descendant of the separately supplied allowed root. The operation refuses symlink paths and refuses to remove the root itself.

## Example

~~~sh
python -m reaper --check examples/host_api_v1.rpr
python -m reaper examples/host_api_v1.rpr
python -m reaper --program-arg host-report.json examples/host_api_v1.rpr
~~~

## Runtime and compilation maturity

Host API v1 is currently implemented by the reference runtime in `reaper/runtime.py`. The bytecode VM dispatches the same builtins through the shared interpreter host. The C17 AOT backend remains a scalar subset and must reject programs using JSON, maps, filesystem, process or host inventory builtins. Do not silently emulate those operations through the build compiler.

The next native milestone is a typed host-call IR, versioned C ABI dispatch table, per-call effect checking and differential treewalk/VM/native conformance tests. Until that work lands, the Python implementation remains the reference host adapter, not an application-layer dependency that Reaper programs should import.
