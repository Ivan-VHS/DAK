# K3 computation workbench v1

**Status:** bounded executable slice implemented in the Reaper-authored K3 support kernel; not a hosted SaaS service or a general-purpose MATLAB replacement.

## Purpose

Provide a reproducible function catalogue and exact-result contract for finite K3 computations. The supplied VHS-MATLAB mockup contributes the interaction pattern—function catalogue, bounded arguments, execution, result view and diagnostic log. Kaskad keeps the computation surface inside its existing Reaper support boundary and does not add a new JavaScript runtime or turn the static research portal into an application.

## Ownership

| Layer | Owner | Responsibility |
|---|---|---|
| Mathematical source | K3 canonical documentation | Definitions, notation, domains and mathematical meaning |
| Bounded executable support | `vhs/k3_exact.rpr` | Exact coefficient-vector operations, canonical parsing and formatting |
| Workspace policy | `research/tenant_workspace.rpr` | Tenant/workspace scope, reproducibility envelope and cumulative quota decision |
| Regression evidence | `vhs/tests/k3_exact.rpr`, `tests/tenant_workspace_tests.rpr` | Positive, negative and boundary cases |
| Presentation | Static research portal and documentation | Explain capabilities and link to primary sources; no competing mathematics database |

The existing Python package remains the compatibility/reference surface. The Reaper slice does not silently replace or remove it.

## Function catalogue

All successful operations return an `OK` record. Invalid inputs return an `ERR` record with a stable diagnostic code; callers must not convert errors to zero.

| Group | Export | Contract |
|---|---|---|
| Parsing | `k3_parse(word)` | Parse strict canonical K3 text into sign and least-significant-first groups |
| Formatting | `k3_format(sign, digits)` | Produce the unique canonical K3 word |
| Arithmetic | `k3_add(left, right)` | Exact signed addition |
| Arithmetic | `k3_subtract(left, right)` | Exact signed subtraction |
| Arithmetic | `k3_multiply(left, right)` | Exact bounded coefficient multiplication |
| Ordering | `k3_compare(left, right)` | Return -1, 0 or 1 by numeric value |
| Equality | `k3_equal(left, right)` | Compare numeric values, not alternate structural encodings |
| Structure | `k3_depth(word)` | Number of canonical positions; zero has depth one |
| Structure | `k3_low_groups(word, count)` | Magnitude groups, least-significant first, padded with zeroes |
| Divisibility | `k3_valuation_1000(word)` | Count trailing zero groups; zero returns the explicit text value `infinity` |
| Radix arithmetic | `k3_divmod_radix(word)` | Euclidean quotient and remainder for division by 1000 |
| Modular arithmetic | `k3_residue_radix_power(word, depth)` | Euclidean residue modulo `1000^depth`, returned as canonical nonnegative K3 |
| Modular arithmetic | `k3_congruent_mod_radix_power(a, b, depth)` | Test equality modulo `1000^depth` |
| Number theory | `k3_is_unit_mod_radix(word)` | Test whether the value is coprime to 1000 |

## Bounds and numeric semantics

- Input words are limited by the parser to 512 characters and at most 128 coefficient positions.
- Coefficients are integers in `[0, 999]`; whole K3 values are not converted into a machine integer.
- `k3_low_groups` accepts counts from 0 through 128.
- `k3_congruent_mod_radix_power` accepts depths from 0 through 128.
- `k3_residue_radix_power` accepts depths from 0 through 127. The extra position needed to represent `1000^depth` for a negative nonzero residue must remain inside the 128-position result bound.
- `k3_divmod_radix` uses Euclidean semantics: `n = q*1000 + r`, `0 <= r < 1000`. For example, `-1 = (-1)*1000 + 999`.
- The unit test is exact because `gcd(n, 1000) = 1` precisely when the least-significant base-1000 group is divisible by neither 2 nor 5.

## Workspace quota helper

`kaskad_computation_quota_decision(used, requested, limit)` is a pure arithmetic decision:

- `used` and `requested` must be nonnegative integer counters.
- `limit` must be an integer; a negative value explicitly denotes an unlimited quota.
- The result reports admission, unlimited status, remaining quota, overage and projected usage.
- The helper does not persist usage or authorize a computation by itself. The caller must also pass tenant/workspace scope validation and the existing reproducible, per-run step/memory admission checks.

The helper is computational policy metadata, not billing, a payment service or a metering database.

## Interaction and evidence boundary

The function-library / argument-editor / execution-log layout in the supplied mockup can be used as a conceptual interaction model. Any future shell must:

1. dispatch only registered Reaper operations;
2. validate argument types and resource bounds before execution;
3. preserve the exact input, operation identity, source revision and deterministic execution metadata;
4. display returned K3 words and coefficient vectors without floating-point conversion;
5. label output as **computational evidence**, never as a proof or theorem verdict;
6. keep external transfer denied by default under the workspace policy.

The uploaded JavaScript is not copied as an executable page: it is outside the repository's new-code language boundary, and its console inserts dynamic messages through `innerHTML`. A future presentation layer must use the repository's approved language boundary and safe text rendering.

## Verification

- Reaper syntax and VM contract: `.github/workflows/vhs-language-integration.yml`.
- Workspace tenancy and compute policy: `.github/workflows/reaper-saas-research-workspace.yml`.
- Python reference and exact K3 vectors remain covered by the repository's existing `ci.yml`.

Passing these checks validates only the implemented finite software behavior and input cases. It does not prove a mathematical theorem.
