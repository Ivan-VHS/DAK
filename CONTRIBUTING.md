# Contributing to DAK

DAK is a Reaper-first operating-system project. Keep its native boot path, Reaper policy layer, and Mora host application as separate implementation tracks. A passing host-side policy test is not evidence of a native kernel capability.

## Engineering boundaries

- Use Reaper for OS policy, service contracts, and system-level logic. Keep C11 limited to the narrow freestanding boot and architecture boundary that requires it.
- Mora is a local host application, not a kernel-launched desktop, native compositor, or privileged system shell.
- Prefer local-first, offline-capable behavior. Do not add hidden network access, remote telemetry, external CDNs, cloud dependencies, or background data transfer.
- Keep device, firmware, process, memory-mapping, and driver operations read-only or simulated until a reviewed native implementation and authorization path exist.
- Version cross-repository contracts with an owner, schema version, limits, provenance, failure states, and maturity.
- A catalog entry or policy validator is not proof of runtime implementation.

## Source of truth

Use [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md) for documentation ownership, ADRs, mathematical traceability, file policy and release evidence. CMake owns native targets; `package.json` owns Node commands; `pyproject.toml` owns Python package metadata. Do not copy version or command definitions into a second independent configuration.

## Local checks

Repository layout and governance contract:

~~~sh
node tools/validate_repository_layout.mjs
node --test tests/repository-layout.test.mjs
~~~

The validator is read-only. It rejects missing required paths, duplicate layout identities, path traversal and paths that resolve outside the repository root.


Native C11 boot-contract tests:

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

## Naming review

For a naming change, follow [the Infernal naming standard](docs/INFERNAL_NAMING_STANDARD.md). Include the current name, A/B/C alternatives, selected canonical name (or a reason to retain the existing name), semantic rationale, compatibility impact and exact verification evidence in the PR. Keep naming-only changes focused and do not silently break public, persisted or cross-repository contracts.
