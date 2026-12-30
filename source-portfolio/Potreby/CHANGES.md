# Changes in the Potreby release-quality calibration overlay

- Added CMake switches for hardened Release builds, optional IPO/LTO, and AddressSanitizer/UndefinedBehaviorSanitizer; exported compile commands for inspection.
- Made CI build Debug, hardened Release and sanitizer variants; repeated CTest to check repeatability and state leakage.
- Corrected packaging verification to exercise the actual TGZ distribution format instead of a ZIP-only smoke package.
- Added a fail-closed release verifier for archive paths/types/size, executable permissions, ELF64 little-endian x86_64 identity, exact binary equivalence and minimal package contents.
- Added artifact provenance manifest and SHA-256 checksums for the binary, TGZ and manifest.
- Added extracted-package CLI and self-test acceptance checks before artifact upload or GitHub Release publication.
- Added a versioned cross-repository calibration record for Reaper, DAK, Pytyliki, OPlague, VentuSample, Kaskad, SAM and Kungen, with reviewed main-branch snapshots, relevant modules, approved uses and prohibited transfers.
- Added a fail-closed integration installer that checks the exact base commit, target branch, Git origin and existing Git blob IDs; it backs up replacements, refuses conflicting new files, and can stage the integrated paths without committing or pushing.
- Kept Potreby's product boundaries intact: C++20/X11, one product build, 60 Hz simulation, no audio-production modules, no unverified archival media, and no unsupported online-PvP/DAK certification claims.

## Verification performed on this overlay

- Release archive helper tests: 7 passed.
- Ecosystem calibration tests: 5 passed.
- Integration installer tests: 3 passed.
- Ecosystem calibration CLI: passed.
- CI and release workflow YAML parsing: passed.
- CMake option/configuration probes for hardened IPO Release and sanitizer Debug: passed.
- Full Potreby compilation and X11 runtime smoke test: not run in this environment because the complete repository checkout and GitHub network endpoint were unavailable.
- GitHub branch push, PR creation and Actions execution: blocked by GitHub API rate limiting during this session.
