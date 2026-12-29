# Pytyliki engineering governance v1

## Source of truth

| Concern | Owner |
|---|---|
| Product scope, safety and entry commands | root `README.md` |
| Native language, targets and test registration | root `CMakeLists.txt` |
| C11 public API and ABI layout | exported headers in `src/` and ABI tests |
| Python tooling configuration | root `pyproject.toml` |
| Architecture and module ownership | `docs/ARCHITECTURE.md`, architecture registries and [ADRs](adr/README.md) |
| Mathematical contracts | [math index](../math/README.md) and linked technical specifications |
| CI verification | `.github/workflows/` |

Do not copy toolchain or dependency versions into independent guides. Update the owning build/contract file first and then the documentation and CI consumer.

## Local verification

The canonical native checks are:

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

CMake owns native targets and CTest registration. The CI workflow adds Windows, Linux and sanitizer builds plus source/contract validators. A local host may not have the same optional platform SDKs; report skipped targets explicitly.

## Module boundaries

- Core safety and bounded data types do not depend on CLI or Win32 GUI.
- Platform acquisition is a narrow, read-only adapter.
- Metric and graph evaluation consume validated caller-supplied records and do not poll hardware.
- CLI/GUI are clients of public native interfaces.
- Reaper owns higher-level policy; Pytyliki owns native mechanisms.
- External consumers use explicit versioned ABI/JSON and caller-owned buffers.

## Mathematical traceability

Use selective `@math-ref MATH-PYTYLIKI-<DOMAIN>-<NNN>` references for graph, arithmetic, memory, DSP and benchmark algorithms. The record states assumptions, domain, units, precision, overflow/resource limits, C11 owner and reference tests. UI glue, string formatting and ordinary accessors do not need theorem IDs.

Property-style C tests should use deterministic seeds and bounded input domains for invariants such as overflow rejection, deterministic ordering, repeatability and scalar/optimized agreement. They provide finite implementation evidence, not universal proof or hardware qualification.

## File hygiene and documentation

UTF-8/LF/final newlines are the repository default. `.gitattributes` classifies source, text formats and binaries; `.gitignore` excludes build outputs and local caches. Do not commit binaries, generated benchmark output, logs, credentials or temporary backups.

Code examples in docs must use the actual CMake/CLI/CTest interfaces and be checked before being described as verified. Mermaid diagrams remain text sources and must agree with the architecture and dependency graph.

## Dependencies, security and release

Dependabot proposes GitHub Actions and Python updates; review proposals against compatibility and reproducibility. The secret-history scan runs on PRs, mainline pushes and weekly. Keep public C ABI versioning and ownership explicit. Conventional Commits are expected. Changelog entries describe shipped, verified changes; SemVer is applied to published package/release versions rather than every commit.

## Merge policy

Existing required workflows, human approval, current-head checks and branch rules remain authoritative. Auto-merge is only a delayed request after all required current-head checks and approval succeed. A JSON ruleset template in the repository does not itself change remote GitHub protection settings.
