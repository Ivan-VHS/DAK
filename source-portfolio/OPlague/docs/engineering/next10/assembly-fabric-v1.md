# NEXT-10: OPlague assembly evidence inspection

## Known / Inferred / Unknown
- **Known:** OPlague is a Rust 2024 read-only inspection workbench. This branch adds a pure Rust, bounded inventory of assembly source statements, labels, directives, architecture hints and sensitive-instruction observations.
- **Inferred:** Static source inventory improves review and triage, but cannot establish instruction validity, object compatibility or runtime safety.
- **Unknown:** cargo fmt, tests, Clippy and full desktop build remain unverified until CI runs.

## Ten-stage rolling horizon
| # | Stage / outcome | Dependency and reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect Rust crate and read-only safety boundary | Starting repository state | Crate root, CI and policy inventory | Never add payload execution | High | Verified |
| 2 | Define assembly inspection scope and resource limits | Stage 1 | Explicit source/line/count bounds and non-execution contract | Heuristic classification can be ambiguous | High | Verified |
| 3 | Add pure Rust source inventory API | Stage 2 | Public report and typed error contract | Avoid pretending to be a full parser | Medium | In progress |
| 4 | Detect x86, x86-64, ARM32, AArch64 and RISC-V hints | Stage 3 | Representative positive fixtures | Shared mnemonics may cause false positives | Medium | In progress |
| 5 | Record duplicate labels and privileged-instruction observations | Stage 3 | Stable diagnostics and warning fixtures | Static warnings are not security certification | Medium | In progress |
| 6 | Run formatter and crate test suite | Stages 3–5 | cargo fmt --all -- --check and cargo test --workspace pass | Toolchain/dependency failures may block | Medium | Ready |
| 7 | Run Clippy and desktop build | Stage 6 | cargo clippy --workspace --all-targets -- -D warnings and workspace build pass | Existing warnings may surface | Medium | Ready |
| 8 | Add malformed-source and fuzz/property coverage | Stages 6–7 | Bounded random-input corpus with deterministic tests | Avoid unbounded test allocations | Medium | Predicted |
| 9 | Connect reports to OPL evidence workflow without executing payloads | Stages 6–8 | Versioned evidence record and caller tests | Preserve OPL/OPLAG distinction | Low | Predicted |
| 10 | Review PR and refresh inspection roadmap | Stages 6–9 | Green checks, reviewed diff and safety confirmation | Review may narrow architecture hints | Medium | Predicted |

## Current milestone
Implemented on branch feature/assembler-fabric-v1-20261209: pure Rust read-only assembly inspection, bounded inputs, architecture/dialect hints, duplicate-label and sensitive-instruction observations, tests and safety documentation. The Rust workspace has not yet been built or tested on this branch. Main remains unchanged.
