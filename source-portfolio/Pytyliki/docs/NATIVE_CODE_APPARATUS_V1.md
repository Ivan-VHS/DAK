# Native Code Apparatus v1

**Concept:** shared Programming Code Engine / native apparatus profile  
**Contract:** `pytyliki.native-codegen-request/v1`  
**Canonical owner:** Pytyliki  
**Compiler baseline:** Semantic Hardware Compiler v1 (stacked implementation branch)  
**Maturity:** bounded semantic frontend and pure C17 lowering; target assembly/object generation is not shipped.

## 1. Role in the Programming Code Engine

Pytyliki is the native mechanism and target-facing side of the shared code lifecycle. Reaper owns general-language syntax, normative source semantics, language-level diagnostics, application policy and compiler orchestration. Pytyliki owns the narrow native and hardware domain: target descriptors, fixed-width values, dimensions and units, resource budgets, register access classes, memory/ABI contracts and explicitly described hardware effects.

The supplied labels are capability names, not twenty new commands or a second executable language. They are mapped to the PCE registry in Reaper; this document defines the Pytyliki implementation boundary.

## 2. PCE capabilities owned by Pytyliki

| PCE ID | Supplied label | Pytyliki responsibility | Current maturity |
|---|---|---|---|
| PCE-011 | Source Coding Program Instructions Hardware | target-aware source and hardware contracts | partial |
| PCE-012 | Application Development Machine Code System | accept typed target lowering requests | specified / contract-first |
| PCE-013 | Program Development Assembly Code Instrument | target assembly emission | planned |
| PCE-014 | Software Construction Binary Code Appliance | object/binary writer and linker integration | planned |
| PCE-015 | Code Crafting Executable Code Contraption | verified artifact construction | planned |
| PCE-016 | System Programming Code Structure Construct | memory, effects, register and ABI contracts | partial |
| PCE-020 | Software Implementation Algorithmic Instructions Mechanical System | reproducible native build evidence | partial |

Other PCE stages remain in Reaper or in a specialist domain frontend. Pytyliki must not become an alternate owner of general `.rpr` grammar or application policy.

## 3. Existing Semantic Hardware Compiler v1 slice

The companion compiler branch adds a bounded source-aware frontend:

```text
.shw source
 -> bounded lexer and parser
 -> declaration/name/type resolution
 -> physical-dimension normalization
 -> register and effect validation
 -> typed, topological Hardware IR
 -> independent HIR verifier
 -> Reaper-facing interchange JSON
 -> restricted pure C17 lowering
```

The accepted grammar includes module/target declarations, finite typed inputs and derived expressions, fixed-width register descriptors, explicit `allow mmio.read` / `allow mmio.write` declarations, and operations that describe MMIO reads or writes. Forward references, duplicate names, unsupported forms, incompatible dimensions, invalid register access and disallowed effects are rejected.

The producer contract is `pytyliki.hardware-ir.v1`; the Reaper-facing envelope is `reaper.typed-hardware-ir.v1`. The interchange preserves typed values, dimensions, effects and source spans. Reaper must import and validate that contract explicitly; it must not cast hardware IR into scalar language IR or erase its effect metadata.

### What the current backend actually emits

The current C17 writer accepts only pure numeric/f64 quantity modules. It rejects modules containing MMIO effects and unsupported types. It does not emit assembly, object files, machine instructions or firmware images.

Target profiles such as `sim`, `riscv64` and `x86_64` identify intended validation targets; their presence does not prove a matching compiler, assembler, linker or executable backend is installed.

## 4. Native compilation request contract

[`contracts/native-codegen-request.v1.schema.json`](../contracts/native-codegen-request.v1.schema.json) defines a bounded, versioned request envelope for future Reaper-to-Pytyliki handoff. It is a data contract, not a claim that a remote request service or a general multi-target backend is implemented.

A request must identify:

- immutable source identity and SHA-256;
- the exact typed IR schema and producer;
- an explicit target profile, ABI and byte order;
- a requested validation/emission mode;
- strict source, IR-node and output budgets;
- the declared IR effects and a capability list;
- a no-implicit-device-access policy.

The initial policy supports validation-only requests for declared target profiles and a pure host C17 emission request for the `host` target using `pytyliki.hardware-ir.v1` only. The current writer does not accept the Reaper interchange envelope directly. A compile request never grants a runtime MMIO/DMA/IRQ/clock/firmware capability.

## 5. Safety and determinism

- Hardware IR is descriptive. Parsing or verifying an MMIO node does not access a device.
- No source compilation stage maps physical memory, installs drivers, flashes firmware, dispatches interrupts, submits DMA or changes clock/power settings.
- Any future runtime action requires a separate host/OS capability grant and a versioned adapter; compiler permission is not runtime permission.
- Target, ABI, word/address width, endianness, layout and resource budgets must be explicit.
- All inputs, token/value tables, recursion and output sizes remain bounded.
- The same source, IR contract, target and toolchain inputs must produce reproducible output.
- Unknown effects, target properties and unsupported instructions fail closed.

## 6. Acceptance gates for future native backends

1. Validate Reaper and Pytyliki schema compatibility with positive and negative interchange fixtures.
2. Prove semantic-hardware HIR verifier invariants and exact source-span preservation.
3. Add per-target capability probes backed by an actual toolchain version and evidence.
4. Add an assembly emitter only after target-specific ABI, relocation, register allocation and calling-convention contracts exist.
5. Add object/linker support with relocation, section, symbol, linker-map and reproducibility tests.
6. Verify produced artifacts independently (object inspection/disassembly and loader/runtime tests) before promoting maturity.
7. Keep device effects out of compilation and test execution unless a separate explicitly scoped hardware test harness is authorized.

The project maturity ledger must distinguish `specified`, `contract-only`, `implemented`, `tested` and `released`. Do not promote a target profile to a backend based on a schema or architecture name alone.
