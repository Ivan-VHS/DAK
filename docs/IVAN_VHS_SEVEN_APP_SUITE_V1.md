# Ivan-VHS Seven-App Suite v1

**Owner:** DAK OS application portfolio  
**Native host:** Mora / Qt Widgets  
**Visual language:** Ivan-VHS Infernal Modernism  
**Status:** native vertical slices; execution maturity is shown per application

## Shared product rules

- Black graphite surfaces, white content and DAK signal yellow are inherited from the existing Mora design system. Glass and translucency are restricted to chrome and hero surfaces; tables, forms and primary content stay opaque and readable.
- Application UI is native Qt Widgets. Do not add an HTML, CSS, JavaScript or WebView runtime to these desktop panels.
- Reuse existing C11 contracts and file formats. State writes use QSaveFile; imported data is bounded and validated before it is stored.
- DAK OS owns system integration and application discovery. Reaper owns cross-application semantics. VentuSample owns all audio and DSP. No audio engine is introduced into DAK.
- A visible application card is not proof that a capability is implemented. Unavailable execution remains disabled and clearly labelled.

## Seven application surfaces

| App | Repository / owner | Delivered surface | Explicit boundary |
|---|---|---|---|
| Cockos | VentuSample | Cockos Project Desk: read-only RPP project inspector integrated into the existing Workstation | No second DAW, no audio/DSP outside VentuSample, no project writer |
| Kavun | DAK | Native local photo library with bounded metadata, search, file verification and explicit open | Original files stay local; provider-backed visual search remains gated by the existing privacy contract |
| Ka-bon | DAK | Native income/expense ledger using integer minor units and the existing approval money C11 core | No floating-point accounting; currencies are never combined |
| Gloverty | DAK | Native rule editor with bounded triggers/actions and dry-run preview | The executor and scheduler are not connected; no shell commands are accepted |
| Po | DAK | Searchable allowlisted command index plus permission-aware external links | No command-string evaluation; private-session metadata does not claim to enforce browser privacy |
| Illidia | DAK | Existing native game catalogue with search and maturity labels | Launch remains disabled until a verified package and host-launch adapter exist |
| Unify | DAK | Native import/export of the existing unify.transfer.v1 manual JSON package | No device pairing, background sync, automatic navigation or implicit permission grant |

## Data and safety contracts

### Kavun

Local photo entries contain only a canonical file path, display name, byte count and modified timestamp. The viewer never uploads an original photo. Similar-image search continues to use the existing dak_kavun_search_build_plan consent boundary; the native gallery does not pretend that a provider is connected.

### Ka-bon

Amounts are parsed into signed integer minor units. The existing dak_approval_money_validate and dak_approval_money_add C ABI validates currency and prevents overflow. Totals are computed separately by ISO currency code.

### Gloverty

Only the following local metadata is admitted: app-opened, workspace-entered, file-imported, manual-review triggers and notification-preview, workspace-shortcut, checkpoint-preview actions. Saving or previewing a rule does not execute it.

### Po

The native index contains application destinations, not arbitrary shell strings. External URLs must be valid HTTP(S) addresses without embedded credentials. ask requires a confirmation; deny is blocked. A private label is only a request hint because the operating-system default browser cannot be forced into private mode by this panel.

### Illidia

The existing dak.game-catalog.v1 parser remains the source of truth. Search is presentation-only. The current catalog maturity policy continues to reject launchable entries until the package and host-launch contract is verified.

### Unify

The existing unify.transfer.v1 schema is reused. Imports are limited to 20 MiB, 1,000 tabs, 100 clips and the existing bounded clip payload. HTTP(S) URLs are records only: importing never opens them. Export remains a user-selected file operation.

## Verification targets

- native-desktop-catalog checks the native application routes and keeps Cockos explicitly unported in DAK.
- native-money-integer-core runs the existing C11 money contract tests from the native desktop build.
- native-game-catalog-contract keeps Illidia maturity and trusted-source validation.
- native-desktop-smoke checks that the DAK native shell can construct.
- ventusample-cockos-project-inspector validates the read-only Cockos project parser.

CI and local build results must be reported from an actual run. This document does not mark unexecuted tests as passed.
