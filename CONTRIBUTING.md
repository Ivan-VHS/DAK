# Contributing to DAK

DAK is a Reaper-first operating-system project. Keep its native boot path, Reaper policy layer, and Mora host application as separate implementation tracks. A passing host-side policy test is not evidence of a native kernel capability.

## Engineering boundaries

- Use Reaper for OS policy, service contracts and system-level logic; use Pytyliki for bounded native mechanisms; keep DAK as the owner of OS-specific boot, kernel, drivers, services, shells, install, update and recovery behavior.
- Choose C, C++ or C# according to the owning module, target ABI, runtime and platform constraints. No repository-wide C implementation anchor or mandatory language migration is required. Preserve freestanding/kernel restrictions for low-level targets; use C++ or C# only where the target runtime and toolchain support them. Do not use a language change to bypass Reaper policy ownership, Pytyliki native-mechanism ownership, ABI checks or security review. A source-language change must include real build/test evidence; decorative stubs are not accepted.
- Select the primary language from `AGENTS.md`, `.vhs/language-profile.v1.json`, the VHS Language Work Router and actual module ownership. Use the repository's GitHub Languages API inventory (`/repos/Ivan-VHS/DAK/languages`) to inform supporting-language selection, never to override ownership or infer compiler/runtime support. Documentation, schema, configuration and static-data-only changes are exempt; never add decorative C stubs.
- Mora is a local host application, not a kernel-launched desktop, native compositor, or privileged system shell.
- Prefer local-first, offline-capable behavior. Do not add hidden network access, remote telemetry, external CDNs, cloud dependencies, or background data transfer.
- Keep device, firmware, process, memory-mapping, and driver operations read-only or simulated until a reviewed native implementation and authorization path exist.
- Version cross-repository contracts with an owner, schema version, limits, provenance, failure states, and maturity.
- A catalog entry or policy validator is not proof of runtime implementation.

## Source of truth

Use [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md) for documentation ownership, ADRs, mathematical traceability and release evidence. CMake owns native targets; package.json owns Node commands; pyproject.toml owns Python package metadata. Update the owning file before synchronizing README and CI.

## Architecture decisions

Record changes to module ownership, privileged boundaries, public contracts or migration strategy as an ADR in `docs/adr/`. Link only non-trivial algorithms and invariants to selective records in `math/`; tests do not replace mathematical proof.

## Local checks

Native boot-contract tests (preserve the standard declared by the target):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Mora host-shell tests (Node.js 22+):

```sh
npm test
```

These checks do not qualify physical hardware, a native process model, a kernel service, or a production desktop. BIOS/UEFI and ISO claims require the repository's QEMU boot and release workflows.

## Architecture decisions

Record changes to module ownership, privileged boundaries, public contracts or migration strategy as an ADR in `docs/adr/`. Link non-trivial algorithms and invariants to the selective `math/` index; do not add theorem references to glue code or claim that tests prove universal mathematical statements.

## Pull request expectations

1. Keep each PR focused on one subsystem or contract.
2. Describe before/after behavior, affected repositories, compatibility impact, resource bounds, and failure behavior.
3. Add or update Reaper tests, CTest cases, Mora tests, schemas, and documentation for the changed surface.
4. Update `docs/IMPLEMENTATION_STATUS.md` when maturity changes; distinguish specified, host-tested, QEMU-tested, and hardware-qualified behavior.
5. Include exact checks and results. Never claim native enforcement from a reference-runtime test.
6. Use Conventional Commit messages and avoid unrelated formatting churn.

Required CI entry points: `.github/workflows/ci.yml` and `.github/workflows/completeness-check.yml`.

## Independent approval

All non-trivial changes follow the [PNO independent approval protocol](docs/INDEPENDENT_APPROVAL_PROTOCOL.md). Automated CI success is not independent approval. Reviews count only when they attest the exact current head SHA, declare conflicts and identify concrete evidence. DAK changes affecting boot, kernel, memory/process, interrupts, MMIO/DMA, ABI/IPC or security use the high-assurance path. Hosted, emulated and physical-device evidence are distinguished.

## Approval, budget and language policy

Follow [APPROVAL_BUDGET_LANGUAGE_POLICY_V1](docs/APPROVAL_BUDGET_LANGUAGE_POLICY_V1.md). C/C++/C# are permitted where the owning module, target and evidence justify them; preserve this repository's kernel or mathematical source-of-truth boundaries. Non-zero spending remains disallowed until financial thresholds are configured. Automated checks are not independent approval.
