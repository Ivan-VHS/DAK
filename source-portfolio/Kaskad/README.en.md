# Kaskad

> Portfolio map: [Ivan-VHS project portfolio](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

**Mathematical research on the K3 positional system, with formal, computational and explanatory records.**

Kaskad keeps definitions, claims, proof obligations, computational experiments and publications traceable in one repository. The Python package is an exact reference implementation for finite K3 operations. Native C tools and the static research website are separate implementation surfaces.

[![CI](https://github.com/Ivan-VHS/Kaskad/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Kaskad/actions/workflows/ci.yml)
[![CodeQL](https://github.com/Ivan-VHS/Kaskad/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Kaskad/actions/workflows/codeql.yml)

## Research structure

| Layer | Contents |
|---|---|
| Foundations | Canonical terminology, assumptions and definitions |
| K3 system | Base-1000 positional notation, syntax and finite operations |
| Claims and proofs | Claim registry, proof obligations, derivations and review status |
| Counterexamples | Known boundaries, failed cases and open questions |
| Computational evidence | Reproducible finite experiments and implementation traces |
| Publications | Reader-facing texts derived from primary records |
| Research website | Static navigation and presentation layer |

The website is not the source of mathematical truth. Canonical definitions, assumptions, proof records and computational procedures remain in the repository.

## K3 positional system

The K3 radix is B = 1000 = 10^3. A finite value is represented by positional groups with canonical coefficients from 0 through 999. Each coefficient is multiplied by its corresponding power of 1000. The separator k separates positional groups; it is not a multiplication operator. Zeroes required by canonical representation must be preserved.

The Python reference package implements parsing, formatting, normalization, exact integer arithmetic, comparison and serialization for finite K3 values. The K3-TI finite-measure API uses exact rational arithmetic. Continuous integrals and floating-point approximations are outside that exact API.

## Install the Python reference package

**Requirements:** Python 3.11 or newer.

~~~sh
python -m pip install -e .
~~~

~~~python
from kaskad_k3 import add, parse_k3, format_k3

total = add("1k", "1")
value = parse_k3("1k1")

assert total == "1k1"
assert value == 1001
assert format_k3(value) == "1k1"
~~~

## Open the research website

**Requirements:** Python 3 and a modern browser.

~~~sh
python -m http.server 8080 --directory site
~~~

Open [http://127.0.0.1:8080](http://127.0.0.1:8080). The static site is a presentation layer. Its diagrams and summaries are not mathematical proofs.

## Build native utilities

~~~sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

The Python reference package and native utilities are independent implementations. A successful native build does not establish the truth of a mathematical claim.

## Read the evidence correctly

| Record | Meaning |
|---|---|
| Definition | Meaning of a mathematical object or term |
| Assumption / postulate | A premise used by an argument |
| Theorem with proof | A derivation under stated assumptions |
| Hypothesis / conjecture | An open statement requiring proof or counterexample |
| Independent review | Assessment of a specific argument or claim |
| Finite computation | Evidence limited to the actual inputs and procedure |

A passing software test is not a mathematical proof. A proof draft is not independently reviewed merely because it is written down. Read the canonical record and assumptions before relying on a claim.

## Research navigation

- [Research index](docs/INDEX.md)
- [V'yunenko Theory](docs/VYUNENKO_THEORY.md)
- [K3 canonical syntax](docs/K3_CANONICAL_SYNTAX.md)
- [K3 claim registry](docs/K3_CLAIM_REGISTRY.json)
- [Formal epistemic and proof framework](docs/FORMAL_EPISTEMIC_AND_PROOF_FRAMEWORK.md)
- [Counterexamples and boundaries](docs/K3_COUNTEREXAMPLES_AND_BOUNDARIES.md)
- [Implementation traceability](docs/08-computational-evidence/IMPLEMENTATION_TRACEABILITY.md)
- [Scientific documentation standard](docs/SCIENTIFIC_MATHEMATICAL_DOCUMENTATION_STANDARD.md)
- [Book index](book/README.md)

Preserve attribution, citations and third-party notices. Read [CONTRIBUTING.md](CONTRIBUTING.md) and [ATTRIBUTION_AND_RIGHTS.md](docs/ATTRIBUTION_AND_RIGHTS.md) before changing primary research material. Kaskad is distributed under [Apache-2.0](LICENSE).