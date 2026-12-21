# Scientific Corpus Revision Standard v1

**Document ID:** `IVAN-VHS-NTSR-001`  
**Version:** 1.0.0  
**Status:** normative review procedure  
**Applies to:** all Ivan-VHS repositories, all inventoried theoretical and scientific material, and scientific/technical claims in specifications, contracts, implementation reports, benchmarks and documentation  
**Relationship:** mandatory scientific-review module within КНФ-20; complements RCS and the Unified Documentation and Semantics Standard

## 1. Purpose and authority

The Scientific Corpus Revision and Semantic Consolidation procedure (NTSR) improves scientific rigor, terminology, compactness, reproducibility and information density without weakening meaning or evidence.

NTSR applies to the complete inventoried corpus, not only newly edited files. The corpus includes theories, axioms, definitions, concepts, models, claims, conjectures, proofs, counterexamples, research plans, methods, datasets, sources, experiments, implementation notes, specifications and documents that make scientific or measurable technical claims.

The procedure is editorial and epistemic governance. It does not create scientific validity, prove a theorem, certify a system, establish peer review or turn an engineering design into a scientific result.

The authority order in the Unified Documentation and Semantics Standard remains in force: source code and executed tests describe implementation; schemas define data contracts; primary sources support attributed facts; mathematical proofs support mathematical theorems; documentation explains but does not override these sources.

## 2. Required preservation rules

Every revision MUST preserve:

- the exact scope, assumptions, quantifiers, definitions and conditions of a claim;
- proofs, proof dependencies, counterexamples, failed approaches and negative results;
- uncertainty, confidence limits, error bounds, caveats and known limitations;
- source identity, author attribution, dates, versions, citations and provenance;
- reproducibility parameters, units, datasets, environment details and transformation history;
- unique results and distinctions, even when they are inconvenient or make a text longer.

A reduction in word count is not, by itself, an improvement. Never delete material merely because it is long, unfamiliar, difficult to translate or inconsistent with a preferred conclusion. Never silently replace an original statement: retain revision history or a traceable change record.

A duplicate may be removed only after semantic equivalence is established. Preserve one canonical definition and link every dependent use to it. Similar wording does not prove equivalent meaning.

## 3. Epistemic classification

Every substantive scientific claim MUST be classified at the appropriate granularity. Use explicit labels or a structured registry for:

| Class | Minimum interpretation |
|---|---|
| Definition | Introduces a term or object; not a discovery or theorem |
| Axiom / postulate | Accepted starting assumption within a named formal system |
| Assumption | A condition required by a model, method or argument |
| Lemma / proposition / theorem / corollary | A mathematical claim with stated premises and proof obligations |
| Conjecture / open problem | Not proved; open status and scope remain visible |
| Counterexample / refutation | A verified case that disproves a stated universal or conditional claim |
| Formal derivation | A conclusion derived under explicit premises and inference rules |
| Empirical observation | Observation tied to a source, sample, method and limitations |
| Numerical / computational result | Output tied to algorithm, parameters, precision, domain and environment |
| Simulation / model output | Result of a model, not direct observation of the modeled system |
| Engineering requirement / design decision | Normative project choice, not a scientific law |
| Hypothesis / interpretation / analogy / metaphor | Exploratory or explanatory material, never presented as established fact |

Do not upgrade a claim's epistemic class because it appears in a README, catalogue, test, schema, generated report or repeated description. A passing test establishes only the tested behavior in the tested domain. A finite exhaustive check establishes only the finite domain it actually enumerated.

## 4. Twenty-stage NTSR / КНФ-20 review

Run the stages in order over the full inventory. Record stage outcome, evidence, unresolved questions and the exact revision reviewed. A stage may be marked not applicable only with a reason. An unperformed stage is not passed.

1. **Corpus inventory.** Enumerate relevant files, datasets, registries, sources, generated materials and cross-repository references. Record the revision, paths, ownership and exclusions.
2. **Coverage reconciliation.** Compare the inventory with READMEs, navigation indexes, project contracts, research catalogues and prior audit registers. Resolve unexplained omissions and orphaned material.
3. **Source and provenance verification.** Confirm origin, authorship, publication state, version, date, stable identifier and retrieval location. Never invent DOI, authors, publication status or source metadata.
4. **Claim extraction.** Identify atomic claims, definitions, assumptions, conclusions, measurements and normative requirements. Split compound sentences when they contain claims with different evidence.
5. **Epistemic classification.** Mark each claim using the classes in §3. Separate fact, proof, hypothesis, interpretation, engineering decision and planned work.
6. **Axiomatic and formal-system audit.** State the formal system, primitives, axioms, inference rules, domains and consistency assumptions. Find hidden premises and circular definitions.
7. **Assumption and boundary audit.** Make implicit premises explicit; identify scope, initial conditions, exceptions, excluded cases and limits of generalization.
8. **Definition and terminology audit.** Remove overloaded terms, incompatible synonyms and undefined jargon. Give each canonical term one stable meaning and define aliases explicitly.
9. **Notation, units and type audit.** Check symbols, indices, dimensions, units, coordinate systems, data types, normalization and domain/codomain declarations. Preserve the distinction between missing, null, zero, empty and undefined.
10. **Logical consistency audit.** Check quantifiers, implication direction, equivalence, dependency order, contradictions and compatibility with adjacent claims. Do not resolve a contradiction by silently weakening a claim.
11. **Proof and derivation audit.** Reconstruct proof dependencies; check every inference, cited theorem, case split, edge case and conclusion. Label incomplete, conditional and machine-assisted arguments precisely.
12. **Counterexample and falsifiability audit.** Search for counterexamples, boundary failures and alternative explanations. For empirical or predictive claims, define what observation would count against the claim.
13. **Methodology audit.** Check whether the method answers the stated question; inspect sampling, controls, baselines, bias, error sources, assumptions, stopping criteria and statistical interpretation.
14. **Data and measurement audit.** Verify dataset identity, units, transformations, missing values, provenance, measurement protocol, calibration, uncertainty, sample size and integrity.
15. **Reproducibility audit.** Capture commands, source revision, parameters, dependencies, platform, random seeds, precision, environment and expected artifacts. A result without enough information to reproduce it remains limited.
16. **Computational-evidence boundary.** Distinguish symbolic proof, proof-assistant checking, finite verification, tests, simulation, numerical approximation and heuristic search. State exactly what the tool established and what remains unproved.
17. **Independent source and crosswalk verification.** Corroborate claims against authoritative independent sources where possible. Check cross-repository contracts, identifiers, versions, dependency direction and ownership. A copied claim is not independent corroboration.
18. **Semantic deduplication and contradiction register.** Find exact and meaning-level duplicates, inconsistent definitions, stale claims and competing sources of truth. Consolidate only proven equivalents; preserve genuine disagreement as an explicit issue.
19. **Formal compaction and academic editing.** Shorten redundant exposition, normalize structure, move repeated definitions to canonical locations, improve information density and use precise academic language. Preserve all conditions, evidence, uncertainty and traceability.
20. **Independent final verification and acceptance.** Recheck the revised corpus against the original claims and all required stages. Confirm links, references, schemas, examples, localized texts and machine-readable registries; record reviewer, date, exact revision and remaining limitations.

## 5. Review loops and completion

The twenty stages form one ordered pass, not twenty redundant copies of the same review. After stages 18–19, revisit any earlier stage affected by a changed definition, proof, source, dataset or scope. Continue only until the review reaches a documented stable state or an explicit blocker is recorded.

For a material scientific change, require:
1. an author/reviser pass;
2. a separate verification pass by a reviewer who did not make the change, where independent review is required or available;
3. a final evidence and scope reconciliation.

Where independent expertise is unavailable, record that limitation. Do not label an internal repository review as external peer review.

## 6. Controlled compaction rules

Prefer these transformations:

- replace repeated explanations with one canonical definition and precise links;
- move symbol tables, assumptions and common method details to a shared section referenced by dependent results;
- replace ambiguous prose with explicit predicates, types, equations or tables when they reduce ambiguity;
- distinguish the result from its proof, evidence and interpretation;
- remove only statements that are genuinely redundant, obsolete or contradicted, and retain a change record.

Do not compress away a proof step needed to validate an inference, an exception, an uncertainty range, a negative result, a safety boundary or a reproduction parameter. Do not replace a detailed result with a slogan, acronym or unexplained formula.

## 7. Evidence and status model

For each claim or review item, record as applicable:

- stable ID and claim type;
- exact statement and scope;
- source and provenance references;
- assumptions and dependencies;
- evidence type, location and revision;
- review stage and reviewer;
- result, limitations and unresolved questions;
- supersedes/superseded-by links and change rationale.

Use RCS inventory labels `DONE`, `PARTIAL`, `STUB`, `MISSING` and `DEPRECATED` only for the audit state they describe. Keep them separate from capability maturity, runtime state, verification result and integration policy. A whole-repository completion claim requires a reconciled inventory and evidence for every in-scope item; a sampled review must be labelled as sampled.

## 8. Project-specific application

The standard is ecosystem-wide but domain-sensitive:

- **Kaskad:** apply the full mathematical and scientific proof discipline. Computation, finite checks and numerical experiments remain supplementary to proof.
- **Reaper:** apply it to language semantics, formal IR, compiler claims, ABI/layout assertions, algorithms and repository-policy logic. Executable behavior requires source and test evidence.
- **Pytyliki:** apply it to hardware models, measurement/diagnostics, dimensional and memory contracts, VELIRON/KREMNIY profiles and evidence records. Preserve C11 as the authoritative engineering implementation boundary where specified.
- **DAK:** apply it to kernel invariants, scheduling, memory, ABI, security, performance and desktop/system claims. Separate mathematical properties from host prototypes and policy documents.
- **OPlague:** apply it to device compatibility, driver metadata, telemetry, security and performance claims. Read-only inspection or a hash match is not a safety verdict or publisher authentication.
- **VentuSample:** apply it to DSP algorithms, signal measurements, loudness, stochastic routing and genre scoring. Distinguish signal-processing properties from artistic labels or genre interpretation.

A domain that contains no scientific claim may be marked not applicable for the proof-specific stages, but its factual, performance, safety and compatibility claims remain subject to provenance and evidence review.

## 9. Acceptance criteria

An NTSR review is accepted only when:

- inventory scope and exclusions are explicit and reconciled;
- every in-scope claim has an epistemic class and source/evidence reference or a recorded evidence gap;
- definitions, symbols, units and terms are stable and unambiguous;
- proofs and derivations are checked at the level claimed;
- empirical and computational results state method, domain and limitations;
- duplicates and contradictions are resolved or retained as explicit tracked issues;
- compaction preserves semantics, proof obligations, uncertainty, provenance and unique results;
- the source, schema, tests, CI, docs and localized materials agree at the reviewed revision;
- unresolved items are assigned truthful RCS and maturity states;
- the audit report identifies the exact revision and does not overstate coverage.

**Acceptance statement:** NTSR completion means that the stated corpus passed the stated review procedure at the recorded revision. It does not certify the truth of every theory, guarantee external recognition or substitute for specialist peer review.
