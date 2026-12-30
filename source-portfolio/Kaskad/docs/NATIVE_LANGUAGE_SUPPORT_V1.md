# Kaskad — Embedded C / Assembly / Swift bridge v1

## Purpose

Kaskad remains mathematics-first. The optional C11/Assembly bridge checks only that a bounded ordered coefficient sequence contains values in D_B = {0,…,999}; zero entries and positional order are preserved. It does not compute theorem truth, rewrite K3 notation, replace proofs, or promote computational observations to theorems. Swift is a read-only consumer adapter for coefficient records. Reaper/Pytyliki remain the canonical executable tool owners.

## Build and verify

```sh
cmake -S native/embedded -B build/native-embedded
cmake --build build/native-embedded --parallel
ctest --test-dir build/native-embedded --output-on-failure
cmake -S native/embedded -B build/native-embedded-c -DREPO_ENABLE_X86_64_ASM=OFF
cmake --build build/native-embedded-c --parallel
ctest --test-dir build/native-embedded-c --output-on-failure
swift test --package-path native/embedded
```

The record validator accepts at most 4096 unsigned 16-bit coefficients and rejects values greater than 999. It returns only a validity result; it does not normalize, reorder, remove zero groups or calculate mathematical claims. CMake optionally uses an x86-64 Assembly scan; SwiftPM links the portable C fallback.

## Support boundary

This is an optional native record-boundary adapter, not a new mathematical engine or third general-purpose implementation language. Kaskad definitions, axioms, theorems, proofs, citations and epistemic statuses remain untouched and authoritative. Computation and finite validation do not replace proof.
