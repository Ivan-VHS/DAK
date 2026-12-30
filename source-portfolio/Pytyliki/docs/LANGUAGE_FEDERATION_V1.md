# PYTYLIKI language and native-host federation profile v1

**Canonical profile:** federation/language-profile.v1.json  
**Schema:** schemas/ivan-vhs.language-profile.v1.schema.json  
**Federation coordinator:** https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_FEDERATION_4X_V1.md

## Responsibility boundary

PYTYLIKI owns native mechanisms: fixed-width numeric contracts, memory and buffer lifetime, CPU/SIMD, target constraints, bounded system operations, and hardware-facing primitives behind explicit host capabilities. It does not own application policy or audio-domain semantics.

The repository contains several language-related surfaces, not one completed general-purpose compiler:

| Surface | What exists | What is not claimed |
|---|---|---|
| Iron Syntax | Bounded token/record recognition, AST-oriented structural parser/checker and diagnostics vocabulary | General execution, code generation, hardware instruction lowering |
| System Array | Recognition and normalization of system(array)-style forms | Typed arrays with full memory/address-space semantics |
| PFL | Native C11 typed dependency-graph API, bounded evaluation, generation publication and provenance | Textual .pfl lexer/parser, live sensor polling, implicit hardware writes |
| Native toolchain | C11 core, stable C ABI v1 and focused native tests | Complete standalone high-level PYTYLIKI language/compiler or universal typed IR |

## ABI and ownership

C ABI v1 remains additive and unchanged: fixed-width values, synchronous calls, caller-owned buffers, explicit status codes and no retained caller pointers. Consumers select an exact trusted library path and check the ABI version before calls. Dynamic library discovery, JIT, source execution and unbounded callbacks remain disabled.

PYTYLIKI owns generic low-level mechanisms. VENTU owns audio-domain algorithms and migrated audio modules. A future VENTU-to-PYTYLIKI reuse path is limited to isolated generic primitives and must add an explicit ABI, alignment/lifetime contract, exact target, conformance tests and real-time deadline evidence. No migrated DSP module is owned by both repositories.

## Peer boundaries

- REAPER may call the existing Pytyliki C ABI v1 through an explicit trusted-library path. It owns source orchestration and policy; PYTYLIKI owns native calculation.
- PYTYLIKI validates the declared Reaper flow-plan contract as bounded data; this does not execute REAPER source or grant hardware authority.
- OPlague consumes trusted Iron AST/diagnostics metadata. It does not lex/parse raw Iron source and does not lower syntax records to driver or MMIO instructions.
- VENTU has no direct runtime dependency on the current Pytyliki library. The possible generic-primitives bridge remains planned.

## Resource and capability model

The language/native-host boundary must declare target, pointer width, integer widths, alignment, endianness, calling convention, buffer ownership, lifetime and bounded failure behavior. Physical device, MMIO, DMA and IRQ effects require a separately granted host capability. A PFL measurement invariant is evidence about one published graph generation, not a reservation or authorization for a later physical operation.

## Verification

The machine-readable profile intentionally distinguishes implemented C11/PFL API work from missing text frontends. The profile schema is mirrored across all federation peers so local checks do not depend on a network fetch.
