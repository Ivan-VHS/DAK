# Pytyliki C11 benchmark bridge + Swift reports

This Swift 6 package imports the repository's existing `src/benchmark_stats.c` implementation through a narrow C ABI bridge. Swift can analyze sample arrays using the canonical native implementation, then validate or decode bounded benchmark evidence for reporting.

No benchmark workload or hardware probe is started by this module. The 100,000-sample bound, finite/non-negative input rule, nearest-rank percentiles, sample deviation and MAD remain owned by the C11 implementation.

Run `swift test --package-path native-swift` from the repository root.