# NEXT-10 — DAK Tier 13 Reaper integration

**Branch:** `feat/dak-tier13-reaper-policy-v1`  
**Outcome:** add Tier 13 as DAK-owned Reaper policy modules with focused reference-runtime and VM evidence.  
**Current stage:** source and targeted tests added; CI evidence pending.

## Known / Inferred / Unknown

- **Known:** DAK's language profile assigns new system policy and service logic to Reaper; Pytyliki owns privileged and hardware-facing mechanisms.
- **Known:** existing Reaper modules cover bounded telemetry, storage journal ordering, history, CRDT, capability policy and service restart policy.
- **Known:** the backend binding currently disables network execution and does not qualify freestanding native code generation.
- **Inferred:** Tier 13 should compose these existing modules and use versioned provider boundaries rather than duplicate native mechanisms.
- **Unknown:** the target storage provider's durable checkpoint/restore API, native code-tier ABI, trusted remote-peer transport and their QEMU/hardware qualification status.

## Rolling ten-stage horizon

| # | Outcome | Dependency / evidence gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Add five Reaper policy modules and sibling tests | Source checks plus tree-walk and VM test suites | Parser/runtime mismatch; narrow each contract if needed | High | In progress |
| 2 | Document source-to-DAK ownership and non-goals | Module map and explicit runtime truth boundary | Avoid claims of JIT, consciousness transfer, blockchain or sensors | High | In progress |
| 3 | Register Tier 13 modules in the DAK platform profile | Machine-readable component paths with backend still pending | Keep policy status separate from backend status | High | Ready |
| 4 | Reconcile policy tests with current Reaper path layout | All import paths resolve from their owning files | Existing legacy aliases may be stale; update only with direct mappings | Medium | Predicted |
| 5 | Qualify capsule checkpoint provider | Crash injection, flush ordering, readback digest and restore tests | No durable-provider evidence; retain policy-only status | Medium | Blocked |
| 6 | Qualify native code-tier provider | Typed IR, source maps, target ABI, signing and execution fence | Existing native AOT is narrow; do not claim JIT | Medium | Blocked |
| 7 | Qualify trusted telemetry ingestion | Authenticated source identity, monotonic ticks, bounded queues and loss accounting | No sensor provider; retain sampled user-space input | Medium | Blocked |
| 8 | Qualify federation transport and CRDT persistence | Consent, signature, replay protection, bounded transport and durable merge tests | Network execution disabled; no auto-dispatch | Medium | Blocked |
| 9 | Run target integration and resource-failure tests | Reaper contracts plus Pytyliki/QEMU provider evidence | Host policy tests cannot establish hardware behavior | Low | Predicted |
| 10 | Review maturity metadata and publish rollout/rollback plan | Evidence-backed status changes, reviewed diff and branch checks | Preserve old capsule and recovery formats | Medium | Predicted |

## Execution notes

- Do not promote a stage based on documentation or a passing JSON validator alone.
- Do not advance provider/backend status until the owning native implementation and focused verification exist.
- After each CI result, refresh this horizon and address only failures attributable to the new Tier 13 work or an explicitly approved migration boundary.
