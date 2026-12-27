# Zero-Touch Repository-to-Release Adoption — OPlague

**Canonical policy:** [Ivan‑VHS Autonomous Repository-to-Release Standard](https://github.com/Ivan-VHS/DAK/blob/main/docs/AUTONOMOUS_REPOSITORY_TO_RELEASE_V1.md)

## Product lane

OPlague is a Windows-first hardware and driver evidence workbench for read-only hardware inventory, bounded package inspection and federated diagnostic artifacts. Python and Rust components, schemas, device catalogues and platform adapters form one evidence-producing product boundary.

## Existing automation to reuse

- `.github/workflows/ci.yml` — Rust formatting, workspace tests, Clippy and desktop build.
- `.github/workflows/backend-engineering.yml` — service/native-core/device-adapter evidence.
- `.github/workflows/project-contract.yml` — capabilities, interfaces and integrations.
- `.github/workflows/project-ladder.yml` — cumulative maturity.
- `.github/workflows/automation-roadmap.yml` — automation and safe-recovery policy.
- Device catalog, ABI and diagnostic workflows remain authoritative for their exact domains.

## Release evidence

Candidate evidence must include Python contract tests, Rust workspace tests and lint, desktop build, schema validation, bounded package-inspection tests, device-catalog coverage and provenance for generated diagnostic artifacts. Windows-first claims require Windows evidence; Linux compilation alone is not Windows validation.

## Backend and safety boundary

The owning backend performs actual bounded inspection, normalization, validation and evidence generation. Discovery is not installation. A matching hardware ID is not proof that a driver is compatible, signed or safe. A dry-run is not a successful mutation. The default product path remains read-only.

Driver installation/removal, firmware flashing, boot changes, system configuration writes and privileged device operations are excluded from generic autonomous release. They require a separate feature contract, explicit authorization, signed-package checks, preflight and a recovery plan.

## Zero-touch blocker policy

The engine may automate read-only analysis, tests, packaging and candidate evidence. Missing hardware/Windows evidence, signing credentials or authorization remains a typed blocker. It must never bypass the read-only boundary to make a candidate appear complete.
