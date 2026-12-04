# Reaper-to-DAK OS source ownership and heritage migration audit v2

**Owner:** Ivan-VHS/DAK  
**Status:** first inventory-defined 73-file heritage tranche copied into DAK; selected native runtime and ABI portions wired to DAK CMake/CTest; full parity and boot qualification remain open.  
**Related work:** DAK PR #395 — migration and implementation; Reaper PR #639 — closed unmerged because deletion was the wrong operation.

## Canonical ownership rule

DAK owns the DAK operating system: requirements, architecture, source modules, policy contracts, target profiles, system-service definitions, kernel/boot artifacts, OS-specific native code, examples, tests, documentation, packaging, integration and release evidence.

Reaper owns the general-purpose programming language and toolchain: grammar, parser, language semantics, type/effect/ownership model, generic IR, verifier, optimizer, VM/reference runtime, standard library, compiler infrastructure, IDE/Studio, LSP/DAP and reusable developer tooling.

A .rpr file belongs to DAK when it implements or tests DAK behavior. The fact that Reaper parses or executes it does not change source ownership. DAK consumes a pinned Reaper toolchain; Reaper is not the canonical repository for DAK target metadata, system behavior, boot policy or services.

Pytyliki supplies bounded native processor/hardware mechanisms through explicit interfaces. DAK owns OS policy, privilege boundaries, capability checks and integration.

## Non-destructive migration rule

The required operation is **copy, adapt, integrate and verify**. Reaper originals are preserved during this work. DAK stores its own copies with DAK naming and directory ownership, maintains provenance to upstream blob SHAs, and implements the DAK-owned behavior from those sources.

No Reaper file is removed by the DAK migration PR. Any future deprecation or removal of an OS-specific duplicate from Reaper must be proposed separately after:
- DAK-owned replacement coverage is complete;
- contract, integration and negative tests demonstrate parity;
- builds are reproducible from DAK-owned paths and pinned toolchain versions;
- downstream imports/callers and release pipelines are migrated;
- rollback/recovery has been tested;
- a human-reviewed deprecation proposal is approved.

## Inventory and copied tranche

The the initial focused inventory contained 73 OS-specific artifacts and the processor-control/RAS extension added nine DAK-relevant artifacts, for 95 tracked source artifacts from Reaper main. They cover:
- DABI64 ABI and process/desktop contracts, system runtime and service catalogue;
- self-hosted kernel/processor modules and target policy .rpr files;
- desktop, mobile and MORA cross-platform shell contracts;
- freestanding x86-64 boot inputs, target descriptors and assembly helper;
- native C interfaces, implementations, code-generation backends and tests;
- examples and engineering/ABI/boot/service documentation.

All 95 inventory entries have DAK-owned destinations in contracts/reaper-os-heritage-import.v1.json, which records source repository/ref/tree SHA, upstream blob SHA, DAK destination and implementation status per file. Two direct C dependencies (include/reaper/system.h, src/system.c) and the upstream license text were copied as additional supporting files.

The extended inventory adds DAK-relevant platform/ABI, boot-order, interrupt-vector, kernel-handle, memory-protection, privilege-transition, syscall and driver-ABI `.rpr` framework modules, native ABI self-hosting fixtures and a target-runtime smoke example. These are tracked as copied and awaiting parser/runtime/integration evidence.

## Implementation status

### Native portions wired into DAK
- `dak_processor_control` compiles the migrated bounded processor-control validation API; its conformance fixture is registered with CTest.
- dak_reaper_system_abi compiles the imported DAK system operation ABI, DABI64 runtime validation, desktop message-frame validation and process return-frame validation.
- dak_system_runtime compiles the imported system-service registry, profile/effect/capability authorization and bounded runtime helpers.
- When the pinned Reaper submodule is present, dak_reaper_dabi64_codegen builds DABI64 program lowering and the x86-64 DAK DABI64 code emitter against the Reaper core IR.
- CTest entries cover DABI64, desktop, process, system runtime, program lowering and DABI64 code generation.

### Copied, but further implementation/qualification remains
- The processor-control and processor reliability `.rpr` modules are now DAK-owned policy sources. The dedicated workflow syntax-checks them; execution and hardware/provider parity remain separate gates.
- The Reaper LIR DAK backend and its tests are copied into DAK. They remain pending a stable Reaper LIR verifier/build target; they are not described as build-qualified.
- Self-hosted .rpr kernel/target modules are copied. Parser/reference-runtime/VM execution is wired into a dedicated workflow but must pass on the actual CI run before acceptance.
- Freestanding C/assembly/linker inputs are copied. They must be reconciled with DAK's current boot chain and verified in QEMU; their presence is not a bootable-image claim.
- OS service and target catalogues are imported; consolidation with current DAK registries must preserve canonical identifiers and avoid two competing sources of truth.
- Documentation and examples are source knowledge; DAK's current architecture, security policy and release contracts take precedence where newer.

## Keep in Reaper

Do not copy or rebrand generic compiler infrastructure as OS implementation. Reaper retains its lexer/parser, semantic analysis, generic IR, type/effect/ownership machinery, optimizer, generic VM/reference runtime, standard library and development tools. DAK-specific requirements, target ABI, OS policy, acceptance fixtures and integration code remain DAK-owned.

docs/MOBILE_BACKEND_FOUNDATION_V1.md and other general Reaper mobile language-service surfaces are not a mobile OS; they remain Reaper toolchain concerns unless a particular DAK-owned OS adapter/contract is identified.

## Verification gates

1. Close inventory gaps across Reaper's full tree and classify each candidate as DAK OS source, Reaper toolchain, shared interface, or unrelated project asset.
2. Check every migrated .rpr source with the pinned toolchain and execute suitable cases through reference and VM engines.
3. Build all native DAK-owned sources with warnings enabled and keep OS-specific codegen behind explicit target contracts.
4. Exercise positive, negative, malformed, boundary, resource and recovery cases in DAK CI.
5. Reconcile DABI64/system runtime with existing DAK ABI/IPC structures; eliminate parallel authorities without losing supported behavior.
6. Integrate boot inputs with the canonical DAK loader/boot protocol and prove boot/syscall/process/memory behavior in QEMU.
7. Qualify hardware/device paths separately; reference/runtime tests do not prove privileged execution.
8. Preserve Reaper originals until replacement parity, downstream migration and rollback evidence are reviewed.

## Current PR/repository state

- DAK PR #395 is open, draft and unmerged. It contains the migration tranche and implementation wiring.
- Reaper PR #639 is closed and unmerged. It proposed source deletion and is superseded; none of its deletion changes were applied to Reaper main.
- Reaper main remains intact as the source for provenance and the canonical language/toolchain project.
- CI must be evaluated from actual GitHub Actions run conclusions. Queued/pending is not a pass; this document does not assert that new checks have passed.

Do not mark the entire migration complete until the wider source inventory, parity and release gates have been satisfied.