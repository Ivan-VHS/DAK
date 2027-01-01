# OPlague — Design map v1

**Scope:** read-only desktop workbench, CLI/report surfaces, security documentation and brand collateral.  
**Primary journey:** Select a local device or package → Read source and format metadata → Inspect bounded contents and identifiers → Review exact candidate relationships → Preserve provenance and uncertainty → Export an evidence report.

## Information architecture

Overview → Device inventory → Package inspection → Identifier comparison → Evidence case → Reports → Preferences → Security/documentation.

## Primary user journey

1. Select a local device or package
2. Read source and format metadata
3. Inspect bounded contents and identifiers
4. Review exact candidate relationships
5. Preserve provenance and uncertainty
6. Export an evidence report

## Surface map

### Device inventory (inventory)

Show the discovered device and the source of each field

- device list and filters
- hardware IDs
- status and manufacturer metadata
- capture time and source

### Package inspection (package)

Inspect selected package contents under explicit safety bounds

- file picker and format
- bounded archive summary
- INF/UDRV metadata
- path and size-limit warnings

### Hardware-ID comparison (matching)

Show exact candidate relationships without asserting compatibility

- normalized identifiers
- exact match explanation
- candidate graph
- unmatched and ambiguous values

### Evidence case (case)

Preserve ordered source-attributed inspection records

- case timeline
- content fingerprints
- provenance fields
- tamper-evident chain status

### Reports and export (reports)

Deliver reproducible findings with limitations attached

- summary and findings
- source references
- unknown/unavailable fields
- versioned JSON export

### Preferences (settings)

Control local presentation and data retention

- theme and density
- retention controls
- platform capability note
- version and security boundaries

![OPlague design map](../assets/identity/design-map.svg)

## Component and state model

inspection-shell · device-row · source-chip · package-summary · limit-indicator · identifier-chip · candidate-link · evidence-timeline · provenance-panel · unknown-value · safety-banner · report-export.

State vocabulary: not-selected · inventory-loading · read-only-ready · inspection-running · inspection-complete · limit-reached · unsupported-format · malformed-input · candidate-match · ambiguous-match · unknown-data · exported.

Use explicit labels for “candidate”, “unknown”, “limit reached”, “unsupported” and “malformed”. A candidate match is a relationship for review, never a compatibility approval. Show parser limits and rejected content rather than hiding them.

## Layout and responsive behaviour

- **Desktop:** two-column workbench with the device list/context rail and a main inspection/evidence pane.
- **Tablet:** inventory and inspection become stacked, switchable panels.
- **Compact:** one-column read-only flow with a persistent safety context.
- Keep selected input, format and active inspection limits visible through the complete review.

## Interaction and evidence presentation

The user explicitly selects each local input. Show the format and bounds before inspection. Keep provenance and content fingerprints beside findings. Let users copy identifiers and hashes. Review the exported report scope before writing it. Never provide controls that imply driver modification or payload execution.

## Accessibility and motion

Use 4.5:1 normal text contrast, 3:1 large text/focus contrast, visible 2 px focus, 44 px targets where possible, keyboard traversal and reduced-motion support. Status combines text, shape/icon and colour. Red is not used for every warning.

## Design-system implementation map

| Layer | Contract | Adoption rule |
|---|---|---|
| Brand | shield/lens and exact wordmark | calm descriptor always accompanies the name |
| Tokens | dark/light teal and amber system | map roles into Tk/ttk and Slint theme values |
| Inventory | source-attributed device fields | unknown stays explicit |
| Package | bounded metadata inspection | expose limits and rejected entries |
| Matching | exact identifier candidates | never show a compatibility approval |
| Evidence | ordered provenance and fingerprints | keep source and hash available |
| Safety | read-only by construction | no mutation or payload execution affordance |

## Verification gates

Run python tools/validate_identity_map.py. Check both themes, a keyboard-only inspection, long hardware IDs, narrow layouts, text scaling and reduced motion. Confirm malformed or oversized inputs remain bounded and that no UI route introduces driver mutation or payload execution.