# SPEC-PYTYLIKI-v1.0

**Specification ID:** `pytyliki.systems.v1`  
**Hardware profile:** KREMNIY v1  
**ABI/layout contract:** `pytyliki.abi-layout/v1`  
**Status:** stable C11 layout core and target contract; source-language compiler/emitter capabilities are separately declared

## 1. Responsibility boundary

Pytyliki owns deterministic low-level system primitives, target profiles, binary layouts, hardware-facing contracts and bounded native tooling. KREMNIY is its hardware-first declarative profile/surface for describing address domains, memory regions, register layouts, interrupt/DMA constraints and target capabilities. KREMNIY is not a second general-purpose executable language, runtime or competing compiler.

Reaper owns policy, dependency planning, state transitions and compatibility plans. It may request a named Pytyliki/KREMNIY contract; it cannot manufacture hardware authority. DAK grants and enforces kernel/driver capabilities. Repository OS tracks source/build/package/artifact identity, provenance and compatibility, without treating an engineering repository as a package repository.

## 2. Stable v1.0 target profile

The baseline target is `x86_64-unknown-none-elf` with:

| Property | v1.0 value |
|---|---|
| ISA | x86_64 |
| Data model | LP64 |
| `char` / `short` / `int` / `long` / pointer | 8 / 16 / 32 / 64 / 64 bits |
| Endianness | little-endian |
| Calling convention | System V AMD64 (`sysv64`) |
| Object format | ELF64, x86-64 machine |
| Execution | freestanding |
| Allocation | `no_alloc` by default; no implicit heap allocation |
| Stack alignment at call boundary | 16 bytes |
| Red zone | disabled for freestanding/kernel-safe objects (`-mno-red-zone`) |

The machine-readable profile is [x86_64-sysv64-freestanding-noalloc.v1.json](../spec/targets/x86_64-sysv64-freestanding-noalloc.v1.json).

`sysv64` describes the function-call ABI, not a kernel syscall ABI. DAK's `DABI64` is a separate OS ABI and must be named explicitly; a SYSV64 object is not automatically a DABI64 kernel module. No hosted libc, process startup, dynamic loader, allocator, or OS service is implied by the freestanding profile.

## 3. Address domains and authority

The canonical address domains are:

- `phys`: physical addresses, meaningful only to a privileged memory/boot adapter;
- `virt`: virtual addresses in a named address space;
- `mmio`: device-register mappings with width, alignment, ordering and side-effect rules;
- `port`: x86 port-I/O space, not a memory pointer;
- `dma`: device-visible DMA addresses and their buffer ownership/coherency contract.

Address values carry a domain and extent. Implicit conversion between domains is forbidden. A physical-to-virtual mapping requires a trusted platform operation and explicit mapping evidence. Port I/O cannot be expressed as a dereference. MMIO access must pass region bounds, alignment, permissions, capability checks and required fences. DMA requires a separately admitted buffer lifecycle, direction, alignment and cache-coherency contract.

The existing low-level C contract implements bounded memory regions, overlap/range checks, MMIO capability checks, bus width/alignment checks, fences, audit callbacks and bounded IRQ registration/dispatch. It does not install drivers or perform real hardware access unless a trusted backend is explicitly supplied.

## 4. Layout semantics

The stable `pytyliki.abi-layout/v1` C11 contract computes layouts without heap allocation. It accepts sizes and alignments from an explicit target type table; host `sizeof` is not silently substituted for a target layout.

- Scalar size is a positive byte count and must be a multiple of its alignment. Alignment is a power of two from 1 through 16 bytes.
- Arrays are contiguous. Element size is the complete object stride (including any type tail padding), must be a multiple of element alignment, and is multiplied by a positive count with checked 64-bit overflow. Array alignment equals element alignment.
- Struct fields remain in declaration order. Field size describes a complete object and must be a multiple of its natural alignment. An implicit offset is the smallest offset at or after the previous field end that satisfies the effective alignment.
- A field may specify an explicit byte offset. It cannot overlap a prior field and must satisfy effective alignment. Gaps are retained.
- Packing is either absent or a power of two up to 16; effective field alignment is the lesser of natural alignment and packing.
- Explicit aggregate alignment may raise, but may not lower, the computed alignment.
- Struct size includes tail padding to the aggregate alignment.
- Union fields all begin at offset zero. Union size is the largest member size rounded up to the union alignment. Explicit member offsets are invalid; the machine-readable descriptor schema rejects them for unions.
- `sizeof` returns bytes; `alignof` returns byte alignment; `offsetof` returns a byte offset and fails for an unknown field.
- Empty aggregates, zero-length arrays, duplicate field names, invalid alignments and integer overflow are rejected.

### Bit-fields

Bit-fields are **experimental and not part of the stable v1.0 layout subset**. The source-level parser and a target-qualified allocation-unit algorithm are not yet implemented. A stable v1.0 consumer must reject bit-field declarations rather than guess storage-unit sharing, zero-width barrier, signedness or bit ordering. A later profile must pin these rules to a specific ABI and prove them against compiler-generated reference objects.

The C helper macros `PL_ABI_SIZEOF`, `PL_ABI_ALIGNOF`, `PL_ABI_OFFSETOF` and `PL_ABI_STATIC_ASSERT` expose C11 compile-time checks for reference fixtures. They do not imply that the Pytyliki source frontend already parses those words as language keywords.

## 5. Memory, allocation and execution

- `no_alloc` forbids implicit and explicit dynamic allocation in the selected compilation unit. Stack and static storage remain available within declared limits.
- Layout calculation uses caller-provided output storage and fixed field limits; the layout library performs no heap allocation and has no undefined libc/runtime symbol dependencies in its freestanding object.
- Interrupt-context handlers are bounded, non-blocking and allocation-free.
- Volatile access is not a memory-order primitive. MMIO/device ordering requires the adapter's fence contract; shared normal memory uses explicit atomic ordering.
- Fixed-width integer overflow, address arithmetic and range endpoints are checked before memory access.
- Unsafe operations require a target profile and an explicit capability. A manifest declaration is a request, not a grant.
- Host simulation and fake backends are test doubles, not physical-hardware qualification.

## 6. Diagnostics

Existing `PL_LL_*` low-level status values remain stable and are not renumbered by this specification. The new layout contract uses:

| Code | Meaning |
|---|---|
| `KREM-ABI-OK` | success |
| `KREM-ABI-E001` | invalid argument or layout shape |
| `KREM-ABI-E002` | invalid alignment or packing |
| `KREM-ABI-E003` | size/address arithmetic overflow |
| `KREM-ABI-E004` | overlapping field placement |
| `KREM-ABI-E005` | explicit field offset is misaligned |
| `KREM-ABI-E006` | duplicate field name |
| `KREM-ABI-E007` | unknown field in `offsetof` |
| `KREM-ABI-E008` | field/name capacity exceeded |
| `KREM-ABI-E009` | bit-field used in stable v1.0 profile (reserved rejection) |
| `KREM-ABI-E010` | failed compile-time assertion |

The `KREM-ABI-E009` and `KREM-ABI-E010` identifiers are reserved for frontend implementations; the current C layout API rejects invalid input using its published status enum and uses the C compiler's diagnostic for `_Static_assert`.

## 7. Stable versus experimental features

| Feature | v1.0 status |
|---|---|
| Target metadata and low-level memory-region validation | implemented in C11 API |
| Bounded MMIO bus adapter, capabilities, fences and audit callback | implemented |
| Bounded IRQ registration/dispatch contract | implemented |
| Scalar, array, struct, union layout calculator | implemented by this change |
| Explicit offsets, packing and aggregate alignment | implemented by this change |
| `sizeof`/`alignof`/`offsetof` C reference macros and `_Static_assert` | implemented for C11 conformance fixtures |
| Typed `.ptl` address-domain syntax and compiler lowering | planned; not claimed as implemented |
| Native Pytyliki ELF64 writer/emitter and linker | not implemented; compiler-produced reference object is used only to qualify the external ABI profile |
| Bit-field lowering | experimental |
| Physical MMIO, port I/O, DMA mapping, driver install or firmware update | trusted platform/DAK adapter only; never implicit |

## 8. Conformance and release rules

Run the layout suite using CMake/CTest:

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel --target pytyliki-abi-layout-tests
ctest --test-dir build --output-on-failure -R abi-layout-v1-tests
node tools/validate_abi_layout_manifest.mjs
sh tools/check_elf64_conformance.sh
```

The corpus includes positive layout cases, negative malformed/overlap/alignment/overflow cases, stable diagnostic codes, compile-time ABI assertions, ELF64 header/symbol/section checks and byte-for-byte repeated object generation. The object test validates the external x86_64 SysV ABI reference compiler, not a Pytyliki ELF emitter.

A release may be called **ABI-layout-v1 conformant** only when the CTest binary, manifest validator, ELF64 profile check and deterministic object comparison all pass on the pinned x86_64 runner. It must not be advertised as full Pytyliki language or native compiler conformance.
