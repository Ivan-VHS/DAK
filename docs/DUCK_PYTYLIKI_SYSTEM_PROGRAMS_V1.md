# Duck — Pytyliki system-program integration v1

**Integration status:** 563 contracts indexed; no system utility executable is installed or enabled.  
**Canonical implementation owner:** `Ivan-VHS/Pytyliki`  
**OS integration owner:** `Ivan-VHS/DAK`

## Delivered boundary

DAK has a versioned index containing 563 unique Pytyliki system-program IDs and a contract pointing to the canonical catalogue. The local index is an ID projection; names, purposes, capability requirements and source maturity remain canonical in the Pytyliki repository.

The index is intended for package-manager discovery at:

`/usr/share/duck/catalogues/pytyliki-system-programs.v1.json`

This revision registers catalogue metadata only. It does not install executables, add runnable commands, start background services or connect the 563 entries to the kernel.

## Compiler maturity

Pytyliki now has an initial executable host compiler slice:
- source checking and typed IR v1 with an independent verifier;
- x86_64 DABI64 assembly emission for pure scalar `i64.add/sub/mul/div`;
- ELF64 ET_REL assembly and a host call-frame smoke harness;
- a partial scalar runtime-reference ABI for values, structured errors, borrowed byte views, fuel/memory accounting and call-depth bounds.

This supports the compiler's first verified code-generation boundary, not the 563 OS utilities. Branches/loops, general function-call lowering, object ownership, the complete runtime value/error model, a production allocator, linker/loader integration and in-kernel process execution are not qualified yet.

The generated host smoke object is not a final DuckOS executable. Final DAK linking and loader checks, including `EI_OSABI=0xD5`, remain separate gates.

## Syscall and capability boundary

DABI64 function calls (`R10` call frame, `R11` result) are separate from the active kernel syscall interface. The current DAK kernel C path uses `int 0x80`; the live syscall registry currently implements `io.write`, `io.read`, `fs.open`, `fs.close` and `scheduler.yield`. Process, IPC, network, clock and memory numbers are planned.

The current syscall policy validates syscall maturity and pointer/length shape; it is not yet connected to the capability broker for per-task authorization. The Pytyliki syscall adapter is therefore `not_connected`, `qualified=false` and `execution_enabled=false`. No compiler-generated syscall is enabled by the current backend.

## Install and execution policy

- The DAK package index remains catalogue-only.
- Imported source is never run during catalogue ingestion.
- Catalogue metadata never grants a capability.
- No Pytyliki executable is installed and no new system service is started.
- MMIO writes, DMA mapping, firmware writes and kernel-module loading remain disabled.
- Filesystem repair, package installation, service restart and shutdown require a separately authorized operation and recovery plan.

Every future executable needs a digest, trusted provenance, ABI declaration, resource budget, sandbox profile, health contract, typed errors and rollback behavior. Every host effect must be authorized at the DAK kernel/service boundary, not by a source annotation or catalogue row.

## Release gates

1. Complete Pytyliki control flow, function-call lowering and runtime value/error/ownership ABI.
2. Integrate a deterministic Duck linker/loader and prove process startup under QEMU.
3. Freeze the kernel syscall interface, connect current-task identity and scoped capability authorization, and qualify safe user-buffer handling.
4. Add typed Pytyliki adapters for actual implemented DAK syscalls; keep planned calls disabled.
5. Promote utilities individually with positive/negative, boundary, sandbox, cancellation, timeout, recovery and QEMU behavior evidence.
6. Pin the canonical Pytyliki commit and produce reproducible target artifacts before any Duck release.

A catalogue row, successful compiler build or host smoke test is not proof that a system utility is integrated or safe to execute.
