# Potreby release quality v1

The supported release is one Linux x86_64/X11 native build. The package and the separately staged executable must pass the same qualification rules in CI and in the tagged release workflow.

## Required gates

1. Configure and build the root CMake project in Debug and Release with BUILD_TESTING enabled.
2. Run CTest with --no-tests=error so an empty or silently skipped suite fails the job.
3. Validate authoritative fighter/arena data, asset manifests, the eight-peer ecosystem calibration manifest and repository hygiene.
4. Smoke-test the native X11 window under Xvfb.
5. Build the CPack TGZ using the same target as the installer. The archive has a root-relative bin/ and share/ layout, not an extra version wrapper.
6. Require exactly the executable, the reviewed README and the project LICENSE in the archive. Candidate artwork, archives and unrelated media are not admitted.
7. Verify ELF64, little-endian, x86_64 identity; executable permissions; safe unique archive paths; bounded file sizes; and byte-for-byte equality between the packaged executable and the separately staged binary.
8. Execute the packaged CLI acceptance options: --help, --version and --self-test.
9. Compare the packaged README and LICENSE with the reviewed files in the source checkout.
10. Create RELEASE-MANIFEST.json with the source tag/ref, 64-character SHA-256 Git commit, compiler/CMake metadata, package inventory and SHA-256 digests.
11. Generate SHA256SUMS for the binary, TGZ and manifest, then verify all hashes and the expected artifact set.
12. Re-download the release candidate in the publication job and repeat manifest, checksum, archive, ELF and source-identity verification before publishing.

## Separate historical core

The C++0.1.0 prototype under Potreby/ is configured and tested by its own CMake project and CI job. It is deliberately not linked into the active 0.4.0 executable and is not installed into the release package. Root-level research files under include/, src/ and tests/ are not part of the default CMake graph.

## Deliberate limits

This pipeline qualifies Linux x86_64/X11 only. It does not certify Windows/macOS, DAK-native startup, online PvP, rollback networking, final sprite animation, redistributed artwork or an audio-production runtime. Reaper and DAK reference checks remain separate from native host acceptance.

Run the release tests with Python unittest discovery in tests/ and tools/. The CI configuration registers both suites through CTest.
