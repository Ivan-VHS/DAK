# OPlague engineering governance v1

## Source of truth

| Concern | Source of truth |
|---|---|
| Product scope, safety and commands | root `README.md` |
| Application/domain responsibilities | `oplague/`, `tools/` and [architecture](ARCHITECTURE.md) |
| Python tool configuration | root `pyproject.toml` (Ruff settings only; not a dependency manifest) |
| Rust native ABI consumer | `crates/pytyliki-diagnostics-abi/Cargo.toml` and its source/tests |
| Versioned data contracts | `schemas/`, `project-contract.json` and federation contracts |
| Architecture decisions | [ADRs](adr/README.md) |
| Mathematical relations | [math index](../math/README.md) |
| CI workflows | `.github/workflows/` |

Keep runtime dependencies separate from linter/tooling configuration. Update the owning manifest and tests before changing examples or documentation.

## Local verification

The canonical offline test command used by CI is:

```sh
python -m unittest discover -s tests -v
```

Useful focused checks include:

```sh
python tools/validate_project_contract.py
python tools/hardware_id_lint.py "PCI\\VEN_8086&DEV_15F3" --json
python tools/udrv_inspector.py path/to/package.udrv --json
```

Live Plug-and-Play inventory is Windows-only. The offline suite must not require real devices, driver packages or privileged host access.

## Component boundaries

- Domain records represent devices, packages, evidence and candidate links without OS/UI side effects.
- Inspection use cases parse untrusted input with explicit size, count and decompression limits.
- Platform adapters acquire read-only Windows PnP and supported telemetry observations.
- Analysis consumes validated records and remains pure over its inputs.
- Reporting serializes deterministic records with provenance and unknown-state handling.
- Presentation starts user-selected workflows; it does not own parsers or hardware access.
- Reaper/Pytyliki federation uses versioned schemas or explicit opt-in ABI consumers.

The two current root launchers are deliberately not consolidated until the call graph and supported entry points are documented.

## Mathematical traceability

Use `@math-ref MATH-OPLAGUE-<DOMAIN>-<NNN>` only for non-trivial matching, metrics or graph algorithms. Link the exact normalization/measurement semantics, accepted inputs, unknown values, implementation and positive/negative fixtures. A match is a candidate; it is never a driver safety or compatibility certificate.

Property-style tests use synthetic hardware IDs and bounded deterministic fixtures. Do not publish live serial numbers, machine identifiers or confidential package content. Finite test coverage is not a proof of universal correctness.

## File hygiene and docs as code

Use UTF-8/LF and final newlines. Do not track cache/build outputs, extracted driver files, dumps, secrets, local inventory or private hardware data. Markdown examples must match actual tool flags and include no real local path. Mermaid diagrams are text-based documentation and must reflect the real module ownership and read-only data flow.

## Security and release

The secret-history workflow scans full Git history and runs weekly. Dependabot updates GitHub Actions, Python and the Rust ABI crate. Review updates for reproducible builds, supported compiler/runtime versions and ABI compatibility. Use Conventional Commits; changelog entries describe only shipped/verified capability. SemVer applies to published versions.

## Merge policy

Existing project gates and required approvals remain authoritative. Auto-merge must wait for all current-head checks and the configured review policy. A repository JSON ruleset file does not itself change remote GitHub branch protection.
