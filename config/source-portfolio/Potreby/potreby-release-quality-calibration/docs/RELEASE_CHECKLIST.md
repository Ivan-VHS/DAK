# Potreby Linux/X11 release and installation checklist

## Source and capability qualification

- [ ] Release version in `02-Current-Source/v0.4.0/project.json`, root CMake and
      the versioned source CMake agree.
- [ ] The pinned ecosystem calibration manifest validates and all eight peer
      checkouts match their pinned revisions.
- [ ] Every Potreby `.rpr` source and test module passes the pinned Reaper
      syntax check; acceptance suites pass.
- [ ] DAK application maturity and execution boundaries validate; privileged
      host access and native process launch remain disabled until implemented.
- [ ] Audio production/DSP modules remain owned by VentuSample and are absent
      from the Potreby runtime/package.
- [ ] Every bundled media asset has verified redistribution rights; archival
      media stays out of the package until then.

## Build and runtime qualification

- [ ] Clean Linux x86_64 Release configure/build succeeds from the repository
      root.
- [ ] Native CTest checks pass, including presentation theme and CLI self-tests.
- [ ] `potreby --help`, `--version` and `--self-test` pass without an X11 display.
- [ ] Interactive game window starts and remains alive in an X11 session/Xvfb
      smoke test.
- [ ] A clean `cmake --install` staging tree contains the executable, README
      and Apache License 2.0.
- [ ] The CPack archive contains exactly one expected executable, README and
      license; archive paths are safe and there are no unapproved media payloads.
- [ ] Installed and archived executable bytes match the tested build executable.

## Release evidence and publication

- [ ] `RELEASE-MANIFEST.json` records product version, Linux x86_64 platform,
      source ref, exact commit, capability claims and artifact SHA-256 values.
- [ ] `SHA256SUMS` covers the executable, installable archive and release
      manifest; every checksum verifies.
- [ ] GitHub Actions uploads the release candidate only after all preflight
      checks pass.
- [ ] A tagged GitHub Release contains
      `Potreby-<version>-Linux-x86_64.tar.gz`, the standalone executable,
      `RELEASE-MANIFEST.json` and `SHA256SUMS`.
- [ ] Release notes state the Linux/X11 platform boundary and do not claim
      Windows/macOS, DAK desktop certification, online PvP, rollback, final
      sprite animation or runtime audio without separate evidence.
- [ ] DAK desktop integration is tested in the matching DAK source/runtime
      before a DAK-specific release is claimed.

## Installation acceptance

- [ ] On a clean Linux x86_64 host,
      `python3 tools/install_potreby.py --release <tag>` downloads and verifies
      the published package without compiling source.
- [ ] The installed application is placed under `~/.local/opt/potreby/<tag>/`
      and the launcher is available as `~/.local/bin/potreby`.
- [ ] `~/.local/bin/potreby --version` and `~/.local/bin/potreby --self-test`
      pass after installation.
- [ ] Missing or invalid release assets and checksum mismatches stop
      installation without leaving a partial destination.
- [ ] Existing launchers and user data remain preserved when a staged
      activation fails.
