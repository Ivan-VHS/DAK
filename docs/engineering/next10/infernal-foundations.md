# NEXT-10 — Infernal Foundations v1 (DAK)

Updated: 2026-12-13

| # | Outcome | Dependency / reason | Acceptance gate | Risk / fallback | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Confirm DAK ownership and current gaps | AGENTS, RMSP, Event Journal and hardware docs inspected | Scope agrees with existing architecture | Existing RMSP overlaps mesh; extend around it | High | Verified |
| 2 | Freeze C11 API and tests | Establish executable acceptance before source | One test exercises four interfaces | C ABI drift; retain fixed-width records | High | In progress (committed; CI pending) |
| 3 | Implement bounded CRDT merge | Offline replication requires deterministic merge | Replay/idempotence and conflict tests pass | Overflow/duplicate IDs rejected | Medium | In progress (committed; CI pending) |
| 4 | Implement domain-separated digest | CAS requires byte identity | NIST SHA-256 vector plus object-ID stability | Missing provider not treated as success | Medium | In progress (committed; CI pending) |
| 5 | Add signature-provider boundary | Authenticity needs trusted key and signature backend | Missing/untrusted/bad provider paths fail closed | Provider not selected; keep unavailable result | High | In progress (provider injected; CI pending) |
| 6 | Implement Splinter ledger and gates | Debt requires durable decision state | Capacity and resolution-proof tests pass | In-memory ledger is not durable | Medium | In progress (caller-owned in-memory slice; CI pending) |
| 7 | Implement advisory power policy | Current OS only has partial host telemetry | Fixed-point thresholds and unknown-state tests pass | No PMIC/CPU target qualification | High | In progress (advisory C11 slice; CI pending) |
| 8 | Add Reaper policy mirror and integration | Reaper owns portable policy | Policy conformance test passes | Interpreter unavailable; leave policy isolated | Medium | Predicted |
| 9 | Build and run CTest/CI | Needed before claims | Native CTest and Actions green | CI may be pending or constrained | Medium | Predicted |
| 10 | Review and open PR | Keep main protected | Branch diff reviewed and PR ready | User remains merge authority | High | Predicted |

## Current execution state\n\nThe C11 interfaces, first native implementations, Reaper policy mirrors, CTest source, and documentation are committed on `feat/phantom-crypto-splinter-power`. GitHub Actions is the verification gate; no native test is marked Verified until its run completes. The new libraries are host-testable and intentionally excluded from the freestanding boot target.\n\n## Known / Inferred / Unknown

Known: DAK has an RMSP v1 policy/protocol contract, a fixed-capacity in-memory Event Journal and read-only host telemetry. CMake currently declares C11. There is no existing verified general-purpose signature-provider or runtime power-control path in the inspected target sources.

Inferred: Bounded host-testable libraries can be added without linking code into the freestanding kernel.

Unknown: Actual durable storage provider, trusted key-store implementation, signature algorithm/provider, supported PMICs and device-specific voltage/clock capabilities.
