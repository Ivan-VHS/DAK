# Zero-Touch Repository-to-Release Adoption — Pytyliki

**Canonical policy:** [Ivan‑VHS Autonomous Repository-to-Release Standard](https://github.com/Ivan-VHS/DAK/blob/main/docs/AUTONOMOUS_REPOSITORY_TO_RELEASE_V1.md)

## Product lane

Pytyliki is a native C11 processor-systems workstation with Python tooling, CMake builds, source diagnostics, bounded measurements and versioned native interoperability. This repository remains authoritative for its source, C ABI, native tests, platform support and local integration behavior.

## Existing automation to reuse

- `.github/workflows/ci.yml` — C11 configure/build/test and repository checks.
- `.github/workflows/backend-engineering.yml` — evidence-backed backend profile validation.
- `.github/workflows/project-contract.yml` — product capability and contract validation.
- `.github/workflows/project-ladder.yml` — cumulative maturity evidence.
- `.github/workflows/automation-roadmap.yml` — automation plan and safe-recovery governance.

The autonomous coordinator must consume these authoritative results rather than duplicate them.

## Release evidence

A candidate must bind the exact source SHA to the CMake Release build, CTest results, Python contract checks, backend-profile validation, product-contract validation and applicable native interoperability checks. Reaper/PytyRe compatibility claims require versioned interface contracts and tests against the pinned peer revision.

## Backend and safety boundary

The real backend is the owning native C11 processing and diagnostics implementation, its bounded measurement logic and verified interfaces. Read-only hardware discovery must remain read-only. Source declarations, catalog entries or simulated processor records do not prove physical hardware access. Do not add HTTP services, cloud dependencies or write-capable device control unless an approved product requirement explicitly requires them.

## Zero-touch blocker policy

The existing deterministic CI can automate verification and candidate evidence. Autonomous source generation and PR creation require a configured, least-privilege agent provider and GitHub App identity. Missing product decisions, platform toolchains or physical evidence are reported as blockers; they are not replaced with fabricated successful checks.
