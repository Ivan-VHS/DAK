# Project quality and identity contract v1

Status: implemented in the C++20 core and covered by the native CTest target. Recognition is explicitly unmeasured unless a sourced study is supplied.

The contract has six independent axes:

- **Specialization:** seeded procedural generation, offline DSP/rendering, audio-buffer diagnostics and versioned genre-parameter contracts; explicit exclusions include real-time DAW hosting and driver modification.
- **Tactfulness:** producer/operator/developer audience, respectful or neutral tone, explicit urgency, consent and uncertainty requirements.
- **Formula technicality:** units, numeric precision, rounding mode, deterministic policy, finite absolute/relative error budgets and exact-integer restrictions.
- **Naming:** canonical VentuSample label and stable lowercase ASCII slug. Registry validation rejects duplicates; it does not establish trademark availability.
- **Marketing:** each factual claim includes evidence references to the implementation and its tests.
- **Recognition:** absent research is represented by an empty optional value. Measured recognition requires a source, positive sample count, collection window and rate in [0, 1].

The six Russian synonym sets are stored in the native concept catalogue. They are lexical labels, not proofs that every phrase is a strict semantic synonym.

## Verification and limits

The implementation is in src/project_quality.hpp and src/project_quality.cpp. CMake registers tests/test_project_quality.cpp as ventusample-project-quality-v1. The contract is descriptive and read-only: it does not claim real-time hosting, automatic genre recognition, external market success, or legal brand clearance.
