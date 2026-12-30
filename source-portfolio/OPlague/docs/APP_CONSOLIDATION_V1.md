# OPlague — application consolidation standard v1

**Status:** repository-specific integration contract and implementation gate. This document records the current application shape and defines how existing working parts become one coherent product without inventing backend parity.

## Product boundary

OPlague is a read-only hardware inventory and driver-package analysis workbench that turns bounded local inspection into source-attributed evidence.

Consolidation means one user journey, shared contracts and clear module ownership. It does not mean merging unrelated repositories, rewriting working subsystems, or creating a generic `utils` layer.

## Unified application model

- **Input adapters:** Windows PnP inventory, explicit INF/ZIP/UDRV files and saved reports are separate bounded input providers.
- **Inspection core:** Normalize device facts, package metadata, hashes, signatures and hardware identifiers without executing imported material.
- **OPL plans:** The OPL v1 engine validates bounded inspection plans; it is not a general host scripting runtime.
- **Evidence model:** Inspection findings and candidate matches are preserved as local, source-attributed JSON records.
- **Workbench surface:** The packaged Python workbench is the currently documented release path; Rust/Slint crates remain a separately buildable surface until parity is demonstrated.

## Canonical user workflows

1. Choose a device inventory, explicit package file or saved evidence record.
2. Run the relevant bounded inspection adapter and retain source identity and parser warnings.
3. Normalize device IDs, package paths, signer metadata and hashes into the common evidence model.
4. Present exact matches and candidate relationships for manual review; expose unknowns and unsupported fields.
5. Export a local report without changing devices, drivers or system configuration.

## Shared contracts

- Use versioned UDRV, OPL and Evidence Case contracts as domain boundaries.
- All file parsing is path-confined and resource-bounded; imported packages are data, never executable code.
- Keep exact match, candidate match, signed metadata and safety/compatibility verdict as distinct concepts.
- One inspection result shape feeds the Python and Rust UI adapters; do not claim cross-surface parity until tests compare them.
- Stable diagnostic codes preserve file path, entry and source location where available.

## Entry points

- `python oplague_app.py` — packaged Python Workbench.
- `python -m oplague.lang check ...` / `run ...` — OPL inspection plans.
- `python tools/udrv_inspector.py FILE --json` — bounded package inspection.
- `cargo run -p oplague-desktop` — independent Rust/Slint surface.

## State and lifecycle

Keep inspection sessions local and reproducible. Reports are immutable evidence snapshots; new scans create new revisions. No background device mutation or implicit upload is allowed.

## Error and diagnostic contract

Distinguish permission unavailable, unsupported platform, malformed package, resource limit, ambiguous identifier, signature metadata unavailable and adapter failure. Partial evidence must be visibly marked partial.

## Security and side-effect boundary

Read-only by default and by architecture. Never install/remove/enable/disable/load drivers, flash firmware, execute payloads or load inspected DLLs. Signature metadata is not a malware verdict; hash equality is not publisher trust.

## Verification baseline

- `python -m unittest discover -s tests -v`
- `python -m oplague.lang check examples/config-audit.opl`
- `python -m oplague.lang run examples/config-audit.opl`
- `cargo build --workspace`
- `cargo test --workspace`

## Explicit non-goals and unqualified capabilities

- Driver installation or mutation.
- Malware verdicts or compatibility certification from metadata alone.
- Automatic remote updates or telemetry upload.
- Full parity between Python and Rust workbenches before differential tests exist.

## Implementation sequence

1. Inventory every existing command, inspector, parser and UI action; assign one input adapter and one result contract.
2. Unify evidence serialization and diagnostic rendering before touching domain algorithms.
3. Move duplicated presentation into the Workbench while keeping Rust and Python adapters explicit.
4. Add paired fixtures proving both front ends display identical normalized evidence for supported operations.
5. Retire duplicate tools only when the new Workbench covers their documented workflows.

## Acceptance gate

The application is consolidated only when every advertised operation has one owner, one versioned request/result contract, deterministic error behavior, an explicit state/side-effect policy, tests at the module and end-to-end workflow boundaries, and documentation generated from the actual supported entry points. A manifest or architecture document alone is not evidence that a runtime feature has been implemented.
