# Architecture

## Engineering entry points

- [Engineering governance](ENGINEERING_GOVERNANCE_V1.md)
- [Architecture Decision Records](adr/README.md)
- [Mathematical evidence contracts](../math/README.md)
- [Architectural restructuring program](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md)
- [Device and driver transaction architecture](DRIVER_TRANSACTION_ARCHITECTURE_V1.md)

| Stage | Responsibility |
|---|---|
| Inventory | Windows Plug and Play identity, state and current binding |
| Inspect | bounded INF/ZIP/UDRV metadata parsing |
| Validate | path, size, architecture, hash and catalog signature |
| Match | exact Hardware / Compatible ID candidate evidence |
| Plan | expiring device/driver transaction with baseline and affected-object preview |
| Authorize | typed user confirmation, explicit elevation and native C11 request allowlist |
| Apply | fixed Windows PnPUtil argument vectors for supported lifecycle actions |
| Verify | refresh PnP and Driver Store state after the operation |
| Recover | export previous package, constrained rollback and manual recovery evidence |
| Analyze | user-supplied normalized metrics |
| Language | OPL source → tokens → AST → typed IR |
| Report | provenance, unknowns, transaction outcome and recovery reference |

Two paths share evidence but not effects:

- **Inspection path:** OPL source → lexer/parser → typed IR → workspace-confined inspector adapters → evidence report. OPL expressions use a closed interpreter; arbitrary host code is not evaluated. Imported driver payloads are not launched.
- **Management path:** desktop intent → expiring transaction plan → user review and typed confirmation → already-elevated Windows session → native request allowlist → PnPUtil → re-query and audit. The management UI does not let .opl programs invoke arbitrary device writes.

The Python workbench is oplage_app.py, with the correctly named oplague_app.py compatibility entry point. The device-management package owns transaction planning and Windows operations; a dedicated desktop panel provides the controls; the native C11 file validates the bounded mutation vocabulary.

## Package inspection boundary

The bounded INF/ZIP inspector is owned by oplague/inspection.py, separately from the management service. It contains package-size, archive-entry, expanded-size, compression-ratio and INF-size limits. It does not extract or execute package payloads. The management service accepts a regular .inf input, validates its package-local catalog signature and hashes the package tree before staging or installation.

Linux/macOS can inspect saved data. Live PnP and the current transaction backend are Windows-only. There is no firmware, raw device IOCTL, arbitrary registry or device-removal backend in this release.
