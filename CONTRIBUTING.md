# Contributing to Duck

Duck is a Reaper-first operating-system project maintained in the DAK repository. Keep its native boot path, Reaper policy layer, and Mora host application as separate implementation tracks. A passing host-side policy test is not evidence of a native kernel capability.

## Engineering boundaries

- Use Reaper for OS policy, service contracts, and system-level logic. Keep C11 limited to the narrow freestanding boot and architecture boundary that requires it.
- Mora is a local host application, not a kernel-launched desktop, native compositor, or privileged system shell.
- Prefer local-first, offline-capable behavior. Do not add hidden network access, remote telemetry, external CDNs, cloud dependencies, or background data transfer.
- Keep device, firmware, process, memory-mapping, and driver operations read-only or simulated until a reviewed native implementation and authorization path exist.
- Version cross-repository contracts with an owner, schema version, limits, provenance, failure states, and maturity.
- A catalog entry or policy validator is not proof of runtime implementation.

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

## Shared Ivan-VHS style contract

Apply the shared [Ivan-VHS / Infernal Systems Manifesto](IVAN_VHS_STYLE_MANIFESTO.md) and repository [AI context](SYSTEM_CONTEXT.prompt). This shared layer supplements, and never weakens, this repository's local architecture, safety, security, licensing, API/ABI, source-of-truth and verification requirements. Reuse existing capabilities before introducing new subsystems; keep side effects, resource limits and maturity evidence explicit; update tests and documentation with affected contracts.

## Local shared-style check

Run the contract guard directly with `bash scripts/validate_ivan_vhs_style.sh`. For automatic local execution, install the development-only pre-commit tool and activate the repository hook:

```sh
python -m pip install pre-commit
pre-commit install
pre-commit run --all-files
```

The same repository-contract guard runs in GitHub Actions. Pre-commit is a development tool, not an application/runtime dependency.
