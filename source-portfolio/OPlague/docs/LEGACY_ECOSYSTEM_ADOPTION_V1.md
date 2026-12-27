# Legacy ecosystem adoption — OPlague

This map places the older hardware, driver and inspection ideas into the current OPlague repository. It deliberately does not invent the missing item-level definition of the historical O7–O14 wave.

## Ownership

OPlague is the evidence workbench for device inventory, driver/package inspection, compatibility candidates, signatures, provenance and explicitly approved Windows driver application. Pytyliki remains the owner of general processor diagnostics, system utility commands and bounded measurements. DAK owns privileged OS facilities and service enforcement.

## Existing implementation to reuse

- `src/inventory/linux.rs` and `src/inventory/windows.rs` — platform inventory adapters.
- `src/snapshot.rs` — versioned device snapshot construction.
- `src/udrv.rs` and `schemas/oplage.device-snapshot.v1.schema.json` — driver package evidence and stable exchange boundary.
- `docs/DRIVER_MANAGEMENT.md` — Driver Vault, extraction, revalidation and install/update safety gates.
- `docs/DEVICE_CATALOG_AND_DRY_RUN.md` — catalog and non-mutating plan generation.
- `docs/OPLAG_LANGUAGE_V1.md` and `docs/OPL_LANGUAGE_ROADMAP.md` — declarative inspection language and its separate maturity gates.
- `docs/GPU_TELEMETRY_BRIDGE_V1.md` — sourced GPU telemetry contract and read-only evidence limits.

## O7–O14 recovery

The conversation history preserves the existence of the O7–O14 second-wave roadmap but not a trustworthy enumeration of its requirements. The machine-readable register therefore keeps it as `roadmap_reconciliation_required`. Its items must be reconstructed from original specifications or current source before being accepted into this repository. No invented sub-features are marked implemented.

## Security and effect policy

Inspection, compatibility scoring, package parsing and plan generation are non-mutating. The separate `tools.driver_apply` path is a narrowly scoped Windows operator action for install/update only; it revalidates package and INF digests, current device identity, package audit state, signature evidence, warnings and exact approval text before invoking the fixed Windows utility without a shell.

Do not broaden this path into firmware flashing, arbitrary installer execution, unreviewed driver loading, device removal, silent policy bypass or general system mutation. A matching Hardware ID is a candidate, not a proof of compatibility or trust.

## Cross-repository boundaries

- Pytyliki: host counters, CPU and read-only system diagnostic commands.
- OPlague: device, driver and package evidence; approved Windows driver application.
- DAK: kernel, privileged services, driver ABI and platform authority.
- Reaper: typed contracts and report/plan validation; not device mutation.
- Klipot in DAK: aggregates specialist security reports but does not take ownership of OPlague's inspection implementation.

The machine-readable crosswalk is `ecosystem/legacy-work-adoption.v1.json`.
