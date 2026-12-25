# Duck / Pytyliki syscall adapter contract v1

**Status:** contract-only; no Pytyliki syscall adapter is connected.  
**Owner:** DAK kernel and capability enforcement.  
**Consumer:** Pytyliki user-space runtime.

## Do not conflate the two ABIs

DABI64 function calls use `R10 = DuckCallFrame*`, `R11 = DuckCallResult*`, return a `DuckAbiStatus` in `RAX`, and use the typed 48-byte frame described in [DABI64 v1](DABI64_V1.md).

The currently implemented DAK kernel syscall path is a separate interface. The C invocation path issues `int 0x80` with the syscall number in `RAX`, up to six scalar/pointer arguments in `RDI, RSI, RDX, R10, R8, R9`, and the result in `RAX`. The source of truth for that active interface is `kernel/src/syscall.c` plus `kernel/core/syscall_policy.c`, not the proposed syscall table in the DABI64 design note.

## Current syscall registry

| Number | Operation | Registry state | Pytyliki adapter |
|---:|---|---|---|
| 1 | `io.write` | Implemented | Not connected |
| 2 | `io.read` | Implemented | Not connected |
| 3 | `fs.open` | Implemented | Not connected |
| 4 | `fs.close` | Implemented | Not connected |
| 5 | `scheduler.yield` | Implemented | Not connected |
| 6 | `process.spawn` | Planned | Disabled |
| 7 | `process.wait` | Planned | Disabled |
| 8 | `ipc.send` | Planned | Disabled |
| 9 | `ipc.receive` | Planned | Disabled |
| 10 | `net.socket` | Planned | Disabled |
| 11 | `net.connect` | Planned | Disabled |
| 12 | `clock.gettime` | Planned | Disabled |
| 13 | `memory.map` | Planned | Disabled |

A registry row is not proof of full syscall safety. In the current code the policy validator checks syscall maturity and pointer/length shape. It does not call `duckos_capability_authorize` or otherwise authorize the operation against a task-bound capability. The current `int 0x80` dispatch also passes the supplied user pointer into VFS after range checks; arbitrary user-memory copying/validation still needs target-specific qualification.

## Activation policy

Pytyliki does not get ambient syscall authority. Every future adapter must:
- receive a scoped handle/token issued for the actual current kernel task;
- be authorized by DAK's capability broker at the privileged boundary;
- validate and safely copy paths and buffers in the active address space;
- enforce per-call transfer limits, deadlines, cancellation and stable error mapping;
- record denials and mutating operations in the audit stream;
- default to deny when a token, service or adapter is stale, missing or unqualified.

The machine-readable contract is `integrations/pytyliki/syscall-adapter.v1.json`. Its `qualified=false` and `execution_enabled=false` values are intentional. No system call is exposed to Pytyliki programs by this contract.

## Promotion gates

1. Select one syscall entry convention and version it. Avoid parallel live syscall tables.
2. Connect kernel-derived task identity and generation-scoped capability authorization.
3. Validate/copy user buffers, paths and descriptors at the kernel boundary.
4. Test allow/deny, stale token, revoked token, resource mismatch, pointer overflow, short I/O and VFS failures.
5. Exercise a user-mode DABI64 process under QEMU and prove that calls cross the real process/kernel boundary.
6. Only then connect the Pytyliki runtime adapter and promote individual utilities.
