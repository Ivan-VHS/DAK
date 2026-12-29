# Kaskad K3 bounded native engine v1

**Status:** implemented in the Pytyliki native C11 branch; release eligibility is pending cross-platform CI.

## Purpose and source identity

This module turns a deliberately bounded subset of Kaskad's canonical K3 integer semantics into a native, offline, deterministic tool. The mathematical source is the Kaskad repository at commit `4bdd61024e8f719222d1cda4651294b9e16c23ec`, principally:

- `src/kaskad_k3/syntax.py` — canonical parsing and encoding;
- `src/kaskad_k3/arithmetic.py` — exact integer operations;
- `docs/K3_CANONICAL_SYNTAX.md` — grammar and positional interpretation;
- `docs/K3_REFERENCE_VECTORS.json` — expected arithmetic and notation vectors.

The C11 implementation is a bounded port, not a replacement for the arbitrary-precision Python reference. It does not import Python or make a runtime request to the Kaskad repository.

## Canonical semantics

The radix is (B=1000), with coefficient range (0 ldots 999). Groups are written most-significant first and separated by the ASCII letter `k`. A terminal `k` contributes exactly one implicit zero coefficient at the least-significant position.

Examples:

| K3 word | Exact decimal value |
|---|---:|
| `0` | 0 |
| `5k` | 5,000 |
| `50k0k` | 50,000,000 |
| `1k0k` | 1,000,000 |
| `-9k223k372k36k854k775k808` | -9,223,372,036,854,775,808 |

The parser accepts only strict canonical words. It rejects leading zeroes, empty groups, repeated separators, explicit trailing zero groups without the terminal separator, negative zero and groups longer than three decimal digits. In particular, `5k00k` is not strict K3; it belongs to the separately specified K3-PAD import profile and is not silently accepted here.

## Exactness and resource boundary

The native engine's integer domain is exactly the signed 64-bit range:

[
-2^{63} le n le 2^{63}-1.
]

- Parsing and formatting are exact inside that domain.
- Addition, subtraction and multiplication detect overflow before evaluating the operation.
- The API has fixed-size output storage, no heap allocation, no recursion and no floating-point arithmetic.
- Inputs exceeding the fixed word buffer or the signed 64-bit domain are rejected.
- An overflow status is not a truncated result and is never converted into success.

This bounded implementation does **not** claim arbitrary precision, support K3-PAD or K3-RAW, perform general rational arithmetic, or evaluate the broader mathematical theories in Kaskad.

## Native API

`src/k3.h` exports:

- `pl_k3_parse` and `pl_k3_format`;
- `pl_k3_add`, `pl_k3_subtract` and `pl_k3_multiply`;
- explicit status values for invalid arguments, syntax errors, overflow and insufficient output capacity.

The API is suitable for a C11 caller and can be linked without the processor-detection or hardware-inspection code in the broader Pytyliki workstation.

## Working program

The build produces `pytyliki-k3`:

```text
pytyliki-k3 parse 50k0k
pytyliki-k3 format 50000000
pytyliki-k3 add 999k999 1
pytyliki-k3 sub 5k 10
pytyliki-k3 mul 50k0k 25
pytyliki-k3 check 1k0k
```

Each successful command emits a single `pytyliki.k3.result.v1` JSON record with the operation, canonical word, decimal value encoded as a string, domain and exactness classification. Decimal strings avoid consumer-side JSON number precision loss.

## Verification boundary

The native test suite covers canonical notation, terminal-zero semantics, the `INT64_MIN` boundary, strict rejection cases, checked arithmetic, buffer limits and round-trip properties. CLI smoke tests exercise parsing and arithmetic.

A passing test means that the implemented finite checks passed for that build. It is not a proof of a Kaskad theorem, a proof of the entire K3 formal system, or evidence of arbitrary-precision support. Mathematical claim and proof status remain owned by Kaskad's versioned claim/proof corpus.

## Build integration

The library and CLI are separate CMake targets:

- `pytyliki_k3` — standalone bounded arithmetic library;
- `pytyliki-k3` — command-line application;
- `pytyliki-k3-tests` — native conformance and boundary tests.

The release build installs the CLI into `bin` and the public header into `include/pytyliki`. The tool is a user-space host program; it is not a kernel module, driver, privileged service or DAK-native executable format.
