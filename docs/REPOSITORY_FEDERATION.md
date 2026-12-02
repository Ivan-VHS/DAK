# DAK repository federation

DAK is the host operating-system repository. Pytyliki, Reaper, OPlague and VentuSample remain independently versioned Engineering Repositories with separate source histories, release cadences, build systems and license notices.

## Source federation is not package distribution

- federation/repositories.v1.json is the existing source-checkout and exact-submodule-pin registry retained for current tooling.
- federation/repository-os.v1.json is the Repository OS lifecycle registry. It records project roles, package-repository targets, channels, lifecycle stages and trust invariants.
- docs/REPOSITORY_OS_V1.md and schemas/repository-os.v1.schema.json define the canonical entity and snapshot contract.

A Git submodule pin identifies a selected source revision. It does not prove that the project was built, packaged, signed, published, installable or integrated into the running DAK kernel.

## Engineering repositories

| Project | Domain | Repository OS role | Boundary |
|---|---|---|---|
| Pytyliki | C11 systems inventory | Read-only observation and verification producer | No remote mutation, package installation or key import |
| Reaper | Language and toolchain | Semantic policy and plan verifier | No repository scanning or privileged execution |
| OPlague | Device and driver evidence | Driver-package evidence adapter | No driver install, load, removal or rollback execution |
| VentuSample | Offline audio content | Reproducible content-artifact producer | Audio packs are not system packages |
| DAK | Operating system | Distribution, activation and recovery consumer | Package manager and filesystem-backed snapshot activation remain future work |

Kaskad is an independent mathematical research corpus and is not a DAK runtime dependency, software package source or part of the Repository OS engineering federation.

## Package repository maturity

No active Package Repository is registered yet. The APT v1 driver is specified as the first reference format; DAK's system package repository, signed indexes, package builder, channel promotion and atomic activation remain planned or specified work. Do not report a package as installable merely because its source repository is pinned.

## Integration and security boundary

Preferred integration order is versioned JSON evidence first, narrow C ABI second and IPC only after DAK has process isolation, capabilities, resource quotas, cancellation and audit. Imported source is not built or executed automatically. Package inspection, package publication, package installation and system activation are separate authority domains.

A successful host-workbench launch is not evidence that a project runs inside the DAK kernel session. Keep user-space tools, host services and kernel subsystems explicitly distinct.

## Reproducibility

Every superproject commit pins exact submodule commits. Update pins intentionally in a reviewed change after upstream tests and license/provenance checks. Do not use branch heads as build inputs. Preserve source history, license files and third-party notices.

The legacy federation validator remains responsible for Git links and .gitmodules. Repository OS registry validation is an additional contract check; it does not replace source federation validation.
