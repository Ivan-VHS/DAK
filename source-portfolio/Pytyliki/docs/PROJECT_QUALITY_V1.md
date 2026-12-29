# Project quality profile v1

The Pytyliki C11 core exports a typed project-quality profile. It treats the six axes independently and stores twenty Russian aliases per axis.

- **Specialization:** included scope IDs and explicit exclusion IDs are non-empty, unique and disjoint.
- **Tactfulness:** audience, respectful/neutral tone, urgency, consent and uncertainty are explicit; consequential actions require consent.
- **Formula technicality:** each formula contract records unit, numeric precision, rounding, finite absolute/relative tolerances and deterministic policy. Exact-integer comparison requires zero tolerance and values within the safe binary64 integer range. The double-based comparator rejects binary32 outputs that are not exactly representable and refuses decimal128 comparison until a decimal-native comparator is supplied.
- **Naming:** canonical display label and lowercase ASCII kebab slug are separate. Registry validation rejects duplicate slugs but does not certify legal trademark availability.
- **Marketing:** every factual claim carries its own ID, statement and non-empty evidence-reference list.
- **Recognition:** unmeasured recognition is a dedicated state. A measured value requires a source, positive sample count, period and rate in [0, 1].

The public header is src/project_quality.h; the implementation is src/project_quality.c. The native CTest target is native-project-quality-v1-tests. This is an application-level profile contract; it does not grant hardware privileges or install drivers.
