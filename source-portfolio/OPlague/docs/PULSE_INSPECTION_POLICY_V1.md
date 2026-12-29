# Pulse inspection policy v1 — OPlague

**Contract:** `vhs.pulse-contract.v1`  
**Status:** read-only policy validator implemented; no device executor or driver-control backend.

OPlague may consume only the inspection portion of a Pulse plan. It does not implement the generic driver-write capability model and must not become an authority broker for privileged device changes.

## Allowed inspection capabilities

- `device.identity.read`
- `device.status.read`
- `device.telemetry.read`
- `driver.package.inspect`
- `driver.package.hash`
- `driver.signature.verify`

Device reads require an exact normalized device-ID allowlist. Wildcards and broad device selectors are rejected. Package inspection remains subject to the existing UDRV resource caps: 4 MiB manifest, 10,000 entries, 512 MiB per file and 2 GiB aggregate declared payload.

## Always denied

Driver install/remove/load/unload/enable/disable, firmware writes, register writes, MMIO/DMA submission, IRQ registration, reset, clock/voltage/power-limit changes, package extraction and network operations are not capabilities in this policy. A policy declaration never executes an action.

## Implementation

- `tools/pulse_driver_policy.py` validates the schema, exact target, capability allowlist, device IDs, resource limits and explicit false side-effect flags.
- `tests/test_pulse_driver_policy.py` covers exact allowlists, wildcard denial, privileged capability rejection, budget caps and side-effect invariants.

The result is an admission record for read-only inspection only. It is not a compatibility verdict, driver certification or authorization to mutate a host.
