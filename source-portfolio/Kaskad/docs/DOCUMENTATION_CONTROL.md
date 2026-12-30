# Documentation control

**Scope:** mathematical theory, formal language, computational evidence, applied models and research publications.

Use the [documentation compression and integrity standard](DOCUMENTATION_COMPRESSION_STANDARD.md) together with the [mathematical documentation guide](DOCUMENTATION_GUIDE.md). This control adds scientific safeguards; it does not replace mathematical review.

## Required publication gates

| Gate | Preserve and verify |
|---|---|
| Definitions | Exact objects, domains, codomains, quantifiers, assumptions and notation |
| Equations | Indices, bounds, operations, coefficients, units and parenthesization |
| Proofs | Every inference, dependency, lemma, case split and cited result; never summarize away a proof obligation |
| Evidence | Separate theorem, conjecture, counterexample, finite computation, empirical observation and implementation fact |
| Boundaries | State where a result applies and where it does not; preserve exceptional and degenerate cases |
| Reproducibility | Revision, inputs, algorithm, precision, environment and expected output for computational claims |
| Navigation | One canonical owner per definition; maintain INDEX, topic hubs, crosswalks and errata |
| Attribution | Preserve citations, author/source provenance, licenses and translation context |

## Safe compression rules

- Remove duplicate exposition, but never remove a unique definition, assumption, derivation step, counterexample or limitation.
- Keep full proofs in their owner pages. Overview pages may summarize the result only with a direct link to the proof.
- Do not merge equality of values, representations, ordered structures and execution traces.
- Preserve zero positions, group order, base/radix, separators and parse modes in notation examples.
- A finite test or enumeration is not a universal proof. Missing CI evidence means unverified, not successful.
- When a statement is uncertain, label it as a hypothesis or open question; do not promote it through editorial compression.

## Change checklist

- [ ] Check notation and mathematical dependencies against the canonical source.
- [ ] Recalculate changed formulas independently and add boundary/counterexample cases.
- [ ] Update INDEX, topic navigation, crosswalks, schemas, vectors and translations as applicable.
- [ ] Verify links, citations, provenance and the complete diff.
