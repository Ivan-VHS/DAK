# Binary Release Readiness Audit — 2026-12-23

## Purpose

This audit identifies projects whose source code and release/integration contracts are already present, but whose current source revision does not yet have a verified, published binary release. A source ZIP, workflow definition, or old binary from a different commit is not treated as a current release.

Snapshot date: 2026-12-23. Repository references below point to the main-branch revisions inspected during this audit.

## Portfolio inventory

| Repository | Main-branch revision inspected | Existing release output | Current binary state |
|---|---|---|---|
| [DAK](https://github.com/Ivan-VHS/DAK) | `17f5c5b1bd3d8e72c434f09b9cf55ebb7fb37433` | BIOS/UEFI ISO workflow; an older ISO release exists | No ISO attached for the inspected revision. The release workflow had a case-sensitive filename mismatch; corrected in [PR #848](https://github.com/Ivan-VHS/DAK/pull/848). Android signing remains dependent on configured signing credentials. |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | `995dc797e769684beaeca5f6f5297130c4660f32` | Windows, Linux and macOS desktop packaging workflow | No current release assets. The Windows run stopped during CMake generation because a removed audio DSP source was still referenced. The stale target and header references are removed in [PR #751](https://github.com/Ivan-VHS/Pytyliki/pull/751); audio functionality is not recreated here. |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | `fe8294c04b14d8d2ada186a5f7ac1127c72ecf4d` | Windows installer/ZIP, Linux archive, macOS app and runtime wheel are intended | No current release assets. The workflow mixed Windows-only steps into Unix runners, labelled macOS output as Windows, omitted platform artifacts from publication, and used the GitHub Release action as an SBOM generator. Corrected in [PR #1115](https://github.com/Ivan-VHS/Reaper/pull/1115). |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | `8110ac3c7d24cd0f18bbe5642ecba3e731bfdc92` | Python desktop packaging and a Rust/Slint native desktop workflow | No current release assets. The latest Windows job ran 814 tests and ended with 19 failures and 72 errors; the Rust UI build also reported missing Slint components/properties and invalid text-wrap values. This is a broader source/test repair, not a packaging-only fix. |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | `162f86431a0e968995cf86848af3f3a1f813aeb1` | Qt 6 Windows package/installer, Linux AppImage and macOS DMG | No current release assets. On tag builds the Windows release-manifest step used the empty dispatch input instead of the tag name. Corrected in [PR #594](https://github.com/Ivan-VHS/VentuSample/pull/594). |
| [SAM](https://github.com/Ivan-VHS/SAM) | `70c1fb77c8c8c62f98550f433cd69fc1fc80b113` | Go cross-build workflow for Linux amd64, Windows amd64 and macOS arm64 | No published GitHub release. The workflow already supports manual build dispatch and tag-based publication; the missing step is to run it for a selected revision and publish a version tag. |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | `f41080771a54885d0d742803042c137b05aaa57a` | K3 Python wheel/sdist, research corpus archive, offline atlas, SBOM and checksums | The intended output is a research distribution, not a desktop executable. A source preview exists; no versioned full research release was found. |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | `8d5f0f46843f0c191889770e586aadc047b8981a07714f98bb7047499db92d83` | Online handbook site and offline handbook ZIP | The intended output is a handbook bundle, not a desktop executable. The release workflow is tag-based; no versioned handbook release was found. |

## Release-contract observations

- A source-only preview is not a binary release. The inspected preview releases for Pytyliki, Reaper, OPlague, VentuSample and Kaskad had no binary assets attached.
- The older DAK ISO belongs to an earlier source snapshot; it is not evidence that the inspected main revision has been built.
- SAM, Kaskad and Kungen already have build/publish mechanisms. Their absent release assets do not by themselves prove missing source code: the required dispatch/tag has not produced a verified release in the inspected release history.
- Kaskad and Kungen should remain in their intended distribution categories. Do not create pretend native executables for a research corpus or a handbook.
- OPlague must not bypass its failing tests or native UI compiler. Its source and test contracts need reconciliation before a binary can be considered releasable.

## Changes prepared in this audit

1. DAK: ISO filename casing made consistent across checksum, QEMU manifest, artifact upload and GitHub Release steps — [PR #848](https://github.com/Ivan-VHS/DAK/pull/848).
2. Pytyliki: deleted audio target references removed from CMake; SBOM generation switched to the dedicated CycloneDX action — [PR #751](https://github.com/Ivan-VHS/Pytyliki/pull/751).
3. Reaper: platform-specific packaging/publication flow repaired for Windows, Linux and macOS; runtime wheel, SBOM, release manifest, checksums and provenance included — [PR #1115](https://github.com/Ivan-VHS/Reaper/pull/1115).
4. VentuSample: tag name is now used as the release version when no manual dispatch input exists — [PR #594](https://github.com/Ivan-VHS/VentuSample/pull/594).
5. OPlague: missing native Slint components/properties, invalid text wrapping values and build-workflow path filters are addressed — [PR #614](https://github.com/Ivan-VHS/OPlague/pull/614). The independent Python suite still has unresolved failures; no test gates are skipped.
6. SAM: platform-specific Go binary sidecars, three-platform integrity checks, SBOM, release manifest and build provenance are added — [PR #205](https://github.com/Ivan-VHS/SAM/pull/205).
7. Kaskad: full research package build now also runs for relevant changes on main; public versioned research publication remains tag-gated — [PR #496](https://github.com/Ivan-VHS/Kaskad/pull/496).
8. Kungen: main/PR/manual builds now assemble the website and offline handbook into one portable ZIP with SBOM, release manifest and checksums — [PR #200](https://github.com/Ivan-VHS/Kungen/pull/200).

## Required completion gates

1. Merge the proposed changes only after their pull-request checks finish successfully.
2. Re-run the relevant release workflows against the exact merged commit. For tag-based releases, use a version tag only after the build and tests pass.
3. Verify the uploaded package files, checksums, manifests and provenance from the resulting workflow run before calling a release complete.
4. Keep OPlague blocked until the Python test suite and Rust/Slint compilation failures are repaired without disabling the gates.
5. Configure the protected signing credentials before attempting the signed Android release for DAK Anthem.

## Audit status

The eight pull requests above have been opened. The main build/release checks were queued when this audit was updated. No merge, tag creation, or successful current-revision binary publication is claimed by this document.
