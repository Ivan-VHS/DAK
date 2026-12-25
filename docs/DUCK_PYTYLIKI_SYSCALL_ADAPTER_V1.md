# Duck / Pytyliki syscall adapter contract v1

**Status:** contract-only; no Pytyliki syscall adapter is connected.  
**Owner:** DAK kernel and capability enforcement.  
**Consumer:** Pytyliki user-space runtime.

## Keep the three boundaries separate

1. **DABI64 function-call ABI:** native compiled functions enter with `R10 = DuckCallFrame*`, `R11 = DuckCallResult*`, return `DuckAbiStatus` in `RAX`, and use the typed 48-byte frame described in [DABI64 v1](DABI64_V1.md).
2. **Generic kernel syscall registry:** the C path in `kernel/src/syscall.c` currently uses `int 0x80`, syscall number in `RAX`, arguments in `RDI, RSI, RDX, R10, R8, R9`, and result in `RAX`. Its registry is described below.
3. **Early DABI64 Ring-3 smoke process:** `kernel/arch/x86_64/dabi64_syscall.S` and `kernel/process/user_process.c` contain a separate single-shot supervised user process path. Its `int 0x80` contract currently supports `console.write` (number 1; RDI=stream 1, RSI=buffer, RDX=byte count up to 512) and `process.exit` (number 2; RDI=exit status). This path is not interchangeable with the generic registry's meaning for numbers 1 and 2.

## Generic kernel syscall registry

| Number | Operation | Registry state | Pytyliki adapter |
|---:|---|---|---|
| 1 | `io.write` | Implemented in generic dispatcher | Not connected |
| 2 | `io.read` | Implemented in generic dispatcher | Not connected |
| 3 | `fs.open` | Implemented in generic dispatcher | Not connected |
| 4 | `fs.close` | Implemented in generic dispatcher | Not connected |
| 5 | `scheduler.yield` | Implemented in generic dispatcher | Not connected |
| 6 | `process.spawn` | Planned | Disabled |
| 7 | `process.wait` | Planned | Disabled |
| 8 | `ipc.send` | Planned | Disabled |
| 9 | `ipc.receive` | Planned | Disabled |
| 10 | `net.socket` | Planned | Disabled |
| 11 | `net.connect` | Planned | Disabled |
| 12 | `clock.gettime` | Planned | Disabled |
| 13 | `memory.map` | Planned | Disabled |

A registry row is not proof of full syscall safety. The generic syscall policy currently checks maturity and pointer/length shape; it does not authorize each operation against a task-bound scoped capability through the kernel capability ledger/broker. The dispatcher currently passes user pointers into VFS after bounded checks. This legacy/generic path must not be used by a new Pytyliki I/O adapter.

## Early DABI64 smoke process

The DAK source also contains an early single-process Ring-3 smoke path:
- its hardware frame is validated against the current process address space;
- the process loader maps bounded ELF segments and a user stack;
- console writes are capped at 512 bytes and validated page-by-page as user-readable before the serial backend reads them;
- the supervisor stores two static capability bits: `DAK_USER_CAP_CONSOLE_WRITE` and `DAK_USER_CAP_PROCESS_EXIT`;
- process identity is fixed to PID 1, generation 1, and the smoke runner is single-shot.

This is a useful first process-boundary fixture, but it is **not** the general DAK capability ledger. It has no per-process handle table, revocable scoped token, quota reservation, or capability-broker call at syscall dispatch. The source is not yet QEMU qualification evidence by itself. The machine-readable descriptor is `dabi64_smoke_process`; its `qualified=false` and `execution_enabled=false` are intentional.

## Activation policy

Pytyliki receives no ambient syscall authority. Every future adapter must:
- use a versioned, unambiguous syscall ABI chosen by DAK;
- resolve the current kernel task and generation internally; never trust a PID/principal supplied from user memory;
- authorize a scoped operation through the DAK capability ledger at the privileged boundary;
- validate and safely copy user buffers and paths using the current address space;
- enforce transfer limits, quotas, deadlines, cancellation and stable error mapping;
- audit denials and mutations;
- default to deny when a token, service or adapter is stale, missing or unqualified.

The two-bit single-shot smoke process is not a substitute for this production authorization path.

## Promotion gates

1. Freeze which syscall entry is the supported runtime boundary; remove ambiguous duplicate numbering.
2. Introduce a process-owned capability handle table backed by the kernel capability ledger and generation-scoped task identity.
3. Move authorization into the live dispatcher and perform safe user-memory copies there.
4. Test allow/deny, missing/revoked/expired/stale capability, wrong resource generation, pointer overflow, short I/O, VFS failures and quota exhaustion.
5. Run an actual DABI64 user process under QEMU and prove that generated Pytyliki code crosses the process/kernel boundary.
6. Only then connect Pytyliki runtime host adapters and promote individual utilities.
