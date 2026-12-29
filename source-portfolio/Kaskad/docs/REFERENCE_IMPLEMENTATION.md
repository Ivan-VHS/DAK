# K3 Reference Implementation

**Package:** kaskad-k3  
**Version:** 0.1.0  
**Mathematical system:** Vyunenko Theory, K3  
**Radix:** 1000  
**Runtime dependencies:** Python standard library only

## 1. Purpose and limits

This package is an executable reference for the finite integer semantics of K3.
It provides a strict canonical parser, encoder, coefficient normalizer,
integer arithmetic, residue operations, the 1000-divisibility depth, and the
associated exact ultrametric.

The package is not a proof assistant and does not prove the theory. Its tests
check implementation behavior and finite instances of algebraic properties.
The unrestricted mathematical results remain supported by their written
definitions and proofs in the theory documents.

The package deliberately does not implement real-valued groups, floating-point
K3 arithmetic, an alternative radix, or an infinite cascade as a finite word.

## 2. Canonical representation

The fixed radix is 1000. Every explicit group is an integer in the range
0 through 999, written with one to three decimal digits and no leading zero.
Groups are displayed from most significant to least significant and separated
by k.

The most-significant group of a positive number must be nonzero. The least
significant group must also be nonzero when written explicitly. If that group
is zero, it is omitted and one terminal k records that exactly one zero group
was omitted.

Examples:

| K3 word | Little-endian coefficient vector | Integer |
|---|---:|---:|
| 0 | (0) | 0 |
| 7 | (7) | 7 |
| 1k | (0, 1) | 1,000 |
| 1k5 | (5, 1) | 1,005 |
| 1k0k | (0, 0, 1) | 1,000,000 |
| 50k0k1 | (1, 0, 50) | 50,000,001 |
| 50k0k | (0, 0, 50) | 50,000,000 |
| -1k | (0, 1), with a negative sign | -1,000 |

The terminal separator is not a multiplier or a digit. For example, 1k means
the two-position vector (0, 1), not the integer 1.

## 3. Public API

All functions are exported from the kaskad_k3 package.

| Function | Contract |
|---|---|
| RADIX | Constant 1000 |
| parse_k3(word) | Strictly parse canonical text to an integer |
| format_k3(value) | Encode an integer as canonical K3 text |
| to_groups(value) | Return abs(value)'s coefficients, least-significant first |
| evaluate_coefficients(values) | Evaluate a finite signed coefficient vector |
| normalize(values) | Normalize arbitrary signed coefficients to canonical K3 text |
| add(left, right) | Add two canonical K3 words |
| subtract(left, right) | Subtract two canonical K3 words |
| multiply(left, right) | Multiply two canonical K3 words |
| valuation_1000(value) | Largest r such that 1000**r divides value; infinity for zero |
| residue(value, depth) | Euclidean residue modulo 1000**depth |
| congruent_mod_radix_power(a, b, depth) | Test congruence modulo 1000**depth |
| distance_1000(a, b) | Exact Fraction-valued divisibility ultrametric |

Coefficient vectors passed to evaluate_coefficients and normalize are ordered
from least significant to most significant. This differs from the visual
left-to-right order of groups in a K3 word.

## 4. Normalization algorithm

For coefficients c[0], ..., c[m], the package evaluates their exact integer
value. If the value is negative, it negates the vector and records the sign.
The nonnegative vector is then processed from low to high position.

At each position, with incoming carry t[i], compute:

    s[i]       = c[i] + t[i]
    t[i + 1]   = floor(s[i] / 1000)
    d[i]       = s[i] - 1000 * t[i + 1]

Euclidean division guarantees 0 <= d[i] < 1000, including when s[i] is
negative. The carry is propagated until it vanishes. The result is trimmed
to its unique canonical length and encoded with the terminal-k rule.

The implementation and test suite check value preservation, canonical output,
negative intermediate coefficients, and cross-group carry behavior.

## 5. Divisibility depth and metric

For nonzero n, valuation_1000(n) returns the largest r >= 0 for which
1000**r divides n. It returns positive infinity for zero.

Because 1000 = 2**3 * 5**3 is composite, this function is not additive on
products in general. In particular, its name in the API is a convenient
identifier, not a claim that it is a prime-adic valuation.

For integers x and y, distance_1000 returns:

    0                         when x = y
    1 / 1000**valuation_1000(x - y) otherwise

The result is an exact fractions.Fraction. The strong triangle inequality
follows from the closure of each ideal 1000**r Z under addition. The topology
is the inverse-limit topology of Z / 1000**r Z; by the Chinese remainder
theorem its completion is topologically and as a ring isomorphic to
Z_2 x Z_5. The implementation computes finite integer distances; it does not
represent points of the completion.

## 6. Verification

The tests include:
- canonical examples from the mathematical specification;
- rejection of malformed and noncanonical words;
- round trips across a dense finite integer range and very large integers;
- exhaustive small signed coefficient vectors;
- arithmetic comparison with Python's exact integers;
- divisibility, residues, and the ultrametric strong triangle inequality.

For nonzero n, valuation_1000(n) returns the largest r such that 1000**r
divides n. It returns positive infinity for zero.

Since 1000 = 2**3 * 5**3 is composite, this depth is not a multiplicative
prime-adic valuation. For example, the depth of 8 and 125 is zero, while
the depth of their product 1000 is one.

The metric returned by distance_1000(x, y) is exactly zero for equal values
and 1 / 1000**r otherwise, where r = valuation_1000(x-y). A finite test grid
checks the strong triangle inequality; the general theorem remains a
mathematical statement in the theory, not a claim made true by the test suite.

The inverse-limit completion and its ring isomorphism to Z_2 x Z_5 remain
mathematical constructions and are not implemented as runtime types.

## 7. Versioned JSON format

Version 1 has exactly four fields:

    {"format":"K3","version":1,"sign":1,"groups":[1,0,50]}

Groups are integer coefficients, least-significant first. Sign is -1, 0,
or 1. Zero must be represented only by sign 0 and groups [0]. Nonzero values
require a nonzero highest group. Unknown fields, wrong versions, duplicate
fields, booleans masquerading as integers, invalid groups, floating-point
integers and noncanonical zero vectors are rejected.

## 8. Conformance and verification

The normative mathematical examples are stored in docs/K3_REFERENCE_VECTORS.json;
tests/test_vectors.py loads that file directly and checks every operand, result,
and supported operation. The extended implementation corpus in
tests/vectors/k3-vectors.json adds malformed words, signed normalization,
carry and borrow, positional shifts, unit classifications and divisibility
boundaries.

Run from the repository root:

    PYTHONPATH=src python -m unittest discover -s tests -v

The tests also cover finite round trips, large integers, exhaustive small
signed coefficient vectors, arithmetic compared with exact host integer
semantics, versioned serialization, and a finite-grid ultrametric inequality
check.

These tests verify executable conformance over specified and exhaustively
enumerated finite domains. They do not prove unrestricted theorems, the
completion result, probabilistic claims, or the correctness of every possible
future extension.


## 9. Algorithmic complexity and performance boundary

Let g be the number of canonical groups, m the number of raw coefficients, and
r the divisibility depth. At the group-operation level:

- Parsing and encoding visit O(g) groups. Each conversion also performs
  arbitrary-precision integer operations whose bit cost depends on operand
  length and the host runtime.
- Coefficient evaluation and normalization make O(m + g) group-level passes.
  Each Euclidean carry/borrow step operates on an exact integer; this is not a
  claim of O(m) bit complexity.
- Addition and subtraction use one exact integer operation after parsing;
  multiplication uses the host's arbitrary-precision multiplication algorithm.
  The package does not specify or benchmark that algorithm.
- Divisibility depth uses r repeated divisions by 1000. Residue and distance
  also depend on arbitrary-precision exponentiation and integer operations.
- Serialization visits the finite group vector and emits deterministic JSON.

These are structural operation counts, not a formal bit-complexity theorem.
No benchmark, speedup, asymptotic bit-cost result, or hardware-performance
claim is published for this package. A future complexity analysis must state
the input-size measure and account for the host's big-integer arithmetic.

## 10. Auxiliary claim-review planning API

The package also exposes `build_review_frontier(registry)` from
`kaskad_k3.review_frontier`. This function plans review work from a typed
claim registry; it is not part of K3 integer arithmetic and is not a theorem
prover.

The registry must contain a non-empty, unique `status_vocabulary` and a
non-empty `claims` list. Each claim must have a unique non-empty `id`, an
`evidence_status` present in the vocabulary, and a list of dependency IDs.
Unknown dependencies, duplicate IDs, repeated dependencies, self-dependencies
and cycles are rejected. The input mapping is not mutated.

Only `definition` and `catalogue_integrity_verified_by_ci` are treated as
closed prerequisites. A definition is available as a dependency and a
CI-verified catalogue-integrity record closes only its own integrity task;
neither state means that a theorem is proved. Other statuses are preserved
verbatim in the output. The frontier, blocked set and topological order are
deterministic for the same registry.

The output retains the version-1 identifier
`kaskad.proof-frontier.v1` so existing consumers of the serialized result
remain compatible. New callers should use `build_review_frontier`. The
package-level name `build_proof_frontier` and module
`kaskad_k3.proof_frontier` remain compatibility aliases for earlier callers.

