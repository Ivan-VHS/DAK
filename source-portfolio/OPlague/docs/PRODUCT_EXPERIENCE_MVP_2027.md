# Product Experience MVP 2027 — OPlague

OPlague is a hardware inventory, package intelligence, evidence and controlled lifecycle workbench. Its UX should help the operator understand evidence and review a proposed change without implying that every operation is already available or that the entire product is read-only.

## Appropriate MVP priorities

| Priority | Capability | OPlague application |
|---|---|---|
| P0 #19 / #22 | Responsive feedback and stable loading geometry | Inventory scans and package inspections should report a clear pending state without blocking the window; placeholders must never be presented as discovered device data. |
| P0 #57 / #64 | Local-first evidence and recovery | Preserve imported package metadata and evidence cases locally with atomic writes and explicit export status. Do not imply cloud sync. |
| P0 #28 | Undo | Apply only to reversible view/filter changes and draft change plans. A driver install/remove/enable/disable action requires a qualified broker-specific compensation, not a generic UI undo. |
| P1 #1–2 / #29 | Layout, visual depth and themes | Keep device topology, package evidence and change plans as separate information views. Maintain readable light/dark/high-contrast states. |
| P2 #31 | Command palette | Search registered inspection, navigation, export and plan-review actions only. Never execute arbitrary command text. |
| P2 #41 / #49 / #50 | AI preview, provenance and critique | An agent may summarize evidence, identify missing identifiers or draft a typed change plan. Every claim links to source evidence; every action is previewed and requires operator approval. |
| P2 #10 / #84 | First-run onboarding | Use a sample report or guided offline package example; label it as sample data and do not alter the host. |

## Privileged action boundary

A future lifecycle action may only be offered when all are true: a supported platform adapter exists, the device identity is exact, package integrity and signature policy pass, authorization is present, recovery is defined, and post-change verification is available. Otherwise the UI should offer evidence inspection or a draft plan, not a fake Run button.

## Acceptance checks

1. A scan-in-progress state is visually distinct from a successful empty inventory.
2. The UI never invents device counts, package signatures, compatibility, or completed changes.
3. Local evidence and change plans survive restart and can be exported.
4. Undo never claims to reverse a privileged host operation that was not compensated and verified.
5. AI-generated suggestions cite evidence and remain a draft until the operator accepts the preview.
