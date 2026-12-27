# SPEC-PYTYLIKI-v1 — KREMNIY hardware profile

**Language contract:** `pytyliki.ptl/v1`  
**Hardware profile:** `pytyliki.kremniy/v1`  
**Implementation owner:** Pytyliki C11 core  
**Baseline target:** `x86_64-sysv64-lp64`  
**Status:** normative profile, native layout validator, bounded C11 frontend subset and deterministic ELF64 probe writer; full language frontend and source-to-object backend remain compiler gates

## 1. Authority and boundary

Pytyliki owns bounded native validation, target descriptions, binary layout contracts and hardware-facing primitives. KREMNIY is the hardware-first declarative profile of Pytyliki Lang (`.ptl`), not a competing general-purpose language and not an authorization mechanism.

Reaper owns source-level policy, dependency/state-transition planning, typed semantic intent and compatibility decisions. Reaper may emit a versioned plan that Pytyliki validates. Pytyliki does not infer policy from Reaper source and does not grant privilege.

DAK and its trusted drivers own privileged execution. A declaration of `phys`, `virt`, `mmio`, `port`, `dma`, an IRQ or a barrier is descriptive until a trusted target adapter validates capabilities and performs the operation. Parsing or validating a file must never read/write a device or install a driver.

Normative sources for this profile are this document, `contracts/pytyliki-layout.v1.json`, the C11 API in `src/layout_contract.h`, and the native layout conformance tests.

## 2. v1 target profile

The only standard target tuple in v1 is:

| Property | Required value |
|---|---|
| ISA | `x86_64` |
| Data model | `LP64` (`int` 32, `long` 64, pointer 64) |
| Calling convention | System V AMD64 ABI (`sysv64`) |
| Byte order | little-endian |
| Object format | ELF64, class 64, machine x86-64 |
| Execution model | freestanding |
| Allocation | `no_alloc` in the hardware-validation and interrupt-safe subset |
| Integer widths | fixed-width `u8/u16/u32/u64` and `i8/i16/i32/i64` |

A target profile must declare every property. Host defaults are not a substitute for target selection. A compiler must reject a target tuple it does not implement rather than silently using the host ABI.

The CI ABI probe verifies the host toolchain's x86-64 LP64 layout and emits a freestanding ELF64 object for inspection. Separately, the bounded C11 writer emits a fixed ET_REL probe and is checked with readelf/objdump; neither artifact is source-generated from .ptl.

## 3. Address domains

The v1 address-domain names are distinct types:

| Domain | Meaning | Restrictions |
|---|---|---|
| `phys<T>` | Physical address | Opaque integer-like address; dereference only through a trusted map/adapter |
| `virt<T>` | Virtual address | Valid only inside the declared address-space and lifetime contract |
| `mmio<T>` | Device memory register | Volatile access, width/alignment validation, capability gate and target fence |
| `port<T>` | x86 I/O-port address | Separate from memory addresses; privileged `in/out` only through a DAK driver |
| `dma<T>` | DMA-visible buffer or address | Requires explicit device, direction, extent, alignment and lifetime; physical contiguity is not inferred |

There is no implicit cast between domains. A conversion must name the source domain, destination domain, extent and owning adapter contract. Integer arithmetic on a domain value does not manufacture a valid mapping.

The native low-level contract already models non-overlapping memory regions, permissions, access alignment, MMIO capabilities, fences, IRQ registrations and bounded registries. Those APIs validate descriptors; their backend callbacks remain the trusted boundary.

Region permissions are domain-specific: phys/virt use ro/rw/rx, mmio/port use device_r/device_rw, and dma uses rw. Every region must have positive size, a power-of-two alignment compatible with its scalar access width, an aligned base and non-overflowing end address. Regions may not overlap within an address namespace; phys and mmio share the physical namespace and are checked against each other. Port regions must remain within the 16-bit I/O-port space and use widths no larger than 32 bits.

User IRQ declarations accept vectors 32..255; vectors 0..31 are processor exception vectors and are rejected. The frontend checks uniqueness inside one translation unit, but DAK must still reject vectors reserved by the active kernel, platform firmware or driver configuration. A parsed IRQ declaration creates no registration or privilege.
The implemented frontend enforces the following hard limits: 65,536 source bytes per translation unit; 31 bytes per identifier; 16 declared types; 64 fields per aggregate; 32 memory regions; 32 IRQ declarations; and 16 barrier declarations. Integer literals and address/size arithmetic are bounded to unsigned 64-bit values with overflow rejection. Port-I/O regions are restricted to the 16-bit x86 port address space and access widths no larger than 32 bits.

## 4. .ptl declarative grammar

The following EBNF freezes the intended v1 source surface. The repository now contains a bounded C11 lexer/parser for the tested subset: module and x86_64 target declarations; scalar and fixed-size array aliases; struct/union definitions; packed and explicit aggregate alignment; explicit field offsets and bit ranges; `sizeof`, `alignof`, `offsetof` and `static_assert` contracts; typed memory-region declarations for phys/virt/mmio/port/dma; bounded IRQ declaration metadata; and memory-order barrier declarations. The frontend validates ranges, alignment, permissions, overlap, vector uniqueness and memory-order names. It does not execute those declarations, resolve modules/imports, parse general expressions or produce a full AST/SourceMap.

```ebnf
translation-unit = module-declaration, target-declaration,
                   { declaration } ;

module-declaration = "module", qualified-name ;
target-declaration = "target", "x86_64", "{",
                     "isa", "x86_64", ";",
                     "abi", "sysv64", ";",
                     "model", "LP64", ";",
                     "endian", "little", ";",
                     "mode", "freestanding", ";",
                     "no_alloc", ";",
                     "}" ;

declaration = region-declaration | type-declaration
            | contract-declaration | irq-declaration
            | barrier-declaration ;

region-declaration = "region", identifier, ":",
                     address-domain, "<", scalar-type, ">",
                     "at", integer, "size", integer,
                     "align", integer, permission-set, ";" ;

address-domain = "phys" | "virt" | "mmio" | "port" | "dma" ;
permission-set = "ro" | "rw" | "rx" | "device_r" | "device_rw" ;

type-declaration = "type", identifier, "=",
                   ( struct-type | union-type | array-type ), ";" ;
struct-type = "struct", [ "packed" | "align", "(", integer, ")" ],
              "{", { field-declaration }, "}" ;
union-type = "union", [ "packed" | "align", "(", integer, ")" ],
             "{", { field-declaration }, "}" ;
array-type = "[", integer, "]", scalar-type ;
field-declaration = identifier, ":", scalar-type,
                    "@offset", "(", integer, ")",
                    [ bit-field ], ";" ;
bit-field = "@bits", "(", integer, ",", integer, ")" ;

contract-declaration = "contract", identifier, ":",
                       contract-expression, ";" ;
contract-expression = layout-comparison
                    | "static_assert", "(", layout-comparison, ")" ;
layout-comparison = "sizeof", "(", identifier, ")", comparison, integer
                  | "alignof", "(", identifier, ")", comparison, integer
                  | "offsetof", "(", identifier, ",", identifier, ")",
                    comparison, integer ;

irq-declaration = "irq", "handler", identifier, "vector", integer,
                  "bounded", "no_block", "no_alloc", ";" ;
barrier-declaration = "barrier", "memory", memory-order, ";" ;
memory-order = "relaxed" | "acquire" | "release" | "acq_rel" | "seq_cst" ;

scalar-type = "u8" | "u16" | "u32" | "u64"
            | "i8" | "i16" | "i32" | "i64" ;
comparison = "==" | "!=" | "<" | "<=" | ">" | ">=" ;
identifier = ( letter | "_" ), { letter | digit | "_" } ;
qualified-name = identifier, { ".", identifier } ;
integer = decimal-integer | hexadecimal-integer ;
decimal-integer = digit, { digit } ;
hexadecimal-integer = "0x", hex-digit, { hex-digit } ;
letter = "A".."Z" | "a".."z" ;
digit = "0".."9" ;
hex-digit = digit | "A".."F" | "a".."f" ;
```

Identifiers are ASCII, start with a letter or underscore and contain at most 31 bytes; qualified module names use dot-separated identifiers. Integer literals are unsigned decimal or `0x` hexadecimal without separators or suffixes. Comments start with `#` and end at LF. In the implemented frontend subset, line endings are whitespace and do not terminate declarations; braces and semicolons delimit nested declarations. A future full parser may tighten line-oriented productions only through an explicit conformance revision. Unknown attributes and target properties are errors, not ignored extensions.

## 5. Layout semantics

The C11 layout validator implements the explicit-layout contract used by the frontend:

- scalar size is positive; alignment is a power of two and divides the scalar size;
- arrays use a positive count and element size; multiplication is checked for overflow;
- natural structs require each field offset to satisfy its declared alignment;
- a packed aggregate uses aggregate alignment 1 and does not silently rewrite caller-supplied offsets;
- struct members may not overlap; the final size is the maximum member end rounded up to aggregate alignment;
- unions place all fields at offset zero; size is the maximum member size rounded up to aggregate alignment;
- bitfields name their storage-unit offset/size and bit range explicitly; overlapping storage is allowed only for disjoint bit ranges in the same storage unit;
- every field must be inside the aggregate, field names must be unique, and all arithmetic is checked;
- `sizeof`, `alignof` and `offsetof` contracts compare against these validated values.

The layout API receives caller-owned descriptors and performs no allocation. The bounded .ptl frontend lowers its supported type declarations to these descriptors and evaluates layout contracts against the validated result. This remains a deliberately narrow frontend, not a general C compiler layout oracle.

## 6. no_alloc and interrupt context

`no_alloc` is a static effect promise, not a hint. A code path declared `no_alloc` must not allocate directly or indirectly, including hidden allocator calls introduced by a runtime, standard library, logging or error path. The C11 layout validator itself uses bounded caller-owned memory only.

An IRQ declaration must explicitly state `bounded no_block no_alloc`; the frontend parses these exact modifiers and checks vector range 32..255 and uniqueness, while the native low-level C contract independently validates IRQ registration descriptors. Neither check performs transitive call-graph effect analysis or installs an interrupt handler. A source-level `no_alloc` declaration is not yet proof of whole-program no-allocation.

This repository change supplies executable source validation for memory-region descriptors, IRQ metadata, barrier orders and explicit type layouts. It does not map memory, access MMIO/ports, submit DMA, register an IRQ, execute a hardware fence or perform whole-program effect analysis.

## 7. Error catalogue

The layout validator returns stable statuses:

| Code | Meaning |
|---|---|
| `PYT-LAYOUT-0000` | Valid layout |
| `PYT-LAYOUT-0001` | Invalid argument or uninitialized diagnostic |
| `PYT-LAYOUT-0002` | Unsupported descriptor ABI |
| `PYT-LAYOUT-0003` | Invalid type or aggregate |
| `PYT-LAYOUT-0004` | Invalid field descriptor |
| `PYT-LAYOUT-0005` | Misaligned field |
| `PYT-LAYOUT-0006` | Overlapping fields or bit ranges |
| `PYT-LAYOUT-0007` | Field outside aggregate |
| `PYT-LAYOUT-0008` | Integer overflow |
| `PYT-LAYOUT-0009` | Invalid bitfield storage/range |
| `PYT-LAYOUT-0010` | Declared aggregate size/alignment mismatch |

The source frontend returns a separate stable KREMNIY status namespace:

| Code | Meaning |
|---|---|
| `KREMNIY-0000` | Valid source |
| `KREMNIY-0001` | Invalid argument |
| `KREMNIY-0002` | Input or fixed-resource bound exceeded, including integer-literal overflow |
| `KREMNIY-0003` | Lexical or grammar error |
| `KREMNIY-0004` | Unsupported target tuple or target property |
| `KREMNIY-0005` | Duplicate type, region or IRQ-handler identifier |
| `KREMNIY-0006` | Unknown or unsupported type |
| `KREMNIY-0007` | Unknown field in `offsetof` |
| `KREMNIY-0008` | Failed `static_assert` / layout contract |
| `KREMNIY-0009` | Layout descriptor rejected; see the underlying `PYT-LAYOUT` code |
| `KREMNIY-0010` | Declaration is outside the implemented frontend subset |
| `KREMNIY-0011` | Invalid/overlapping address region, permission, alignment or range |
| `KREMNIY-0012` | Reserved/out-of-range IRQ vector or duplicate IRQ vector |
| `KREMNIY-0013` | Unsupported memory-order declaration |

The deterministic ELF64 probe writer has its own status namespace:

| Code | Meaning |
|---|---|
| `KREMNIY-ELF64-0000` | Object bytes emitted successfully |
| `KREMNIY-ELF64-0001` | Invalid output argument or I/O failure in the CLI |
| `KREMNIY-ELF64-0002` | Caller-provided output buffer is too small |

The CLI prints the underlying `PYT-LAYOUT` code for layout failures so that invalid offset/alignment fixtures can assert the precise native cause. The C API still returns `KREMNIY-0009` as its frontend status and exposes the native status separately in `kremniy_report_v1`.

Machine status and field index are authoritative. Message text is explanatory and must not be parsed by callers.

## 8. Conformance and CI

`tests/test_layout_contract.c` exercises valid scalar/array/struct/packed/union/bitfield descriptors and invalid overlap, misalignment, out-of-bounds, overflow, ABI and bitfield cases. `tests/test_kremniy_frontend.c` covers memory regions, permissions, IRQ bounds/uniqueness and barrier orders. `tests/x86_64_abi_probe.c` contains compile-time size/alignment/offset assertions for the target profile.

The `Pytyliki KREMNIY Conformance v1` workflow compiles the parser, native validator and ELF64 writer with strict diagnostics; runs positive/negative .ptl fixtures and native layout tests; emits two identical ET_REL probes and byte-compares them; checks `.text`, `.symtab`, `.strtab`, symbol metadata, relocation absence and disassembly with `readelf`/`objdump`; and checks the host toolchain's freestanding x86-64 ABI probe. CTest also runs the frontend, layout and writer tests through the main CMake build.

The supported .ptl fixtures are executed by the frontend runner; invalid layout fixtures must return the corresponding stable `PYT-LAYOUT` status, while overlapping regions, duplicate IRQ vectors and unknown barrier orders must return `KREMNIY-0011`, `KREMNIY-0012` and `KREMNIY-0013` respectively. The ELF64 writer currently emits a deterministic fixed x86-64 code probe as ET_REL with `.text`, `.symtab`, `.strtab` and `.shstrtab`; it does not consume .ptl or emit relocations. A full language release still requires the remaining grammar productions, AST/source spans, region/IRQ/barrier semantics, transitive effect checks, a Reaper-to-Pytyliki contract adapter and a source-integrated ELF64 backend with relocations, symbols, section-layout and repeatable-byte-hash goldens.

## 9. Compatibility and versioning

The layout descriptor ABI is additive and independently versioned as `pytyliki.layout-contract/v1`. Existing `pytyliki.c-abi.v1`, low-level bus and flow-plan APIs are unchanged. Incompatible descriptor changes require a new ABI major version. The `.ptl` language version, KREMNIY profile version, target profile version and emitted artifact ABI are separate identities.

Any semantic change requires synchronized updates to this specification, the JSON contract, positive/negative fixtures, C implementation, tests, CI and downstream DAK/Repository OS evidence.

## 10. Versioning and RFC governance

The .ptl language, KREMNIY hardware profile, layout descriptor ABI, existing Pytyliki C ABI, ELF64 target profile and Pytyliki toolchain use independent version identities. They must not be collapsed into one package version.

| Surface | Version identity | Change policy |
|---|---|---|
| Pytyliki toolchain | SemVer | Patch fixes implementation defects without changing contract meaning; minor adds compatible tooling or opt-in capabilities; major may change supported source or runtime behavior |
| .ptl language | `pytyliki.ptl/v1` | v1 grammar and semantics are frozen; incompatible syntax/semantic changes require a new language major identity |
| KREMNIY profile | `pytyliki.kremniy/v1` | Target and hardware meaning are versioned independently from the language implementation |
| Layout descriptor ABI | `pytyliki.layout-contract/v1` | Structure size, field meaning, alignment or ownership changes require a new ABI major identity |
| ELF target profile | `ELF64-x86_64-sysv64-lp64` | Object-format and relocation changes require explicit profile revision and object goldens |

The v1.0 target tuple and accepted frontend subset are frozen after acceptance. A clarification or implementation bug fix must preserve existing fixture meaning. Any semantic change must use [RFC_TEMPLATE.md](RFC_TEMPLATE.md), update the contract and diagnostic catalogue, add positive and negative fixtures, and obtain Reaper/DAK/Repository OS compatibility review. The current frontend subset must not be represented as full `.ptl` v1 conformance.
