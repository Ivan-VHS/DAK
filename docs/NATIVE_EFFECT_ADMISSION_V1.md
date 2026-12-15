# DAK Native Effect Admission v1

**Modules:** `kernel/core/effect_policy.h` / `effect_policy.c`  
**Authority source:** generation/epoch capability ledger.

## Rule

A Reaper source effect is a static declaration of a requirement. It is never a capability token. Every privileged host operation must map to one concrete operation and resource/right, then reserve against a DAK-issued capability before execution.

## Operation mapping

The policy maps concrete operations such as:
- `filesystem.read` → storage / READ;
- `filesystem.write` → storage / WRITE;
- `network.receive` / `network.send` → network / READ or WRITE;
- `process.spawn` and `native.invoke` → process / EXECUTE;
- `device.read` / `device.write` → device / READ or WRITE;
- `memory.allocate` / `memory.release` → memory / WRITE or MANAGE;
- synchronization and unsafe control → separately declared event/device rights.

## Admission lifecycle

1. Resolve the operation requirement.
2. Reserve the exact capability for principal, resource type, object ID and object generation, rights, range, sequence and current time.
3. Execute the host operation only after a successful reservation.
4. Commit actual usage or abort the reservation on a failed operation.
5. Reject replayed sequence numbers, exhausted quotas, stale generations and absent grants.

## Security boundary

This policy only protects host paths that actually call the reservation API. A backend or driver that performs privileged I/O directly bypasses the policy and is not compliant. The final integration gate is a repository-wide call-site audit proving that every privileged operation routes through this admission point.
