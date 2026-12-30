# VHS-IR v2 adoption — OPlague

**Role:** read-only platform/device/package inspection, Rust domain logic and source-attributed evidence.  
**Current status:** Rust and Python implementation surfaces exist; a complete VHS-IR adapter is not claimed.

## Canonical contract

All executable cross-language modules target **VHS-IR v2**. Reaper owns its semantic contract; the machine schema is [v2 IR schema](https://github.com/Ivan-VHS/Reaper/blob/main/language-fabric/v2/ir.schema.json), and the normative design is [VHS-IR v2 — Unified Executable IR](https://github.com/Ivan-VHS/Reaper/blob/main/docs/VHS_IR_V2_UNIFIED_EXECUTION.md). The shared opcode and repository/language registries are maintained in the Reaper repository under `language-fabric/v2/`.

A repository adapter must preserve the source language's observable behavior, source-byte spans, type identity, evaluation order, errors, ownership/lifetime, effects, ABI and resource limits. An adapter is not complete because a parser accepts a file or because a source-language name appears in a manifest.

## Required adapter lifecycle

1. Identify the exact language, version, dialect, compiler/toolchain and source digest.
2. Parse using the language's authoritative frontend and retain UTF-8 byte source maps.
3. Build a typed semantic model; preserve the source language's runtime profile.
4. Lower only supported constructs into registered VHS-IR v2 operations.
5. Run structural, CFG/dominance, type, effects, ownership, exception, concurrency and target-ABI verification.
6. Execute through a qualified VHS VM or backend and compare against the authoritative language runtime.
7. Publish conformance evidence and the exact implemented feature matrix.

Unverified constructs must fail closed or stay outside the executable module. They must not be silently replaced with a similar-looking operation.

## Existing implementation anchors

- `src/` and `crates/` — Rust crates and native inspection logic.
- `oplague/` and `oplag/` — inspection and declarative-language surfaces.
- `security/`, `tests/` and evidence schemas — policy and conformance boundaries.

## OPlague responsibilities

- Build a Rust frontend adapter that preserves ownership, moves, lifetimes, drop order, trait dispatch, panic strategy and unsafe boundaries.
- Map device/package inspection to typed, bounded operations with source-attributed evidence.
- Keep imported driver, DLL, firmware and package payloads inert. Inspection IR must never imply payload execution.
- Use read-only hardware/filesystem effects by default; any future mutation path requires a separate product and security contract.
- Represent hashes, signatures, compatibility candidates and measured facts as distinct typed results. A digest is not a signature verdict; a candidate match is not certification.

## Acceptance gates

Require Rust differential fixtures, malformed package/metadata boundaries, bounded decompression/parsing, evidence provenance tests, read-only capability tests and explicit rejection of unregistered or mutating operations. A source file being compiled to VHS-IR is not permission to load a driver or execute an imported binary.
