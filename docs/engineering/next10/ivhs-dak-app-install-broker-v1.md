# IVHS / DAK Application Broker — NEXT-10

**Owner:** Ivan-VHS/DAK  
**Branch:** feature/ivhs-app-install-broker-v1  
**Primary owner:** DAK OS-specific integration and enforcement  
**Primary language:** Reaper contract/policy; C11 native validation anchor; Python host compatibility adapter  
**Outcome:** A user-space DAK package broker consumed by IVHS-Installer, with attestation verification, host target enforcement, explicit per-package approval, bounded archive extraction, atomic version state and rollback.

## Known / Inferred / Unknown

### Known
- DAK's AUR C11 core performs system image A/B update transactions and is not an application package installer. It delegates trust, persistence, slot writes and boot-control to platform callbacks.
- native/pkg/duckpkg.py is a host-independent file-store prototype. Its documentation explicitly says its SHA-256 manifest is not publisher authentication and it is not a privileged production package manager.
- MORA's native Qt launcher uses QProcess, a fixed manifest allowlist, path resolution inside the DAK package root, and user-initiated launch. Browser panels cannot launch host processes.
- DAK currently has Linux x86_64 and Windows x64 host application build jobs. The host desktop is Qt 6; the kernel remains experimental and is not a target for user-space app packages.
- Reaper owns cross-project package orchestration; DAK owns host/OS-specific install policy and enforcement. The DAK language profile requires a meaningful C implementation anchor for executable source changes.

### Inferred
- A separate app-broker core is safer than adapting the OS A/B update state machine or extending the unsigned native/pkg prototype into privileged installation.
- GitHub artifact attestations can authenticate first-party release builds; DAK can verify them with the GitHub CLI and exact repository identity before package placement.
- Default installation should remain per-user and should not invoke host package managers or elevation. OS package formats can be added later through narrowly scoped platform adapters.

### Unknown
- Whether each publishing repository has the required public GitHub artifact-attestation entitlement and its release workflows can be updated to grant OIDC/attestation permissions.
- Whether MORA's current native launcher catalogue can discover installed registry entries without a separate UI/API update.
- Native OS shortcut/signing/notarization policy for Windows and macOS packages.

## Rolling ten-stage horizon

| # | Stage / outcome | Dependency | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect AUR, package-store, MORA launcher, DAK language profile and release CI | None | Existing ownership and safety limits recorded | Similar naming hides distinct package/update semantics; keep boundaries separate | High | Verified |
| 2 | Define DAK app manifest, host target and approval contracts | 1 | Versioned schema; exact app/repo/target/digest binding | Caller metadata is untrusted; validate every field | High | Ready |
| 3 | Implement C11 app-install admission policy | 2 | Exact host, digest, release sequence, epoch and payload bounds tested | No publisher key configured; signature attestation required at host adapter | High | Ready |
| 4 | Implement DAK host package broker | 2, 3 | Per-user roots, GitHub attestation check, typed approval and no-shell process boundary | Missing gh/attestation must fail closed; never claim signed status on checksum alone | High | Ready |
| 5 | Implement bounded archive staging, atomic version registry and rollback | 3, 4 | Path/link/bomb checks, durable state and rollback regression tests | Filesystem atomic replace differs; use same-volume staging | High | Ready |
| 6 | Expose DAK CLI/service contract for IVHS-Installer | 4, 5 | JSON request/response, allowlisted command, negative approval tests | Running a separate broker executable is a capability boundary; never use shell=True | High | Ready |
| 7 | Add MORA installed-app discovery/launch handoff | 6 | Native launcher resolves installed paths under DAK user root and still requires explicit launch | Existing catalogue is static; first stage may expose list/registry bridge only | Medium | Ready |
| 8 | Add signed provenance to first-party release assets and publish Linux/macOS alongside Windows where qualified | 1, 6 | Per-platform build, smoke tests, SHA256SUMS, attestation and release asset matrix | Product toolchains differ; unsupported targets stay unavailable | Medium | Ready |
| 9 | Connect IVHS catalog/download flow to the DAK broker and enforce verified provenance | 6, 8 | Full plan→download→attest→approve→install→list→rollback integration test | Reaper PR branch may not be merged yet; keep an adapter-contract versioned handshake | High | Ready |
| 10 | Run DAK/Reaper CI, review changed paths, update docs and open DAK PR | 3–9 | CI results, clean diff, draft PR and precise supported-platform matrix | Hosted CI availability and branch protection; do not bypass | High | Ready |

## Safety invariants

- AUR system-slot transactions stay separate from user-space app installation.
- User-space installation never elevates, alters services, installs drivers, writes firmware or executes package scripts.
- GitHub attestation verification must succeed for the exact source repository and asset before installation. SHA-256 alone is not publisher authentication.
- Approval is interactive and bound to the exact app ID, version, platform target, repository and artifact digest.
- All packages install beneath the current user's DAK application-data root; symlinks, hardlinks, devices, traversal and special files are rejected.
- Unknown targets, unsupported package types, missing attestations, missing C policy library, invalid digests and missing approval fail closed.
- Current and previous immutable versions remain available for rollback.
- MORA launches only registered binaries under the installed app root with its existing user-confirmed QProcess allowlist. The package broker never auto-launches after install.

## Execution record

- DAK repository reconnaissance completed.
- No DAK application-install bridge exists. AUR is a system-image update core and is not reused.
- DAK branch created; first ready work is the C11 admission ABI and DAK Python broker.