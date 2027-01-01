# Executable preservation and SASV kernels v1

**State:** C11 headers, implementation and CTest cases are committed to the integration branch. CI is the authoritative build result.

## Implemented

- `src/preservation_manifest.h/.c` — bounded asset record, SHA-256 computation through the existing hash primitive, byte-size validation, fixity verification and deterministic caller-buffer JSON serialization.
- `src/sasv_evaluator.h/.c` — bounded research-sample evaluator with required-assay accounting, duplicate detection, quality/calibration gates, clock skew and uncertainty checks, protocol range comparison and PASS/FAIL/INDETERMINATE results.
- Result flags explicitly state research-sample-only scope and false clinical, human-subject and cryogenic-equipment authorization.

## Build and test

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build -R "preservation-manifest-v1-tests|sasv-research-sample-tests" --output-on-failure
```

## Boundaries

These are memory-buffer and numeric kernels. They do not open instruments, read raw sensor hardware, control cryogenic systems, make clinical decisions, write archives or authenticate the identity of a source. A host service must supply measurements, explicit acceptance limits and provenance. The hash proves byte equality against a reference digest, not source authenticity.
