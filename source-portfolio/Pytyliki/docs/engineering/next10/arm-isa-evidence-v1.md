# NEXT-10 — ARM ISA evidence

**Task:** extend the existing read-only processor inventory to report ARM SIMD and crypto/vector capabilities without changing execution state.

## Known / Inferred / Unknown

- **Known:** `pl_processor_scan` identifies ARM/ARM64 architecture but populates only x86 CPUID/XCR0 flags. The topology evidence writer has a versioned v2 schema and records hardware presence separately from OS usability.
- **Known:** Linux exposes process-usable ARM features through `getauxval(AT_HWCAP)`; missing HWCAP bits must not be interpreted as proof that the silicon physically lacks an optional feature.
- **Inferred:** exposing NEON/ASIMD, ARM AES and SVE evidence will let future dispatchers select a compatible kernel without executing unsupported instructions.
- **Unknown:** availability of cross-compiled ARM64 and Windows ARM64 CI runners for this branch; actual SVE presence on the target deployment systems.

## Rolling stages

| # | Deliverable | Dependency / reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect processor scanner, topology writer, schema and tests | Required before editing public evidence | Existing ownership, flags and test paths recorded | None | High | Verified |
| 2 | Add bounded Linux ARM HWCAP discovery | Uses current scanner; avoids privileged instructions | Successful compile; flags sourced only from `AT_HWCAP` | Headers vary by libc/toolchain; guard optional macros | High | Ready |
| 3 | Preserve hardware-known vs OS-usable distinction | Required to avoid claiming hidden hardware is absent | Positive HWCAP sets both; absent optional bits remain hardware-unknown | Incorrect evidence semantics | High | Predicted |
| 4 | Extend topology feature masks and JSON output | Makes discoveries available to clients | JSON emits NEON, ARM AES and SVE with explicit evidence | Schema compatibility | High | Predicted |
| 5 | Extend v2 JSON schema | Schema is closed at feature-object level | New evidence labels validate; existing x86 fixture unchanged | Consumer validators | High | Predicted |
| 6 | Add positive, negative and unknown-state tests | Guards regressions and evidence semantics | Native topology test covers all three ARM cases | Host is likely x86; fixture tests remain deterministic | High | Predicted |
| 7 | Compile changed C11 targets and run focused tests | Verifies code and regression behavior | Compiler and CTest output | Full checkout/build not locally available; use CI if needed | Medium | Predicted |
| 8 | Verify ARM target compilation | Runtime discovery is target-specific | AArch64 cross-build or CI evidence | Runner/toolchain might be unavailable | Medium | Predicted |
| 9 | Update feature and processor documentation | Prevents unsupported execution claims | Docs state detection source and unknown-value rules | None | High | Predicted |
| 10 | Review complete diff and PR checks | Release gate for native source changes | No unrelated files; required CI green or explicit blocker | CI/hardware runner may be unavailable | High | Predicted |

## Safety and compatibility constraints

- Keep discovery read-only. Do not add MSR, MMIO, DMA, firmware, voltage, clock, power-limit, interrupt or kernel-write paths.
- Do not execute AVX/NEON/SVE instructions from detection code.
- Report optional hardware as unknown when the OS does not expose enough evidence; never convert unknown to false.
- Preserve the existing C11 standard, public API ordering, x86 feature semantics, topology JSON envelope and all current read-only guarantees.
