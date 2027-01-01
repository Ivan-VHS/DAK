# Project hierarchy, identity and reference model

**Contract:** `ivan-vhs.project-hierarchy.v1`  
**Project:** `pytyliki`  
**Repository:** `Ivan-VHS/Pytyliki`

## Purpose

This document defines the typed project tree and the rules for names, identifiers and references. It consolidates directory-tree typing, file-structure classification, symbolic naming, object identity, address resolution, dependency references and schema links into one versioned contract.

The machine-readable instance is [`project-hierarchy.v1.json`](../project-hierarchy.v1.json). Its structural definition is [`project-hierarchy.v1.schema.json`](../schemas/project-hierarchy.v1.schema.json). The manifest records the repository's observed top-level directory roots and declares path/identifier/reference rules. It is not a claim that every file or symbol has already been inventoried.

## 1. Distinct types

| Type | Meaning | Canonical representation |
|---|---|---|
| `ProjectId` | Durable identity of this repository project | `project:pytyliki` |
| `DirectoryId` | Identity of a directory node | `directory:pytyliki/<relative-path>` |
| `FileId` | Identity of a file node | `file:pytyliki/<relative-path>` |
| `ModuleId` | Semantic identity of a module or subsystem | `module:pytyliki/<qualified-name>` |
| `SymbolId` | Semantic identity of a declared symbol | `symbol:pytyliki/<module>#<symbol>` |
| `ResourceId` | Identity of a domain-owned resource | `resource:pytyliki/<domain>/<key>` |
| `SchemaId` | Identity of a versioned serialized contract | `schema:pytyliki/<contract-version>` |
| `PathRef` | Address of a repository file or directory | Repository-root-relative POSIX path |
| `UrlRef` | Address of an external resource | HTTPS URL |
| `GitRef` | Immutable source revision | Full Git commit SHA |
| `DigestRef` | Content-addressed artifact identity | SHA-256 digest plus encoding/metadata |

A path can change while a semantic identity remains stable. Conversely, a path may be reused only after the previous path owner has been retired explicitly. Never use a display name, path string or mutable branch name as a substitute for a typed identifier.

## 2. Project tree and directory ownership

The project hierarchy is a containment tree rooted at the repository root. Each node has a path, a semantic type, an owner and a purpose. The manifest records the top-level roots detected in this repository; nested ownership is declared by the component that owns the nested subtree.

The `pathTypes` table assigns semantic types to path patterns. A pattern is a classification rule, not an assertion that every matching path currently exists. Generated files, build outputs, fixtures and vendored material keep their own ownership boundaries.

The primary domain is:

> Native processor, memory, device and compute mechanisms with bounded diagnostics and explicit hardware contracts.

## 3. Naming and normalization

- Existing public paths and symbols are preserved. This contract does not authorize mass renames or cosmetic directory reshuffles.
- New neutral directory names and neutral filenames use lowercase kebab-case.
- Source symbols follow the owning language or domain convention; their spelling is never inferred from a filename.
- Canonical path comparison uses Unicode NFC followed by case folding. Two paths that collide under this comparison are invalid, including on case-sensitive hosts.
- Stored internal paths use UTF-8 and `/` separators and are relative to the repository root.
- Stable identifiers are immutable. A moved or renamed path-derived entity needs a migration record or explicit alias to the canonical identity.

## 4. Identifier namespaces

The manifest declares typed namespaces for projects, directories, files, modules, symbols, resources, schemas and dependencies. Each namespace defines its identity subject, uniqueness scope, stability policy and example.

An identifier must carry its namespace prefix. Resolution is type-directed; an unqualified string must not be guessed to be either a path, symbol or URL. Aliases are compatibility aids and always resolve to one canonical identifier.

## 5. Reference and address model

References are typed edges between tree nodes or semantic entities:

- **Repository path:** resolve from repository root, then verify containment and expected node kind.
- **Typed identifier:** resolve through the declared namespace and canonical registry before consulting aliases.
- **Schema reference:** resolve to an explicit versioned schema; schema version mismatch is an error.
- **Module dependency:** resolve the declared module/project identity, not a guessed directory name.
- **Symbol reference:** resolve through the language-specific symbol table.
- **External URL:** HTTPS only; credentials are forbidden. Mutable external resources need a pinned revision or digest.
- **Git revision:** use a full commit SHA for reproducible locks; a branch name is descriptive, not immutable.
- **Content digest:** SHA-256 over exact bytes with the content encoding declared by the owning manifest.

These reference kinds are not interchangeable. In particular, a URL is not a local path, a Git branch is not a stable revision, and a file path is not a stable symbol ID.

## 6. Resolution procedure

A conforming consumer applies the following order:

1. Parse the manifest and validate it against the versioned JSON Schema.
2. Read the project identity and select the requested identifier namespace.
3. Normalize path text to UTF-8/NFC and POSIX separators without silently repairing invalid input.
4. Reject absolute paths, parent traversal, backslashes and control characters.
5. Resolve internal paths from the repository root and verify that symlinks cannot escape that root.
6. Compare canonical path keys using NFC plus case folding; reject collisions.
7. Confirm the target exists and has the declared node type.
8. Resolve semantic identifiers using their namespace, then an explicit alias if one exists.
9. Resolve external references only under the declared HTTPS, revision and digest policy.
10. Treat an unresolved internal reference or type mismatch as an error, not as an empty or successful result.

## 7. Native pointers, handles and address spaces

The project hierarchy stores logical references, never runtime addresses.

| Type | Meaning | Persistence |
|---|---|---|
| `PathRef`, `UrlRef`, `GitRef`, `DigestRef` | Repository or external logical reference | May be stored under the declared resolution and provenance rules |
| `BorrowedPtr<T, Region>` | Non-owning pointer valid only inside an explicit memory region | Runtime only; region lifetime and bounds required |
| `OwnedPtr<T, Allocator>` | Owned allocation with one explicit owner or a separately specified shared-ownership rule | Runtime only; allocator and destruction authority required |
| `OpaqueHandle<Kind, Generation>` | Non-dereferenceable identifier resolved only by its owning subsystem | Runtime only; owner, kind, generation and rights checked on every use |
| `ProcessVirtualAddress`, `KernelVirtualAddress`, `PhysicalAddress` | Address in a particular runtime address space | Never a project ID, file reference or persisted hierarchy field |
| `MMIOAddress<Target, Region>`, `DMAAddress<Device, Buffer>` | Device-scoped address requiring a privileged target contract | Never serialized in project manifests or general language values |

A native handle's identity is the tuple `(owner, kind, generation, rights, region, lifetime, bounds, abiVersion)`; the raw pointer or numeric address is not its identity. Revocation advances the generation. A stale generation must fail closed.

Pointer arithmetic is valid only within the allocation or region that owns the pointer and its declared bounds. Reinterpretation across address spaces, integer-to-pointer construction, unchecked dereference and implicit ownership transfer are forbidden. Borrowed pointers cannot outlive their region; owned memory is released only by the declared owner.

Repository paths, symbols and schema IDs remain logical references. Pytyliki may use ephemeral native pointers only within its C ABI and validated host boundary; the current hardware baseline still denies physical MMIO/DMA/IRQ operations. VentuSample buffer pointers are scoped to their owning offline audio buffers. OPlague does not dereference arbitrary driver or device pointers and remains read-only.

This section defines the shared type policy. It does not claim that every runtime pointer/handle implementation already exists in each repository.

## 8. Required invariants

The machine-readable `invariants` array is normative. In particular:

- containment and dependency graphs are distinct;
- stable IDs are independent from mutable addresses;
- unresolved internal references fail closed;
- case-folded and Unicode-normalized collisions are rejected;
- cross-repository dependencies are explicit and pinned where reproducibility requires it;
- no path may escape the repository boundary;
- current names remain compatible until a reviewed migration says otherwise.

## 9. Scope and evolution

This v1 contract defines structural types and resolution rules. It does not rename files, rewrite imports, claim symbol-level coverage, or change runtime behavior. Future inventory expansion must add exact paths and identities from inspected source, preserve ownership, and update the schema/manifest together.

A schema or identifier-format change requires a new contract version or a compatibility-preserving migration. Consumers must reject unknown major versions rather than guessing their meaning.


## 9. Pytyliki workstation topology

Pytyliki is a native processor/workstation and bounded observation system. Its architecture is an evidence pipeline, not a general-purpose language runtime and not a privileged device-control layer.

~~~text
contracts/ + schemas/       versioned descriptors, target and ABI contracts
          │
          ▼
iron/ + apsia/              native foundations and platform/processor-facing boundaries
          │
          ▼
src/                        C11 implementation; public ownership follows current headers
          │
          ├── machine discovery / CPU topology / ISA feature evidence
          ├── bounded probes / benchmark execution / resource accounting
          ├── ABI and layout inspection / compatibility evidence
          └── diagnostics and deterministic report composition
          │
          ▼
data/ + fixtures/           captured, labelled and bounded observations
          │
          ▼
integrations/ + federation/ Reaper request/response and cross-repository adapters
          │
          ▼
tools/ + tests/             CLI, validators, native regression and conformance evidence
~~~

The existing root-level apsia/, iron/, omega-null/, contracts/, data/, integrations/, language/, src/, tests/ and tools/ remain distinct ownership roots. Do not invent an include/ directory or move headers until the current CMake target graph and public include consumers prove that extraction is safe. The C11 core is the current bootstrap/native implementation boundary; .ptl remains the project-facing file identity.

### Pytyliki invariants

- Observation is read-only by default; measurements carry source, timestamp/profile, units and uncertainty where applicable.
- Unknown is not zero, unsupported is not false, and a missing sample is not a measured result.
- CPU/ISA support is reported from the actual detected target; no host-specific result is generalized to all machines.
- Reaper owns domain policy and orchestration. Pytyliki owns bounded native mechanism, ABI, memory and target qualification.
- Benchmarks are reproducible experiments with warm-up, sample count, limits and environmental caveats, not marketing numbers detached from conditions.

## 10. Pytyliki pull-request anatomy

A Pytyliki PR is a native-evidence packet:

| PR class | Required review packet |
|---|---|
| Discovery/telemetry | source of observation, CPUID/XSTATE/platform path, validity bits, units and unknown-state handling |
| Benchmark | workload, target profile, warm-up, iterations, resource/time budget, raw samples and aggregation method |
| ABI/layout | exact ABI version/size, alignment, ownership, lifetime, calling convention and cross-language fixtures |
| Native mechanism | memory/resource bounds, privilege/capability boundary, failure cleanup and target-specific tests |
| CLI/workstation | command contract, exit/error behavior, deterministic report, UX/accessibility and portability |
| Reaper integration | versioned request/response schema, effect admission, fail-closed cases and independent Reaper conformance |

Every performance claim must include the machine and execution conditions. A passing host test does not prove hardware access, MMIO/DMA support or another architecture's compatibility. Use [.github/pull_request_template.md](../.github/pull_request_template.md) for every change.
