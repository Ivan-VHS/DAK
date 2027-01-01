# Kaskad — Getting Started

A first guide to the K3 positional system and the research repository.

## 1. What Kaskad contains

Kaskad is a mathematical research repository. It keeps canonical definitions, assumptions, claims, proof obligations, counterexamples, computational experiments, and publications traceable to one another. The Python package is the exact reference implementation for finite K3 operations; native C tools and the static research website are separate surfaces.

## 2. The K3 idea in one minute

The K3 radix is:

`B = 1000 = 10^3`

A finite K3 integer is represented as positional groups with coefficients from 0 through 999. The separator `k` separates positional groups; it is not a multiplication symbol. Preserve required zero groups in canonical representations.

The Python package handles finite parsing, formatting, normalization, exact integer arithmetic, comparison, and serialization. The exact finite-measure API uses rational arithmetic; continuous integrals and floating-point approximations are outside that exact API.

## 3. Install the Python reference package

Requirements: Python 3.11 or newer.

```sh
python -m pip install -e .
```

Try a finite operation:

```python
from kaskad_k3 import add, parse_k3, format_k3

total = add("1k", "1")
value = parse_k3("1k1")

assert total == "1k1"
assert value == 1001
assert format_k3(value) == "1k1"
```

## 4. Preview the research website

```sh
python -m http.server 8080 --directory site
```

Open `http://127.0.0.1:8080`. The website is a presentation layer; canonical definitions and proof records remain the source of truth.

## 5. Build native research tools

Requirements: CMake and a supported C compiler.

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The separate Windows native research workbench instructions are in [docs/KASKAD_NATIVE_WORKBENCH.md](docs/KASKAD_NATIVE_WORKBENCH.md).

## 6. Read research evidence correctly

Distinguish definitions, assumptions, proved theorems, open conjectures, independent reviews, and finite computations. A passing software test validates the tested implementation behavior; it is not a mathematical proof of a conjecture. A draft proof is not independently reviewed merely because it is recorded.

Start with [Research Index](docs/INDEX.md), [K3 canonical syntax](docs/K3_CANONICAL_SYNTAX.md), [Claim Registry](docs/K3_CLAIM_REGISTRY.json), [Counterexamples and Boundaries](docs/K3_COUNTEREXAMPLES_AND_BOUNDARIES.md), and [Scientific Documentation Standard](docs/SCIENTIFIC_MATHEMATICAL_DOCUMENTATION_STANDARD.md).

## First contribution checklist

Preserve notation, zero groups, assumptions, provenance, and attribution. Link new claims to explicit proof obligations or counterexample records, and label computational evidence with its exact inputs and method.
