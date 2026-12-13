# NEXT-10: DAK AUR Transaction Hardening

**Task:** Harden the native C11 AUR update transaction and prepare a verifiable DAK release candidate.  
**Repository:** `Ivan-VHS/DAK`  
**Base:** `main` at `2f6515bca3fe9b358cce350d3b61951826ddd366`  
**Working branch:** `feat/dak-aur-transaction-hardening`  
**Status:** Implementation in progress; not a release.

## Known / Inferred / Unknown

### Known
- DAK already has a C11 AUR update transaction library and CTest target under `aur/`.
- The updater persists PREPARED and BOOT_PENDING before arming the candidate slot.
- The existing callback contract requires durable persistence but does not explicitly define idempotence for boot-control callbacks.
- The last observed ecosystem release workflow on the base commit concluded with failure. The PR run then exposed a separate pre-existing native-test compile blocker: the DABI64 desktop test referenced DAK_SYSTEM_WINDOW_CREATE, while the canonical enum is DAK_SYSTEM_DESKTOP_WINDOW_CREATE.

### Inferred
- An error returned by the journal callback must not leave a newer transaction phase or attempt count visible in memory.
- Rollback must be retryable after the boot-control effect succeeds but its completion record is not durably committed.

### Unknown
- The precise cause of the prior release-workflow failure; the available run metadata did not expose its jobs.
- The hardware profiles and signing infrastructure available for the next release candidate.
- Whether all optional ecosystem-language adapters have verified executable toolchains in this DAK checkout.

## Ten-stage rolling forecast

| # | Stage / outcome | Reason and dependency | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Audit DAK tree, AUR source, CMake target, tests, policy and release state | Required before changing transaction semantics | Repository tree and source contracts inspected | Incomplete provider integration; keep change at existing callback boundary | High | Verified |
| 2 | Define transaction invariants and failure cases | Must precede code and tests | Phase, attempt, slot and retry invariants documented in the implementation and tests | Ambiguous callback durability; make the callback contract explicit | High | Verified |
| 3 | Harden C11 transaction transitions and recovery validation | Immediate defect in the existing implementation | Failed persistence restores in-memory state; invalid records fail closed | ABI compatibility; preserve existing structs and add only an API function | High | Implemented; awaiting tests |
| 4 | Add focused regression tests | Required to prove the failure cases | CTest covers bounded policy strings, malformed records, failed writes and retryable rollback | Test callback may not model durable storage; document its atomic failure semantics | High | Implemented; awaiting execution |
| 5 | Add release hardening plan and changelog evidence | Keep implemented changes separate from roadmap | Forecast, release plan and changelog committed on the feature branch | Release claims may exceed evidence; use explicit maturity labels | High | Verified in PR |
| 6 | Run the AUR C11 CMake/CTest target and sanitizers | Validate the smallest affected surface | AUR tests pass on supported GCC/Clang configurations | Local toolchain unavailable; use required CI evidence and report limitation | Medium | Predicted |
| 7 | Run repository contract, kernel and boot verification workflows | AUR patch must not regress existing DAK paths | Required GitHub Actions checks green | Existing A-07 regex heuristic findings remain outside the immediate AUR change; review before promotion | Medium | In progress |
| 8 | Review complete diff and PR feedback | Catch ABI, contract and documentation drift | Corrected desktop operation identifier; independent review still required | Rework or split the patch if scope expands | High | In progress |
| 9 | Build source/ISO candidate and verify checksums plus QEMU BIOS/UEFI paths | Release artifact must match the reviewed commit | Reproducible artifact, SHA-256 manifest, boot evidence | Host/toolchain-specific failures; keep preview status | Medium | Predicted |
| 10 | Publish a signed release candidate only after all gates | Publication depends on clean CI and artifact evidence | Tag, notes, verified assets and provenance all point to the same commit | Missing hardware/signing evidence; defer publication rather than bypass gates | Medium | Predicted |

## Execution boundary

Execute stages only when their dependencies are evidenced. Do not add filler data to reach a requested repository or artifact size. A 50 GB distribution target is valid only when real, licensed, checksummed payloads and a reproducible packaging manifest justify that size. Never pad an ISO, source archive or repository with empty or duplicate data.
