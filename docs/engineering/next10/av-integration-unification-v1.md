# NEXT-10 — AV integration unification v1

**Task:** unify DAK endpoint-scanner verdicts, DAK native security events and the cross-repository Beelzebul tooling without crossing repository ownership boundaries.  
**Primary owner:** DAK (OS security/event integration).  
**Supporting owners:** Reaper (policy/orchestration), Pytyliki (native mechanisms), OPlague (read-only evidence), VentuSample (offline product scope).

## Known / Inferred / Unknown

- **Known:** DAK contains a Java user-space scanner, a separate C11 event/risk/authorization foundation, and a read-only 66-rule repository scanner. The Java file reader now uses `NOFOLLOW_LINKS`, caps actual streamed bytes and rejects detected file mutation; the C event engine returns advisory recommendations.
- **Known:** Pytyliki, Reaper, OPlague and VentuSample contain a common Beelzebul repository scanner; Pytyliki carries additional GitHub workflow permission analysis and regression tests.
- **Known:** OPlague is read-only and VentuSample is an offline audio/product repository. Neither owns OS enforcement.
- **Inferred:** an authenticated AV verdict can be added to the existing 'file.modify' event contract without changing the C struct layout or making an enforcement claim.
- **Unknown:** native filesystem/process sensors, a production DAK decision broker, the bundle trust root, signed update activation and real-target latency/false-positive measurements are not present in the inspected evidence.

## Rolling ten-stage horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect repository owners, scanner implementations and native event ABI | Read DAK, Reaper, Pytyliki, OPlague and VentuSample source/AGENTS/workstream maps | Hidden generated bundle may need separate inspection | High | Verified |
| 2 | Add an advisory malware-match signal to the DAK C11 engine | Header flag, indicator validation, critical advisory score and positive/negative native tests; native caller authentication remains upstream work | Do not execute the recommendation; keep advisory-only | High | Implemented; CI pending |
| 3 | Register the shared AV integration contract and schema | Schema validates DAK threat-policy ownership, repository roles, event mapping, maturity state and safety invariants | Avoid claiming unavailable capabilities | High | Implemented; CI pending |
| 4 | Synchronize common Beelzebul scanner and conformance tests | Same source/test/federation hashes on the four peer repositories; run local tests and branch-aware federation CI | Keep repository-specific workflows outside byte-parity contract | High | Implemented; CI pending |
| 5 | Implement signed bundle trust and anti-rollback | Pinned owner-provisioned Ed25519 trust root, canonicalization tests, sequence high-water store | Reject unknown/revoked/expired keys and lower sequences | Medium | Predicted |
| 6 | Complete scan-result cache and content identity | Partial guard implemented: no-follow open, streamed-byte cap and before/after metadata/file-key checks. Remaining cache must key by verified content hash, engine version and signed bundle version, with invalidation tests | Invalidate on uncertain identity; never trust path/mtime alone | Medium | In progress |
| 7 | Complete quarantine passport and transactional restore | Original metadata, SHA-256, policy/rule IDs, atomic move, collision and interruption tests | Preserve source on failed quarantine; never silently delete | Medium | Predicted |
| 8 | Build bounded native file and process sensors | Create/close-write/rename/execute events, sequence/gap tests and backpressure metrics on supported targets | WatchService remains best-effort; no driver shortcut | Low | Predicted |
| 9 | Connect policy broker and capability-enforced response | Verified broker enforces deny/quarantine/restore only under per-action capabilities and required approval | Missing broker must leave state advisory/degraded | Low | Predicted |
| 10 | Qualify production readiness | Fuzzing, archive bombs, performance budgets, false-positive corpus and real-target filesystem/exec tests | Do not label production until every required gate is measured | Low | Predicted |

## Executed scope and verification

The initial implementation adds a constrained C11 signal for a malware-match event on a 'file.modify' event. The C engine validates the declared trust enum but does not authenticate the caller; a native authenticated adapter remains a required gate. The regression suite verifies the positive critical advisory path, rejects the flag on a process event or without an indicator, and rejects an event from a merely validated (not trusted) source. The unified ownership manifest explicitly keeps DAK malware verdicts separate from Reaper's source scanner and Red Sparrow context review. The shared Beelzebul scanner/test/federation core is version 1.1.0 in Pytyliki, Reaper, OPlague and VentuSample; workflows and product documentation remain repository-local. CI remains the authoritative compiler/test result for the branches; no local result is claimed.
