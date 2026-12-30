# Kaskad — delivery and release guide

## 1. What is being released

Kaskad is a documentation-first mathematical research corpus. Its permanent scope is the Theory of Vyunenko K3, related mathematical research, claim and evidence registries, reproducible reference vectors, and optional supporting computations.

The release is therefore a **research-corpus release**, not a desktop application release. The repository contract explicitly excludes a standalone application product, OS, IDE, general-purpose programming language, or driver platform. The current `site/` surface is static HTML/CSS with links into the tracked source tree; it has no application runtime or JavaScript application shell.

## 2. Version lines

| Component | Current version | Release identity | Meaning |
|---|---:|---|---|
| Canonical Theory of Vyunenko K3 | 0.9.0 | `kaskad-v0.9.0` | Theory and full research-corpus release |
| K3 Python reference package | 0.2.0 | `kaskad-k3` metadata | Exact reference library; versioned independently |
| Book volume 01 | 0.1.0 | No public tag | Editorial preparation only; no ISBN/DOI or final book release is claimed |

Never force the package version to equal the theory version. They version different deliverables.

## 3. Build matrix

A `kaskad-vX.Y.Z` tag pointing to a commit on `main` runs two complementary workflows.

| Workflow | Output | Publication target |
|---|---|---|
| **Kaskad Full Research Release** | Complete tracked-source `.tar.gz`; static/offline atlas `.zip`; K3 `.whl` and `.tar.gz`; SHA-256 sums; release manifest | GitHub prerelease assets |
| **Kaskad Research Snapshot** | Immutable full-source archive, manifest and checksum handoff; OCI artifact, keyless Sigstore signature and build provenance | DAK delivery fabric, `research` channel |
| **Kaskad Release Build** | K3 Python package distribution and its package-specific smoke tests | Package-only release workflow, triggered by `v*` tags |
| **Kaskad book editorial preflight** | Review manuscript and provenance manifest | Short-lived Actions artifact only |

The atlas ZIP preserves `site/`, `docs/`, `assets/`, `book/` and the root reading/contribution files at their relative paths. The corpus TAR is the complete tracked Git snapshot at the exact tagged commit.

## 4. Release gates

A research tag is publishable only when:

1. its version matches the canonical theory version;
2. `project-contract.json` agrees with the canonical theory version;
3. the K3 reference package compiles and its unit/property tests pass;
4. the built Python wheel passes a clean-environment smoke test;
5. the source and atlas archives are non-empty;
6. the release manifest records the exact source commit, version lines, sizes and SHA-256 digests;
7. the checksum file verifies;
8. the tag points to a commit already contained in `main`.

The GitHub release is intentionally marked as a **prerelease**. This is a research snapshot, not a claim of independent academic review, stable commercial software, or completed book publication.

## 5. OCI and replicas

The existing `research-snapshot.yml` workflow delegates the OCI delivery process to the DAK reusable workflow. The research channel can publish an immutable OCI artifact and keyless Sigstore signature/build provenance. The three S3-compatible replicas are conditional on configured Vault and mirror credentials; they must not be reported as completed when the workflow skips that step.

The stable channel is not enabled by this Kaskad release profile. Stable delivery has separate credential and three-mirror requirements in DAK.

## 6. Operator procedure

1. Merge the release-preparation PR and wait for the main-branch validation workflows to complete successfully.
2. Verify the canonical theory and `project-contract.json` both say 0.9.0.
3. Create and push the annotated or lightweight tag `kaskad-v0.9.0` on the reviewed main commit.
4. Monitor **Kaskad Full Research Release** and **Kaskad Research Snapshot** for that exact commit.
5. Download the GitHub release assets and run `sha256sum --check SHA256SUMS`.
6. Confirm the release manifest's `source_commit` equals the tagged commit and record the OCI digest/signature from the DAK workflow summary.

The full-release workflow can also be run manually to build a non-published candidate snapshot; a manual run from a branch does not publish a GitHub release.

## 7. What is deliberately not included

- No native desktop/GUI executable, installer, mobile app or production application deployment exists in the current Kaskad contract.
- The K3 wheel is a Python reference library, not the entire Kaskad corpus.
- The static research atlas is a navigation site, not a full interactive mathematical IDE.
- The book volume is in editorial preparation. Its temporary manuscript artifact is not a final PDF/EPUB or public book release.
- No ISBN, DOI, external peer review, scientific priority, or empirical validation is invented by a packaging workflow.

A separate executable application would require a separately reviewed project-scope decision and its own product specification; it must not be smuggled into this corpus release.
