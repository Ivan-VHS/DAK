# Potreby release engineering v1.1

## Product target

The default root CMake project builds the active C++20/X11 application from 02-Current-Source/v0.4.0. The currently supported package is Linux x86_64. Its version is taken from the root CMake project and calibrated against the active source project and the versioned project metadata.

## Build and acceptance

CI checks the exact SHA-256 Git commit. It configures Debug and Release, compiles the native executable, and runs CTest with an explicit non-empty-suite requirement. Registered Python gates cover release quality, the independent archive/ELF verifier, ecosystem calibration and repository-audit helpers.

The workflow also runs the canonical data validator, asset-manifest validator, the pinned eight-peer ecosystem policy validator and the read-only repository audit. The sanitizer job executes the registered CTest suite under AddressSanitizer and UndefinedBehaviorSanitizer.

## Package qualification

The supported installer artifact is Potreby-<version>-Linux-x86_64.tar.gz. CPack generates a TGZ with the required root-relative layout. Release checks require the exact three-file payload: bin/potreby, share/doc/potreby/README.md and share/doc/potreby/LICENSE.

The package and the separately staged executable must agree byte-for-byte. The verifier checks ELF64 little-endian x86_64, safe archive members, file limits, executable permissions, package documentation parity and the CLI help/version/self-test contract.

The release job records the source Git commit, source timestamp, CMake/compiler versions, package file inventory and SHA-256 hashes. SHA256SUMS covers the staged executable, archive and manifest. The publish job downloads the artifact and repeats verification against the same tag and source SHA before creating the GitHub Release.

This manifest is a CI-generated verification record; it is not a cryptographic signature or an in-toto/SLSA attestation.

## Cross-repository calibration

Reaper remains the canonical language/source-contract owner. DAK owns its OS/desktop and platform ABI. Pytyliki contributes host verification and bounded-release patterns. OPlague contributes fail-closed validation discipline. Kaskad and SAM contribute determinism, reproducibility and evidence-gate patterns. Kungen contributes structured content provenance. VentuSample remains the audio-production/DSP owner; Potreby does not absorb an audio-production subsystem.

The exact peer revisions, reviewed module surfaces, allowed use and excluded functionality are recorded in ecosystem-calibration.v1.json and validated by tools/validate_ecosystem_calibration.py. These sources are pinned references, not runtime dependencies.

## Historical source boundary

Potreby/ contains a historical C++0.1.0 prototype. It has an independent build/test job so preserved code stays verifiable without contaminating the active 0.4.0 application. The root include/, src/ and tests/ directories remain research/reference material until explicitly restored to the root CMake build graph.
