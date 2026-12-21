# Ivan-VHS Portfolio Monolithic Platform Standard v1

**Status:** proposed portfolio contract, published for review  
**Canonical owner:** Ivan-VHS/DAK architecture registry  
**Version:** 1.0.0  
**Applies to:** every repository, module, application, library, desktop surface, runtime and integration in the Ivan-VHS portfolio.

## 1. Goal: one logical platform, one owner per capability

The portfolio is governed as one **logical monolithic platform** made of bounded, internally modular products. Each application is a modular monolith: one composition root, one domain model per capability, one authoritative implementation, and explicit internal module contracts.

This does **not** mean flattening every repository into one directory, linking unrelated products into one executable, or forcing the OS kernel, audio callbacks, device brokers and desktop applications into one process. Those boundaries are real engineering and security boundaries and must remain intact.

“Monopolization” in this standard means **single ownership of each capability**: no parallel engines, competing schemas, duplicate policy authorities or copied private implementations. The owning repository provides the canonical implementation and a versioned contract for consumers.

## 2. Portfolio topology and canonical owners

| Repository | Exclusive domain authority | Must not become a second owner of |
|---|---|---|
| DAK | Operating system, kernel, native ABI, system services, capability policy, Mora session and application manifests | General language semantics, audio/DSP implementation, hardware measurement |
| Reaper | Programming language semantics, compiler, FlowIR, verifier, backends, language runtime and language tooling | OS kernel, generic hardware measurement, audio engine |
| VentuSample | Audio production, sample generation, slicing, synthesis, DSP, routing, mastering, plugin host and audio project data | OS/device policy, general compiler, repository merge policy |
| Pytyliki | Processor/host characterization, hardware capability evidence, repeatable measurement and native diagnostics | OS policy, audio DSP, device inventory/product UX |
| OPlague | Hardware inventory, driver/package evidence, operator change plans and controlled device lifecycle UX | Processor benchmark authority, kernel mechanisms, audio engine |
| SAM | Repository intake, merge eligibility, dependency-aware queue planning, GitHub auto-merge actuation and decision receipts | Product build logic, domain application runtime |
| MEMENTO | Local-first task, memo and alert records, RIFT lifecycle, persistence and projections | General-purpose decision compiler, project-specific session state |
| Kaskad | K3 mathematics, proof/research records, numerical experiments and scientific-computing workflows | General-purpose programming language, OS and audio runtime |
| Ynifed | Decision archive, YNI federation language, Ynifed Data Language and proof-compiler domain | General compiler authority, generic task/memo storage |
| Kungen | Martial-arts curriculum, methodology, technique library, learning material and practice-safety guidance | OS, compiler, hardware and audio subsystems |

A capability has exactly one canonical owner. A consumer may adapt or present that capability, but must not silently fork its semantics. The detailed local module inventory remains in each repository's own architecture files.

## 3. Internal modular-monolith shape

Every product uses the smallest structure that fits its existing language and build system. The conceptual layers are:

1. **Composition root** — one application entry point and explicit module registration.
2. **Domain core** — authoritative business rules, value types, invariants and state transitions.
3. **Application services** — use cases that coordinate domain modules without owning their semantics.
4. **Adapters** — OS, filesystem, database, network, device, UI and foreign-format boundaries.
5. **Presentation and hosts** — CLI, desktop, browser preview, editor or service front ends over the same application/domain contracts.
6. **Verification** — unit, integration, contract, conformance, fuzz, performance and release evidence.

A repository can retain multiple binaries where the host platform or threat model requires them. They must share the same owned domain library and contract definitions rather than reimplementing domain behavior.

## 4. Dependency and reuse rules

- Dependency direction is inward: presentation/adapters may call application and domain APIs; the domain core does not depend on UI, host frameworks or deployment details.
- The internal module graph must be acyclic. Cycles are removed by extracting a narrow contract or moving the owner of the shared concept; do not add a service layer merely to hide a cycle.
- One canonical source exists for every schema, policy, algorithm and serialized format. Generated copies identify their source and are reproducibly regenerated.
- Cross-repository source imports are prohibited. Repositories exchange versioned schemas, ABI/API contracts, package artifacts, manifests, or explicit IPC/protocol messages.
- Shared code is extracted only after at least two real consumers and a stable semantic owner are demonstrated. The canonical implementation stays with its owner.
- Do not create speculative universal frameworks, singleton managers, global mutable registries or abstraction layers without measured reuse.
- Preserve public APIs, ABI, user data, file formats, product-specific visual identities and licenses. Breaking changes require a versioned migration and compatibility tests.
- A repository's existing architecture, module-boundary and ecosystem contracts remain authoritative for local implementation detail. This standard resolves portfolio-level ownership; it does not replace those documents.

## 5. Required process and security boundaries

A single logical platform does not override necessary runtime isolation:

- **DAK:** kernel, privileged mechanisms, user-space services and Mora remain separate protection/execution layers. An application manifest never grants ambient kernel authority.
- **OPlague / Pytyliki:** inspection and evidence collection are separate from privileged device mutation. Operator approval, exact device matching, recovery and post-change verification remain mandatory.
- **VentuSample:** real-time audio callbacks remain bounded, allocation-free and non-blocking. Offline rendering and UI work stay outside the callback. The audio engine remains uniquely owned by VentuSample.
- **SAM:** policy evaluation and queue planning are side-effect-free; one allow-listed actuator requests auto-merge only after the canonical gate passes.
- **All products:** browser previews, scaffolds, specifications and generated catalogues must not be described as implemented native runtime capabilities without executable evidence.

## 6. Shared portfolio contracts

The following are shared **contracts**, not a mandate to place every concern in one shared library:

- repository/product identity and version metadata;
- capability and application manifests for DAK discovery;
- stable diagnostics and structured result/error envelopes;
- versioned schemas and serialization rules;
- build, test, conformance and release evidence;
- explicit permissions, effect declarations and lifecycle transitions;
- provenance for generated, mirrored, vendored and archived material.

Product-local design systems, terminology, data models and domain APIs remain owned by their product. Shared visual standards do not erase a product's approved palette or brand system.

## 7. Migration sequence

1. **Inventory:** map every source file, module, target, executable, schema, workflow and consumer. Record owner, purpose, status, canonical source, dependencies, tests and migration risk.
2. **Ownership:** reconcile duplicates by semantic behavior and history. Select one owner; keep compatibility adapters only where a real consumer still needs them.
3. **Module graph:** declare composition roots, module APIs, allowed dependencies and forbidden edges. Reject cycles.
4. **Unification:** consolidate implementations into the owning module. Replace duplicates with calls or generated projections from the canonical source.
5. **Contracting:** version cross-repository schemas and package/ABI boundaries. Pin dependencies and record provenance.
6. **Verification:** run old/new parity, regression, conformance, security, performance and reproducible-build checks.
7. **Retirement:** remove old paths only after consumers have migrated and release evidence proves parity.
8. **Governance:** SAM validates repository change evidence; DAK publishes the platform/application integration contract; each product remains responsible for its domain tests.

No file is deleted or moved solely to reduce file count. No migration is marked complete based on documentation alone.

## 8. Acceptance gates

A repository is **architecture-bound** when its machine-readable binding identifies its owner, module model, runtime boundaries, integration contracts and migration gates.

A module is **consolidated** only when:
- one implementation is authoritative;
- call sites and dependency edges point to it;
- duplicate implementations are removed or documented as compatibility adapters;
- public behavior, data and ABI remain compatible or have a versioned migration;
- focused tests and clean build evidence pass.

A portfolio capability is **unified** only when all known consumers use the canonical owner and the dependency graph contains no competing authority.

The phrase **monolithic platform adopted** must not be used as a claim that every module has already been physically consolidated. Track target architecture, changes merged, tests run and remaining work separately.
