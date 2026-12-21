# Ivan-VHS Portfolio Delivery — ten-repository release matrix

**Revision:** 1.0  
**Audit date:** 2026-12-13  
**Canonical machine-readable catalog:** [`distribution/ecosystem-delivery.v1.json`](ecosystem-delivery.v1.json)  
**Shared publisher:** [`.github/workflows/reusable-delivery.yml`](../.github/workflows/reusable-delivery.yml)

## Purpose and ownership

This document defines one release and distribution contract for ten independently owned repositories. It does not flatten their source trees, replace their local build systems, or claim that every product is one executable.

- Each repository owns its source, tests, public interfaces, product-specific build, local release evidence and compatibility policy.
- This repository owns the cross-repository delivery catalog, shared package-manifest format, registry namespace policy and reusable publication workflow.
- **Reaper Studio** is the intended common programming IDE and engineering workspace. It may host code-oriented project adapters after each adapter has a verified contract.
- **Mora** is the Duck desktop and launcher surface. It is not the compiler/IDE runtime and does not confer kernel privileges on hosted applications.
- Kaskad, Kungen and SAM are distinct research, educational and automation products. They are registered as portfolio modules, not misrepresented as programming-language plugins.

The `application` field on each catalog entry is a registry descriptor. It is not proof that the common IDE already loads, executes or updates that module. Runtime adapters, UI routes and end-to-end checks must be delivered and verified separately.

## Repository package matrix

| Repository | Product module | Existing or prepared package | Install mode today | Native system installer |
|---|---|---|---|---|
| `Ivan-VHS/DAK` | Duck OS / Mora | x86_64 ISO, checksums, boot evidence; separate host desktop release | Boot media / host desktop bundle | Not a completed OS installer |
| `Ivan-VHS/Reaper` | Reaper Studio | Windows x64 desktop archive; Python distributions and source | Portable desktop bundle / language package | MSI/MSIX/DEB/RPM/AppImage pending |
| `Ivan-VHS/Pytyliki` | Pytyliki Workbench | Windows x64 archive and native CI artifacts | Portable desktop bundle | MSI/MSIX/DEB/RPM/AppImage pending |
| `Ivan-VHS/OPlague` | OPlague Workbench | Windows x64 archive | Portable desktop bundle; inspection stays read-only by default | MSI/MSIX/DEB/RPM/AppImage pending |
| `Ivan-VHS/VentuSample` | VentuSample | Windows x64 release archive and release manifest | Portable desktop bundle; audio generation is offline-first | MSI/MSIX/DEB/RPM/AppImage pending |
| `Ivan-VHS/Kaskad` | Kaskad Research Workbench | K3 sdist/wheel, research corpus, offline atlas, manifest and checksums | Versioned research archive / Python install | Not applicable to the corpus |
| `Ivan-VHS/Ynifed` | Ynifed Workbench | Windows x64 archive, Python sdist and wheel | Portable desktop bundle / Python package | MSI/MSIX/DEB/RPM/AppImage pending |
| `Ivan-VHS/MEMENTO` | MEMENTO RIFT Workbench | Windows x64 Qt desktop archive | Portable desktop bundle | MSI/MSIX/DEB/RPM/AppImage pending |
| `Ivan-VHS/SAM` | SAM | Linux x86_64 CLI archive, Windows x64 CLI archive, source archive | Portable CLI bundle | DEB/RPM/MSI/MSIX pending |
| `Ivan-VHS/Kungen` | Kungen Digital Handbook | Offline static handbook ZIP, release manifest and checksums | Extract and open `index.html` | Not applicable to the handbook |

A ZIP or TAR archive is a package, not a native OS installer. The catalog records the distinction explicitly. Installer formats remain planned until packaging, dependency collection, install/upgrade/uninstall behavior, signing and rollback are tested on their target operating systems.

## Common user-space installer

The shared installer core is `tools/ivhs_portfolio_installer.py`. It accepts local ZIP and TAR.GZ packages, checks the caller-supplied SHA-256, rejects path traversal, symbolic links, hard links and special archive entries, then installs into a versioned directory under the user's data folder. An active-version pointer is updated atomically; older versions are preserved.

Example:

```bash
python tools/ivhs_portfolio_installer.py install \
  --archive ./Reaper-Studio-windows-x64.zip \
  --project reaper \
  --version 0.2.0 \
  --sha256 <64-lowercase-hex-digest>
```

Use `python tools/ivhs_portfolio_installer.py list` to inspect installed versions and `activate --project reaper --version 0.2.0` to switch the active version. The optional `--root PATH` argument must appear before the subcommand when a custom user-space package directory is needed.

The installer is deliberately unprivileged: it does not download packages, execute installed binaries, write to system directories, install drivers, modify boot media or delete previous versions. SHA-256 comparison detects corruption but does not establish publisher identity; verify the signed DAK delivery provenance before treating a package as trusted. This CLI is the common installation core; a verified Mora/Reaper Studio UI handoff still requires a separate adapter and end-to-end UI test.

## Common application and consolidation layer

The portfolio has two different shared surfaces, with separate responsibilities:

- **Reaper Studio** is the common engineering IDE for code-oriented repositories. Each language/toolchain remains an adapter with its own compiler, diagnostics, tests and build contract; the IDE does not claim to compile every project merely because it appears in the catalog.
- **Mora Commons inside Mora** is the desktop catalogue and user-facing workbench surface. DAK owns the external-workbench index in `federation/mora-external-workbenches.v1.json`; each upstream repository owns its `integrations/mora/workbench.v1.json` contract.

The Mora registry now describes nine peer workbenches: Reaper, Pytyliki, OPlague, VentuSample, Kaskad, Ynifed, MEMENTO, SAM and Kungen. The four core code/audio workbenches have existing native integration contracts. The five other peers are **panel-only and not activated**. The native Mora application catalogue reads those five descriptors and displays non-launchable cards with their repository identity and an explicit inactive state. The panel contracts are offline/read-only by default, and no new external process launch, remote fetch or automatic merge permission is granted.

The common installation core is available as a CLI in this PR. It is not yet a graphical Mora installer, a Reaper Studio UI integration, or a verified live launch adapter for every peer. A native adapter must be reviewed separately, resolve only to a local trusted package, require a user gesture, and pass the existing no-shell/package-boundary tests before it becomes launchable.

## Release pipeline

```text
repository source + exact commit
        |
product-specific build, tests and smoke checks
        |
named GitHub Actions artifact
        |
DAK reusable delivery workflow
        |
profile + repository + SHA + version + channel validation
        |
release manifest + SHA-256 checksums
        |
immutable OCI package in GHCR
        |
Sigstore signing / GitHub build provenance
        |
optional mirrors + signed channel feed
```

The reusable delivery workflow refuses an unregistered project, a profile/repository mismatch, an unsupported channel, a malformed source SHA, or an already-used immutable package tag. Stable publication additionally requires the protected release environment, Vault Transit signing and all three configured mirrors.

## Delivery channels

- **nightly:** verified development artifacts from the default branch; mutable channel pointer and short retention.
- **beta:** versioned pre-release artifacts; keyless Sigstore signing.
- **stable:** production artifacts; requires environment approval, Vault-backed signing and three distinct object-store mirrors.
- **research:** immutable, provenance-preserving research or handbook snapshots; long retention and explicit version selection.

Kaskad and Kungen use the research channel. Their archives must preserve source version and checksums; they do not get a fake application updater or a fake executable installer.

## External provisioning still required

The delivery workflows are repository code. They do not create cloud infrastructure or secrets. Production publication remains blocked until the following external configuration is actually provisioned and verified:

1. Three independent HTTPS S3-compatible buckets in distinct regions.
2. HashiCorp Vault JWT/OIDC authentication, KV v2 and Transit.
3. Ten repository-bound OIDC roles and one operator role.
4. Ten non-exportable per-project Transit signing keys.
5. Least-privilege per-project object-store credentials.
6. GitHub repository variables, protected environments and release approvals.

No credentials or private signing keys belong in repository files.

## Acceptance gates

A repository is release-ready only when its own build workflow completes successfully on the exact source commit, its named artifact exists, the artifact can be installed or extracted according to its declared mode, its checksum validates, and the DAK reusable publisher accepts the repository profile. A green documentation build alone is not application-build evidence.

The portfolio is not described as fully integrated until Reaper Studio has tested adapters for the code-oriented modules, Mora has a verified launcher contract, and cross-repository smoke tests cover each advertised handoff. Until then, registry presence means **catalogued**, not **runtime-integrated**.
