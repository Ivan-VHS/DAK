# NEXT-10 — Kaskad full research release

**Task:** Organize and prepare a complete, verifiable Kaskad research-corpus release with repeatable CI builds and immutable release assets.
**Branch:** `release/kaskad-research-bundle`
**Base:** `main`
**Candidate theory release:** `kaskad-v0.9.0`
**Release class:** research prerelease; not a desktop application or final book publication.

## Known / Inferred / Unknown

- **Known:** Main is at `15dae9436c2b8702caeab9737b3f229f69adb138`; PR #274 merged K3-RF and updates the canonical theory to 0.9.0. Kaskad's project contract excludes an OS, IDE, application product or general-purpose software product. The repository has a static HTML/CSS research atlas, a Python reference package `kaskad-k3` at 0.2.0, a full-source snapshot workflow, and a separate Python package release workflow.
- **Known:** The only existing GitHub Release is `preview-2026-12-04`, a source-only preview with zero assets. The full snapshot workflow uses `kaskad-v*` tags and delegates OCI delivery to DAK's reusable delivery workflow on the `research` channel.
- **Inferred:** The user asks for the complete currently-supported Kaskad deliverable, not a scope change that turns the mathematics corpus into a desktop product. Therefore the release will package the entire tracked corpus, the static atlas, and the existing K3 reference library.
- **Unknown:** No current CI success for the merge commit was visible at inspection time; main push workflows were queued. Stable-channel external mirror credentials/readback are not verified. No desktop application, GUI executable, installer, or production app deployment is present in the repository.
- **Environment limitation:** The working container cannot resolve `github.com`, so a local clone/build cannot be run here. The new GitHub Actions workflow will execute the builds on GitHub-hosted runners.

## Ten-stage forecast

| # | Outcome | Dependency / reason | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect actual product boundary, release workflows, package, site, book status, and current releases | Read before write | Main SHA, current release, workflow outputs, package version, and no-app scope are verified | Do not call a corpus archive an executable application | High | Verified |
| 2 | Define a single versioned research-release contract and clear artifact matrix | Separate theory, Python package, site and book versions | `kaskad-v0.9.0` maps to theory 0.9.0; package remains independently versioned at 0.2.0 | Avoid false version coupling | High | Verified |
| 3 | Add one CI workflow that builds the tracked corpus, offline atlas, and K3 Python sdist/wheel | Needed repeatable builds | PR build checks source archive, atlas ZIP, Python tests, twine metadata, checksums and manifest | Third-party runner network failures are reported, not hidden | High | Verified on source inspection; runner result pending |
| 4 | Add publish job for immutable GitHub research prereleases from `kaskad-v*` tags | Workflow must be release-safe | Only tags pointing to commits on main publish; assets are immutable and prerelease-marked | No tag creation or workflow dispatch is available through the current connector; leave tag publication pending | High | Predicted |
| 5 | Reconcile canonical contract and website version with the merged K3-RF theory 0.9.0 | Prevent release metadata drift | `project-contract.json` and site identify K3 0.9.0 and link K3-RF | Preserve versioned registry counts; do not edit unrelated counters | High | Verified |
| 6 | Document release channels, artifact meanings, checksums, and no-app/no-book boundaries | Release operator needs truthful install expectations | `distribution/README.md` explains corpus vs package vs editorial draft vs OCI delivery | Do not imply ISBN/DOI, stable release, S3 mirrors or desktop installer | High | Verified |
| 7 | Run local structural checks possible from fetched source and numerical/package metadata inspection | Before merge | JSON parses, YAML structure is reviewed, links/version strings verified | Local build unavailable because GitHub DNS is unreachable | Medium | Predicted |
| 8 | Open focused PR and let GitHub Actions build artifacts and run required gates | CI is the build environment | Build workflow has successful PR run and existing required checks pass | Repair failures using workflow logs; do not publish from failing checks | High | Predicted |
| 9 | Publish research prerelease and verify downloadable assets, checksums, manifest, OCI digest/signature | Requires tag-triggered Actions and delivery credentials | GitHub release assets and OCI research bundle are discoverable and checksum-valid | S3 replication is conditional on configured credentials; stable remains disabled | Medium | Blocked pending tag/CI |
| 10 | Refresh release status, document exact artifacts and decide whether separate application scope is needed | Close the loop | Report release URLs and built artifacts, or a precise blocker | A GUI/desktop app requires a separate approved project scope and implementation | High | Predicted |

## Release boundary

This task does **not** create a desktop/GUI application, installer, or stable book publication. The static atlas is an HTML/CSS research navigation surface; the Python package is a reference library, not the whole corpus. The complete source archive remains the authoritative full project snapshot.


## Implemented release-preparation state

- Added `.github/workflows/kaskad-full-release.yml`: the branch push trigger builds the exact release candidate, and `kaskad-v*` tags publish prereleases only after the build job succeeds.
- Added `distribution/README.md` with artifact inventory, version separation, research-channel delivery and explicit non-application boundaries.
- Reconciled `project-contract.json` with K3 0.9.0 and registered K3-RF as a required source.
- Updated the research atlas to show K3 0.9.0, the K3-RF module and the release guide.
- Added the release guide to the root README and research index.
- Workflow source review confirms build commands and release gating are present. No GitHub-hosted workflow run result has yet been observed for this branch.
- Local clone/build is not possible in this execution environment because DNS resolution for `github.com` failed. The GitHub Actions runner is the designated build environment.
