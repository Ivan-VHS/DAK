# Contributing to Potreby

## Workflow

1. Create a focused branch for one change.
2. Read `GAME_DESIGN.md` and `ARCHITECTURE.md` before changing combat rules.
3. Add regression coverage for state, collision, hit-stop and replay boundaries.
4. Keep Duck/host platform code outside the portable deterministic core.
5. Do not add assets without source, author and usage-rights records.

## Requirements

- C++20; keep compiler warnings clean.
- Keep authoritative combat code integer-only and independent of render timing.
- Version replay format changes; never silently reinterpret an existing `.rply` field.
- Validate moveset and asset manifests.
- Run CMake build and CTest before opening a pull request.
- Describe any change to balance, replay compatibility or resource policy.

## Pull request

Explain the problem, implementation, changed combat rules, verification commands, replay compatibility impact, and known limitations.
