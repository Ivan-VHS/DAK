# Reaper Systems ABI v1 (DAK-owned)

Status: experimental, host-validated metadata contract. This is not a claim that
Reaper's source frontend already supports all listed constructs.

The first integration slice defines a DAK-owned C11 ABI boundary for compiler
and module metadata:

- fixed-width scalars, pointer/slice/array descriptors, struct field layouts,
  and enum discriminants;
- duplicate/unresolved type detection, array extent checks, field bounds,
  alignment and overlap checks, and by-value recursion rejection;
- memory-region descriptors with address-space, memory kind, permissions,
  ownership generation, pinning, DMA/MMIO restrictions, and W^X policy;
- a bounded request validator for the currently implemented DAK x86-64
  `int $0x80` syscall table (`write`, `read`, `open`, `close`, `yield`).

The validator checks metadata and request shape only. It does not prove that a
user pointer is mapped or safe to dereference. That remains the job of the
kernel's address-space and copy-in/copy-out layer.

## ABI separation

Reaper DABI64 function calls use R10 (call frame), R11 (result), and RAX
(status). DAK syscalls use `int $0x80`, with RAX as syscall number and RDI, RSI,
RDX, R10, R8, R9 as arguments. These are intentionally separate contracts.

## Current boundary

The current Reaper native backend emits a constrained scalar subset through
HIR/MIR/LIR to DABI64 assembly. The existing `dak_assemble.py` helper uses a
host assembler to create and validate ELF64 ET_REL objects, then marks the DAK
OSABI and requires the DAK ABI note. It is not yet a compiler-owned ELF object
writer or a complete freestanding backend.

The new metadata validator does not add source-language syntax or lowering for
user structs/enums, pointer/slice values, ownership/borrowing, modules,
atomics, MMIO/DMA intrinsics, interrupt handlers, or syscalls. Those require
compiler frontend, type/effect/ownership analysis, MIR/LIR lowering, and target
backend work in Reaper itself.
