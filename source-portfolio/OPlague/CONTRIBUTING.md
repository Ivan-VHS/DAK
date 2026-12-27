# Contributing to OPlague

OPlague is a Windows device/driver evidence and management workbench with a separate, reversible gaming power-plan workflow. Contributions must preserve bounded inspection, clear evidence provenance and explicit transaction authorization/recovery.

## Source of truth

- Product scope and supported commands: root README.md.
- Python formatting/lint configuration: root pyproject.toml (it does not define runtime dependencies).
- Rust ABI crate: crates/pytyliki-diagnostics-abi/Cargo.toml.
- Data formats and capability boundaries: schemas/, project-contract.json and docs/.
- Architecture decisions: docs/adr/; mathematical matching/metrics: math/.

Use engineering governance v1 for the full map and test requirements. Update the source manifest/contract first and keep docs and CI aligned.

## Architecture decisions and mathematical traceability

Record changes to the non-mutating inspection boundary, device/driver transaction policy, parser boundaries, platform ownership, launchers or federation in an ADR. Use @math-ref MATH-OPLAGUE-<DOMAIN>-<NNN> only for non-trivial exact-matching or metric logic. References must preserve input semantics, normalization, resource limits, edge cases, implementation source and tests. Candidate edges never certify compatibility.

## Before opening a pull request

1. Use synthetic or sanitized fixtures; remove serial numbers, private paths and personal identifiers.
2. Keep INF/ZIP/UDRV parsing metadata-only and bounded. Never extract or execute driver payloads as part of inspection.
3. Route all device/Driver Store writes through oplague/device_management.py and its dedicated UI. Require exact targets, fresh plans, typed confirmation, already elevated sessions, native request validation, backup where relevant, post-state verification and audit.
4. Never use wildcard targets, /force, weakened signature enforcement, automatic elevation, arbitrary registry/service writes, firmware changes, raw device IOCTLs or device removal.
5. Treat exact hardware-ID matches as candidates, not compatibility or safety verdicts.
6. Keep gaming-session system changes explicit, snapshot-backed and guarded on restore.
7. Update the English, Ukrainian, Russian and Simplified Chinese documentation when public behavior changes.

## Local verification

~~~sh
python -m compileall -q oplague_app.py oplage_app.py oplague tests
python tools/validate_visual_canon.py ui_theme.py
python -m unittest discover -s tests -v
python -m oplague --verify
git diff --check
~~~

For UDRV changes, also run the relevant inspector tests and validate against the versioned schema. For changes to the native request guard, compile with the C11 compiler used by the target build.

## Pull request expectations

Describe the input format, bounds, evidence source, safety implications, platform limitations and test cases. Label desktop screenshots and authored architecture illustrations accurately. Keep docs aligned with FEATURES.md and DOCUMENTATION_CONTROL.md.

## Security

To wrap an existing JSON result in the common report metadata contract, run python tools/report_envelope.py --tool oplague --version VERSION < result.json. Keep the tool-specific payload unchanged. The optional input-file flag records a SHA-256 digest without disclosing the local path. Tests live in tests/test_report_envelope.py.

## Independent approval

All non-trivial changes follow the PNO independent approval protocol. Automated CI success is not independent approval. Reviews count only when they attest the exact current head SHA, declare conflicts and identify concrete evidence. OPlague changes affecting driver manifests, device inspection, native FFI, security boundaries or integration contracts use the high-assurance path. A simulated result is not evidence of physical-device behavior.

## Approval, budget and language policy

Update public documentation in the same change as code, CLI, schema, configuration or build behavior. Follow the compression and integrity standard; verify every retained contract against its source and preserve all limits, warnings and recovery behavior.
