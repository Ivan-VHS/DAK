# Kaskad research and computational-support agreement

Kaskad is a mathematical research corpus. Its definitions, axioms, claims, theorems, proofs, counterexamples, notation, citations and source documents are the authoritative research material.

## Permanent scope

- Keep Kaskad documentation-first and mathematics-first. Do not turn it into an OS, IDE, programming language, application or general-purpose software product.
- The native implementation languages for optional executable support tools are Reaper and Pytyliki only.
- Reaper may own research workflow orchestration, typed record/claim validation, source indexing and deterministic report assembly.
- Pytyliki may own bounded exact arithmetic, finite enumeration, numeric kernels and reproducible reference-vector processing.
- Domain-specific mathematical notation and formal systems remain scientific source material. Do not flatten or rewrite them to fit Reaper syntax.

## Migration rules

- Existing Python, JavaScript/MJS and shell tools are compatibility/bootstrap sources. Do not add new third-language validators, generators, tests or runtime dependencies.
- Retire an existing support tool only after its Reaper/Pytyliki replacement produces equivalent validated output and preserves IDs, links, dependencies and provenance.
- Markdown, LaTeX, BibTeX, citations, schemas, JSON data and figures are scientific/documentation artifacts, not executable product code.
- Never modify a theorem, proof, axiom, definition or research claim as a side effect of a software migration.
- Computation and finite verification do not replace proof. Never promote a conjecture or computational observation to a theorem based on tool output.
- Preserve epistemic statuses as distinct values and preserve exact arithmetic for discrete results. Label numerical estimates with units, precision, rounding mode and error bounds.

## Verification and attribution

- Keep exact reference vectors and boundary/overflow fixtures for every migrated calculator.
- Pin algorithm versions, seeds, dataset checksums and source revisions for computational experiments.
- Distinguish proof evidence, finite exhaustive verification, computational observation and numerical approximation in every report.
- Preserve authorship, upstream attribution, citations and licenses.
- Keep PRs narrow and reviewable; report exact validation evidence and do not claim an unexecuted check.

## Architectural naming

Apply [Infernal Style naming standard](docs/INFERNAL_NAMING_STANDARD.md) to code and repository structure. For every candidate rename, record the A/B/C alternatives, selected name, rationale, compatibility impact and verification. Preserve established language conventions, public contracts and repository-specific boundaries; do not rename for decoration.


## Structural and factual engineering

Apply [the structural and factual engineering standard](docs/STRUCTURAL_AND_FACTUAL_ENGINEERING_STANDARD.md) to repository-layout changes, code/documentation audits and changes to data or build contracts. Treat a dated [engineering audit](docs/REPOSITORY_ENGINEERING_AUDIT.md) as a bounded snapshot tied to its exact Git commit, not as a perpetual quality claim.

Before describing a feature, command, module or status as implemented or verified, inspect its actual source and the relevant workflow result. Update the owner document, architecture map, index and dependent contracts together. Preserve the mathematical/evidence boundary: engineering checks do not prove theorems or change claim statuses.

This standard does not relax the Reaper/Pytyliki-only rule for new executable support logic. Do not add new Python or JavaScript validators, generators, tests, build steps or runtime dependencies as a shortcut to automation.

## VHS Language Fabric v1

The authoritative ecosystem language contract is [VHS Language Fabric](https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_FABRIC_V1.md); this repository's exact ownership and compatibility inventory is `.vhs/language-profile.v1.json`.

- Reaper is the canonical language for new general product logic, domain policy, applications, workflow orchestration and canonical tests.
- Pytyliki is the canonical language for bounded native mechanisms, target-specific operations, native host supervision and low-level execution services.
- Kaskad remains mathematics-first and documentation-first. Reaper owns mathematical/symbolic semantics and research workflow; Pytyliki owns bounded exact computation and independent verification. Do not rewrite notation, definitions, proofs, citations or claim statuses as a consequence of software-language unification.
- Existing bootstrap and compatibility sources may remain only under the repository's declared migration boundary. Do not add new third-language product logic or retire existing implementations without parity evidence.
- Imported or newly registered foreign-language code is inspect-only until a versioned adapter, compatible runtime, source-map/diagnostic bridge, conformance suite, sandbox and explicit capability policy are verified.
- A language catalogue entry, syntax parser, installed compiler or successful metadata validation does not by itself establish executable support.
- Preserve public interfaces, ABI, file formats, numeric semantics, resource bounds, provenance and existing evidence. Any migration must be incremental and independently verifiable.

See [K3 Keyboard-First Source Profile v1](docs/K3_SOURCE_KEYBOARD_PROFILE_V1.md) for the canonical source/display distinction.

## ASCII-first mathematical source input

- Any executable source, expression language, command or custom DSL that a person must type uses ordinary ASCII keyboard characters only.
- Use lower-case English keywords and identifiers matching [A-Za-z_][A-Za-z0-9_]*. Prefer compact letter/digit names such as x0 where an underscore adds no value.
- Use +, -, *, /, ==, !=, <= and >= only where they improve clarity; prefer word forms `and`, `or`, `not`, `implies`, `maps_to(...)`, and named calls such as `sum(...)`, `product(...)`, `pow(...)`, `compose(...)`, `tensor_product(...)` and `direct_sum(...)`.
- Do not require Greek letters, Cyrillic identifiers, Unicode mathematical operators, combining marks, typographic arrows, subscripts, superscripts or decorative sigils in source.
- UTF-8 remains allowed in strings, comments, citations, documentation, localized UI and rendered mathematical notation.
- Preserve the authoritative mathematical definitions, formulas, axioms and proofs. A rendered LaTeX formula is a display representation, not a required spelling for source code.
- The canonical K3 positional word remains ASCII, for example 50k0k. The letter k remains the positional-group separator; this policy does not alter its mathematical meaning.

- Follow the shared [Mobile-Keyboard Source Standard v1](https://github.com/Ivan-VHS/Reaper/blob/feat/mobile-first-source-syntax-2026-12-02/docs/MOBILE_KEYBOARD_SOURCE_STANDARD_V1.md) for all first-party manual-entry source.

## NEXT-10 Development Forecast (mandatory)

For every non-trivial coding, architecture, debugging, migration, research-tooling or release task, follow [NEXT-10 Development Forecast](NEXT10_DEVELOPMENT_FORECAST.md). Before writing, forecast ten evidence-backed, project-specific next stages; execute only ready work; refresh the rolling horizon after discoveries and milestones. Track dependencies, acceptance gates, confidence, risks and Known/Inferred/Unknown. Never present predictions as completed work or fabricate verification. Preserve this repository's existing domain, language, architecture and safety rules.

## NEXT-10 is an execution loop, not a prediction-only plan

For every requested substantial task, immediately execute the first ready forecast stage, verify it, inspect the resulting repository state, regenerate the next ten stages, and execute the newly ready work. Repeat this cycle in the same task until the requested outcome is delivered or a genuine blocker / safety boundary / execution limit is reached. Do not stop after writing a forecast or after one stage merely because the horizon was refreshed. Implement predicted work, run checks, repair failures and reforecast from evidence. Report implementation and verification truthfully. Ordinary reversible repo edits are within the user's requested work; destructive, release, deployment, publishing, credential-sensitive or risky hardware actions still require appropriate approval.

## Quality, clarity and research integrity

Apply [Quality and Clarity Assurance](docs/QUALITY_AND_CLARITY_ASSURANCE.md) to repository structure, research navigation, schemas, claims metadata, citations, computational tools and rendered figures. Do not alter mathematical source material or epistemic statuses as a side effect of engineering cleanup. Engineering validation, finite computation and visual clarity checks do not constitute mathematical proof.

## AutoForge computational-evidence hardening

Use the [VHS AutoForge Ecosystem Hardening Standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/AUTOFORGE_ECOSYSTEM_HARDENING_V1.md) as the cross-repository adoption map. Apply the Kaskad section only.

- Preserve mathematical source material, notation, claims and epistemic statuses during engineering changes.
- Keep proof, independent review, finite verification, computational observation and approximation as separate evidence classes.
- Pin versions, seeds, checksums and source revisions for computational experiments; preserve exact arithmetic for discrete results.
- Never promote a conjecture to theorem or describe engineering/test output as proof.


## Every user message is a repository implementation task (mandatory)

Treat every incoming user message that expresses a requirement, correction, defect, feature, product decision, UX direction, or engineering feedback as work to be reflected in the relevant authoritative repository during the same task. Do not stop at acknowledgement, analysis, architecture commentary, a roadmap, or a proposed patch in chat.

- Convert feature requests into executable source and regression tests.
- Convert bug reports into reproduction, a regression test, a root-cause fix, and verification.
- Convert architecture and product decisions into enforceable contracts, implementation, and tests.
- Convert explanation/status requests into repository-side diagnostics, queries, validation or reporting code where a useful executable result is warranted.
- Keep documentation/configuration/CI tasks grounded in working scripts, schemas, tests or workflows. Never add decorative stubs merely to force a code change.
- Select the repository and module from the request and this repository's ownership boundaries. Preserve public APIs, ABI, formats, licenses, compatibility and product safety.
- Inspect before editing. Make focused, reviewable changes. Never overwrite unrelated work.
- Run the relevant checks; state exact changed files, commits/PRs, commands and real results. Never invent verification.
- If permissions, missing source or a genuine blocker prevents a repository change, provide the most useful grounded executable artifact and state the blocker explicitly. A chat-only acknowledgement is not task completion.

## Ivan-VHS portfolio identity (mandatory)

Use **Ivan-VHS** as the exact text-only parent-brand wordmark on first-party repository surfaces. Keep the identity textual: do not add SVG, raster logo/lockup, banner or decorative portfolio artwork. Product-specific UI palettes and functional interface icons remain governed by their owning design contracts.

- Keep this product's own name, visual symbol, audience, license, scope and maturity claims primary. Ivan-VHS is the portfolio/publisher endorsement, never a product rename.
- Use the exact spelling `Ivan-VHS` in authored UI, artwork, documentation and metadata intended for people.
- Keep `Ivan-VHS` unchanged in GitHub owner names, repository URLs, clone URLs, source provenance and other machine identifiers that require the account namespace.
- Do not add third-party logos, vendor marks, promotional attribution banners, assistant/provider names, or external product branding as this project's identity. Provider interoperability, wire-format, SDK, dependency, model and service references may remain only where technically necessary and must be described neutrally and accurately.
- Do not alter third-party licenses, copyrights, upstream notices, trademarks, SDK ownership, provenance records, or copied/vendor assets.
- For visual changes, read the central [Ivan-VHS Portfolio Brand Standard v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_BRAND_STANDARD_V1.md) and retain product-specific design tokens. The README must show the exact text wordmark **Ivan-VHS** near the project heading and link to the standard; it must not embed a graphic lockup.

## Ivan-VHS Engineering Operating Profile (2026-12-04)

This section translates the owner's durable engineering preferences into repository behavior. It supplements—not replaces—this repository's architecture, safety policy, language profile, contribution guide, and release gates. Local contracts take precedence whenever a general ecosystem ambition conflicts with verified repository reality.

### Design intent

- Think in systems and interfaces: optimize the whole ecosystem while keeping each repository a bounded, independently testable component.
- Favor depth, precision, craftsmanship, useful originality and durable capability over superficial feature count, code volume, branding changes or inflated claims.
- Treat ambitious goals as a sequence of small, complete vertical slices. Every slice must have a concrete user/developer outcome, an owner, explicit inputs/outputs, a contract and an executable acceptance check.
- Preserve context without bloating it: maintain concise architecture maps, decision records, current-state/evidence ledgers and next-action notes. Read the smallest authoritative sources needed for the task; do not reconstruct architecture from stale chat or assumptions.
- Prefer automation, reproducible tooling, strong diagnostics, tests and documentation that reduce future cognitive load and make progress inspectable.

### Execution and prioritization

1. Inspect the real repository, working state, ownership map, dependency graph, contracts, tests and CI before editing.
2. Rank work by user value, risk reduction, dependency leverage, maintainability and evidence—not by novelty or apparent size.
3. Make the smallest semantically complete change that advances the larger roadmap. Avoid unrelated refactors, speculative frameworks and parallel edits to shared contracts.
4. Complete a vertical slice end-to-end where feasible: implementation, negative/boundary tests, integration, docs and automated verification.
5. When a broader capability is not yet supportable, implement and verify the strongest bounded slice; document the precise gap and next dependency rather than simulating completion.
6. Use parallel contributors only for genuinely independent work with frozen interfaces, separate file ownership and an integration test. The coordinator owns contract reconciliation and final verification.
7. Repair failures by root cause. After repeated attempts reveal an external or architectural blocker, stop looping, preserve logs and report the reproducible blocker and recovery path.

### Quality and completion invariants

- Every change must preserve or improve architectural clarity, reliability, security, reproducibility, modularity or developer efficiency; explain the trade-off when it cannot.
- Keep public API/ABI, syscall, file-format, numerical, timing and hardware contracts versioned and regression-tested.
- Distinguish implemented, tested, experimental, simulated, host-dependent and planned capabilities. Never infer production readiness from a manifest, mock, UI preview or successful metadata check.
- No fake tests, empty handlers, unverified success claims, silent error swallowing, needless mass renames or generated-file edits without updating their source of truth.
- Keep user data and existing repository changes safe; review the full diff and verify the resulting branch/PR/CI state before reporting.
- A task is complete only when its stated acceptance criteria pass or the remaining blocker is precisely documented with evidence, impact and a concrete next step.

### Ecosystem coherence

The ecosystem roadmap (DAK, Pytyliki, Kaskad, OPlague/Oplag, Reaper and Ventu/VentuSample) is a strategic direction, not proof that every proposed subsystem or product name is already implemented. Follow the checked-in federation, language profile, ADRs and repository-specific ownership as the current source of truth. Cross-repository changes require explicit versioned contracts, compatibility evidence and coordinated tests; do not force a migration merely to make repositories look uniform.

### Required completion note

Report: outcome and design choice; changed files/repositories; exact checks and results; contract/integration effects; Git/PR/CI/release state; remaining risks or external blockers. Keep it concise, factual and evidence-linked.

## Continuity doctrine (mandatory)

The [Continuity Doctrine v1](docs/CONTINUITY_DOCTRINE_V1.md) is normative for this repository. **C001–C100 are mandatory**. Keep each control's status tied to traceable evidence; planned means planned, and partial or implemented requires an assigned executable verification with a passing result.
