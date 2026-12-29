# OPlague — Competitive Readiness and Release Qualification

**Baseline:** 2026-12-15. This plan strengthens the documented read-only inspection product. It does not authorize driver installation or claim malware detection.

## Product promise

OPlague Workbench should help a user inventory devices, inspect untrusted driver-package material, compare hardware identifiers and review traceable evidence before making a separate human decision. Inventory, metadata inspection, signature metadata and compatibility candidates are different evidence types; none alone certifies that a driver is safe or compatible.

## Current documented scope

The repository describes Windows Plug-and-Play inventory, bounded INF/ZIP/UDRV inspection, normalized hardware-ID candidates, selected Authenticode metadata, local JSON evidence records and bounded OPL inspection plans. The Python Workbench and Rust/Slint desktop are separate surfaces and must not be assumed to have full parity.

## P0 — Harden untrusted-input inspection

- Treat every imported archive, INF, manifest, path and saved report as hostile input.
- Enforce limits for compressed and expanded size, entry count, path depth, total strings, parser work and recursion.
- Reject path traversal, absolute paths, duplicate/conflicting entries, malformed encodings and unsupported schema versions.
- Never execute payloads, load inspected DLLs or invoke package-provided commands.
- Preserve source path, archive entry, parser version, hash and warning for each extracted fact.
- Distinguish cryptographic signature validity, signer identity, timestamp metadata and policy trust. A valid signature is not a safety verdict.

**Acceptance:** fuzz and adversarial fixtures cover malformed headers, zip bombs, traversal, duplicate entries, oversized metadata and interrupted parsing; all operations remain read-only.

## P0 — Make conclusions explainable

- Display exact device identifiers and their source.
- Label hardware matches as exact, candidate or unknown; do not present a candidate as a compatibility verdict.
- Explain missing metadata and conflicting identifiers.
- Show parser warnings, signature limitations, input hashes and resource-limit outcomes in the export.
- Keep Evidence Case hash chaining distinct from digital signatures and non-repudiation.

**Acceptance:** the same input produces a deterministic evidence record; every conclusion links to the exact input fact and transformation that generated it.

## P1 — Close the operator workflow

Qualify: select host or package → inspect → review identifiers/signature facts → examine candidate matches → export evidence → compare a saved case. Add clear empty, unsupported-host, malformed-input, permission and partial-result states. Document feature differences between Python and Rust/Slint surfaces.

## P1 — Keep privileged lifecycle work separate

Any future operation that changes a device or driver must be a separate approved capability. It requires a narrow typed broker, explicit user authorization, administrator boundary, exact target revalidation, signed/hashed input policy, rollback/recovery plan, post-change verification and audit receipt. Do not expose an enabled action until those tests exist.

## Release gate

- [ ] Parsing is bounded and read-only.
- [ ] Adversarial input suite passes.
- [ ] Signature, identity and compatibility claims are separately labelled.
- [ ] Evidence is source-attributed and reproducible.
- [ ] Desktop surfaces disclose their parity boundaries.
- [ ] Clean install, upgrade and export verification pass.
- [ ] No release copy claims malware detection or driver safety certification.

## Metrics

Track malicious/malformed fixture rejection, parser-limit enforcement, evidence completeness, determinism, false-positive candidate review findings, first-run completion and clean-install success. Do not treat package count or number of inspected metadata fields as a quality score.
