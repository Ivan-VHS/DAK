# NEXT-10 — DAK identity migration

Task: `dak-identity-migration-v1`  
Repository: `Ivan-VHS/DAK`  
Implementation branch: `feat/duck-ring3-dabi64-first-process-20261219`  
Parent work: [PR #681](https://github.com/Ivan-VHS/DAK/pull/681)

## Known, inferred and unknown

**Known:** the English, Russian, Ukrainian and Chinese root READMEs now identify the operating system as **DAK**. The source tree still contains old product spellings in paths and historical/current documentation. The first-party loader path is still visible as `duckboot/`; the planned canonical path is `dakboot/`.

**Known:** public C headers, native ABI declarations and serialized v1 schemas contain established identifiers such as `duckos_*`, `DUCKOS_*`, `DuckValue` and schema IDs containing `duckos`. These are compatibility contracts, not safe candidates for blind replacement. The migration script now preserves those names and their protected include/schema/federation paths until versioned aliases exist. `DuckStory` is also preserved as a distinct product name.

**Selected naming:** product = `DAK`; first-party UEFI loader = `DAKBoot`; lowercase source/import prefixes = `dak`; command entry points = `dak` / `dak-tools` / `dak-services`. Mora, Potreby, Reaper, Pytyliki and DuckStory remain distinct product/project names.

**Measured path inventory:** the current recursive Git tree contains 6,637 tracked paths; 397 path names include `duck` (case-insensitive), including 21 loader-related paths. This is a path-name inventory, not a full text scan of every file or downstream repository. A complete repository-wide rename cannot be claimed until the remaining paths/content are classified and all affected builds pass.

## Ten-step rolling horizon

| # | Stage | Dependency / reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Record canonical identity and migration policy | Avoid conflicting product names and accidental renames of unrelated projects. | Task record and this forecast define DAK, DAKBoot, A/B/C decisions and compatibility rules. | Keep separate brands and v1 external contracts intact. | High | Recorded |
| 2 | Rename the first-party bootloader source tree to DAKBoot | Loader paths and public diagnostics still use DuckBoot. | Canonical `dakboot/` source tree; C, headers, assembly, CMake, ISO build and tests all use DAKBoot names. | Change all source/include references atomically; preserve boot envelope layout and version. | High | Ready |
| 3 | Migrate boot-image markers and configuration | QEMU and release evidence use boot markers to prove the tested path. | BIOS/UEFI logs, config filename, volume metadata and tests use DAK markers consistently. | Preserve machine-readable marker semantics; update producers and consumers together. | High | Pending |
| 4 | Add canonical DAK user-space service package and command | Current Python package and state directory use DuckOS naming. | `dak_services` import/CLI works; old import path remains a tested compatibility shim. | Avoid losing relative module imports and existing state data. | High | Pending |
| 5 | Add canonical DAK system-tools package and executable | Packaging metadata and command names still advertise DuckOS. | `dak_tools` and `dak-tools` are installable; old entry point is an explicit compatibility alias. | Keep entry-point collisions and package discovery under test. | Medium | Pending |
| 6 | Migrate package, sandbox, service and desktop launch paths | Paths and systemd IDs are part of scripts and installed systems. | New DAK paths are used by packaging/build; old paths are either migrated or intentionally aliased. | Keep rollback and existing user data paths readable. | Medium | Pending |
| 7 | Version DAK-native public header/schema names | Public ABI and v1 schema names may be consumed externally. | DAK-prefixed declarations and schema v2 are added with v1 adapters and layout/semantic tests. | Never silently change layout, numeric IDs, JSON keys or syscall values. | Medium | Pending |
| 8 | Update architecture docs, catalogs, workflow titles and generated manifests | Current documentation includes inconsistent old product spellings. | All current product-facing documents and build metadata use DAK; historic evidence is labeled historical. | Preserve provenance and old release evidence verbatim where it records an actual past artifact. | High | In progress |
| 9 | Enforce naming with automated stale-reference audit | Manual cleanup can miss hidden imports, filenames and path triggers. | A validator scans tracked files and paths; any legacy match must be an allowlisted compatibility/historical reference; tests and CI gate pass. | Allowlist must be narrow, reviewed and carry a removal reason. | High | In progress |
| 10 | Sync downstream consumers and qualify release artifacts | DAK identity is ecosystem-wide, not a repository-only text edit. | Dependant repositories, pinned submodules, release metadata, ISO labels and installed package names align; BIOS/UEFI and host test evidence is green. | Do not publish or merge until compatibility and firmware evidence is complete. | Medium | Pending |

## Verification truth

- **Created:** canonical identity decision, a compatibility-safe migration tool and regression tests for product-name, ABI-token and path preservation.
- **Verified in source:** English/Russian/Ukrainian/Chinese root READMEs now display DAK; the migration tool preserves DuckStory and public v1 ABI/schema identifiers rather than rewriting them blindly.
- **Measured:** 6,637 tracked paths; 397 legacy-spelled path names, including 21 loader-related paths. The scan measured names only; it did not claim to inspect every file's contents.
- **Not claimed:** repository-wide rename, DAKBoot source-path migration, complete ABI v2 aliasing, downstream consumers migrated, successful full build, successful BIOS/UEFI test or production readiness.
- **Acceptance rule:** only report a full rename after classifying every remaining path and content match, reviewing compatibility references, and running the affected host, packaging and firmware tests on the exact target SHA.
