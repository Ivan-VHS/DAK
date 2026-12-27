# OPlague Workbench — Application Layers 2026

**Scope:** extend the device-inventory and driver-package inspection workbench. The default product remains read-only; a proposed lifecycle operation is never treated as an applied change.

## User-facing product layers

1. **Device Home.** Inventory coverage, scan freshness, platform support, recent inspections and clear warnings when a source is unavailable.
2. **Device Graph.** Searchable device tree, parent/child relationships, hardware IDs, manufacturer/model, status and evidence source. Allow saved filters and device groups.
3. **Package Lens.** Bounded INF/ZIP/package inspection, file manifest, signer/certificate metadata, hash report, version/architecture/OS targeting and parse warnings.
4. **Compatibility Desk.** Compare device identifiers to package declarations; show exact, partial, conflicting and unknown matches separately. Explain every match and preserve raw evidence.
5. **Change Planner.** Build a proposed sequence with prerequisites, conflicts, authorization requirements, restore point and expected verification. Planning is not execution.
6. **Risk and Drift Monitor.** Compare inventory snapshots, detect new/removed devices or package changes, group findings by severity and explain each issue.
7. **Recovery Receipt Viewer.** Display pre-change state, approved action, host response, post-change verification and recovery outcome. Missing evidence is failed/unknown, not success.
8. **Workspace and support.** Saved investigations, notes, comparison history, exportable evidence bundles, redacted diagnostics, accessibility and localization.

## Domain and persistence layers

Add versioned records for device snapshot, package inspection, signature evidence, compatibility result, change plan, approval, recovery point, operation receipt and drift event. Preserve raw inputs, normalized facts, source adapter, collection time, parser version and hashes.

Keep parsing, matching and plan review unprivileged. Any future apply broker must accept typed allow-listed operations only and require exact device identity, administrator authorization, explicit user confirmation, integrity checks, recovery strategy and post-operation verification. Never accept arbitrary shell strings or silently elevate.

## Main workflows

- Inventory → select device → inspect package → review compatibility evidence → save investigation.
- Snapshot A/B → normalize supported fields → explain drift → export report.
- Draft change plan → validate prerequisites → request approval → hand off to a separately verified broker → inspect result and recovery receipt.

## Release gates

Test malformed packages, path traversal, archive bombs, signature uncertainty, mismatched IDs, stale inventory, insufficient privileges, cancellation, partial application, failed verification and recovery. The interface disables unavailable operations and explains why. A signature observation is not a security guarantee; a match is not a compatibility certification.

**Definition of complete:** a user can investigate a device or package from intake to evidence-backed conclusion, compare changes over time and preserve an auditable report—without accidental system modification.