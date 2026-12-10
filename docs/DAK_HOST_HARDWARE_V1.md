# DAK Native Hardware Services v1 — historical contract

**Status:** superseded by [DAK host hardware management v2](DAK_HOST_HARDWARE_V2.md).

This v1 document described an earlier host-desktop milestone. Its product-wide inventory-only and package-management exclusions are no longer the current contract. The present Windows capabilities, operator permissions, transaction journal, recovery semantics and remaining limitations are documented in v2.

The following boundaries remain valid: telemetry collection itself is observational; device actions require explicit operator approval and OS privileges; host-side SetupAPI/PnPUtil adapters are not kernel-owned DABI64 services; and no firmware flashing or general-purpose kernel driver loader is claimed.
