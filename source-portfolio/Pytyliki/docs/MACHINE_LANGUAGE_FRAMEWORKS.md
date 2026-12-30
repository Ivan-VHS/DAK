# Pytyliki machine-language frameworks

**Contract:** `pytyliki.machine-framework-registry.v1`  
**Catalogue:** `contracts/pytyliki-machine-frameworks.v1.json`  
**Maturity:** planned language contract; not yet parsed or executed by the current frontend.

## 1. An open-ended framework space

The machine language must not have a hard-coded, closed enum of frameworks or a fixed product-level maximum. A framework is a versioned declarative descriptor identified by a stable string ID. Frameworks can be added as independent manifests, parameterized, specialized, namespaced and composed from other frameworks.

This gives Pytyliki an **unbounded extension model**: there is no language-design ceiling on the number of framework definitions that may be authored over time. It does not mean a finite computer can load or execute literally infinitely many definitions at once. Every individual parse, registry load and composition remains finite and must obey explicit resource budgets.

The registry is designed around these rules:

- No global `FRAMEWORK_COUNT` enum or fixed built-in list limit.
- Stable IDs are namespaced, for example `pytyliki.machine.core.assyy`; display names are labels and may contain spaces or punctuation.
- Each framework has its own semantic version, input/output types, parameters, declared stage, dependencies and effect boundary.
- Built-ins and third-party definitions use the same descriptor contract. A third-party definition cannot shadow a built-in ID.
- A registry is data, not executable code. Loading a manifest does not load a native library, spawn a process, access the network or touch hardware.
- Every compilation session has finite limits for input bytes, manifest bytes, AST nodes, composition depth, template expansion, memory and processing time. Exceeding a limit produces a deterministic diagnostic, never silent truncation.

## 2. Canonical invocation

The canonical machine form uses a selector and an explicit major version:

```pytyliki
apply ASSYY@1 {
    target = "x86_64";
}

apply EMB@1 {
    memory_budget = 65536;
    address_width = 64;
}

apply "Clone Eposh"@1 {
    source = "artifact.ir";
}

apply "::;"@1 {
    namespace = "pytyliki.machine";
    path = "core::array";
}

apply "(uben)"@1 {
    region = "scratch";
    capacity = 4096;
}
```

Simple identifiers may be unquoted. Display names containing spaces, leading digits or punctuation must be quoted. The quoted selector resolves to a stable manifest ID; it is not used as an executable symbol or a privilege token.

The Russian invocation phrases supplied for this catalogue are preserved as human-readable surface aliases. A future frontend may accept them as alternative invocation prefixes and normalize them to the same `apply selector@major { ... }` AST form. Their presence in the manifest does **not** mean the current `system-array` or QCS parser already accepts Russian phrases.

## 3. Framework catalogue

All 20 definitions below are versioned declarative contracts. Their current maturity is `planned`; they describe the intended machine-language responsibilities, not shipped runtime functionality.

| Selector | Russian invocation phrase | Intended responsibility | Typed result |
|---|---|---|---|
| `ASSYY` | Применив фреймворк ASSYY | Select and validate an explicit architecture/target profile. | `architecture.selection` |
| `EMB` | Воспользовавшись фреймворк EMB | Describe an embedded target envelope: word/address width, endian, memory regions and budgets. | `embedded.contract` |
| `UTILA` | Задействовав фреймворк UTILA | Resolve typed utility/intrinsic capabilities from a declared target catalogue. | `intrinsic.plan` |
| `CONS` | Осуществив применение фреймворк CONS | Check type, range, alignment, overflow, ownership and cross-framework invariants. | `validation.report` |
| `PONS` | Прибегнув к фреймворк PONS | Build a deterministic phase/dependency DAG from validated framework outputs. | `phase.dag` |
| `ZHOIU` | Использовавши фреймворк ZHOIU | Lower typed operations to an abstract target-independent machine-op graph. | `abstract.opcode.graph` |
| `ULELE` | Эксплуатировав фреймворк ULELE | Propose bounded scalar/vector/batch parallelization from explicit data shapes and ISA evidence. | `parallelization.plan` |
| `CONEKI` | Употребив фреймворк CONEKI | Assign abstract operands to declared register classes and track clobbers/constraints. | `operand.assignment` |
| `COCOMBUR` | Применив на практике фреймворк COCOMBUR | Compose multiple compatible framework graphs into a typed composite graph. | `composite.graph` |
| `COCONE` | Внедрив фреймворк COCONE | Canonicalize equivalent nodes, normalize ordering and remove only proven-safe duplicates. | `canonical.graph` |
| `COCOCICI` | Интегрировав фреймворк COCOCICI | Map typed graph boundaries to a declared ABI/schema without loading a library. | `interop.map` |
| `Clone Eposh` | Активировав фреймворк Clone Eposh | Capture immutable IR/metadata snapshots and produce deterministic replay descriptions. | `snapshot.manifest` |
| `Clone Epoh` | Приведя в действие фреймворк Clone Epoh | Derive an immutable specialized framework from a template plus typed parameters, retaining lineage. | `derived.framework` |
| `1` | Обратившись к фреймворк 1 | Identity transform: preserve the input type and value without mutation. | same type as input |
| `::;` | Привлекая фреймворк ::; | Parse and resolve namespace, scope and symbol-route boundaries. | `symbol.route` |
| `(uben)` | Подключив фреймворк (uben) | Model bounded memory regions, ownership, lifetime and permitted access classes. | `memory.region.contract` |
| `Kalesa` | Использовав в работе фреймворк Kalesa | Validate lifecycle transitions and admission gates (boot/idle/active/degraded/halted). | `lifecycle.plan` |
| `Kateeehan` | Взяв за основу фреймворк Kateeehan | Expand typed parameterized templates with explicit recursion and expansion budgets. | `template.expansion` |
| `Ka` | Опираясь на фреймворк Ka | Represent atomic typed machine primitives and target operation requirements. | `primitive.op.graph` |
| `Pa` | Воспользовавшись средствами фреймворк Pa | Derive array/record layout plans with explicit stride, alignment, padding and element type. | `data.layout.plan` |

### Separation of similar names

- **Clone Eposh** is for snapshots and deterministic replay metadata. It does not clone or launch processes.
- **Clone Epoh** derives a new immutable framework definition from a template. It does not copy executable memory or patch code.
- **1** is the identity transformation; it is not a default framework or a wildcard.
- **::;** is a symbolic scope/router selector and must be quoted in source.
- **(uben)** describes memory regions and ownership contracts; it does not allocate memory or map physical addresses.

## 4. Composition model

Frameworks compose through typed edges, not by name order alone:

- `then(A, B)`: allowed only when A's output type satisfies B's input contract.
- `parallel(A, B)`: allowed only when declared inputs/effects are independent and merge rules are explicit.
- `compose(A...N)`: creates a typed composite graph; cycles are rejected unless a future contract explicitly declares bounded recursion.
- `derive(template, parameters)`: creates a new immutable definition with a provenance link to the parent.
- `normalize(graph)`: may reorder or merge only transformations proven equivalent under the declared semantics.

A dependency cycle, missing capability, incompatible ABI, unknown selector, ambiguous unqualified name or invalid type edge must fail closed with a stable diagnostic. No framework may grant itself permissions by composing with another framework.

## 5. Effects and hardware boundary

The initial framework contract is declarative and supports syntax metadata, static validation, analysis plans and simulated plans. It does not execute machine instructions.

In particular, a framework invocation alone must never:

- execute imported source or generated instructions;
- load a native plugin or shared library;
- spawn a compiler, shell, debugger or external process;
- make network requests or install tools;
- write CPU registers, MMIO, DMA buffers, firmware, BIOS/UEFI or device state;
- change clock, voltage, affinity, scheduler policy or power state.

Any future real backend must be a separate, explicitly selected and trusted target adapter with its own capability checks, versioned ABI, audit trail, hardware qualification and tests. `ASSYY`, `EMB`, `UTILA` and the other framework names are not capabilities.

## 6. Descriptor requirements

Every future manifest entry must define:

1. Stable namespaced ID, exact display selector and semantic version.
2. One or more invocation aliases, including the exact Russian phrase where supplied.
3. Input types, output type, parameter schema, defaults and bounds.
4. Processing stage and deterministic ordering rules.
5. Dependencies and compatibility constraints.
6. Declared effects and explicit non-effects.
7. Resource bounds and failure diagnostics.
8. Maturity and source/test evidence.

Unknown fields are rejected unless a schema version explicitly allows an extension namespace. Display-name collisions are resolved only by stable ID; ambiguous short names are errors. A manifest must not silently replace a previously published major version.

## 7. Implementation status and rollout

The current repository frontend recognizes the documented `system(array)` directive and QCS source syntax only. The 20 framework definitions in this document are therefore **planned**, not implemented.

A safe implementation sequence is:

1. Validate the JSON descriptor contract and stable ID rules.
2. Add a C11 registry reader/resolver that treats manifests as data and uses caller-owned bounded storage.
3. Add an AST node for `apply selector@major { ... }` and preserve source spans.
4. Add typed composition, cycle detection and per-session budgets.
5. Add abstract lowering and register/layout plans.
6. Consider a real code-generation backend only after a target ABI and explicit backend trust model exist.

A catalogue entry, example or parser stub must not be reported as an executable machine framework. Promotion to `implemented` requires source, normal/invalid/boundary tests, CI evidence, documentation and a versioned interface contract.
