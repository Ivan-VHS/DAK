# NEXT-10 — Native language support v1 (Pytyliki)

**Task:** `native-language-support-v1`  
**Repository:** `Ivan-VHS/Pytyliki`  
**Branch:** `feature/native-language-support-v1-20261207`  
**Status snapshot:** 2026-12-07  
**Primary workstream:** repository-specific; see `.vhs/tasks/native-language-support-v1.json`

## Ten-stage rolling horizon

| # | Outcome and dependency | Evidence / acceptance gate | Risk and contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect repository ownership, current language profile, source tree and engineering rules | `AGENTS.md`, workstream map/profile and domain docs inspected | An undiscovered constraint would narrow the bridge before implementation | High | Verified |
| 2 | Define this repository's narrow integration scope | Scope recorded in `docs/NATIVE_LANGUAGE_SUPPORT_V1.md`; existing owners preserved | Risk of broadening into a duplicate language runtime; keep the bridge as an adapter | High | Verified |
| 3 | Specify a bounded C ABI contract | Public header declares explicit arguments, bounds and failure result | ABI drift; keep the API private to `native/embedded` until a consumer contract is reviewed | High | Verified |
| 4 | Implement the meaningful Embedded C implementation and regression cases | `bridge.c` compiles with warnings-as-errors; positive, negative and boundary assertions pass | Host/target differences; retain the portable C implementation as the fallback | High | Verified |
| 5 | Add optional x86-64 Assembly leaf with C fallback | Assembly-enabled CMake build and CTest pass; fallback build with `REPO_ENABLE_X86_64_ASM=OFF` passes | ABI or architecture mismatch; disable assembly and use C until target evidence is available | High | Verified |
| 6 | Add Swift Package wrapper and tests over the same C ABI | `swift test --package-path native/embedded` passes on Swift 6.2.1 | Swift availability differs by platform; keep Swift outside freestanding/kernel targets | High | Verified |
| 7 | Integrate build instructions, CI workflow and task-language manifest | Workflow and manifest are present in the PR; schema-required task fields are supplied | Repository-specific CI policies may add gates; adapt the workflow without weakening existing checks | High | Verified |
| 8 | Obtain remote CI evidence on the PR commit | New native workflow and existing repository checks complete successfully | CI is currently queued/in progress; inspect logs and repair any host/toolchain mismatch | Medium | In progress |
| 9 | Complete maintainer review and resolve actionable findings | Review comments addressed; PR checks green; diff and API contract re-reviewed | Requested changes may require a narrower API or different source owner | Medium | Ready |
| 10 | Integrate the bridge with one real repository-owned consumer, after review/merge | Versioned consumer integration plus cross-module regression tests; no claim until demonstrated | Premature coupling may destabilize existing behavior; keep current bridge independently usable until the consumer contract is approved | Low | Predicted |

## Known / Inferred / Unknown

**Known**
- The hardware/native workstream owns bounded processor and memory helpers. C11 implements overflow-safe spans and a bounded byte search; x86-64 Assembly accelerates only the search leaf; Swift remains a read-only host adapter.
- The change is isolated under `native/embedded` with a separate workflow, adapter tests, CMake target and task manifest.
- Local C/Assembly tests passed on the current x86-64 Linux environment, and the pure-C fallback tests passed with Assembly disabled.
- The Swift package test passed locally on Swift 6.2.1.

**Inferred**
- The bridge can serve as a stable starting point for future repository-owned consumers, provided that the public API and ownership boundary remain unchanged.
- The optional Assembly leaf is not required for correctness because the C fallback remains available.

**Unknown**
- Remote GitHub Actions completion and results for this PR.
- Behavior on non-Linux and non-x86-64 target machines.
- Whether an existing production module should consume this ABI directly or through a separate versioned adapter.

## Repository-specific guardrail

Hardware-specific discovery remains read-only. No MMIO, DMA, firmware, privileged writes or physical backend is added.

## Delivery state

Implemented in the feature branch and opened as draft PR #488. Local validation is recorded above; remote CI and review are not yet complete. No merge, release or deployment has been performed.
