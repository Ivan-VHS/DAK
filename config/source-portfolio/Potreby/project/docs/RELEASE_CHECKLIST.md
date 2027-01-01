# Potreby Linux/X11 release and installation checklist

## Source and build identity

- [ ] The `vX.Y.Z` release tag matches the root CMake project version exactly.
- [ ] The release manifest records the repository, exact source ref and full source commit SHA.
- [ ] A clean Linux x86_64 GCC Debug build succeeds and runs the complete CTest suite.
- [ ] A clean Linux x86_64 GCC Release build succeeds and runs the complete CTest suite.
- [ ] Clang Debug builds and runs CTest under AddressSanitizer and UndefinedBehaviorSanitizer.
- [ ] CTest covers the active native game, deterministic reference combat/runtime/replay, tournament smoke and release-preflight tests.
- [ ] `python tools/validate_data.py` and `python tools/validate_assets.py` pass.
- [ ] The repository audit and its regression tests pass.
- [ ] Reaper acceptance tests pass on the pinned reference engine and VM engine when Reaper source changes.

## Package and publication

- [ ] Every bundled media asset has verified redistribution rights; the portrait atlas and archival media stay out of the package until then.
- [ ] The X11 game window starts and remains alive for the Xvfb smoke-test interval.
- [ ] CPack TGZ contains only `bin/potreby`, `share/doc/potreby/README.md` and `share/doc/potreby/LICENSE` under the expected versioned package root.
- [ ] The staged executable is a 64-bit x86_64 ELF and is byte-identical to `bin/potreby` inside the TGZ.
- [ ] Release preflight rejects path traversal, duplicate paths, links, special files, oversized inputs and unapproved payloads without extracting or executing the archive.
- [ ] `SHA256SUMS` contains exactly the staged executable and TGZ, and both digests verify.
- [ ] `POTREBY-RELEASE-MANIFEST.json` records source identity, platform, artifact sizes and SHA-256 values.
- [ ] GitHub Actions uploads the executable, installable TGZ, checksums and manifest only after all gates pass.
- [ ] Release actions are pinned to reviewed immutable commit references.
- [ ] Release notes retain the Linux/X11 platform boundary and make no unsupported claims about DAK host certification, Windows/macOS, online PvP, rollback or final sprite animation.
- [ ] DAK host integration is tested against matching headers/runtime and an explicit ABI before any host-specific certification claim.

## Installation acceptance

- [ ] A tagged GitHub Release contains `Potreby-<version>-Linux-x86_64.tar.gz`, `SHA256SUMS` and `POTREBY-RELEASE-MANIFEST.json`.
- [ ] On a clean Linux x86_64 host, `python3 tools/install_potreby.py --release <tag>` downloads and verifies the published package without compiling source.
- [ ] Installed files land under `~/.local/opt/potreby/<tag>/`; the launcher is available as `~/.local/bin/potreby`.
- [ ] The installed executable passes `--version` and `--self-test`.
- [ ] Missing release assets, checksum mismatches and unsafe archive entries fail closed without leaving a partial installation.
