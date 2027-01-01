# OPlague — Steward Integrity Observatory 2026

> **Status:** design/content proposal dated 2026-12-13. This document does not claim the proposed capabilities are already implemented or released.

![OPlague — Steward Integrity Observatory 2026](EVOLUTION_ATLAS_2026-12-13.svg)

## Purpose and decision

OPlague is a device inventory and driver-intelligence workbench. Its public README currently describes read-only inspection; this atlas preserves that as the shipped default. Driver lifecycle work remains a separately gated design track until platform-specific authorization, recovery behavior and independent review are proven.

**Design thesis:** Separate package facts, trust signals, compatibility candidates and authorized actions.

## Proposed capability package

### 1. Bounded Intake and Quarantine

Treat INF, ZIP, UDRV manifests, saved reports and device snapshots as untrusted input. Apply entry-count, expanded-size, nesting-depth, path-length, compression-ratio and parse-time budgets before deeper inspection.

**Acceptance direction:** Reject path traversal, duplicate normalized paths, unsupported encodings and resource-exhaustion attempts with stable reason codes.

### 2. Device Graph and Match Explanation

Normalize hardware IDs while preserving original strings and source. Model bus, parent/child relations, device state, OS build, architecture and driver candidate metadata. Rank candidates only from explicit matching rules.

**Acceptance direction:** Every candidate lists matching IDs, version/architecture constraints, missing facts and reasons for uncertainty.

### 3. Package Integrity and Trust Desk

Keep content hashes, manifest consistency, publisher identity, certificate chain, timestamp and signature validity as separate evidence dimensions. Capture source file and inspection-tool version.

**Acceptance direction:** A valid signature does not certify correctness or safety. A hash identifies bytes; it does not establish who published them.

### 4. Offline Provenance Export

Create a package inventory and component manifest for inspected files, including hash, path, size, parser version and source attribution. Preserve an append-only case receipt with verification metadata.

**Acceptance direction:** Case files are evidence records, not a malware verdict or proof of non-repudiation unless a separate signing key and policy exist.

### 5. Lifecycle Plan Boundary

Keep the release path read-only. A future apply-capable plan must be reviewable, admin-authorized, device-scoped, allow-listed, cancellable, recoverable and separately tested for each OS/device class.

**Acceptance direction:** No install, disable, remove, firmware flash or driver load follows from parsing, matching or signature verification alone.

## Versioned contracts to define

- `oplague.inspection.v1` records bounded input facts, parser budgets, tool version, source hash and findings.
- `device-match.v1` stores normalized/raw IDs, matching rule IDs, compatibility caveats and explanation.
- `package-evidence.v1` separates hash, manifest, signer, chain, timestamp and trust-policy outcomes.
- `driver-plan.v1` is inert data until a separately reviewed and authorized platform executor accepts it.
- `case-receipt.v1` records ordered inputs, checks, decisions and outputs; it does not imply digital non-repudiation by default.

## Verification and quality gates

1. Fuzz INF and archive parsers with bounded memory, CPU and time budgets.
2. Adversarial archive tests for path traversal, zip bombs, duplicate paths and symlink-like entries.
3. Authenticode fixtures for unsigned, expired, revoked, timestamped, malformed and valid-chain packages.
4. Hardware-ID normalization tests preserving original source evidence.
5. Golden case exports proving stable ordering and deterministic hashes.
6. Permission tests proving current inspection flows remain read-only.
7. Platform executor contract tests remain disabled until independent review and recovery validation.

## Non-negotiable boundaries

- Shipped behavior remains read-only unless a separate release explicitly proves more.
- No package payload execution, DLL loading or arbitrary shell command acceptance.
- Device compatibility, publisher trust and package integrity are distinct claims.

**Cross-repository ownership:** Duck owns kernel and privileged driver ABI policy. Pytyliki owns performance characterization. OPlague inspects devices and packages; it does not become a general system optimizer or kernel-control service.

## Visual and product surfaces

The companion SVG is an architectural map for documentation, release notes and review discussion. It is deliberately labeled as a proposal. Before publishing product screenshots or feature claims, replace conceptual elements with captures from a verified build. Keep diagrams accessible, version-controlled and consistent with source contracts.

Recommended follow-on visual set:
- component map showing ownership and data flow;
- state-machine view for the primary lifecycle;
- diagnostic/evidence example with realistic values;
- storyboard for the main desktop/CLI workflow;
- verification map showing which claims are actually covered.

## Delivery sequence

1. Align README and architecture language on the read-only shipped boundary.
2. Harden intake, evidence schemas and compatibility explanations.
3. Only then consider a separately reviewed, dry-run-first lifecycle executor.

## Release readiness checklist

- [ ] Each proposed feature has an owner and bounded acceptance criterion.
- [ ] Existing canonical contracts and project terminology are reused where possible.
- [ ] No unsupported capability is described as shipped, stable or production-ready.
- [ ] Negative tests cover missing, stale, malformed and ambiguous inputs.
- [ ] The diagram matches the implementation boundary and has accessible text.
- [ ] CI, independent review, rights/licensing and release evidence are checked before public release.
- [ ] The default branch remains unchanged until review and required checks pass.

## Change policy

This atlas is additive. It does not silently replace existing architecture, licenses, API contracts, release workflows or safety policy. If an existing normative document conflicts with a proposal here, resolve the conflict explicitly and update the canonical source first.

---
*Prepared for the OPlague repository by the Ivan-VHS ecosystem content pass.*
