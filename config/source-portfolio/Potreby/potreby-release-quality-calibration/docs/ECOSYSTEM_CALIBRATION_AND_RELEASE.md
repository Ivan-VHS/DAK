# Potreby ecosystem calibration and release engineering

## Purpose

Potreby remains the game product and owns its game-specific source, tests,
manifests and release identity. The wider Ivan-VHS repository fleet supplies
reviewed engineering contracts and specialist capabilities; its runtimes are
not copied wholesale into the game.

The machine-readable source of truth is
`Manifests/ecosystem-calibration.v1.json`. The
`tools/validate_ecosystem.py` validator checks the peer inventory, immutable
revision pins, required module surfaces, local project manifest and DAK
execution boundaries.

## Calibrated repository responsibilities

| Repository | Calibrated responsibility | Potreby adoption boundary |
|---|---|---|
| Reaper | Canonical `.rpr` language, deterministic simulation, static checks and release-contract practices | Pin the reference runtime and validate Potreby Reaper modules; keep game rules in Reaper |
| Pytyliki | Native build repeatability, diagnostics, bounded test harnesses and quality governance | Apply independent quality gates and explicit native build settings |
| OPlague | Authorization, transaction safety, driver state and evidence | Reuse principles for package integrity and staged activation; do not link a new security runtime without an ABI decision |
| VentuSample | Audio DSP, signal analysis, sample generation and media provenance | Retain audio ownership there; Potreby ships no audio runtime or production modules |
| DAK | Duck host, kernel/application schemas, shared game-engine and capability policy | Validate manifests and maturity claims; process launch remains disabled until host implementation and consent flow exist |
| Kaskad | Formal validation, research evidence, workflow analysis and release proof | Require source identity, checked package layout and checksum evidence |
| SAM | Distribution orchestration, reusable build workflows and transactional install patterns | Stage and inspect packages before activating or publishing them |
| Kungen | Documentation governance and deterministic offline release practices | Keep release documentation aligned with verified commands and artifacts |

Peer revisions are pinned instead of tracking `main` implicitly. The ecosystem
workflow checks out each peer at its recorded revision and verifies both the
revision and the required module paths. A pin update must be reviewed alongside
the module contract it is intended to provide.

## Runtime and product boundaries

- Reaper is the canonical Potreby simulation language/runtime; the authoritative
  game clock remains 60 Hz.
- The current native host is C++20/X11 on Linux x86_64.
- DAK native process launch, privileged host access, a DAK native session
  service, renderer and online services are not shipped capabilities.
- Online PvP, rollback and final animated fighter assets are not release claims
  without independent implementation and tests.
- Audio production, DSP, plugins and sample-generation modules remain in
  VentuSample. Audio-source provenance does not create an audio runtime in
  Potreby.
- Third-party assets enter a package only when provenance and redistribution
  permission have been accepted.

## Build and test contract

Run from the repository root:

```sh
python -m compileall -q tools tests/test_release_contracts.py
python tools/release_preflight.py --self-test
python tools/install_transaction.py --self-test
python tools/validate_ecosystem.py --self-test
python tools/validate_data.py
python tools/validate_assets.py \
  --sprite-manifest Manifests/sprite-atlas-manifest.v1.json \
  --audio-manifest Manifests/audio-source-library.v1.json \
  --layer-manifest Manifests/presentation-layers.v1.json \
  --moveset Manifests/default-moveset.v1.json \
  --asset-root .
python tools/validate_ecosystem.py
python -m unittest discover -s tests -p "test_release_contracts.py" -v
cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
cmake --build build --config Release --target package
```

The ecosystem-calibration workflow additionally verifies all eight peer
checkouts at their exact pins. The Reaper contract workflow syntax-checks all
Potreby `.rpr` modules and runs the acceptance suites.

## Release qualification

A Linux release is publishable only after the following stages pass:

1. Source and capability contract validation.
2. Native C++20 Release configure and build.
3. CTest acceptance suite.
4. X11 startup smoke test under Xvfb.
5. A clean staged `cmake --install` tree.
6. Archive inspection: safe member paths, one expected executable, README and
   license; no unapproved media or audio payloads.
7. Equality of the installed and packaged executable bytes with the tested
   build executable.
8. Successful binary `--help`, `--version` and `--self-test` checks.
9. A release manifest containing source ref, source commit, platform, claims,
   peer calibration status and artifact SHA-256 values.
10. The complete eight-repository source-module inventory is attached as
    `ECOSYSTEM-CALIBRATION.json` and included in the checksum index.
11. A verified `SHA256SUMS` file for the executable, archive, calibration
    inventory and release manifest.

The workflow uploads artifacts only after the complete preflight succeeds.
Tagged releases attach that exact verified asset set. Manual workflow runs
produce verifiable artifacts but do not publish a tagged release.

## What a passing check means

A passing native CI run verifies the root CMake product, declared data/resource
contracts and installable package format. A passing ecosystem calibration
run verifies the pinned peer source revisions and required module presence.
A passing Reaper run verifies the checked `.rpr` sources and test suites against
the pinned Reaper interpreter.

These checks do not certify Windows/macOS builds, DAK process launch, online
PvP, rollback netcode, final animation or runtime audio.
