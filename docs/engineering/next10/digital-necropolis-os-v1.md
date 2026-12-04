# NEXT-10 Forecast — Digital Necropolis OS Application v1

**Task:** Turn the capsule/archive concept into a Reaper-authored DAK system-service policy and desktop/mobile presentation model.
**Repository:** Ivan-VHS/DAK
**Branch:** feat/digital-necropolis-backend-v1
**Status:** Active; implementation starts after contract/schema groundwork.

| Stage | Outcome / dependency | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1. Define app boundary | Reuse the existing archive domain schema, storage journal, VFS path policy and capability broker | App manifest lists bounded operations and owner | Existing host API may not expose all required effects; keep unresolved effects explicit | High | Verified |
| 2. Capsule model | Define stable record tuple, validation, bounded collections, IDs, generations and retention | Reaper reference + VM tests cover valid, malformed and boundary records | Avoid unimplemented maps/struct syntax; use current list model | High | Ready |
| 3. Lifecycle backend | Stage, verify, seal, replicate, degrade, restore, expire and delete decisions | Transition matrix tests every allowed and denied edge | Crypto/storage effects remain trusted provider operations | High | Predicted |
| 4. Service orchestration | Authorize operations, produce bounded provider jobs, require confirmations | Capability escalation, replay and invalid host-result tests | No implicit ambient authority; no arbitrary host path or command | High | Predicted |
| 5. Worker isolation | Add purpose-bound read/index/verify/derive workers with TTL and quota | Worker rejects root/write/delete/network/delegate and out-of-range quota | Worker execution/supervision needs native runtime support | High | Predicted |
| 6. Desktop/mobile UI model | Reaper screen registry, responsive layout, accessible view-models and route policy | 320px mobile, tablet and desktop layout tests; hidden/unknown routes rejected | Native renderer bridge does not yet consume Reaper view-models | Medium | Predicted |
| 7. App packaging | Add DAK application manifest and host-adapter contract | Strict schema validation and valid cross-references | Existing MORA registry uses a separate panel model | Medium | Predicted |
| 8. Regression suite | Register dedicated Reaper reference-engine and VM tests in CI | Both engines execute all contract fixtures | Pinned Reaper submodule version may not include needed parser fixes | High | Predicted |
| 9. Architecture integration | Document service supervisor, storage journal, VFS, capability broker and shell boundaries | Architecture doc identifies every implemented vs pending host adapter | Avoid claiming actual daemon, network replication or filesystem driver | High | Predicted |
| 10. Native host completion | Implement trusted storage provider, signed/hash verification, authenticated IPC and UI renderer | Native integration tests, capability-ledger tests, desktop/mobile smoke tests | Requires native host code and platform/device access; keep as blocked follow-up | Low | Blocked |

## Known / Inferred / Unknown

- **Known:** DAK already has Reaper-owned policy modules for capabilities, storage journal, VFS paths, system services, supervisor dispatch, desktop shell and window management. The pinned Reaper runtime supports the implemented .rpr grammar and managed text files; the current OS architecture explicitly assigns privileged operations and durable storage to native providers.
- **Inferred:** the Digital Necropolis manager can be implemented as a Reaper-first system application and control plane while delegating file/object I/O, cryptographic hashing/signatures, authenticated IPC, native window rendering and platform boot/hardware access to trusted DAK providers.
- **Unknown:** the final native storage provider, key-management/signing service, actual Reaper-to-shell view-model transport, supported mobile target and device-specific storage/restore guarantees. These are not assumed to exist.

The current task will execute stages 1–9 only where repository evidence permits. Stage 10 remains explicitly blocked until the native provider and renderer exist and can be tested on real targets.
