# Recursive Repository Mesh 4x v1

**Canonical registry:** federation/ivan-vhs-ecosystem-mesh.v1.json  
**Native operator:** dak_mesh4 in foundation/mesh4.c  
**Host-side runner:** tools/validate_repository_mesh.py  
**Status:** repository-level A^4 operator implemented; local component/subsystem graph export and cross-mesh federation remain contract-defined, not runtime-certified.

## 1. Meaning of fourfold self-composition

The mesh uses one directed adjacency matrix A and composes it four times:

**A^4 = A × A × A × A**

Each A[i][j] is the count of explicit, declared contract links from source node i to destination node j. Therefore A^4[i][j] counts the distinct directed walks containing exactly four contract transitions from i to j. Walks may revisit a node; feedback cycles are valid graph structure.

This is a path-composition and impact-analysis operator. A non-zero result is not a live runtime route, authorization, dependency, build order or permission to execute a peer.

## 2. Four recursive scopes

The same operator is intended to apply at each level:

| Depth | Scope | Exchange geometry | Current evidence |
|---|---|---|---|
| 1 | Components | Horizontal: component-to-component inside an owned subsystem | Contract-defined; component graph export is pending |
| 2 | Subsystems | Horizontal and diagonal: subsystem exchange inside one repository | Owner domains catalogued; subsystem graph export is pending |
| 3 | Repositories | Vertical and diagonal: repository-to-repository contracts | Registry is composed by the native A^4 operator |
| 4 | Federation meshes | Mesh-to-mesh exchange between separately governed ecosystems | One canonical mesh; peer-mesh import contract defined |

The local component and subsystem graphs are owned and exported by their repositories. The central index does not guess imports, create hidden dependencies or claim that every listed domain already exchanges data.

## 3. Horizontal, vertical and diagonal exchange

- **Horizontal:** reciprocal exchange between a repository's own components and subsystems. Internal ownership remains local.
- **Vertical:** exchange between repositories through an explicit interface, artifact, ABI or data contract.
- **Diagonal:** a direct link between selected components in different repositories. It avoids coupling whole repositories when only one boundary needs to interact.
- **Mesh-to-mesh:** composition of independently governed mesh registries, preserving their authorities and provenance.

Every proposed edge records its direction, contract, transport, maturity, source reference and permitted effects. No edge is inferred from a directory name, source pin or similar vocabulary.

## 4. Evidence and maturity

The registry distinguishes implemented interoperability, partial integrations, policy-only adapters, specified-only links, specified-but-not-runtime-certified context references and planned links. Composition never upgrades an edge: the maturity of a composed path is bounded by its weakest edge.

A Git submodule pin is not an interface. A schema is not an adapter. A source reference is not a runtime. A four-hop walk through specified edges remains a design-time candidate, not a working integration.

The Ynifed-to-Kaskad direct path is explicitly excluded because Ynifed's owner policy limits Kaskad mathematical-artifact exchange to Reaper. Kaskad's proof corpus and claims retain their own authority.

## 5. Native system implementation

dak_mesh4_compute is a deterministic, allocation-free C11 function with a 32-node bound. It accepts a row-major matrix of unsigned contract multiplicities, calculates A^4, supports aliased input/output, reports saturation and performs no I/O. The CLI accepts a bounded matrix on standard input and returns the exact result matrix.

The host runner reads the canonical JSON registry, validates repository identity, edge endpoints, contract provenance, recursion levels and deny-by-default rules, then serializes the adjacency matrix for the local C operator. The runner uses an argument array, a five-second timeout and no shell. It does not contact GitHub or invoke peer code.

Run after configuring and building the native target:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

    cmake --build build --target dak_mesh4_cli dak_mesh4_tests --parallel

    ctest --test-dir build --output-on-failure

    python tools/validate_repository_mesh.py --binary build/dak_mesh4_cli

## 6. Safety and ownership invariants

- The owning repository remains the source of truth for its modules and domain behavior.
- Reuse transfers a distilled principle through a versioned contract, not an unreviewed source-code copy.
- The central mesh is an index and analyzer; it is not a code loader or execution gateway.
- No automatic repository discovery, source mutation, build, execution, merge or source-pin advancement is enabled.
- Kernel authority cannot originate from a graph path. Device evidence remains read-only by default and audio generation remains offline by default.
- User-owned MEMENTO state is not changed by graph traversal; changes require explicit user consent.
- Every edge preserves contract and source provenance. Missing providers remain unavailable rather than being simulated as successful.
- Matrix overflow saturates at UINT64_MAX and is reported, never wrapped.

## 7. Delivery boundary

Implemented here: canonical eight-repository registry, schema, bounded C11 A^4 primitive and CLI, host-side registry runner, regression tests and CI integration.

Not claimed here: automatic local source-tree discovery, live peer adapters, cross-repository code transfer, network synchronization, recursive submodule import, kernel mesh daemon or runtime execution of any peer capability. Those require separate owner-approved contracts and evidence.
