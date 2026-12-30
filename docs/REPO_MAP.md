# DAK Repository Map

DAK is the operating-system integration host. It uses one system graph while
keeping kernel privilege, native ABI contracts, user-space services, desktop
presentation and source-portfolio ownership separate.

## Product path

```text
Boot / platform
    ↓
Kernel
    ↓
DABI64 + native contracts
    ↓
User-space services
    ↓
Mora desktop and session
    ↓
First-party apps / utilities / external workbenches
```

## Canonical layers

| Layer | Owns | Does not imply |
|---|---|---|
| Boot and platform | Handoff validation, architecture setup, early memory ownership | A complete hardware boot path on every target |
| Kernel | Privileged mechanisms, memory, interrupts, scheduling, processes, VFS and syscalls | User-space application behavior |
| DABI64 and native contracts | Stable application, service, device and capability boundaries | Every declared API has a complete implementation |
| User-space services | IPC, files, settings, packages, notifications and lifecycle | Ambient authority for applications |
| Mora | One desktop/session shell and system overview | A browser preview being a native kernel session |
| Apps and workbenches | Focused application behavior behind manifests and service APIs | Kernel or driver ownership |

## Source-portfolio ownership

The upstream trees are pinned in `federation/repositories.v4.json` and
materialized under `source-portfolio/`. Their presence provides inspectable
source and provenance, not automatic execution or native integration.

| Project | Responsibility |
|---|---|
| Pytyliki | Host-side processor and hardware evidence |
| Reaper | Language and compiler semantics |
| OPlague | Host device and driver lifecycle tooling |
| VentuSample | Audio and DSP |
| Kaskad | Mathematical research |
| SAM | Repository delivery and merge policy |
| Potreby | Native game source |
| DIND | Reaper-native creative production work orders |

## Integrity entry points

- `python tools/project_atlas.py validate` checks the Atlas manifest and paths.
- `python tools/project_atlas.py check` checks committed Atlas HTML consistency.
- `python tools/federate_repositories.py status --json` inspects source snapshots.
- `python tools/dak_system_lens.py --strict` joins repository-level checks.
- `python -m unittest tests.test_dak_system_lens tests.test_repository_federation -v`
  runs the focused Python contract tests.

Component maturity remains evidence-based: specified, implemented, tested,
integrated or release-verified. This map is not a substitute for those proofs.
