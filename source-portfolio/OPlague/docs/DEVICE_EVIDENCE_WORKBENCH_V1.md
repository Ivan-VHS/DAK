# Device Evidence Workbench — eight-stage reconciliation

**Canonical application:** OPlague Device Evidence Workbench  
**Owner:** OPlague  
**Status:** adapted source roadmap based on current inventory, package and evidence modules.

**Recovery limit:** the surviving history preserves the O7–O14 wave labels, but no reliable original item-by-item stage definitions. The eight stages below are a new reconciliation against present source. They must not be presented as verbatim recovery of the former roadmap.

## Adapted stages

| Stage | New application capability | Existing source of truth | Maturity |
|---|---|---|---|
| O7 | Device Inventory & Snapshots | `src/inventory/linux.rs`, `src/inventory/windows.rs`, `src/snapshot.rs` | Existing read-only inventory and snapshot paths |
| O8 | Driver Package Evidence | `src/udrv.rs`, `tools/inf_catalog.py`, `docs/DRIVER_MANAGEMENT.md` | Existing package/INF inspection; unknown constructs remain unknown |
| O9 | Compatibility Evidence | `tools/driver_compatibility.py`, device/INF ID comparison and candidate graph | Existing evidence ranking; not Windows SetupAPI rank or installability proof |
| O10 | Device Registry & History | `tools/device_registry.py`, versioned schemas, snapshot/diff contracts | Existing v1 registry and content-addressed snapshots |
| O11 | Device Telemetry | `docs/GPU_TELEMETRY_BRIDGE_V1.md`, GPU snapshot exporter | Read-only and provider-limited; NVIDIA provider only, missing sensors remain null |
| O12 | Change Plan & Freshness | `tools/dry_run.py`, `docs/DEVICE_CATALOG_AND_DRY_RUN.md` | Existing non-applying plan and tamper/staleness checks |
| O13 | Approved Driver Maintenance | `tools/driver_apply`, operator review, package revalidation and exact confirmation | Narrow Windows install/update path only; not arbitrary installer or firmware execution |
| O14 | Recovery Evidence & Verification | `docs/ROLLBACK_EVIDENCE_V1.md`, archive hash verification, audit receipts | Read-only archive-presence proof; not an executed rollback or restore point |

## Application integration

These are views and workflows inside the existing OPlague app, not new product names, CLI families or replacement repositories:

- Inventory: device list, platform/provider facts, instance identity and snapshot history.
- Package Evidence: parsed INF metadata, package digest, signature evidence and parser coverage.
- Compatibility: candidate ordering with explicit reasons and an unknown state.
- Registry: validated registry, baseline snapshots and exact diffs.
- Telemetry: source-backed sensor values, capture time and provenance; unavailable data stays unknown.
- Plans: read-only install/update/rollback preview plus freshness checks.
- Maintenance: the only write-capable Windows driver path remains a separate reviewed operator action.
- Recovery: verify exact archived package bytes against the baseline digest; do not claim machine restoration.

## Security/effect boundary

The default is read-only inspection. A matching hardware ID is candidate evidence, not trust. A SHA-256 digest proves byte identity, not publisher authenticity. The dry-run plan has `will_modify_system: false` and `execution_supported: false`; only the separate reviewed maintenance path can apply the narrow supported driver operation. No firmware flashing, arbitrary installer payload, driver removal, device disabling, global system mutation or policy bypass is introduced by this stage map.

## Acceptance gates

Each app capability remains separately versioned and testable. Require:
1. platform fixture tests for inventory and normalization;
2. INF parser negative/unsupported-case tests;
3. exact device/INF ID evidence tests;
4. strict schema, snapshot digest and diff tests;
5. provider availability and null-preservation tests;
6. plan tamper/freshness and policy-block tests;
7. Windows-only operator approval, revalidation and postcondition evidence for maintenance;
8. archive hash, symlink and changed-file tests for recovery evidence.

The stages are an application roadmap. They do not promote missing original O7–O14 definitions into historical facts.

## Desktop application integration

The native Slint workbench now binds its inventory summary, device list, PCI/USB counts, warnings and status to the Rust host adapter. The existing pages use the same single MainWindow:

- Overview and bus topology refresh the read-only inventory snapshot.
- Device Registry displays the current inventory detail.
- Package Evidence reports that the INF/package inspection adapter is not yet connected to the UI; it does not simulate an install.
- Latency Evidence reports the ETW/DPC/ISR provider's current availability.
- Snapshot & Recovery exposes explicit local snapshot export and the current history limitation.
- Diagnostics displays real provider warnings from the last inventory pass.

These pages are functional evidence views where a provider exists. Unavailable providers continue to report their state; they do not fabricate measurements or trigger device/driver writes.
