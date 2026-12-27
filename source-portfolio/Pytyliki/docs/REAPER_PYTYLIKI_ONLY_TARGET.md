# Reaper + Pytyliki native implementation target

**Migration workstream:** `RPR-PYT-MIGRATION-2026` · **Slice:** `MIG-03`  
**Status:** target contract; the native source-language toolchain and complete parity are not yet demonstrated.

## Canonical ownership

Pytyliki is the ecosystem's native systems and compute side. It owns processor/topology discovery, memory and resource primitives, low-level platform interfaces, bounded numerical kernels, DSP, and the target-specific implementation behind approved ABIs.

Reaper is the canonical application and policy language. It owns user-space orchestration, typed domain behavior, effect policy, diagnostics contracts, resource admission, deterministic pipelines and integration decisions. Pytyliki must not become a second owner of Reaper's grammar or application policy.

## Current baseline and migration rule

The current repository is implemented primarily in C11 with CMake, native C ABI, CLI/Win32 GUI, CTest, plus Python-based supplementary validators and audit tools. This is the observed bootstrap implementation. It is not a reason to add new C/C++/Python/JavaScript/Rust/Lua application components.

The target is a Pytyliki-owned native language/toolchain and runtime with Reaper as its policy/contract layer. Before porting existing C11 modules, the Pytyliki grammar, type system, module model, memory/effect rules, compiler output, target ABI and test representation must be specified by the owning Pytyliki toolchain. Do not invent an extension or pretend a C11 file renamed to a new suffix is Pytyliki source.

## Component ownership

| Component | Target owner | Required migration |
|---|---|---|
| Processor/ISA/topology collection | Pytyliki | Native read-only target implementation with source-attributed evidence |
| Memory, regions, arenas, DMA/MMIO/IRQ validation | Pytyliki | Native bounded APIs with explicit capabilities and target-specific backend gates |
| Numerical, geometry, vector, statistics and compute kernels | Pytyliki | Typed deterministic kernels with exact/reference vectors and overflow rules |
| Low-level ABI and FFI | Pytyliki | Versioned fixed-width ABI, caller-owned buffers, checked lengths and stable error codes |
| Domain admission and policy | Reaper | Reaper source contracts, no duplicated policy implementation |
| DSP source ownership | VentuSample | Pytyliki native kernels are consumed through a versioned interface; no duplicate DSP tree in Pytyliki |
| Documentation and contract data | owning repository | Machine-readable schemas/data remain declarative; documentation is not executable language code |
| Python supplementary validation | Reaper or Pytyliki | Port validators/tests to target-native checks before removing Python |

## Safety boundaries

- Discovery remains read-only. No automatic driver install, firmware write, device reconfiguration or privilege elevation is introduced by a language migration.
- MMIO, DMA, IRQ and device operations require explicit capability grants, bounded validated spans, target-specific qualification and deny-by-default tests.
- FFI loads only an explicitly selected trusted library with a verified ABI version. No implicit dynamic loading.
- No hidden network, process, shell or filesystem side effects; effects are explicit and testable.
- Preserve the repository's existing license and all third-party notices. A migration does not authorize copying dependencies or upstream sources into the new implementation.

## Acceptance gates before retiring C11/Python bootstrap modules

1. Pytyliki's canonical source syntax, modules, static/dynamic types, memory model, effects and diagnostics are documented and machine-checked.
2. Compiler/runtime builds its core from Pytyliki-authored sources; the bootstrap compiler is isolated and reproducible.
3. Existing C11 behavior has source-to-source golden fixtures and differential outputs covering success, invalid input, boundaries, overflow, resource limits and platform errors.
4. Native ABI layouts are fixed-width and versioned; no compiler-dependent C struct layout is used as a wire format.
5. Windows/Linux target CI builds and runs native conformance tests; device-specific behavior is simulated unless a separately qualified physical backend is explicitly scoped.
6. Python validators and test runners are replaced with Reaper/Pytyliki tests and produce equivalent evidence.
7. README, project contract, feature matrix and CI accurately identify bootstrap versus completed native implementation.

**Completion statement:** MIG-03 establishes ownership and gates. The repository remains C11-based until the target Pytyliki toolchain proves parity.