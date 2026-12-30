# NEXT-10 — OPlague read-only inspection language integration

## Known / Inferred / Unknown

- **Known:** OPL v1 has a bounded lexer, recursive-descent parser, compiler/IR and read-only runtime for INF/UDRV/PE/driver/DLL/config inspection.
- **Known:** workspace roots reject absolute paths, parent traversal and symlinks; OPL has bounded file-count, per-file and total-inspection budgets.
- **Known:** OPlague must not install, load, unload, start or mutate drivers.
- **Inferred:** a reusable Reaper admission module can validate intended actions before the OPL runtime is called.
- **Unknown:** the external Reaper caller and OPL CLI are not wired to consume this contract yet.

## Ten stages

| # | Stage / dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect OPL grammar, runtime and read-only AGENTS contract | Supported statements and limits recorded | Runtime limits may change; keep tests tied to constants | High | Verified |
| 2 | Freeze the inspection action and artifact allowlists | Unsupported mutations have explicit denial codes | Avoid widening the language accidentally | High | Verified |
| 3 | Implement path, file-count and byte-budget preflight | Positive, traversal, absolute-path and limit cases | Path preflight is not a substitute for no-follow OS opens | Medium | In progress |
| 4 | Run policy fixtures with the Reaper runtime | All positive and negative tests pass | Host may not include Reaper runner | Medium | Ready |
| 5 | Invoke preflight from the OPL compile/run boundary | Rejected request causes zero file opens | Keep filesystem side effects inside OPL's bounded runtime | Medium | Predicted |
| 6 | Add versioned adapters for archive/package metadata | Parser fuzz and size budgets pass | Unsupported binary format remains inspect-only | Low | Predicted |
| 7 | Verify signatures and provenance through qualified read-only providers | Deterministic test fixtures and signature failure tests | Never infer trust from file extension | Low | Predicted |
| 8 | Add symlink/race and workspace-boundary adversarial tests | No-follow and TOCTOU tests pass | OS-specific behavior requires platform matrix | Medium | Predicted |
| 9 | Fuzz OPL lexer, parser and binary metadata decoders | Reproducible corpus and crash-free campaign | Fuzzer/toolchain availability | Medium | Predicted |
| 10 | Publish supported-format matrix and security review | Docs, tests and actual adapters agree | External driver execution remains prohibited | High | Predicted |

## Boundary

The preflight code does not read files and is not an authorization substitute for the runtime's OS-level no-follow/path checks. OPlague remains inspection-only; no driver or package installation/loading functionality is introduced.
