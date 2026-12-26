# DAK System Lens

DAK System Lens is a read-only repository integrity auditor. It connects four
sources of project truth into one repeatable check:

1. **Project Atlas** validates the versioned system map, unique module IDs and
   every repository-relative source reference.
2. **Source federation** reuses the canonical federation validator and checks
   that each pinned source tree exists at its declared path.
3. **Native build contract** verifies the root CMake project's explicit C11
   baseline and native library targets.
4. **Project navigation** checks that the audit and repository map are present
   and discoverable from the root README.

## Run

```sh
python tools/dak_system_lens.py
python tools/dak_system_lens.py --strict
python tools/dak_system_lens.py --format json
python tools/dak_system_lens.py --format markdown
```

JSON output is suitable for CI annotations and later Mora system-overview
integration. Markdown output is suitable for review notes and release evidence.

## Safety and scope

- Read-only: the audit does not create, delete or rewrite repository files.
- No network access, subprocesses, builds, source synchronization or code
  execution.
- Manifest paths are checked for traversal and symlink escapes.
- Federation policy remains authoritative; System Lens never changes upstream
  pins or enables automatic builds.
- A clean repository audit does not prove a successful boot, hardware support,
  kernel runtime integration or release readiness.

## Exit codes

| Code | Meaning |
|---|---|
| `0` | No failures. Warnings are allowed unless strict mode is enabled. |
| `1` | One or more integrity checks failed. |
| `2` | Strict mode found warnings. |

The tool uses only the Python standard library.
