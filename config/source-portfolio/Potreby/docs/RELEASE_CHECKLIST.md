# Release checklist

## Before packaging

- Confirm the exact source commit and the CMake/project version.
- Configure a clean Release build with BUILD_TESTING enabled.
- Build the active C++20/X11 application.
- Run CTest with --no-tests=error.
- Run the authoritative data and asset validators.
- Validate the eight-peer ecosystem calibration manifest.
- Run the read-only repository audit.
- Run the X11 window smoke test under Xvfb.
- Build the installer-compatible CPack TGZ.

## Package acceptance

- Require the expected Potreby-<version>-Linux-x86_64.tar.gz filename.
- Require only bin/potreby, share/doc/potreby/README.md and share/doc/potreby/LICENSE.
- Reject traversal paths, duplicate entries, links, special files, unapproved media and excessive archive members.
- Verify ELF64 little-endian x86_64 identity and executable permissions.
- Verify the packaged binary matches the separately staged executable byte-for-byte.
- Run the packaged --help, --version and --self-test commands.
- Compare README and LICENSE bytes against the source checkout.
- Generate RELEASE-MANIFEST.json and SHA256SUMS; verify the exact asset set and all SHA-256 digests.

## Publication

- Re-check the manifest, checksum file, TGZ and binary after downloading the release artifact.
- Require the downloaded source commit and tag to match the workflow event.
- Publish only the verified Linux x86_64 assets.
- Do not claim Windows/macOS, DAK-native, online PvP, rollback or unverified asset support.

## Preserved projects

- Build/test the historical Potreby/ C++0.1.0 project independently.
- Do not link that project or root research sources into the active 0.4.0 release without a separate design review and parity tests.
