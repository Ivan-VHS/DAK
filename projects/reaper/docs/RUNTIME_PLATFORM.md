# Reaper reference runtime and Host API

| Contract | Current limit/behavior |
|---|---|
| Source | UTF-8 .rpr; max 2 MB per module |
| Import depth | ≤64; cycles rejected |
| Heap accounting | default 64 MiB estimate |
| Open resources | default ≤64 handles |
| Execution | step and call-depth quotas |
| Collections / text | item and UTF-8 text limits |
| Host API | v1 JSON, maps, environment, file/path, hash, host inventory and process builtins |
| Process execution | opt-in only: `--allow-process`; argv vector, no shell |
| Recursive deletion | opt-in only: `--allow-destructive-fs`; explicit allowed root |
| Modules | exports only; relative canonical paths |

The Host API v1 contract is documented in [HOST_API_V1.md](HOST_API_V1.md). It is implemented in the reference runtime and shared by the tree-walk and bytecode VM. Host access is capability-gated where an operation can start a process or recursively delete files. These capabilities are not a security sandbox; only run trusted source and grant the minimum permissions required.

Heap byte counts are host-runtime estimates, not a process-RSS cap or security sandbox. Python remains the host adapter for the current reference runtime. The application-facing language is Reaper; the native C17 AOT backend is still a limited scalar subset and does not implement Host API v1.
