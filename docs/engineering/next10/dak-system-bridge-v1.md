# NEXT-10 — DAK System Bridge v1

**Task:** dak-system-bridge-v1  
**Branch:** feat/dak-system-bridge-v1-20261208  
**Forecast baseline:** repository main at f8b3be39ff23321816b6234577b52c30ffec48f9  
**Status:** implementation assembled; verification is pending CI.

| # | Outcome | Dependency / reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Freeze DABI64 v1 and endpoint boundary | Existing ABI and endpoint sources | 40-byte Request and 32-byte Response layouts preserved; operation catalogue is shared | Historical type names include Desktop; preserve ABI names and document generic operation scope | High | Verified by source inspection |
| 2 | Generalize bounded transport to Request/Response/Event | Stage 1 | DAK validators accept registered operations; response framing and message kind are covered by tests | Response ABI has no sequence; keep sequence semantics only for Request/Event | High | Implemented; test pending |
| 3 | Add pre-publication / pre-consumption admission hooks | Stage 2 | Denied send does not publish; denied read preserves queue item | Callback re-entry or concurrent use; enforce external serialization | High | Implemented; test pending |
| 4 | Bind endpoint to Capability Ledger | Existing fixed-capacity ledger | Four exact principal-bound READ/SUBMIT grants; reserve/commit frame bytes and operation quota | Incorrect object generation must fail closed | High | Implemented; test pending |
| 5 | Add bounded request lifecycle and deadlines | Stages 2–4 | Duplicate/full pending tables reject; request/response match; timeout boundary is exclusive | Stale pending entries persist until maintenance; maintenance is explicit and bounded | Medium | Implemented; test pending |
| 6 | Add native regression suite and CTest targets | Stages 2–5 | Transport, capability, denial, replay, quota, deadline and zeroization tests registered | CMake wiring may expose platform/compiler differences; fix at source | High | Implemented; CI pending |
| 7 | Mirror the public policy decisions in Reaper | Stages 1–5 | Reaper assertions for endpoint shape, message kinds, capability admission, queue backpressure and response deadline | Reaper syntax/import behavior; use pinned checkout in CI | Medium | Implemented; policy run pending |
| 8 | Publish operational and ABI boundary docs | Stages 1–7 | Docs distinguish host-testable primitives from live syscall/kernel integration | Avoid stating a production IPC service exists | High | Implemented |
| 9 | Inspect PR diff and execute available checks | Stages 1–8 | CI job results tied to the exact feature commit; diff free of unrelated changes | No local GitHub clone/network in current environment; rely on PR CI | Medium | In progress |
| 10 | Integrate only after evidence gate | Stage 9 | Required checks green, review complete, merge only under repository policy | If CI unavailable/failing, retain PR and report blocker | Medium | Predicted |

## Known / Inferred / Unknown

- **Known:** the base branch already defines DABI64 request/response v1, the system operation catalogue, the bounded endpoint queue and the capability ledger.
- **Inferred:** the owner kernel service will serialize all endpoint API calls, in keeping with the existing endpoint contract.
- **Unknown:** the current native syscall dispatcher, scheduler-owned process identity lookup, process-owned handle table, wait/wakeup implementation and cross-core locking are not part of the inspected integration seam.

## Execution loop

After each CI or review result, update the corresponding stage and regenerate the remaining horizon. Do not mark the bridge hardware-integrated or user-visible until the syscall, scheduler, locking and wakeup stages have evidence.
