# Contributing to Kaskad

Kaskad develops the Vyunenko Theory of K3 cascade numbers. Contributions must
preserve the fixed base, canonical syntax, exact integer semantics, and the
distinction between definitions, proved results, conjectures, and research plans.

## Mathematical contract

The base system is fixed at:

- radix: 1000;
- coefficient range: 0 through 999;
- group separator: k;
- finite positional value: sum of coefficient[i] times 1000 raised to i;
- coefficient vectors are indexed from the least-significant group in code;
- a terminal k in canonical text denotes exactly one omitted zero group.

Do not silently introduce another radix, mixed-radix behavior, fractional groups,
or a new meaning for k. Any change to the mathematical semantics requires an
explicit versioned specification change and updates across the theory, syntax,
crosswalk, reference implementation, and tests.

Use the [Kaskad Institute Charter](docs/KASKAD_INSTITUTE_CHARTER.md) and the [current mathematical status record](docs/DEVELOPMENT_STATUS.md#4-mathematical-status).

Keep these axes separate:

- Mathematical: definition, conjecture, proof written, independent proof review, formal proof checking.
- Computational: procedure specified, executed on an exact commit, finite exhaustive verification, independent reproduction.
- Implementation: not implemented, specified only, partial, implemented, conformance checked in a stated scope.
- External reception: preprint, submitted work, peer-reviewed publication, independent use or citation.
- Institutional/legal: only externally documented registration or accreditation; repository naming does not create it.

A test run is not a proof. A finite enumeration proves a universal claim only when its entire finite domain is exhausted and the checked predicate matches the claim. CI validates only the checks actually executed on the identified commit. An application model does not inherit theorem status from the theory to which it is mapped.

Every theorem needs explicit domains, quantifiers, assumptions, dependencies and a complete proof. Every new construction needs a signature, semantics, examples, edge cases and a classical mathematical crosswalk. Missing independent review must remain visible; an author cannot certify their own work as independently reviewed.

## Institute research workflow

Kaskad is organized as a repository-native virtual research institute. The charter is an internal governance model, not a claim of legal incorporation, academic accreditation or external scientific recognition.

Before a substantial research change:
1. Identify the primary theory and canonical source; do not merge independent axiomatics.
2. State the exact question, domain, assumptions, expected result and possible counterexample.
3. Check classical definitions and results before making novelty or priority claims.
4. Add/update stable claim IDs, dependencies and proof obligations.
5. Separate mathematical proof from computational, implementation and empirical evidence.
6. Request independent review for any status claiming independent verification.
7. Update the primary document, claim registry, schemas, index, language register and dependent material in the same coordinated change where applicable.

A GitHub PR review is useful project review, but is not automatically academic peer review. Preserve reviewer, date, scope, exact revision and report for every independent assessment. Use the [main consolidation protocol](docs/KASKAD_CENTRAL_CONSOLIDATION.md) when a change affects multiple documents or research tracks.

### Claim classification

1. Definition or convention.
2. Postulate.
3. Theorem with a complete proof.
4. Corollary with its dependency.
5. Conjecture or open problem.
6. Computational observation or finite test result.

## Working on the reference implementation

The implementation uses only the Python standard library.

Run the test suite from the repository root:

~~~~sh
PYTHONPATH=src python -m unittest discover -s tests -v
~~~~

On Windows PowerShell:

~~~~powershell
$env:PYTHONPATH = "src"
python -m unittest discover -s tests -v
~~~~

Compile-check the package and tests:

~~~~sh
PYTHONPATH=src python -m compileall -q src tests
~~~~

Every behavior change must include tests for:
- canonical and noncanonical inputs;
- zero, one-group and multi-group values;
- negative values and signed intermediate coefficients;
- carry and borrow across group boundaries;
- exact preservation of the weighted value;
- divisibility and residue edge cases when affected.

## Documentation changes

Keep the canonical semantics synchronized across:

- docs/VYUNENKO_THEORY.md;
- docs/CHAPTER_II_CASCADE_BALANCE.md;
- docs/K3_CANONICAL_SYNTAX.md;
- docs/CLASSICAL_MATHEMATICS_CROSSWALK.md;
- docs/CONSTRUCTIVE_RESEARCH_ROADMAP.md;
- docs/REFERENCE_IMPLEMENTATION.md.

Use the established mathematical notation and define every new symbol before use.
State the domain and quantifiers in every theorem. Do not call a statement a theorem until its proof is present and its assumptions are explicit. Follow the [documentation compression and integrity standard](docs/DOCUMENTATION_COMPRESSION_STANDARD.md): preserve proof obligations, notation, edge cases, provenance and evidence while removing repeated exposition.

## Pull requests

Use a focused branch and a Conventional Commit title, for example:

- docs: clarify the K3 completion construction
- feat: add a K3 residue operation
- test: cover negative carry normalization
- fix: reject a noncanonical terminal zero group

Describe the mathematical rule, implementation change (if any), evidence,
tests, and remaining proof obligations. Do not present a software milestone as
a mathematical theorem or as completion of the overall research programme.

## Independent approval

The [PNO independent approval protocol](docs/INDEPENDENT_APPROVAL_PROTOCOL.md) governs review attestations for repository changes. PNO is a workflow/procedure gate and does not update mathematical claim statuses. A GitHub pull-request review is not automatically academic peer review; proof review, formal proof checking, independent reproduction and external scientific recognition remain separate.

## Naming review

For a naming change, follow [the Infernal naming standard](docs/INFERNAL_NAMING_STANDARD.md). Include the current name, A/B/C alternatives, selected canonical name (or a reason to retain the existing name), semantic rationale, compatibility impact and exact verification evidence in the PR. Keep naming-only changes focused and do not silently break public, persisted or cross-repository contracts.

## Approval, budget and language policy

Follow [APPROVAL_BUDGET_LANGUAGE_POLICY_V1](docs/APPROVAL_BUDGET_LANGUAGE_POLICY_V1.md). C/C++/C# are permitted where the owning module, target and evidence justify them; preserve this repository's kernel or mathematical source-of-truth boundaries. Non-zero spending remains disallowed until financial thresholds are configured. Automated checks are not independent approval.
