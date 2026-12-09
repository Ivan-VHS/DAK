# NEXT-10 — Approval Workflow Polyglot v1

## Outcome

Adapt DAK's existing languages to an approval workflow without duplicating policy: Reaper owns workflow behavior; C11 owns the shared fixed-point money ABI; C++17 and .NET 8 expose scoped host adapters; JSON Schema and shared vectors preserve boundary agreement.

## Known / Inferred / Unknown

- **Known:** DAK mandates Reaper for policy/orchestration, Pytyliki for bounded native mechanisms and C implementation anchors for executable changes.
- **Known:** Root CMake has C11 targets and optional C++ host code; CI runs CMake/CTest and Reaper reference/VM tests.
- **Known:** Reaper supports explicit-path native C ABI loading through \`ffi_open\` and \`ffi_bind\`; the current .rpr policy remains a pure reference implementation.
- **Inferred:** C++17 and .NET 8 are useful interop consumers of the exact same money C ABI, not separate approval engines.
- **Unknown:** Whether the .NET 8 hosted runner can build and execute the adapter on all supported target platforms; CI is required evidence.
- **Unknown:** Which production identity provider, audit store, FX-rate provider and business-side-effect adapter will consume the workflow.

## Ten-stage forecast

| # | Stage / outcome | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect language ownership, runtime, CMake, CI and Reaper test path | DAK language profile and actual source/build files inspected | Do not expand language ownership without a scoped adapter | High | Verified |
| 2 | Define versioned money, rule, request and state contracts | JSON Schema, enum/status list, tuple map and resource bounds exist | Keep external JSON distinct from positional Reaper memory layout | High | Verified |
| 3 | Implement portable checked C11 money ABI | Strict compile, boundary tests and round-half-even vectors pass | Avoid compiler-specific 128-bit integer extensions | High | Verified |
| 4 | Add C++17 value adapter | Adapter calls the C ABI; it contains no duplicate arithmetic | Preserve host C++ target conventions | High | Verified |
| 5 | Add .NET 8 P/Invoke adapter | Explicit absolute library loading, ABI check and shared vectors | CI required because local .NET SDK is unavailable | Medium | In progress |
| 6 | Implement Reaper reference workflow | Rule selection, budgets, ALL/ANY/QUORUM, states, SLA, delegation and audit records | Reference policy must not be misrepresented as a payment engine | Medium | In progress |
| 7 | Add shared rule fixture and cross-layer conformance | JSON schema and C/C++/.NET money vectors; Reaper tree-walk and VM tests | Fix semantic divergence before claiming parity | Medium | In progress |
| 8 | Integrate root CMake, Python and .NET CI | Existing native C job plus dedicated .NET 8 job | Avoid duplicate generic workflows | High | In progress |
| 9 | Document ownership, security boundary and migration state | README, language profile, task manifest and operations guide agree | State unavailable production adapters explicitly | High | In progress |
| 10 | Run repository CI, inspect branch diff and open a draft PR | CI evidence plus reviewed diff and unresolved-gap report | .NET runner/network/CI queues may delay verification | Medium | Predicted |

## Implementation decisions

- DAK-specific approval routing/state transitions remain in Reaper.
- C11 implements money operations used by external consumers and conformance tests.
- C++17 and C# .NET 8 call the same C ABI. They do not implement duplicate rule matching or stage progression.
- The Reaper reference module uses integer-only values with the same scale/currency contract; host JSON validation owns the full external schema boundary.
- Delegation authorization, SHA-256 computation, durable audit persistence and atomic business side effects remain host-owned integrations.

## Verification record

- C11 strict compile and standard money cases: PASS in an isolated compiler check.
- Portable 128-by-64 rational rounding helper: PASS in strict C11 and 20,003 randomized exact-arithmetic comparisons.
- C++17 wrapper: previous local adapter compile/test reported PASS; rerun against integrated root CMake target.
- Reaper tree-walk and VM workflow tests: added; full Reaper package source is not mounted in this integration workspace, so repository CI must verify execution.
- .NET 8 adapter: source and CI job added; NOT RUN locally because dotnet is not installed.
- Full root build/CTest, complete Python suite and GitHub Actions: pending branch CI.
