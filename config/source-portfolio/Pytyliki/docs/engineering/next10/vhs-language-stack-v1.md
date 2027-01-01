# NEXT-10 — Pytyliki native services and memory boundary

## Known / Inferred / Unknown

- **Known:** the repository already provides aligned allocation, bounded buffer views, arena and pool allocators, secure reset/free, and a capability/effect-aware language host.
- **Known:** Pytyliki owns native memory, processor, device and bounded host mechanisms; Reaper owns language semantics and application policy.
- **Inferred:** a Reaper-authored preflight contract can standardize the validation done before crossing the existing C ABI.
- **Unknown:** the exact downstream call sites that will consume these request plans have not yet been wired.

## Ten stages

| # | Stage / dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect memory ABI v2, allocator implementation, host effect IDs and tests | Existing API and bounds recorded | ABI drift; recheck header before integration | High | Verified |
| 2 | Define allowlisted operations and request fields | Each operation maps to one existing ABI symbol | Name mismatch; resolver fails closed | High | Verified |
| 3 | Implement alignment, byte-budget, read-only and explicit-grant validation | Positive/negative contract fixtures | Arithmetic edge cases; reject non-integers and overflow inputs | Medium | In progress |
| 4 | Run Reaper tests and existing C memory tests | All contract cases and C tests pass | Runner/toolchain not present; keep result unverified | Medium | Ready |
| 5 | Wire validated plans to the versioned native call bridge | ABI signature and ownership are checked | A plan must not execute by itself | Medium | Predicted |
| 6 | Add pointer/view lifetime contracts and region ownership | Use-after-release and alias tests | Existing ABI does not prove language borrow safety | Low | Predicted |
| 7 | Add atomic/concurrency memory-order layer | Model tests and target-specific evidence | No guessed memory-order semantics | Low | Predicted |
| 8 | Qualify processor/register/interrupt lowering | Simulator and real-target parity | Hardware must remain opt-in and bounded | Low | Predicted |
| 9 | Add native fuzzing and sanitizer matrix | ASan/UBSan/property cases pass | Target/compiler availability | Medium | Predicted |
| 10 | Retire C11 bootstrap paths only after Pytyliki parity | Explicit parity report and migration gate | No premature bootstrap removal | Low | Predicted |

## Boundary

The module creates validated call plans only. It does not allocate memory, execute a process, grant device access or perform hardware writes. Existing C11 APIs remain the bootstrap/native boundary until the Pytyliki compiler and parity gate are complete.
