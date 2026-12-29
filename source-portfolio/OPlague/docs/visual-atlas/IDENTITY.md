# OPlague — Identity Profile

## Product truth
The current README describes OPlague as **read-only hardware inventory and driver-package analysis**. It collects local device metadata, inspects bounded driver-package inputs and records source-attributed evidence. The control-center guide also says installation and modification of drivers are not performed.

## Visual identity: Evidence Inspection Bench
- **Metaphor:** a forensic inspection bench with labeled specimen trays, a magnifier and chain-of-custody tags.
- **Palette:** Deep Petrol `#0E2024`; Inspection Mint `#6FC1A8`; Oxide `#D85B3D`; Evidence Paper `#D5E0DC`; Seal Amber `#E5B45B`.
- **Geometry:** specimen windows, bounded rectangles, locator rings, file-entry strips and provenance connectors.
- **Typography:** condensed sans for case titles; monospaced labels for paths, hashes and metadata.
- **Graphic signature:** a magnifier over a three-part evidence tray: device, package, receipt. The magnifier indicates inspection, not repair.

## Verified product map
- **Read-only workflow:** Device Inventory → Package Inspection → Identifier Matching → Signature Metadata → Evidence Record.
- **Named tools:** `tools/oplague_cli.py`, `tools/pnp_inventory.py`, `tools/udrv_inspector.py`, `tools/evidence_case.py`.
- **Desktop surface:** `apps/desktop/src/main.rs` and `ui/app.slint` are present; the README describes the Rust/Slint desktop as separately buildable.
- **Repository areas present:** `src/`, `tools/`, `tests/`, `apps/`, `ui/`, `oplague/`, `oplage/`, `schemas/`, `security/`, `scripts/`, `docs/`, `data/`.
- **Workflow files present:** `.github/workflows/ci.yml`, `desktop-build.yml`, `codeql.yml`, `device-catalog-tests.yml`, `docs.yml`.

## Documentation discrepancy to resolve
`ARCHITECTURE.md` describes a broader staged device-lifecycle model that includes authorization and apply operations. The current `README.md` and `CONTROL_CENTER.md` explicitly describe a read-only inspection scope and say driver installation/modification is not performed. This visual identity and atlas follow the current user-facing README/control-center boundary and **do not depict install, disable, update or rollback functionality as implemented**. The source-of-truth conflict should be reconciled separately.

## Accuracy boundaries
- A driver signature or identifier match is evidence, not a safety or compatibility guarantee.
- Workflow presence is not a successful run; no test count, coverage rate or security verdict is invented.
- Device inventory and package inspection are not represented as driver installation or repair.

## Asset isolation
OPlague's inspection-tray geometry, petrol/mint/oxide palette and specimen-label visual language belong only to OPlague.

## Evidence reviewed
`README.md`, `CONTROL_CENTER.md`, `ARCHITECTURE.md`, repository tree on `main`, and the listed workflow files. Default branch: `main`.
