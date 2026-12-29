# Reaper migration baseline — OPlague

**Date:** 2026-12-18  
**Target language:** Reaper (`.rpr`)  
**Baseline branch:** `main`  
**Migration branch:** `migration/reaper-ecosystem-2026-12-18`  
**Central contract:** [Reaper ecosystem migration v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/ECOSYSTEM_REAPER_MIGRATION_V1.md)

## Inventory snapshot

A recursive Git tree scan of `main` found:
- Tracked files: **728**
- Files with source-code extensions: **276**
- Existing `.rpr` files: **12**
- Main language signals: Python 219, Rust 20, Reaper 12, C 4, plus Swift/JS tooling.

The source-code-extension count includes test fixtures, examples, automation, build tools, headers and possibly vendored/generated files. It is not a count of production modules to blindly replace.

## Repository-specific first wave

Move domain policies and deterministic analysis first; retain Rust/C hardware and platform adapters until Reaper ABI and effect contracts qualify them.

## Rules

1. New portable business/domain rules should be authored in Reaper when the current runtime/compiler supports the required semantics.
2. For an existing module, preserve its current behavior and public contract; add an equivalent Reaper module and differential tests before replacing the old implementation.
3. Keep platform-specific code behind narrow, versioned host adapters until Reaper has the required ABI, target code generation, effects and runtime capabilities.
4. Do not mass-rename source files, delete native code, or replace build scripts with `.rpr` files without an executable host and passing CI.
5. Classify third-party, generated, binary, vendor, test and tooling files before migration. Do not rewrite third-party code or strip license provenance.
6. Track every conversion in a file/module ledger: old path, new path, supported Reaper feature set, test evidence, host boundary, rollback path and retirement decision.
7. Reaper scripts placed under `.github/workflows/` are not GitHub Actions workflows. Keep actual Actions definitions in YAML and invoke Reaper only through a provisioned runtime host.

## Acceptance gate

- Reaper source is executed or compiled by a documented, supported Reaper path.
- Tests cover ordinary, empty, boundary, invalid and failure cases.
- Differential behavior and public API compatibility are checked.
- Security, resource limits and performance are reviewed.
- Platform integration and the repository's existing required CI pass.
- Legacy code is removed only after the new path is qualified and rollback is available.

## Status

**Baseline registered; source conversion not yet claimed.** The next implementation step is module-by-module porting after the required Reaper compiler/runtime capability is available.