# Kaskad — claim graph, exact computation and research evidence

> Version: 1.0.0  
> Date: 2026-12-02  
> Status: research-architecture proposal  
> Scope: mathematical corpus, not a runtime or general-purpose software product

## 1. Target

Strengthen Kaskad as a traceable mathematical corpus in which every definition, formula, conjecture, proof, counterexample and computation has an explicit epistemic role.

The public theory title remains **Теория Вьюненко**. The established positional base-1000 formalism remains a mathematical subsystem; it is not appended to the theory title.

## 2. Claim graph

Represent the research corpus as a typed directed graph:

~~~text
ResearchGraph = (Definitions, Assumptions, Claims, Proofs,
                 Counterexamples, Experiments, Sources, Edges)
~~~

Permitted edge meanings include defines, assumes, uses, derives, proves, refutes, specializes, verified_by, observed_by, cites and supersedes.

Do not use an untyped generic link where mathematical dependence matters. Every claim points to the exact definitions and assumptions under which it is stated.

A claim record includes: stable ID, complete statement, domain and quantifiers, notation, assumptions, dependencies, epistemic status, proof reference (when any), counterexample references, computational evidence and source revision.

## 3. Separate kinds of evidence

Keep these dimensions orthogonal:

| Dimension | Examples |
|---|---|
| Mathematical status | definition, conjecture, theorem, refuted claim, open |
| Proof status | absent, sketch, formal proof, independently checked |
| Computational evidence | none, finite exhaustive check, sampled experiment |
| Numerical evidence | exact, interval-bounded, approximate with precision/error |
| Engineering status | specified, implemented, tested, unavailable |

A finite check verifies only its declared finite domain. A numerical experiment does not prove a universal statement. A program passing tests does not prove a theorem. Do not promote a conjecture based on a generated report.

## 4. Exact base-1000 arithmetic

Preserve the canonical coefficient model:

~~~text
B = 1000
a_i in {0, ..., 999}
Val(a) = sum(a_i * B^i), i = 0..m
~~~

Keep the lexical delimiter k distinct from the numeric base and from arithmetic operators. Preserve the distinction between different coefficient groupings; for example, 50k0k and 5k00k are not silently normalized into the same source representation.

Every exact-arithmetic implementation specifies:

- coefficient order and canonical serialization;
- integer width and overflow behavior;
- normalization rules and invalid forms;
- exact comparison, addition, multiplication and conversion semantics;
- round-trip properties between source form and canonical value.

Use Reaper for typed research records and reproducible report orchestration. Use Pytyliki for bounded native exact-arithmetic kernels and reference-vector evaluation. Neither replaces the proof layer.

## 5. Tensor, geometry and operator extensions

A tensor representation is acceptable only after the index set, shape, coordinate semantics, basis, contraction rules and transformation laws are defined.

A proposed lensing, smoothing or fractal operator must declare:

1. its domain and codomain;
2. parameter units and admissible ranges;
3. invariants and boundary behavior;
4. continuity/regularity assumptions, when relevant;
5. exact or approximate evaluation rules;
6. counterexample and stability tests.

Do not introduce a mathematical operator because its name sounds useful. Do not combine independent research programs into one axiom system without an explicit mapping.

## 6. Formula admission

Any new flow or stability formula enters the corpus as a **proposed model**, not a theorem. Before acceptance, document every symbol, units, domain restrictions, singularities, sign constraints, limiting cases and known correspondences. Then state whether the expression is a definition, empirical model, conjecture, derived identity or theorem.

The expressions from the ecosystem prompt involving ln(E), K(l), F(n) and P(o) are not admitted as canonical claims until their variables and semantics are defined and reviewed. No implicit physical, probabilistic or dynamical interpretation is allowed.

## 7. Reproducible computation

Each experiment pins source revision, algorithm version, inputs, exact seed, dataset checksum, numeric precision, rounding mode, runtime budget and output digest. Reference vectors include boundary, malformed-input and overflow cases.

A report states exactly which cases ran and whether the result is exact, finite, sampled or approximate.

## 8. Acceptance criteria

The improvement is implemented only when the claim schema, graph validator, exact-arithmetic conformance vectors and evidence renderer exist; the research index resolves all referenced IDs; and CI rejects dangling dependencies, contradictory status promotion and invalid coefficient forms. Mathematical proofs remain human/formal research artifacts, not generated claims.

## 9. Multi-level mathematical research evolution

Kaskad is improved as a research corpus. Engineering work may strengthen indexing, exact computation and publication, but it must not rewrite mathematical claims or blur proof and experiment status.

| Level | Responsibility | Advancement gate |
|---|---|---|
| L0 — research governance | source identity, authorship, citation, revision and epistemic vocabulary | provenance and status consistency |
| L1 — mathematical foundations | definitions, axioms, domains, notation and scope | every symbol and assumption is locally defined |
| L2 — theory and claim records | stable claim IDs, quantifiers, dependencies and supersession | claim graph resolves and has no undeclared dependencies |
| L3 — proof and refutation | proof arguments, counterexamples and boundary conditions | independent review and explicit proof status |
| L4 — exact formal core | canonical base-1000 syntax, integer semantics and exact arithmetic | round-trip, overflow, canonical-form and reference-vector tests |
| L5 — finite computation | exhaustive checks, search bounds and reproducible algorithms | declared finite domain, exact input and bounded runtime |
| L6 — numerical research | approximation, precision, units, rounding and error intervals | numerical method and error budget are explicit |
| L7 — synthesis and crosswalk | relations to classical mathematics and independent research programs | correspondence, specialization and conjectural analogy remain distinct |
| L8 — publication and knowledge navigation | book, atlas, indexes, multilingual summaries and derived artifacts | links, citations, equation rendering and source revision validate |

No layer may promote a conjecture to a theorem, convert a numerical observation into proof, or merge independent axiom systems without an explicit formal mapping. The title of the theory remains **Теория Вьюненко**.

### Implementation waves

1. Validate canonical source, claim IDs, assumptions and reference-vector integrity.
2. Repair dependency graphs, citations and counterexample links without rewriting claims.
3. Harden exact arithmetic and finite verification with overflow/boundary vectors.
4. Separate numerical estimates from exact results and attach method/error metadata.
5. Improve book, atlas, translation and navigation as derived views of canonical sources.

### Kaskad pull-request taxonomy

Use focused families: foundations, notation, claim, proof, counterexample, exact-core, reference-vector, finite-check, numeric-method, crosswalk, citation, book, atlas or governance. A mathematical-content PR requires a claim-level diff and review evidence; a tooling PR must prove that mathematical text, IDs, statuses and citations remain unchanged.
