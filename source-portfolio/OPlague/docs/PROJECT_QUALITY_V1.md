# Project quality and identity contract v1

Status: implemented Python data contract and desktop read-only profile view; measured market recognition remains unmeasured.

The project profile is exposed by the OPlague desktop toolbar and validated by tools/project_quality.py. Its six axes remain separate:

- **Specialization:** declared supported scope and explicit exclusions. The profile describes read-only inventory and offline package inspection; it excludes installation, removal, device mutation and execution of package payloads.
- **Tactfulness:** target audience, respectful tone, urgency, explicit uncertainty and consent requirements for consequential actions.
- **Formula technicality:** stable formula identifier, unit, numeric precision, rounding mode, finite absolute/relative tolerances and deterministic behavior. The float-backed comparator enforces exact binary32 representability, rejects decimal128 comparisons (which require a decimal-native comparator), and limits exact integers to the safe binary64 integer range with zero tolerance.
- **Naming:** canonical display name plus lowercase ASCII kebab-case slug. Internal slug uniqueness does not establish trademark availability.
- **Marketing:** each factual claim carries one or more evidence references. The profile avoids absolute compatibility or safety certification claims.
- **Recognition:** null means not measured. A measured value requires a source identifier, positive sample count, collection window and rate in [0, 1].

The aliases in AXIS_ALIASES are discovery labels, not proof that all terms are exact semantic equivalents.

## Verification

The module is covered by tests/test_project_quality.py. The profile is read-only metadata; it does not install drivers, change devices, send telemetry or collect market-recognition data. Evidence references must be audited against the same repository revision before using the profile as an external claim.
