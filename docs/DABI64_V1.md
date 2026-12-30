# DuckOS Application Binary Interface — DABI64 v1

**Status:** versioned C call-frame contract and host-side validators exist. A bounded Pytyliki x86_64 code-generation slice is being qualified independently. DAK process loader, kernel call dispatch, final linker and executable boot integration remain separate gates.

DABI64 is Duck's typed native **function-call ABI**. It is not the same interface as the currently implemented kernel syscall transport. The initial target is little-endian x86-64; another architecture requires its own register map and conformance suite.

## 1. Target identity

| Property | DABI64 v1 |
|---|---|
| Target triple | `duckos-x86_64-unknown-dabi1` |
| Machine | x86-64 |
| Endianness | little-endian |
| Data model | LP64 |
| Pointer width | 64 bits |
| ABI major/minor | 1.0 |
| Frame/value alignment | 16 bytes |
| Stack alignment | 32 bytes immediately before CALL |
| Red zone | none |
| Variadic functions | unsupported in v1 |

An unsupported major version is a hard load/call error. The current C validator requires the exact v1.0 pair.

## 2. Implemented typed values

The public header `include/duckos/abi/dabi64.h` currently defines a 16-byte `DuckValue`:

| Offset | Size | Field |
|---:|---:|---|
| 0 | 8 | payload (u64) |
| 8 | 4 | kind (u32) |
| 12 | 4 | flags (u32) |

The currently defined stable tags are:

| Tag | Name |
|---:|---|
| 0 | UNIT |
| 1 | I64 |
| 2 | BOOL |
| 3 | STRING |
| 4 | ARRAY |
| 5 | ITERATOR |

The wider value model sometimes described in proposals (float, pointer, byte-view, handle and error tags, ownership flags and borrowing rules) is **not** part of the currently published C header. Those tags need a versioned contract, layout rules, ownership semantics and conformance tests before they may be used by generated code.

## 3. Native function-call convention

A DABI64 function is entered with:

| Register | Entry value |
|---|---|
| R10 | pointer to const `DuckCallFrame` |
| R11 | pointer to `DuckCallResult` |
| RAX | `DuckAbiStatus` on return |

The caller aligns RSP to 32 bytes immediately before CALL. The callee preserves RBX, RBP and R12–R15. The v1 contract has no red zone. A successful call writes the result slot; a failed call must leave it unchanged.

The 48-byte `DuckCallFrame` layout is:

| Offset | Size | Field |
|---:|---:|---|
| 0 | 4 | DABI magic |
| 4 | 2 | ABI major |
| 6 | 2 | ABI minor |
| 8 | 4 | total frame byte size |
| 12 | 4 | argument count |
| 16 | 4 | capture count |
| 20 | 4 | flags |
| 24 | 4 | reserved, zero |
| 28 | 4 | reserved, zero |
| 32 | 8 | argument-array pointer |
| 40 | 8 | capture-array pointer |

The frame, result and non-empty value arrays are 16-byte aligned. Captures and non-zero frame flags are reserved in v1. The caller owns the storage until return; a callee may not retain a pointer after return.

The public header provides frame/result validators and typed i64 result helpers. These host C tests verify structure layout and malformed frames; by themselves they do not establish a running process ABI.

## 4. Kernel syscalls are a separate interface

The R10/R11 DABI64 function-call convention must **not** be interpreted as a kernel syscall convention.

The current live DAK C invocation path uses `int 0x80`, with the syscall number in RAX and scalar/pointer arguments in RDI, RSI, RDX, R10, R8 and R9. The return value is in RAX. The active source of truth is `kernel/src/syscall.c` and `kernel/core/syscall_policy.c`, documented in [DAK syscall ABI registry v1](SYSCALL_ABI_REGISTRY_V1.md).

| Number | Operation | Current registry state |
|---:|---|---|
| 1 | `io.write` | implemented |
| 2 | `io.read` | implemented |
| 3 | `fs.open` | implemented |
| 4 | `fs.close` | implemented |
| 5 | `scheduler.yield` | implemented |
| 6 | `process.spawn` | planned |
| 7 | `process.wait` | planned |
| 8 | `ipc.send` | planned |
| 9 | `ipc.receive` | planned |
| 10 | `net.socket` | planned |
| 11 | `net.connect` | planned |
| 12 | `clock.gettime` | planned |
| 13 | `memory.map` | planned |

The older DABI64 design proposal for a typed `SYSCALL` entry and its proposed syscall-number table is not connected to this active `int 0x80` path. It must not be used as an implementation reference for a Pytyliki adapter until a versioned kernel migration is approved and tested.

The current syscall policy checks maturity and pointer/length shape. It does not yet authorize each operation through the DAK capability broker. Consequently, the presence of a syscall number in the registry is not a scoped capability grant and is not sufficient to activate a user-space host adapter.

The repository additionally contains a separate early **single-shot DABI64 Ring-3 smoke-process** entry in `kernel/arch/x86_64/dabi64_syscall.S` and `kernel/process/user_process.c`. That path currently exposes `console.write=1` and `process.exit=2`, checks two supervisor-populated process capability bits and validates user-page access in the active process address space. It is not the generic registry above, is not backed by the kernel capability ledger, and is not a general multi-process syscall ABI. It still needs its own QEMU process-path qualification; source presence alone is not proof of a running user-mode adapter.

## 5. Object identity and linker contract

DABI v1 uses ELF64 as a container, not as the System V calling convention. A final DuckOS-linked image is required to use EM_X86_64, EI_OSABI `0xD5` and a mandatory `.note.duckos.abi` record containing ABI version, architecture and required features.

The initial static-linker relocation subset is R_X86_64_64, R_X86_64_PC32, R_X86_64_PLT32, R_X86_64_32 and R_X86_64_32S. Unsupported relocations must fail the link.

The current Pytyliki backend emits an ELF64 ET_REL object from generated x86-64 assembly and includes the DABI64 note. The assembler-produced relocatable object is a host qualification artifact; it is not yet a final DuckOS executable, and it does not prove that the Duck linker or loader accepts the object. Final OS identity, relocation processing, note verification and loader acceptance remain DAK-owned gates.

## 6. Runtime boundary

The intended entry point is `duck_main`. A DuckOS startup object must validate the process frame, call `duck_main` and invoke the selected process-exit syscall with its final status.

A production runtime still needs:
- a versioned runtime value and structured error ABI;
- explicit ownership/lifetime rules for strings, byte views, arrays and handles;
- checked allocation and memory-region APIs;
- startup, panic and process-exit support;
- capability-gated I/O and clock adapters;
- a user-mode loader and linker path with relocation/note validation.

User-space runtime code cannot create, widen or renew its own capabilities.

## 7. Current qualification and next gates

The DAK repository contains the public DABI64 layout header, status codes, frame/result validators and host tests. The Pytyliki branch now adds a source-to-typed-IR-to-x86_64 assembly path for a deliberately small pure scalar-i64 subset, plus a host bridge that calls generated functions using R10/R11 and checks arithmetic/error behavior.

That is not yet a complete Pytyliki compiler or a running Duck runtime. In particular, there is no general control flow, aggregate/ownership model, function-call lowering, native linker, DAK loader integration or capability-authorized syscall adapter in this slice.

Promotion requires: (1) a passing typed-IR and generated-code workflow, (2) runtime value/error and ownership ABI, (3) deterministic linker/relocation integration, (4) loader and startup validation, (5) capability-broker-backed syscall adapters, and (6) end-to-end QEMU process/syscall tests. Each system utility must then be promoted separately with its own target and behavior evidence.
