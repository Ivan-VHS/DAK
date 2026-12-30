# ADR-0001: Device evidence pipeline

- **Status:** Superseded by [managed driver operations v2](../DRIVER_TRANSACTION_ARCHITECTURE_V2.md)
- **Date:** 2026-12-02
- **Scope:** OPlague evidence collection and operation admission

## Context

OPlague originally separated device/package observations from any operation that could change host state. That separation prevented metadata from being mistaken for compatibility or safety approval, but it also left the product without a supported device lifecycle workflow.

## Decision

Keep evidence collection and mutation as distinct effect classes, not as a product-wide capability ceiling. Parsers, package inspection and compatibility analysis remain deterministic evidence producers. Explicit driver/device changes use the managed transaction executor in `oplague/driver_operations.py`.

The executor requires a reviewed plan, an elevated operator session and the exact confirmation phrase. It rechecks package bytes, catalogue signature, exact target identity and the set of affected devices; exports the current package where one exists; invokes the platform adapter without a shell; verifies the result; and records commit, failure, rollback or recovery-required state.

## Consequences

- Evidence remains local, attributable and independently testable.
- A parser or compatibility match cannot trigger a host change.
- Windows PnP operations are available through the supported CLI.
- Other platform backends remain unavailable until implemented and tested; they are not simulated as working.
- Firmware writes and package-payload execution remain outside this transaction service.

## Verification

Run `python -m unittest discover -s tests -v`. Windows integration and rollback qualification must run on disposable Windows VMs before a release claims production recovery coverage.
