# NEXT-10 — FIR ring-index optimization

**Task:** remove repeated integer remainder operations from the offline FIR inner loop while preserving its circular-buffer ordering and numerical output.

## Known / Inferred / Unknown

- **Known:** the C11 FIR kernel stores samples in a bounded caller-owned circular state buffer and limits taps to 4096.
- **Known:** every tap currently computes a wrapped index with `%`, and every sample computes the next cursor with `%`.
- **Inferred:** decrement-and-branch wraparound removes integer division from the inner multiply-accumulate loop without changing the sample order.
- **Unknown:** target-specific speedup; a benchmark on target hardware is needed before claiming a numeric improvement.

## Rolling stages

| # | Deliverable | Dependency / reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect FIR implementation, ABI and focused test | Preserve offline DSP contract | Header, callsites and CTest target inspected | None | High | Verified |
| 2 | Replace modulo tap indexing with a decrementing cursor | Keeps MAC order and wrap sequence | Source review proves same index sequence | Off-by-one at cursor zero | High | Ready |
| 3 | Replace modulo cursor advance with bounded branch wrap | Avoids modulo at each sample | Cursor remains in [0,taps) | Single-tap edge case | High | Predicted |
| 4 | Add reference-kernel parity test | Numerical behavior must not change | Exact output/state equality against modulo reference | Floating-point operation order must remain identical | High | Predicted |
| 5 | Exercise non-power-of-two tap counts | Prevents accidental mask/power-of-two assumptions | Taps=5 reference fixture | None | High | Predicted |
| 6 | Exercise cursor wrap across multiple blocks | Tests persistent filter state | Consecutive blocks match reference | State lifetime mistakes | High | Predicted |
| 7 | Compile the C11 target with warnings | Catch portability regressions | Build log | Full checkout unavailable locally; CI fallback | Medium | Predicted |
| 8 | Run focused test and sanitizers | Verify bounds and state handling | DSP test and ASan/UBSan | Toolchain support varies | Medium | Predicted |
| 9 | Preserve documentation and product boundary | No new hardware/real-time claim | No change to offline rendering semantics | None | High | Predicted |
| 10 | Review full diff and PR checks | Final gate | CI evidence and focused diff | Target-specific speedup remains unmeasured | High | Predicted |

## Constraints

- Keep the C11 ABI, filter coefficient order, double-precision accumulation, float output conversion and state mutation sequence.
- Do not add SIMD intrinsics, platform-specific instructions or heap allocation.
- This is an offline DSP kernel optimization, not a live audio engine or real-time/WCET claim.
