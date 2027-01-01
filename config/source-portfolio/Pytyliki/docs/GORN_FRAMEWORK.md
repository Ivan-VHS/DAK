# GORN framework — heterogeneous mathematical language system

**Canonical name:** GORN — Global Oriental Real-Mathematics kNowledge  
**Host project:** Pytyliki  
**Framework baseline:** 0.1.0  
**Implementation language:** portable C11  
**Maturity:** framework foundation and dialect registry; domain parsers and mathematical engines remain separate work

## 1. Purpose

GORN is a framework for building a family of mathematical languages rather than forcing every mathematical domain into one uniform syntax. It is hosted by Pytyliki as a local, bounded C11 framework. The intended system combines independent grammars, notations and paradigms with explicit semantic adapters and a shared canonical mathematical intermediate representation (IR).

GORN is not a replacement for Pytyliki's processor workstation, QCS frontend or numerical metric library. It is a new mathematical-language subsystem alongside them.

## 2. Governing principle: maximal heterogeneity at the language boundary

A GORN project may use different grammar worlds in one mathematical work:

- symbolic and operator notation;
- predicate and proof notation;
- coordinate and invariant geometry;
- indexed tensor notation;
- evolution and flow notation;
- bracket-oriented Poisson notation;
- chain-complex and cohomology notation;
- category and morphism notation;
- user-defined, freeform and composite grammars;
- reflective and self-describing metasyntax.

These worlds are intentionally not normalized into a single surface syntax. Each dialect owns its lexical rules, precedence, delimiters, layout, declarations, scoping rules and notation policy.

Heterogeneity applies independently to syntax, notation, paradigm, type vocabulary, semantic interpretation, execution strategy, proof style, spatial representation, composition and metaprogramming. A dialect may be declarative in one region and operator-oriented in another. Such mixing must be explicit at language boundaries.

## 3. Shared core without a uniform surface grammar

The common layer is deliberately narrow:

1. stable dialect identity and versioned metadata;
2. source spans and diagnostics;
3. a bounded, source-aware canonical transport IR;
4. explicit semantic-profile identity;
5. explicit adapter registration;
6. trust and maturity metadata;
7. module boundaries and composition contracts.

The canonical transport IR is an interoperability format, not a claim that all mathematical notions are equivalent or that one notation can express every domain naturally. IR nodes preserve the originating dialect identifier and source span. Domain-specific information may be carried by future typed IR extensions rather than erased during normalization.

A dialect adapter translates its own syntax into canonical IR. Another adapter may render the same semantic object in a different notation. Cross-dialect transformations require explicit mappings and declared preconditions.

## 4. Dialect worlds

The initial catalogue reserves profiles for:

| Profile | Intended area | Surface character |
|---|---|---|
| core.symbolic | Formulae and operators | symbolic |
| core.logical | Logic and predicates | declarative |
| core.geometric | Geometry | coordinate and invariant |
| core.tensorial | Tensor calculus | indexed |
| core.dynamic | Evolutionary systems | flow-oriented |
| core.proof | Formal proofs | terms and tactics |
| core.freeform | User-authored grammars | unrestricted profile |
| core.mixed | Polyglot mathematical documents | composite |
| core.custom | User notation | custom symbols |
| core.meta | Language and grammar construction | reflective |
| core.self | GORN self-description | self-hosting boundary |
| math.algebra | Algebraic structures | symbolic and operator |
| math.geometry | Differential and general geometry | geometric |
| math.nijenhuis | Nijenhuis geometry | tensor and bracket |
| math.poisson | Poisson geometry | bracket |
| math.hamiltonian | Hamiltonian mechanics | symplectic and flow |
| math.integrable | Integrable systems | Lax and evolution |
| math.pde | Partial differential equations | differential |
| math.cohomology | Cohomology and complexes | graded and chain |
| math.category | Category theory | morphism and diagram |
| math.number_theory | Number theory | arithmetic and positional |

These are reserved profiles, not completed parsers. The C11 registry currently reports their maturity as profile-only and does not pretend that their grammar, symbolic semantics or proof engine already exists.

## 5. Framework layers

### GORN CORE

Owns stable identifiers, diagnostics, bounded buffers, source spans and common status codes.

### GORN GRAMMAR

Owns independently versioned grammar profiles and parser adapters. The framework supports explicit in-process callback registration; it does not load arbitrary shared libraries, execute source text or download extensions.

### GORN NOTATION

Owns notation tables, symbol aliases, precedence and rendering preferences per dialect. Notation is not globally canonicalized.

### GORN TYPE

Will define domain-specific type systems, including dependent, graded, dimensional and geometric types. The initial IR is a transport structure and is not yet a complete type checker.

### GORN IR

Carries node kinds, dialect identity, source provenance and bounded expression text. This baseline is a transport IR, not a complete typed mathematical IR. Current C11 storage is caller-owned and fixed-capacity to keep memory use explicit.

### GORN SEMANTICS

Will provide explicit semantic profiles and mappings between domains. A syntax adapter alone does not establish mathematical meaning.

### GORN SYMBOLIC

Will implement exact symbolic expressions, rewrite systems and domain-specific algebra. It is not implemented by the current profile registry.

### GORN PROOF

Will host a small trusted proof kernel, proof terms and independently checkable certificates. A theorem declaration, a numerical experiment or a successful parser run is not a proof.

### GORN META / THEORY FACTORY

Will allow users to define grammars, type vocabularies, semantic profiles and theory packages inside GORN. This requires staged reflection and a stratified metatheory; unrestricted self-reference must not collapse logical universes.

### GORN SELF

Will gradually support self-description and self-hosting. Self-hosting is a later milestone and is not implied by the current C11 registry.

## 6. Mathematical modules

The reserved domain map includes algebra, geometry, tensor calculus, Nijenhuis geometry, Poisson geometry, Hamiltonian mechanics, integrable systems, PDEs, cohomology, category theory and number theory.

The Nijenhuis profile is intended to represent smooth manifolds, vector fields, endomorphism fields, Lie brackets and the Nijenhuis torsion

N_L(X,Y) = [LX,LY] - L[LX,Y] - L[X,LY] + L^2[X,Y].

Its defining condition is N_L = 0 for all smooth vector fields X and Y. This document records the mathematical target; the current framework does not compute this tensor or prove Nijenhuis theorems.

Poisson and Hamiltonian profiles will similarly require explicit Schouten-bracket, bivector, symplectic and flow semantics. Integrable-system profiles will need differential-operator algebra, Lax pairs and spectral data. Cohomology profiles will need typed chain complexes, differentials and verified maps. No such engine is claimed as implemented in this baseline.

## 7. Composition model

A document may declare several dialect regions. Each region is parsed by its selected adapter and translated into canonical IR. Composition is permitted only through explicit shared declarations or typed mappings.

A future composite document should preserve:

- source order and exact source spans;
- dialect identity for every node;
- local symbol scopes and notation choices;
- semantic-profile identity;
- conversion preconditions and proof obligations;
- original expressions for round-trip rendering where available.

Ambiguous syntax must be rejected or explicitly disambiguated. GORN must not silently reinterpret a symbol because another dialect gives it a different meaning.

## 8. C11 API and resource rules

The current public interface is in src/gorn.h and implementation in src/gorn.c.

- Registry and IR storage are caller-owned and fixed-capacity.
- Parser input is limited to 1 MiB per call.
- A parser is invoked only after explicit callback registration by trusted in-process code.
- Parsing stages into a temporary IR; failed parsing does not append partial nodes to the caller's output.
- IR nodes carry dialect IDs and one-based line/column positions.
- All source spans are checked for size overflow.
- The GORN core itself performs no dynamic library loading, network access, process execution, filesystem access or hardware access.
- Parser callbacks are trusted native code executed inside the host process; they are not sandboxed and must not be accepted from untrusted sources.
- The callback API passes source text, dialect identity, bounded IR storage and diagnostics. It does not grant additional hardware capabilities.
- No parser, symbolic engine, theorem prover or mathematical semantics is shipped by the initial catalogue.

## 9. CLI

The framework exposes:

~~~sh
pytyliki-gorn profiles
pytyliki-gorn show math.nijenhuis
pytyliki-gorn self-check
~~~

The CLI inventories reserved dialects and reports adapter availability. It does not compile or execute mathematical source code.

## 10. Relationship with existing Pytyliki components

- QCS remains its own bounded, frame-aware syntax frontend.
- The metric geometry library remains a numerical metrics API; floating-point outputs are not exact symbolic results or formal proofs.
- GORN is added as a distinct C11 framework with its own registry, parser-adapter boundary and IR.
- Future QCS, Reaper or other language bridges must use explicit, versioned adapters and trust boundaries. They are not enabled by implication.

## 11. Delivery phases

1. **Foundation (this baseline):** registry, heterogeneous dialect profiles, bounded adapter API, source-aware canonical IR, CLI inventory and CTest coverage.
2. **Syntax adapters:** one independently tested adapter per selected grammar world; mixed-document boundaries and diagnostics.
3. **Mathematical IR:** typed expressions, binders, scopes, exact literals, tensors, operators, maps and differential forms.
4. **Exact symbolic kernel:** rational arithmetic, expression normalization and safe rewrite rules.
5. **Domain engines:** geometry, Nijenhuis, Poisson, Hamiltonian, integrable systems, PDE and cohomology.
6. **Proof kernel:** formal proof terms and certificate validation, separated from numerical testing.
7. **Meta and theory factory:** user-defined grammars, semantic profiles and theory packages.
8. **Self-hosting:** staged GORN compiler implementation and reproducible bootstrap.

Each phase requires its own public API, examples, tests and maturity evidence. Do not mark a phase implemented merely because a profile or design document exists.

## 12. Acceptance criteria for the foundation

- At least 20 distinct built-in dialect profiles exist.
- Surface profiles retain different paradigm, notation, grammar and semantic identifiers.
- A custom dialect can be registered without changing the core.
- Parser callbacks are opt-in and only trusted in-process functions are invoked.
- Parser output is staged and validated before it reaches caller-owned IR.
- Unknown dialects, duplicate identifiers, invalid spans and capacity overflow are rejected.
- The catalogue and API build as portable C11 on supported Windows/Linux toolchains.
- CTest covers registry, extension, parser isolation and IR validation.
