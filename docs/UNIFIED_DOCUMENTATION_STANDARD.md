# Ivan-VHS Unified Documentation and Semantics Standard

**Document ID:** `IVAN-VHS-DOCS-STD-001`  
**Version:** 1.2  
**Scope:** all Ivan-VHS repositories, their documentation, machine-readable project contracts and cross-project integrations  
**Normative language:** MUST, SHOULD and MAY are used in their ordinary standards-writing sense.

This standard establishes one shared vocabulary and one consistent way to describe implementation maturity, runtime state, verification results, evidence and project boundaries. It does not make the repositories identical products: each project keeps its own architecture, domain terminology, interfaces and technical constraints.

## 1. Authority and source of truth

Use the following authority for the type of fact being described:

1. **Source code** defines the behavior currently implemented.
2. **Tests and CI results** show which behavior was exercised, with the limits of the tested platform, configuration and revision.
3. **Versioned schemas, protocol definitions and ABI declarations** define machine-readable and externally visible contracts.
4. **Build files and release workflows** define supported build and packaging procedures.
5. **Documentation** explains the behavior, constraints and supported workflows; it MUST agree with the sources above.
6. **Diagrams, screenshots and catalogues** are explanatory evidence or inventories. They are not implementation proof by themselves.

When these sources disagree, do not silently choose the most optimistic description. Record the discrepancy, check the current source and tests, then correct the lower-authority description. A roadmap, registry entry, mock-up, reserved identifier or design proposal MUST NOT be described as a shipped capability.

A document may be authoritative for a design decision or a normative contract. That does not make it proof that the contract is implemented.

## 2. Canonical terminology

Use these terms consistently:

| Term | Meaning |
|---|---|
| **Repository** | The version-controlled code and assets in one Git repository. |
| **Project** | The product and engineering work represented by a repository. |
| **Product** | The user-facing application, tool or library delivered by a project. |
| **Component** | A bounded implementation unit, such as a service, module, process, library or UI subsystem. |
| **Capability** | A user-visible or machine-observable behavior that can be stated and verified independently. |
| **Feature** | A user-oriented grouping of one or more capabilities. A feature is not automatically fully implemented. |
| **Contract** | A normative statement of inputs, outputs, invariants, limits, errors and compatibility expectations. |
| **Interface** | A boundary through which components or projects exchange calls or data. |
| **Schema** | A machine-readable description of a structured data format and its validation constraints. |
| **API** | A source-level or message-level callable interface. |
| **ABI** | A binary-level calling, layout, symbol and compatibility contract. |
| **Runtime state** | The current operational condition of a component or process. |
| **Implementation maturity** | How far a capability has progressed from specification to verified behavior. |
| **Verification evidence** | A reproducible test, CI result, capture, benchmark or review supporting a specific claim. |
| **Integration policy** | Whether a connection to another component or project is required, optional or explicitly enabled. |

Use **capability** for atomic status claims. Avoid assigning one maturity value to a broad product area when its constituent capabilities have different maturity.

## 3. Keep status dimensions separate

A bare word such as “status” is ambiguous. New documentation SHOULD name the dimension explicitly: `maturity_status`, `runtime_state`, `verification_status`, `integration_policy` or `inventory_state`.

### 3.1 Implementation maturity

Use only these canonical identifiers for capability maturity:

| Identifier | Meaning | Minimum evidence |
|---|---|---|
| `not_assessed` | The capability has not been audited against current source and tests. | No implementation claim may be made. |
| `specified` | A written contract, design or schema exists; executable behavior is not claimed. | Link to the specification or schema. |
| `planned` | Work is accepted as a future target but is not implemented. | State the intended scope and acceptance conditions. |
| `partial` | A working subset exists; missing behavior and boundaries are explicit. | Source paths and tests for the implemented subset. |
| `implemented` | The described behavior exists in the product and is connected to a real workflow. | Source paths and a reproducible way to exercise it. |
| `verified` | The implemented capability meets its stated acceptance criteria in the named environment and revision. | Passing relevant tests or reproducible checks, with environment and revision recorded. |
| `deprecated` | The capability remains for compatibility but SHOULD NOT be used for new work. | Reason, replacement and migration/removal policy. |
| `unsupported` | The project explicitly does not provide or support the capability. | A clear scope or architecture boundary. |
| `not_applicable` | The capability does not apply to this project or component by design. | A brief reason tied to project scope. |

Rules:

- `verified` implies `implemented`; it is not a synonym for “documented”.
- `specified` and `planned` are not interchangeable. A specification describes a contract; a plan records accepted future work.
- `partial` MUST say what works and what does not.
- `implemented` MUST NOT imply complete parity, production readiness, certification or universal platform support.
- `deprecated` is not the same as removed. Use `unsupported` when the capability is not provided.
- `not_assessed` and `unknown` MUST NOT be presented as negative test results.
- A catalogue count, feature ID or registry entry MUST NOT raise a capability's maturity.

### 3.2 Runtime state

Runtime state describes what a component is doing now, not how complete its implementation is. Where a shared lifecycle is suitable, use these identifiers:

| Identifier | Meaning |
|---|---|
| `uninitialized` | The component has not started initialization. |
| `initializing` | Initialization is in progress. |
| `ready` | Initialization succeeded and the component can accept work. |
| `running` | The component is processing an operation or workload. |
| `degraded` | The component remains usable, but a documented capability or dependency is unavailable. |
| `stopping` | Shutdown is in progress. |
| `stopped` | The component is not running and has shut down normally. |
| `failed` | The component cannot continue the current lifecycle or operation. |
| `unknown` | The state was not observed, is stale or cannot be determined. |

A component MAY define domain-specific substates, such as audio-render, package-inspection or device-discovery states. It MUST document their meaning and map them to the shared lifecycle where that mapping is meaningful. Do not force irrelevant states onto a component.

For every non-trivial state machine, document the state owner, entry conditions, exit conditions, valid transitions, timeout behavior and failure recovery. Do not use `implemented`, `planned` or `verified` as runtime states.

### 3.3 Verification result

Use these identifiers for a test, build, check or review execution:

| Identifier | Meaning |
|---|---|
| `not_run` | The check has not been executed. |
| `passed` | The check completed and met its stated criteria. |
| `failed` | The check executed and did not meet its criteria. |
| `blocked` | The check could not be completed because a prerequisite or environment was unavailable. |
| `skipped` | The check was intentionally not run under the documented conditions. |
| `not_applicable` | The check does not apply to this target. |

A missing dependency is `blocked`, not `passed`. A skipped test is not evidence of success. A passing test applies only to the behavior, revision, platform and configuration it actually exercised.

### 3.4 Integration policy and availability

Use integration policy separately from maturity:

- `required` — the documented workflow requires the integration.
- `optional` — the integration is supported but not necessary for the core product.
- `opt_in` — the operator or caller must explicitly enable or select it.
- `disabled` — the integration is deliberately disabled in the described configuration.
- `not_applicable` — no such integration exists in the project scope.

Describe current availability separately: available, unavailable in this environment, disabled by configuration, failed, or unknown. A capability may be implemented while an optional integration is disabled. An integration may be planned without an implementation. The words `optional` and `opt_in` MUST NOT be used as implementation-maturity values.

### 3.5 Legacy manifest fields

Some existing project-contract v1 files use a generic `status` property in more than one object type. Interpret it according to that object's schema and context; do not infer that every `status` field means capability maturity.

This standard does not silently change existing manifest schemas or field meanings. Any schema migration MUST be versioned, validated by the repository's contract checks and documented with a compatibility path. New schemas SHOULD use explicit property names for each status dimension.

### 3.6 Repository completeness inventory state (RCS)

Use the following five values only for the state of an item in a repository-completeness inventory. This is a separate axis from capability maturity, runtime state, verification result and integration policy.

| Inventory state | Meaning | Minimum acceptance evidence |
|---|---|---|
| `DONE` | The in-scope item exists and all item-specific acceptance criteria are satisfied. | Source or authoritative artifact, linked tests/checks, exact revision and reproducible evidence. |
| `PARTIAL` | A real subset exists, but one or more declared criteria remain unmet. | Evidence for the working subset plus explicit gaps and next acceptance criteria. |
| `STUB` | Only a placeholder, scaffold, reserved identifier, mock, design-only artifact or non-operational shell exists. | Exact placeholder location and the missing behavior; never imply that it works. |
| `MISSING` | No qualifying artifact or implementation exists in the audited scope. | Inventory/search scope and the unmet requirement; absence claims must state the checked revision and scope. |
| `DEPRECATED` | The item is retained only for compatibility or has been superseded and must not be extended for new work. | Deprecation reason, replacement, compatibility boundary and migration/removal policy. |

Rules:

- `DONE` is not automatically equal to capability maturity `implemented` or verification result `passed`; the axes answer different questions. A RCS item may be DONE because the required documentation, design or inventory itself is complete while the product capability remains only `specified`.
- `PARTIAL` must name the unmet criteria; it must not be used as a vague synonym for uncertain.
- `STUB` must not be promoted to `PARTIAL` or `DONE` merely because its identifier, schema or UI shell exists.
- `MISSING` is a scoped finding, not a claim that no such capability exists anywhere. Record repository, branch/revision, directories and search method.
- `DEPRECATED` requires a migration path and must not erase historical evidence.
- Every RCS row MUST carry a stable item ID, owner, scope, status, evidence references, acceptance criteria, reviewer/date and next action or an explicit no-action rationale.
- The audit summary MUST report counts by state and identify unassessed or excluded areas; do not silently omit them.

## 4. Evidence and claims

Every material implementation claim SHOULD point to the smallest useful evidence set:

- source files or public declarations;
- focused unit or integration tests;
- CI workflow and the tested platform/configuration;
- schema validation or protocol conformance checks;
- a real application capture for a visual/UI claim;
- a benchmark with hardware, OS, build mode, workload and measurement method;
- a manual review record when automation cannot establish the claim.

Use precise wording:

- **“Implemented”** means the behavior exists and is wired into a real path.
- **“Verified”** means the stated acceptance check passed; name the check and environment.
- **“Measured”** means an actual measurement was performed; report conditions and method.
- **“Simulated”** means the result comes from a model or simulation, not physical hardware or a live system.
- **“Example” / “demo”** means illustrative input or output, not live production data.
- **“Read-only”** applies only to the specific operations shown to avoid writes.
- **“Safe”, “secure”, “compatible”, “production-ready” and “certified”** require a defined threat, compatibility or operational scope and evidence. Do not use them as decorative adjectives.

Performance claims MUST NOT be based only on a proposed algorithm, a synthetic example or a single unqualified timing. Hardware and operating-system observations MUST state platform restrictions. A screenshot proves the visible state of that capture, not hidden runtime behavior.

## 5. Documentation structure

Use a predictable documentation hierarchy:

| Location | Responsibility |
|---|---|
| Root `README.md` | Product identity, verified scope, current capabilities, boundaries, quick start and links to authoritative docs. |
| Localized root READMEs | Equivalent scope, maturity, warnings, commands and links in the target language. |
| `docs/README.md` | Complete, maintained navigation index for technical documentation. |
| `docs/ARCHITECTURE.md` | Actual components, data/control flow, dependencies, trust boundaries and failure paths. |
| `docs/FEATURES.md` | Capability-level maturity matrix, constraints and evidence. |
| `docs/ENGINEERING.md` | Build, test, review, security and release gates. |
| Contract/API/ABI/schema documents | Exact versioned external behavior and compatibility rules. |
| User/operator guides | Reproducible tasks, prerequisites, expected outcomes and recovery steps. |
| Catalogues and roadmaps | Clearly labelled inventory or future work; never a substitute for feature documentation. |

Normative or frequently changing technical documents SHOULD include: purpose, scope, maturity where relevant, current behavior, explicit non-goals/boundaries, evidence, verification instructions and related links. Do not add empty headings merely to satisfy a template.

The documentation index MUST link the current canonical standard and all maintained normative documents. Remove or repair stale links when files are renamed or deleted. Avoid duplicate competing descriptions of the same contract: choose one canonical document and link to it.

## 6. Language and localization

English identifiers in code, schemas and machine-readable status values remain canonical and stable. Translations MAY localize prose, headings and examples, but MUST preserve:

- the same capability scope and maturity;
- the same runtime-state and verification meanings;
- warnings, limitations, safety boundaries and non-goals;
- command names, file paths, schema keys, enum values and version identifiers;
- the same evidence strength.

A localized README MUST NOT claim more than the canonical README. Keep technical terms consistent across English, Ukrainian, Russian and Simplified Chinese documentation. When a term has no safe direct translation, retain the canonical identifier and explain it once.

## 7. Cross-project contracts

Projects remain independently buildable and retain ownership of their own implementation. A federation or peer integration MUST state:

- provider and consumer;
- interface name and explicit version;
- transport and data direction;
- opt-in/required policy;
- schema/ABI validation and evidence;
- compatibility and failure behavior;
- what data is exchanged and what the receiving project does not do.

Do not imply that one repository's capability is available in another simply because a schema, adapter stub or catalogue entry exists. Document the real call path and its trust boundary. Keep optional native loading explicit and identify the trusted library or executable selected by the operator.

## 8. Change acceptance checklist

Before merging a documentation change, check:

1. Does the text describe behavior present in the current source, or clearly label it as specified/planned?
2. Is each maturity claim attached to an atomic capability and supported by evidence?
3. Are implementation maturity, runtime state, verification result and integration policy kept separate?
4. Are unknown, unavailable, disabled, unsupported and not-applicable cases distinguished?
5. Do limits, platform requirements, failure modes and non-goals remain visible?
6. Do README, docs index, localized versions, schemas and examples agree?
7. Are commands and paths real and reproducible on the stated target?
8. Are screenshots, diagrams, demo data and benchmarks labelled accurately?
9. Are cross-project interfaces versioned and opt-in behavior explicit?
10. Were stale links and contradictory duplicate claims removed?

A documentation-only change does not change implementation maturity. A source change that changes behavior MUST trigger a review of the affected README, feature matrix, architecture page, user guide, schema and localized documentation.


## 9. Scientific corpus revision and semantic consolidation

Every repository MUST apply the [Scientific Corpus Revision Standard v1](SCIENTIFIC_CORPUS_REVISION_STANDARD_V1.md) to its complete inventoried scientific/theoretical corpus and to factual or measurable technical claims. This is the NTSR module of the КНФ-20 cascade. The twenty stages are distinct checks, not repeated copies of one generic review.

The procedure requires provenance, epistemic classification, axiomatic and assumption audits, terminology/notation normalization, logical and proof checks, counterexample search, methodology/data/reproducibility review, computational-evidence boundaries, semantic deduplication and controlled compaction. Every reviewed item must retain its scope, evidence, uncertainty, limitations and source trace.

A document may be shortened only when meaning and verifiability are preserved. Tests do not prove general mathematical claims; finite verification is limited to the enumerated domain; schemas establish structure, not implementation; simulations and models are not direct observations. Unique results, proofs, counterexamples, negative findings and caveats MUST NOT be removed as redundant.

The procedure is domain-sensitive: Kaskad applies mathematical proof discipline; other repositories apply the relevant parts to formal semantics, hardware, kernel, security, DSP, measurements, performance and compatibility claims. Every excluded or not-applicable area must be recorded. Full completion requires a reconciled inventory and a revision-specific evidence report; a sampled review MUST be labelled sampled.

## 10. Density-preserving documentation compaction

**Goal:** increase useful information per line without changing behavior, contracts, evidence strength or reader decisions. Shorter is not automatically better; retain a document when further compression would reduce precision.

### 10.1 Preserve the complete information set

Before editing, record the document's functional inventory. Preserve:

- exact commands, flags, identifiers, paths, environment variables, schema keys, error codes and version numbers;
- inputs, outputs, defaults, side effects, ordering and state transitions;
- prerequisites, applicability conditions, platform/toolchain requirements and compatibility limits;
- resource bounds, timeouts, permissions, trust assumptions and safety warnings;
- failure modes, diagnostics, recovery steps, rollback procedures and data-loss risks;
- evidence links, provenance, citations, license notices and links to canonical contracts;
- theorem assumptions, domains, quantifiers, definitions, proof dependencies, counterexamples and unresolved conditions in research documents.

Do not paraphrase machine identifiers or infer missing values. When prose conflicts with source, tests, schemas or build configuration, record the mismatch and correct the lower-authority source of description only after checking the evidence.

### 10.2 Remove only non-functional repetition

Remove filler, generic introductions, repeated summaries, duplicated navigation entries and explanations that add no information beyond a nearby command or code sample. Merge repeated warnings only when scope and consequence are identical. Keep distinct exceptions, contexts and failure consequences separate.

Do not delete unique rationale required to understand a design decision, negative findings, historical migration evidence, independent review, authorship, third-party attribution or legally required notices. Do not collapse separate maturity, runtime, verification and integration states into one vague status.

### 10.3 Use dense, scannable structures

Prefer a compact table when readers compare options, fields, limits, states or error classes. Use ordered steps for operations whose sequence matters; use bullets for independent requirements. Put shared prerequisites once above the applicable steps.

For examples, keep one complete runnable baseline and state each variant's exact delta. Never omit a negative, boundary or recovery example when it defines a supported contract or safety limit.

### 10.4 Progressive disclosure and canonical ownership

Keep the primary path focused on purpose, prerequisites, common commands, key contracts, limits and common recovery. Move exhaustive field catalogs, rare cases and deep diagnostics to a named reference page or appendix, with a direct contextual link. Keep one canonical definition of each contract; other pages summarize it and link to the owner.

Every moved detail MUST remain reachable. Update the source and destination links in the same change. Do not replace a working example, schema or full specification with a summary.

### 10.5 Safe editing and acceptance

For every edited document:

1. Inventory facts, requirements, identifiers, conditions, warnings, examples, errors, rollback steps and links before editing.
2. Remove only proven duplication or non-functional wording.
3. Reformat comparisons and sequences without changing their meaning or order.
4. Compare the revised document against the inventory item by item.
5. Validate local links, heading anchors, code fences, tables, command names and paths.
6. Check that a reader without author context can perform the task and recover from the documented failures.

A compaction change is accepted only when every inventory item is preserved or has an explicit, working canonical destination. If equivalence cannot be established, keep the original wording and record the unresolved issue.

### 10.6 Audit scope and reporting

A documentation audit MUST record repository, branch, commit, inventory method, file scope, excluded paths, checks run, findings, edits and unresolved items. Distinguish `complete` from `sampled`; never describe a sampled review as a full-repository correction. Do not report links, commands, builds or tests as verified unless they were actually checked.


---

**Attribution:** Preserve the authorship and copyright notices already present in each repository. Attribute Ivan-VHS as project author/developer where appropriate; do not replace the authorship of other contributors or third-party works.


## 12. README and documentation publication standard

This section adopts the repository's 50-point GitHub README checklist as the shared publication contract for all Ivan-VHS repositories. The local `docs/DOCUMENTATION_CONTROL.md` file supplies the checklist in each repository; the README and information map are the public entry points.

### 12.1 First screen and repository identity

A root README MUST begin with the canonical project name and a one-sentence technical description. A compact specification table MUST identify the repository, version or stage, development status, license state, supported runtime/desktop platforms and main toolchain. A missing value MUST be stated as undeclared rather than inferred from a package version. A real architecture diagram or product screenshot SHOULD appear near the top and MUST identify its actual environment and revision when known.

### 12.2 History and release provenance

Release chronology MUST be based on Git tags, published releases, migration files or other reviewable artifacts. Stable, nightly, experimental, archived, deprecated and EOL labels MUST NOT be invented. The README MUST distinguish repository-level product versions from library/package versions and component-specific protocol versions. Breaking changes MUST identify the affected contract, rationale and migration route.

### 12.3 Architecture and implementation status

Every multi-component product MUST document data flow, ownership, integration boundaries and meaningful design trade-offs. Normative specification, current implementation, partial implementation and planned work MUST be visibly separate. Use the canonical maturity identifiers from Section 3; `verified` requires an implemented capability plus test evidence tied to a named environment and revision. A catalogue, screenshot, prototype or roadmap MUST NOT upgrade maturity.

### 12.4 Limitations, security and compatibility

README and relevant technical documents MUST identify unsupported platforms/architectures, host and toolchain dependencies, privilege requirements, untrusted-input boundaries, resource limits, known integration gaps and material performance constraints. Security-sensitive claims MUST distinguish checksums from signatures, metadata from verification, candidate matching from certification, and policy validation from runtime enforcement. Breaking changes and data-loss risks MUST be prominent and accompanied by safe migration guidance where available.

### 12.5 Evidence, metrics and third-party material

Performance claims MUST link reproducible workloads, build configuration, processor/OS details, sample counts, statistical method and raw or derived artifacts. API, ABI, schemas, architecture, examples, RFCs and external standards SHOULD have separate navigation destinations. Audits and certifications require an issuer, scope, date and evidence link. External code, algorithms, assets and copied protocol headers MUST preserve attribution and license notices.

### 12.6 Navigation, localization and change propagation

A long or multi-subsystem README SHOULD include a table of contents. The information-architecture map MUST catalog all maintained documentation pages and provide contextual topic hubs; important contracts SHOULD have at least two meaningful inbound paths. Internal links MUST use valid repository-relative paths; cross-repository links MUST use canonical HTTPS URLs. Localized READMEs MUST preserve section order, commands, maturity, limits and legal status. Changes to CLI flags, environment variables, schemas, APIs, build instructions or support matrices MUST update the README and affected docs in the same pull request.

### 12.7 Release readiness

Before publication, maintainers MUST check each command in a clean environment or provide an explicit reason it cannot be exercised. They MUST verify all changed local links, release/version claims, license references, third-party notices, platform claims and locale parity. Do not claim a security review, CI pass, benchmark, production deployment or feature completion without its corresponding current evidence.


## 13. Compression, monolithization and unification

All Ivan-VHS repositories MUST apply these three complementary practices. They govern how information is maintained; they do not require identical product architectures, terminology, folder layouts or document counts.

### 13.1 Compression — higher information density without loss

Compression removes repetition, filler, stale summaries and ambiguous wording while preserving every unique fact needed to implement, operate, verify, maintain, recover or safely use the project.

- State each normative rule once. Other pages link to the owner instead of paraphrasing it.
- Prefer exact verbs, explicit subjects, measurable constraints and tables for comparable facts.
- Keep exceptions, negative findings, units, versions, risks, prerequisites, failure behavior and evidence qualifiers.
- Move detail only to a discoverable owner page; never make it disappear into an unlinked appendix.
- Keep one canonical example and document only meaningful variations.
- Do not shorten mathematical proofs, safety instructions, ABI contracts, recovery procedures, legal notices or research caveats by deleting necessary reasoning.

### 13.2 Monolithization — complete topic modules, not giant files

Monolithization consolidates fragmented information into complete, bounded modules. It does NOT mean merging an entire repository into one file or flattening distinct technical domains.

A canonical topic module SHOULD contain the applicable elements: purpose and scope; terms and invariants; current behavior or governing rule; inputs/outputs and constraints; dependencies and ownership; failure modes and exceptions; verification/evidence; migration and compatibility; related links.

- Select one canonical owner for every recurring subject: architecture, API/ABI, schema, workflow, feature status, release process, security boundary or terminology.
- Merge duplicate fragments into that owner only after comparing them for unique constraints and provenance.
- Keep distinct interfaces, languages, evidence classes, product surfaces and safety regimes separate when their semantics differ.
- Preserve a short legacy notice or compatibility link when a file is superseded; do not leave two competing normative copies.
- Create a topic hub where a subject needs multiple reference pages; the hub summarizes and routes, not duplicates their specifications.

### 13.3 Unification — one editorial and semantic contract

Use the canonical vocabulary in this standard for repository, project, component, capability, contract, evidence and status. Each project MUST also maintain its own approved domain glossary for terms that are not shared across the fleet.

- Exact project names, API names, symbols, file extensions, schema IDs, enum values, units, error codes and version identifiers MUST be stable.
- A concept has one canonical name and definition. Aliases are documented explicitly and are not treated as separate features.
- Distinguish historical facts, current implementation, normative contracts, proposals, simulations and editorial interpretation.
- A shared document template is a scaffold, not a form-filling obligation. Omit irrelevant headings rather than inventing content.
- Localized documentation MUST preserve the same scope, caveats, commands, constraints and evidence strength.
- Repository-native navigation may use docs/README.md, docs/INDEX.md, a MkDocs navigation tree or another maintained index. Use the native map that already serves the project; do not add competing indexes for appearance.

### 13.4 Canonical document lifecycle

Classify maintained documentation by role:

| Role | Authority and maintenance rule |
|---|---|
| Normative contract | One canonical owner; changes require compatibility and dependent-reference review. |
| Architecture / design decision | Records ownership, boundaries and rationale; implementation status remains separate. |
| Operator / user guide | Describes a tested workflow, prerequisites, expected result and recovery. |
| Feature or research catalogue | Indexes atomic items and evidence; does not replace contracts or proofs. |
| Roadmap / proposal | Future intent only; cannot override current source or maturity. |
| Audit / verification record | Revision- and environment-specific evidence; never presented as a timeless guarantee. |
| Historical / superseded note | Retained only when provenance or migration history has value; clearly labelled and linked to its replacement. |

When consolidating files, first inventory the candidate pages and their incoming links. Compare their unique statements, choose the owner, merge and verify meaning, update the topic hub and root README, then mark or remove the superseded material only after references are repaired. Record the reason and the affected subject in the commit message or change record.

### 13.5 Consolidation workflow

1. Inventory files, links, symbols, schemas, examples and evidence for the selected topic.
2. Group material by subject and classify each item by document role and maturity.
3. Identify the authoritative code, contract, proof, data or decision owner.
4. Compare duplicate passages; preserve unique facts, counterexamples, caveats and provenance.
5. Consolidate into a complete topic module and replace repeated copies with contextual links.
6. Normalize naming, headings, metadata and status vocabulary without renaming public interfaces for decoration.
7. Update the native documentation index, root README and affected locale pages in the same change.
8. Verify paths, anchors, examples, commands, schemas and affected tests; inspect the complete diff.

### 13.6 Acceptance criteria

- [ ] Every repeated normative subject has one named owner.
- [ ] Each important topic is a complete, bounded module rather than a disconnected fragment.
- [ ] Duplicate pages are either merged, linked as summaries, or labelled historical/superseded with a replacement.
- [ ] No unique behavior, proof, exception, safety restriction, attribution or evidence has been lost.
- [ ] Project-specific terms remain precise and are not forced into another repository's vocabulary.
- [ ] Root navigation and the repository-native documentation map resolve to the canonical owner.
- [ ] Status and evidence claims are consistent across code, schemas, tests, docs and translations.
- [ ] The consolidation can be reviewed through a focused diff and a clear commit record.

This standard requires progressive, evidence-led consolidation. It does not authorize a blind repository-wide rewrite, automatic deletion of documents, mass renaming or a claim that an unaudited corpus is complete.


## 14. Universal read/write application requirement

The [Universal Application Access Policy v1](APPLICATION_ACCESS_POLICY_V1.md) is normative for every application in every Ivan-VHS repository. Every desktop, mobile, web, CLI, workbench, system utility and sub-application MUST provide working write operations for application-owned data. No application may be classified or shipped as globally `read-only`.

Every application requires at least one tested end-to-end workflow that creates, updates, saves, appends, annotates, configures or exports useful application-owned state. Suitable resources include projects, workspaces, documents, preferences, presets, sessions, tasks, notes, progress, runbooks, evidence receipts, reports, histories and generated artifacts.

The term `read-only` is permitted only for a particular non-mutating operation or data source, such as hardware inventory, sensor sampling, package inspection or static analysis. Such operations MUST coexist with writable product workflows.

Application-owned writes and external/system mutations are separate capability domains. Ordinary writes remain scoped to application data. Operating-system, driver, firmware, hardware, other-user and production-service changes require typed, scoped authorization and audit/recovery controls; those boundaries do not justify a globally read-only application.

If a write backend is not implemented, record that capability's actual maturity as `specified`, `planned`, `partial` or `missing`; never label the entire app read-only. A product is not complete/release-ready until at least one core write workflow passes persistence and failure-path tests. Existing schemas are migrated only through a new version.


---

## 12. Standalone document contract (v1.3)

A technical document MUST be understandable when opened directly from a search result, issue, code reference or external link. It MUST NOT require the reader to reconstruct its subject from the repository README or from an undocumented chain of links. Related pages may deepen the explanation, but the page itself owns enough context to explain what it describes.

### 12.1 Minimum self-contained opening

Every non-trivial document MUST open with the following information, in a compact form appropriate to its type:

| Item | Required meaning |
|---|---|
| **Title** | The exact subject, component, interface or procedure. |
| **One-paragraph summary** | What the subject is, why it exists and what the page covers. |
| **Document role** | Normative contract, architecture, implementation guide, runbook, tutorial, research note, decision record, reference or roadmap. |
| **Status and revision** | Current status of the described artifact and a real review/update date when known. A date MUST NOT be fabricated. |
| **Scope** | What is included, what is explicitly excluded and the version/platform/profile to which the statements apply. |
| **Authority** | Owning source, schema, configuration, accepted decision or evidence location. Use links that can be followed from this repository. |

A short reference card may combine these items into a small metadata table. Do not add empty sections or ceremonial front matter to a one-screen note.

### 12.2 Type-specific completeness

Select the profile that matches the document. A document may combine profiles, but it MUST identify its primary role.

| Document type | Minimum content that makes it independently usable |
|---|---|
| Architecture | Problem and goals; component responsibilities; ownership boundaries; data/control flow; dependency direction; failure boundaries; current implementation maturity. |
| API, ABI or schema | Version; purpose; caller/provider; exact fields or signatures; types, widths, units, encoding and ownership; preconditions; outputs; errors; limits; compatibility and evolution rules; valid example. |
| Algorithm or technical specification | Definitions and notation; assumptions; ordered steps or formal rules; invariants; edge cases; complexity/resource bounds where relevant; counterexamples or non-goals; worked example; verification method. |
| Build or installation guide | Supported host/platform; prerequisites and versions; exact commands; working directory; expected artifacts/output; verification; common failures and recovery; clean-up/rollback where applicable. |
| User guide or workflow | Intended user and starting state; required inputs/permissions; ordered actions; visible result at each meaningful stage; reversible and destructive actions; accessibility or safety constraints; troubleshooting. |
| Runbook or operations | Trigger; impact; preflight; permissions; step-by-step procedure; success/failure signals; stop conditions; recovery/rollback; evidence to retain. |
| Research or theory | Definitions; assumptions; scope; claim status (definition, conjecture, proposition, proof, computation or hypothesis); derivation; evidence and reproducibility; limitations and open questions. |
| Architecture decision record | Context; decision; alternatives; consequences; rejected options and reasons; status; supersession links. |
| Roadmap | Target outcome; explicit non-claims about current implementation; staged work; dependencies; acceptance gates; risks; evidence required to advance. |
| Catalogue or inventory | Inclusion criteria; meaning of each status/field; source and generation method; last verified date if known; known omissions; how to interpret the list. |

### 12.3 Technical preservation is mandatory

Documentation improvement MUST be loss-preserving with respect to technical meaning. Editors MUST retain and re-check, where applicable:

- identifiers, public names, paths, file extensions, command names, flags, defaults and environment variables;
- signatures, field names, types, integer widths and signedness, alignment, ownership, lifetimes, ordering and ABI layout;
- formulas, definitions, assumptions, constants, units, rounding rules, seeds and deterministic behavior;
- protocol versions, serialization, encoding, endianness, error codes, exit statuses and compatibility guarantees;
- preconditions, postconditions, invariants, security boundaries, permissions, quotas, limits and failure behavior;
- platform, compiler, runtime, hardware and feature-gate qualifications;
- citations, attribution, licenses, source provenance and explicit uncertainty.

Do not turn a narrower implementation into a broader product claim. Do not silently resolve conflicting specifications by choosing one. Record the conflict, inspect the owning source and tests, then update the canonical owner and its dependants.

### 12.4 Visual information contract

Visuals MUST carry information that is otherwise harder to understand in prose. Choose the smallest useful form:

| Reader question | Preferred visual |
|---|---|
| What belongs to this system? | Component/context diagram with named ownership boundaries. |
| What happens first, next and on failure? | Flowchart or sequence diagram with branches and stop conditions. |
| How do values or messages move? | Data-flow diagram with formats, units and ownership labels. |
| Which option should be selected? | Decision table with prerequisites, trade-offs and consequences. |
| How do versions, states or capabilities differ? | Comparison or status matrix with explicit definitions. |
| What is the exact order or shape? | Numbered procedure, timeline, state table or annotated example. |

Use Mermaid where a source-controlled diagram is appropriate. A diagram MUST use the same names and boundaries as the accompanying text. Label optional paths, trust boundaries, external dependencies and unimplemented stages. Add a short caption that explains what the reader should notice. Add meaningful alternative text to images. Never present a concept illustration, mock-up, generated catalogue or roadmap graphic as a screenshot or proof of working implementation.

A visual is optional when a table, compact example or short paragraph communicates the matter more precisely. Decorative diagrams, duplicated diagrams and unlabeled screenshots MUST NOT be added merely to make a page look full.

### 12.5 Navigation without dependency

- Use descriptive link text and repository-relative links for pages in the same repository.
- A document MUST define the terms needed to understand its own main argument before relying on a glossary link.
- Link to the canonical contract for normative details; summarize the relevant rule locally instead of saying only “see another document”.
- Include a small **Related documents** section only when the links genuinely help the next task.
- Avoid long lists of portfolio links that do not explain the current page's local behavior.
- Every important document MUST be reachable from an appropriate topic index, but the index is navigation, not a substitute for a self-contained explanation.
- If a page is archived or superseded, state that near the top and link directly to its replacement.

### 12.6 Recommended authoring shape

Use only the sections that fit the subject. This is a working pattern, not a rigid form:

1. **At a glance** — purpose, role, status, scope and revision.
2. **Context and terminology** — the problem, actors and terms needed on this page.
3. **Contract or model** — rules, components, data structures, equations or state.
4. **How it works** — workflow, lifecycle, algorithm or procedure.
5. **Examples** — realistic valid inputs and expected outputs, including a boundary case.
6. **Limits and failure modes** — exclusions, unsupported cases, security and recovery.
7. **Verification and evidence** — commands, tests, source references and what each proves.
8. **Related material** — canonical deeper references, not required reading for basic comprehension.

### 12.7 Editorial acceptance

A document is ready only when all applicable questions below can be answered “yes”:

- [ ] A reader can identify the subject, purpose, document role, status and scope from the opening.
- [ ] Acronyms, symbols, actors and local terminology are defined before use.
- [ ] The main contract or explanation is present on this page; links are supplementary.
- [ ] Technical identifiers, values, formulas, units, limits and behavior match the owning source.
- [ ] Implemented, partial, specified, planned and verified behavior are not conflated.
- [ ] The chosen table, diagram or example clarifies a real relationship or decision.
- [ ] The visual matches the prose and is captioned; images have useful alternative text.
- [ ] A reader can reproduce the stated procedure or understand exactly why it is not yet executable.
- [ ] Relative links, anchors, code fences, heading order and examples are checked.
- [ ] The page is discoverable from its topic index and does not duplicate another canonical owner.

The acceptance checklist MUST be applied proportionally: a reference table does not need a deployment rollback section, and a research note does not need CLI installation steps.
