# OPL v1 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox syntax for tracking.

**Goal:** Add a real, versioned OPlague DSL with a lexer, parser, typed IR, bounded read-only runtime, CLI and testable workflows for INF/UDRV/PE/SYS/DLL/config artifacts.

**Architecture:** OPL owns its syntax, AST, semantic checks and typed IR. The first runtime is a narrow host adapter over existing OPlague inspectors. File resolution is workspace-confined and the runtime has no dynamic evaluation, system mutation or binary-loading capability.

**Tech Stack:** Python 3.10+, standard library only, existing OPlague inspectors, unittest, GitHub Actions.

**Spec:** docs/superpowers/specs/2026-12-02-opl-language-design.md

## Global Constraints

- Preserve Python 3.10+ compatibility and add no runtime dependency.
- Preserve existing OPlague entry points, schemas, inspectors and public APIs.
- No driver installation/removal, service control, device mutation, registry/firmware writes or hardware writes.
- No loading or executing inspected PE, SYS, DLL or EXE files.
- Imported files are untrusted; enforce source, file-count, path and byte limits.
- Read-only inspector results are evidence, not compatibility or safety certification.
- Run tests with deterministic synthetic fixtures; never depend on vendor driver payloads or live host identifiers.

## Review Focus

- Symlink replacement or nested symlink paths must not escape the workspace; test traversal and symlink rejection in Task 4.
- Extremely nested expressions and oversized source/token streams must fail with bounded diagnostics; test in Tasks 1–2.
- A field from one artifact kind must not be accepted for another kind; test in Task 3.
- Duplicate JSON keys, malformed UTF-8 and INI interpolation must not create ambiguous config evidence; test in Task 4.
- Authenticode unavailable or non-Valid status must fail closed when required, without turning signature status into a safety verdict; test in Task 4.

---

## File map

- Create oplague/lang/diagnostics.py: stable source spans and language diagnostics.
- Create oplague/lang/syntax.py: immutable source AST nodes.
- Create oplague/lang/lexer.py: bounded tokenization and string/comment handling.
- Create oplague/lang/parser.py: v1 grammar and expression parser.
- Create oplague/lang/ir.py: immutable typed instruction/expression IR.
- Create oplague/lang/compiler.py: alias/field/type validation and AST-to-IR lowering.
- Create oplague/lang/runtime.py: workspace confinement, bounded inspection adapters, expression evaluation and report assembly.
- Create oplague/lang/cli.py, __main__.py, __init__.py: check and run entry points.
- Create tests/test_opl_language.py: lexer, parser, compiler, runtime and CLI regression coverage.
- Create examples/driver-audit.opl: representative multi-artifact audit.
- Create docs/OPL_LANGUAGE_V1.md and docs/OPL_LANGUAGE_ROADMAP.md: language reference and evolution gates.
- Create .github/workflows/opl-language.yml: isolated language CI.
- Do not modify existing inspectors or public workbench modules unless integration tests reveal a concrete adapter gap.

## Interfaces

- lexer.tokenize(source: str) -> list[Token]
- parser.parse(source: str) -> Program
- compiler.compile_program(program: Program) -> ProgramIR
- runtime.execute(program: ProgramIR, source_path: Path) -> dict[str, object]
- runtime.run_file(source_path: str | Path) -> dict[str, object]
- cli.main(argv: list[str] | None = None) -> int
- oplague.lang.compile_source(source: str) -> ProgramIR

### Task 1: Language diagnostics, syntax model and lexer

**Files:**
- Create oplague/lang/diagnostics.py
- Create oplague/lang/syntax.py
- Create oplague/lang/lexer.py
- Test tests/test_opl_language.py

**Interfaces:**
- Produces SourceSpan, OplDiagnostic, Token, AST expression and statement dataclasses, and tokenize(source).
- Token kinds use stable uppercase names; every token retains line, column and character offset.

- [x] Add lexer tests for keywords, identifiers, JSON-compatible strings, integers, punctuation, comments and EOF.
- [x] Add failure tests for unterminated strings, invalid escapes, unexpected characters, source-size overflow and token-count overflow.
- [x] Implement diagnostics, AST nodes and lexer with source/token/expression bounds.
- [ ] Run focused tests and confirm they pass.

### Task 2: Parser and OPL v1 grammar

**Files:**
- Create oplague/lang/parser.py
- Test tests/test_opl_language.py

**Interfaces:**
- parse(source: str) -> Program
- Program contains optional workspace and policy declarations plus ordered inspect, require and report statements.
- Expression operators: or, and, comparisons (==, !=, <, <=, >, >=, in), unary not, parentheses and arrays.

- [x] Add parser tests for a complete source, omitted optional blocks, operator precedence and source spans.
- [x] Add failure tests for duplicate block keys, unknown declarations, unsupported language versions, malformed arrays and nesting overflow.
- [x] Implement recursive-descent declarations and precedence-based expression parsing.
- [ ] Run parser tests and confirm they pass.

### Task 3: Semantic analysis and typed IR

**Files:**
- Create oplague/lang/ir.py
- Create oplague/lang/compiler.py
- Test tests/test_opl_language.py

**Interfaces:**
- compile_program(program: Program) -> ProgramIR
- ProgramIR has immutable workspace, policy and typed instructions.
- IRExpression carries an explicit value type and a source span.
- Artifact field maps are closed per artifact kind.

- [x] Add tests for valid field access, unknown alias/field, duplicate alias, mixed-type comparisons, boolean require and typed in.
- [x] Implement alias resolution, field typing, policy validation and AST-to-IR lowering.
- [ ] Run compiler tests and confirm they pass.

### Task 4: Bounded read-only runtime and artifact adapters

**Files:**
- Create oplague/lang/runtime.py
- Test tests/test_opl_language.py

**Interfaces:**
- execute(program: ProgramIR, source_path: Path) -> dict[str, object]
- run_file(source_path: str | Path) -> dict[str, object]
- Adapter kinds: inf, udrv, pe, driver, dll, config.
- Supported config formats: JSON and INI. Report format: JSON.

- [x] Add end-to-end config tests and synthetic INF/PE/UDRV/PE-symbol adapter tests with deterministic fixtures.
- [x] Add typed scalar accessor tests for string, integer and boolean values in JSON/INI; reject absent keys and wrong types; confirm scalar values never appear in reports.
- [x] Add path traversal, absolute path, nested symlink, non-regular file, file-count, per-file byte and aggregate-byte tests.
- [x] Add duplicate JSON key, malformed encoding, non-Valid signature and unsupported-platform policy tests.
- [x] Add tests for failed require, allowed architecture and workspace-relative path reporting.
- [x] Implement workspace confinement, bounded adapters, explicit expression evaluation and deterministic report assembly.
- [ ] Run runtime tests and confirm they pass.

### Task 5: CLI, examples, documentation and CI

**Files:**
- Create oplague/lang/cli.py, oplague/lang/__init__.py, oplague/lang/__main__.py
- Create examples/driver-audit.opl
- Create docs/OPL_LANGUAGE_V1.md, docs/OPL_LANGUAGE_ROADMAP.md
- Create .github/workflows/opl-language.yml
- Extend tests/test_opl_language.py

**Interfaces:**
- python -m oplague.lang check path/to/program.opl
- python -m oplague.lang run path/to/program.opl
- python -m oplague.lang run path/to/program.opl --output report.json
- compile_source(source: str) -> ProgramIR

- [x] Add CLI tests for help, check, run, output file safety and exit codes.
- [x] Implement CLI and public module exports; keep python -m oplague unchanged.
- [x] Add complete example, language reference, staged roadmap and CI.
- [ ] Confirm the latest OPL language CI and full repository/Windows build are green.
- [x] Commit the v1 vertical slice to the feature branch and open draft PR #301.

## Verification

Run:

    python -m unittest discover -s tests -p 'test_opl_language.py' -v
    python -m unittest discover -s tests -v
    python -m compileall -q oplague/lang tests

The hosted CI workflow additionally checks python -m oplague.lang --help.

## Evolution schedule

The v1 implementation is the foundation, not a claim that every future language facility is complete. Follow-up milestones are defined in docs/OPL_LANGUAGE_ROADMAP.md; each milestone must preserve the same read-only and evidence contracts.
