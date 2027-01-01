# DAK — Application Modularization v1

**Product boundary:** DAK OS desktop with Mora; DAK Anthem mobile operating system  
**Portfolio task:** `2027-01-01-application-modularization`  
**Status:** canonical target map created; source migration is not yet claimed complete.

## User-facing product

Keep the complete DAK experience intact. The user reaches the product through: DAK OS boot/session entry; Mora desktop session; DAK Anthem mobile boot/session entry. The internal modules below are ownership boundaries, not separately installed apps or disconnected user workflows.

## Canonical module ownership

| Module | Responsibility | Owns | Contract |
|---|---|---|---|
| `platform-core` | Own low-level boot, architecture bring-up, memory, execution and syscall primitives shared only where the same ABI is explicitly guaranteed. | boot protocol, DABI64, memory and execution primitives | DABI64 and boot contracts |
| `system-services` | Own user-space service lifecycle, IPC, capabilities, supervision, security and recovery interfaces. | service registry, IPC, capability grants, recovery | service and capability contracts |
| `device-io` | Own device discovery, driver ABI, I/O routing and hardware-specific qualification boundaries. | driver ABI, device profiles, I/O services | driver and device profile schemas |
| `desktop-mora` | Own the separate desktop product session, desktop shell, windows, workspaces and desktop applications. | desktop session, Mora shell, desktop settings | desktop session contract |
| `anthem-mobile` | Own the independent mobile OS lifecycle, adaptive mobile shell, mobile services, app lifecycle, update and recovery. | Anthem shell, mobile device state, mobile app lifecycle | mobile OS and device-profile contracts |
| `system-distribution` | Own reproducible OS image composition, manifests, signed update packages, release receipts and rollback metadata. | image manifest, package/update receipt, release provenance | system image and update schemas |

Implementation roots currently identified: `src/`, `mora/`, `config/`, `tests/`, `docs/`. Machine-readable ownership is recorded in `config/application-modules.v1.json`.

## Canonical data and compatibility

- Public APIs, ABI, schemas and stable identifiers remain canonical under their current owners.
- DABI64, boot, driver, service, package, IPC and device-profile APIs remain canonical in their versioned contracts; DAK OS and Anthem only share explicitly versioned platform interfaces.
- Kernel/platform state, desktop workspace data, mobile device/profile state, installed packages and user files remain owned by their corresponding OS domains; no cross-platform mirrored authority.
- Desktop Mora settings and Anthem device/user preferences remain separate per product, with common defaults only in a declared shared settings contract.
- Boot/session history, package/update transactions, recovery records, device enrollment and desktop workspace history remain persistent and independently addressable.
- Kernel/build/toolchain revision, boot profile, device class, driver ABI, image hash and update receipt stay attached to system artifacts.
- Old entry points are not renamed or deleted during this initial inventory. Exact aliases are registered only after caller and entry-path discovery; none are guessed.
- Once identified, a legacy name becomes a temporary thin facade to the canonical module. It must not keep independent state or duplicate behavior.

## Migration order

1. Inventory actual files, callers, settings stores, serialized formats, generated outputs and entry points.
2. Consolidate one responsibility at a time behind its canonical public contract.
3. Route known old names through compatibility facades and migrate internal callers.
4. Verify normal, boundary, failure, persistence, restart and recovery parity.
5. Retire superseded implementations and aliases only after every cleanup gate is evidenced.

## Cleanup gate

Do not delete implementation code, user data, content, settings, project files or history in this phase. Physical cleanup requires no live callers, migrated external consumers, passing parity tests, validated persistence, tested rollback and updated builds/CI/docs/packages. Every retirement must record deleted paths, successor module and verification evidence.

The portfolio-wide rules are maintained in [Reaper's modularization standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/APPLICATION_MODULARIZATION_PORTFOLIO_STANDARD_V1.md). The schema is [application-modules.v1.schema.json](https://github.com/Ivan-VHS/Reaper/blob/main/schemas/application-modules.v1.schema.json).

## Existing local task-path compatibility

This repository's current local portfolio workflow still consumes `config/.portfolio/task.json`. It is retained as a temporary compatibility mirror of the canonical root `.portfolio/task.json`; its pre-migration content is archived under `config/.portfolio/history/`. Remove this path only after the workflow and all callers migrate and CI verifies the root path exclusively.
