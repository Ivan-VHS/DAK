# Reaper-native migration contract

**Status:** planning contract; Python cutover is not complete.  
**Target:** Reaper modules for portable inspection logic, Rust for the existing native desktop/hardware adapter boundary.

## What must move

The Python-backed inventory, INF/ZIP/UDRV parsing, normalized hardware-ID comparison, evidence assembly, OPL plan validation, command-line workflows, tests and Windows packaging must be migrated by behavior. Preserve the current read-only boundary: never install, load, remove, enable, disable or modify drivers; never execute package payloads.

## Target architecture

- Reaper owns portable workflow rules, canonical record schemas, parsing orchestration, matching policy, report envelopes and deterministic validation.
- The existing Rust crates own OS-specific Windows PnP collection, Authenticode metadata adapters and the Slint desktop shell.
- A versioned, bounded C ABI / JSON interchange connects Reaper to Rust. Input paths, archive entries, file counts, decompressed bytes, recursion, time and output sizes remain bounded.
- Native CLI and desktop packages call the same Reaper-owned contracts. There is no bundled Python interpreter.

## Required migration gates

1. Create golden fixtures from the current implementation for INF, ZIP, UDRV, hardware IDs, signatures, evidence records, malformed input and resource-limit cases.
2. Implement Reaper schemas and validation first; then move portable parsing/matching/reporting behaviors.
3. Keep Windows PnP and Authenticode in explicitly scoped Rust adapters; report unavailable platform data instead of fabricating it.
4. Run differential tests on every fixture; preserve deterministic ordering, hashes, error codes, exit codes and JSON envelopes.
5. Replace Python CLI/packaging entry points with the native CLI and Rust desktop bundle. Verify the produced ZIP contains no Python runtime or Python-created bootstrap.
6. Delete Python code only after the Rust/Reaper path passes all regression fixtures on supported platforms.

## Non-goals and safety

Reaper code does not gain kernel privilege. Rust adapters must remain read-only. Signature presence is not a malware verdict or driver-safety guarantee. Offline package inspection must remain possible without network access.

## Definition of done

A clean machine without Python can build, test, inspect fixtures, run the CLI and launch the desktop package. CI verifies the absence of Python runtime dependencies and asserts the existing read-only policy for every adapter.
