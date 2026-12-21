# DAK repository engineering governance v1

## Source of truth

- Product scope and supported user workflows: root `README.md`.
- Current implementation maturity: `docs/IMPLEMENTATION_STATUS.md` and source-backed capability evidence.
- Architecture and ownership: `docs/ARCHITECTURE.md`, `.architecture/` and [ADR index](adr/README.md).
- Mathematical kernel contracts: [math index](../math/README.md) and the canonical kernel/boot specifications linked there.
- CMake targets and native build behavior: root `CMakeLists.txt`.
- Node commands: root `package.json`.
- Python package metadata: root `pyproject.toml`.
- CI execution: `.github/workflows/`; this document does not redefine commands or claim checks not present in those workflows.

When a command changes, update its owning build configuration first, then the README/CONTRIBUTING examples and CI in the same PR. Do not maintain a second list of version values.

## Local verification

Use the project entry points documented in [CONTRIBUTING.md](../CONTRIBUTING.md). The authoritative command definitions are the existing CMake, npm and Python project files. The repository quality workflow checks changed-file formatting/lint policy; the domain workflows remain authoritative for actual boot, kernel, native and application behavior.

## File policy

UTF-8, LF and final newlines are the default. Binary media and generated build outputs are classified by `.gitattributes` and excluded through `.gitignore`. Do not add generated images, ISO files, dumps, logs, local credentials, machine-specific paths or temporary backups to source control.

## Mathematical traceability

Use `@math-ref MATH-DAK-<DOMAIN>-<NNN>` selectively for non-trivial arithmetic, resource accounting, scheduling, graph and safety algorithms. Each reference must resolve to a specification with preconditions, postconditions, units/precision, implementation owner and regression fixtures. Mathematical documentation is not proof of implementation, and finite tests are not universal proofs.

## Dependency and naming policy

- Follow the ownership boundary in [ADR-0001](adr/0001-source-of-truth-and-module-boundaries.md).
- Prefer explicit versioned interfaces to shared internal headers, global mutable state or cross-repository source imports.
- Preserve Infernal Style's semantic intent without renaming established public symbols solely for decoration.
- Any dependency removal must be supported by import/build graph evidence and a clean native/host verification run.

## Pull requests and release evidence

Use the repository Issue and Pull Request templates. A PR must state affected owners, compatibility, resource/security effects, exact commands run, results and unverified limits. Conventional Commit messages are expected. Changelog entries describe shipped, verifiable behavior, not plans.

## Automation

`repository-quality.yml` is incremental and checks changed files. `secret-scan.yml` scans full Git history on PRs, mainline pushes and a weekly schedule. Existing completeness, native, boot, security and federation workflows remain responsible for domain-specific assurance. No workflow or configuration file overrides repository rulesets, required approvals or human review.
