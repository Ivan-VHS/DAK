# Kaskad Native K3 Core — first implementation slice

**Status: experimental native backend; Python remains the behavioral reference.**

This directory contains an independently implemented C11 K3 integer core. It is designed to become a native execution surface for finite K3 operations without changing the existing K3 text format.

## Implemented surface

- Strict canonical K3 word parse and format.
- Signed arbitrary-precision integers in base 1000, stored as little-endian groups.
- Exact addition, subtraction, multiplication and comparison.
- Representation depth and trailing-zero divisibility depth.
- Euclidean residue modulo powers of 1000, congruence and distance-depth calculation.
- Euclidean division by 1000, low-group extraction and unit test modulo 1000.
- Normalization of signed int64 coefficient vectors.
- Fixed maximum of 4,096 groups (bounded public object, no heap allocation in the arithmetic core).

## Compatibility rules retained

- Radix is exactly 1000.
- Groups are canonical decimal integers from 0 through 999.
- K3 words use k as the positional separator.
- A terminal k represents one implicit least-significant zero group.
- Negative values use a leading minus sign; negative zero is rejected.
- Coefficients are low-significance first for native normalization, matching the reference contract.

The native module does not introduce a new external file format or ABI. Its public C API is additive and internal to Kaskad.

## Current parity boundary

This is **not full replacement of kaskad_k3.core yet**. The following are not covered by this first slice:

- K3-PAD and K3-RAW import modes.
- Versioned JSON v1 serialization/deserialization and duplicate-key rejection.
- Normalization of coefficient values wider than signed 64-bit.
- Python unbounded group-count behavior beyond the native 4,096-group cap.
- Higher-level terminal integral, research and proof modules.

The reference package remains installed and tested. Do not remove it or switch consumers solely because this native library compiles.

## Build and test

Standalone module:

~~~sh
cmake -S native/k3 -B build/native-k3 -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/native-k3 --parallel
ctest --test-dir build/native-k3 --output-on-failure
build/native-k3/kaskad-k3-native-bench
~~~

The fixture suite covers canonical and malformed words, positive/negative arithmetic, large values, normalization vectors, residues, congruence, signed Euclidean division, low groups, unit checks, output capacity and group-capacity failure behavior. The CI job also builds under AddressSanitizer and UndefinedBehaviorSanitizer.

The throughput executable measures parse, format, add and multiply on a fixed vector. Its output is a machine/compiler-specific baseline, not a cross-machine performance claim. Compare against the Python reference only on the same host, inputs and repetition settings.

## Safety model

- No file, network, process, database or OS calls.
- No dynamic allocation in the arithmetic kernel.
- All public operands are validated before use.
- Capacity and buffer failures return explicit status codes.
- Multiplication and addition fail closed on result overflow.
- The fixed-width coefficient adapter is explicit; it does not silently truncate wider values.

A native implementation is eligible to replace a reference operation only after differential vectors, fuzz/property tests, sanitizer runs, data-format parity and performance comparisons pass for that operation.
