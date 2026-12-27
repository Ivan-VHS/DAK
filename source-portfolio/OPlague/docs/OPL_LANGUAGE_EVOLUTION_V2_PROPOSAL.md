# OPL / OPQ language evolution — domain-safe adoption v1

**Status:** design proposal only; no grammar or runtime change is made by this document.  
**Owners:** OPlague owns OPL and any future inspection-plan frontend; existing inspector adapters remain owners of evidence collection.  
**Normative v1:** [OPL Language v1](OPL_LANGUAGE_V1.md).  
**Related proposal:** [Inspection Language and Workbench Architecture](INSPECTION_LANGUAGE_AND_WORKBENCH.md).

## 1. Scope and compatibility decision

OPlague has two distinct language tracks and they must not be conflated:

- **OPL v1 (.opl)** is the implemented, declarative read-only inspection language. It parses a finite set of input declarations, typed evidence predicates and JSON report selection.
- **OPQ (.opq)** is a proposed inspection-plan language and typed OPIR pipeline described separately. It is not implemented and is not a new spelling or implicit successor for OPL v1.

The thirty workflow constructs below are evaluated against those boundaries. They do not turn OPL or OPQ into a general-purpose scripting language. The inspection path remains local, bounded, deterministic after input materialization, read-only with respect to devices and packages, and incapable of loading or executing inspected binaries.

**No syntax from this proposal is accepted source syntax.** A future feature must receive a versioned grammar, typed semantics, effect policy, verifier, resource bounds and positive/negative conformance fixtures before implementation status changes.

## 2. Data flow, transformations and state

| # | Proposal | Disposition | OPlague-specific interpretation |
|---:|---|---|---|
| 1 | Named pipeline steps | **Adapt for OPQ** | Named immutable evidence stages may label approved inspection operations. A step is a typed plan node, not a user function or arbitrary callback. Keep OPL v1 unchanged. |
| 2 | `mutate ... within` | **Reject** | Plans cannot mutate devices, packages, registry, services or evidence inputs. Derived report data is built separately from immutable evidence. |
| 3 | Conditional flow branch | **Adapt for OPQ** | A future conditional may select a report projection or a bounded pure analysis from already materialized evidence. It must not skip required safety checks or grant capabilities. |
| 4 | Unpack with fallback | **Reject silent fallback** | Missing, unsupported or ambiguous evidence remains `Unknown<T>` with a reason. A default value must never fabricate architecture, signature or compatibility evidence. |
| 5 | Transactional attempt/commit/rollback | **Reject as source mutation** | Inspection is read-only. Report publication may use an atomic temporary-file/rename boundary in the host, but a plan cannot roll back observations or imply rollback of external state. |
| 6 | Named snapshots | **Adopt as immutable evidence references** | A plan may bind a caller-selected device snapshot or package baseline by content digest and version. Snapshot identity and provenance stay attached to all derived results. |
| 7 | Automatic retry policy | **Reject in the inspection language** | Do not retry a changed or unreadable input silently. Return a stable conflict/I/O diagnostic; the caller may explicitly start a new inspection. |
| 8 | Execution mode block | **Keep existing boundary** | CLI `check` validates source without opening artifacts; `run` performs bounded read-only inspection. The only policy mode remains `read_only`; `dry_run` must not become a misleading third execution mode. |
| 9 | Deferred/lazy binding | **Reject ambient deferred reads** | Referenced inputs are resolved and bounded during an explicit run. No hidden first-read filesystem access, background event trigger or deferred device capture. |
| 10 | Generic value swap | **Reject** | Mutable variables and pointer-like values are not part of OPL's domain. Any ordering change must be an explicit, deterministic report operation. |

## 3. Contracts, types, errors and module boundaries

| # | Proposal | Disposition | OPlague-specific interpretation |
|---:|---|---|---|
| 1 | Refinement/predicate types | **Adopt as typed domain constraints** | Future types may express `ByteCount`, bounded path, architecture set or digest length. Constraints are checked at parse/plan boundaries and revalidated by the inspector; OPL v1 primitive types remain stable. |
| 2 | Phase-aware failure records | **Adopt** | Normalize diagnostics around stable code, phase (`lex`, `parse`, `resolve`, `type`, `inspect`, `report`), source span, artifact alias and safe reason. Never emit raw absolute paths or secrets. |
| 3 | Explicit require/expose contracts | **Adapt** | Keep OPL's existing `require` predicate. A future plan manifest may declare required read capabilities and an explicit report field allowlist; it must not add dynamic imports or executable exports. |
| 4 | Guard-based type narrowing | **Future OPQ candidate** | A guard may refine `Unknown<T>` only when the evidence predicate proves the refinement. The unknown branch remains explicit; no truthiness-based narrowing. |
| 5 | Exhaustive matching | **Future bounded candidate** | If a finite evidence-state enum is introduced, every state (`known`, `unknown`, `unsupported`, `invalid`) must be handled. No open-ended user-defined variant system is required. |
| 6 | Unit-bearing literals | **Adopt selectively** | Byte limits may use explicit `ByteCount` units such as KiB/MiB. Do not introduce arbitrary physical units or implicit conversions where the domain only measures bytes or counts. |
| 7 | Effect declarations | **Already a core boundary; formalize further** | OPL policy remains read-only. Future profiles enumerate exact read capabilities (selected files, supplied snapshots, optional Windows PnP read) and explicit report output. Network, shell, package execution and device mutation stay unavailable. |
| 8 | Partial function binding | **Reject** | OPL/OPQ have no general function values or arbitrary callbacks. Approved operation parameters are explicit typed fields. |
| 9 | Record projection/renaming | **Adapt to report selection** | The existing `report json` field allowlist remains authoritative. A future typed projection may select and rename approved evidence fields, but cannot inspect arbitrary host objects or reveal suppressed config values. |
| 10 | Preconditions and postconditions | **Adopt as plan assertions** | Separate input/workspace preflight conditions from post-inspection evidence requirements. Both use stable diagnostics; a passed predicate is evidence for that run, not a compatibility certification. |

## 4. Composition, iteration and meta-forms

| # | Proposal | Disposition | OPlague-specific interpretation |
|---:|---|---|---|
| 1 | Indexed/stepped `for` loop | **Reject** | No general loops. Inspection work remains a finite list of approved operations with compiled resource limits. |
| 2 | Accumulator/reduce chain | **Adapt to bounded built-ins** | A small allowlist of deterministic aggregates (for example verified file count or total bytes) may operate on bounded evidence arrays. No user-supplied reducer function. |
| 3 | Right/left function composition | **Adapt to named plan stages** | A future OPQ pipeline may compose registered operations in declared order. It does not create first-class functions or add another general expression language. |
| 4 | Declarative named rules | **Future bounded candidate** | Named rules may express a finite set of pure hardware-ID or architecture predicates. Every rule must preserve `candidate`/`unknown` status and must never produce a safety or compatibility verdict. |
| 5 | Scoped configuration block | **Adapt to immutable declarations** | Existing workspace and read-only policy declarations are the configuration context. Nested overrides must create a new validated immutable profile, not mutate process environment or expand limits at runtime. |
| 6 | Dedented multiline literal | **Defer / low value** | Current inputs are paths, identifiers and bounded configuration scalars. Multiline text is not needed for the inspection contract; do not expand the lexer without a concrete report/template need. |
| 7 | Seeded sequence generator | **Reject** | Synthetic data generation is not evidence acquisition and must not be confused with device or package observations. |
| 8 | Weighted branch selection | **Reject** | Inspection and evidence classification must be deterministic. Random selection has no place in deciding which evidence is collected or how a candidate is classified. |
| 9 | Lexical file-handle scope | **Keep inside adapters** | The inspector owns file descriptor lifetime and closes resources on every path. OPL exposes bounded artifact values, not raw handles or user-managed file lifetimes. |
| 10 | Macro/template block | **Adapt to data templates only** | Reusable inspection profiles may be versioned declarative data. No user macros, AST rewriting, generated host code or arbitrary expansion. |

## 5. Delivery order

1. Preserve OPL v1 grammar and `read_only` semantics.
2. Complete OPQ's typed operation/effect model and resource-limit manifest before adding more authoring syntax.
3. Standardize phase-aware diagnostics and immutable snapshot provenance across OPL and existing inspectors.
4. Add only domain-safe constructs with exact semantics: named stages, typed byte quantities, explicit pre/post predicates and bounded report projections.
5. Keep unknown evidence explicit; never make a fallback, default or heuristic look like verified evidence.

## 6. Acceptance gates

A future OPL/OPQ capability is eligible for `implemented` only when:

- source grammar and typed IR agree on exact operations and field types;
- every operation has an explicit read capability, bound and stable failure category;
- path traversal, symlink, file-size, archive, duplicate-key and malformed-input cases fail closed;
- deterministic fixtures prove identical semantic report content for identical inputs and plan versions;
- unknown, unsupported and non-matching evidence remain distinct;
- no test or implementation path loads, executes, extracts, installs or mutates inspected artifacts or device state.

This document is an adoption map, not a new language version, implementation claim or authorization to add general-purpose control flow.
