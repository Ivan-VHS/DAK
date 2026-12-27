# OPlague Ecosystem Visual Synthesis v2

**Status:** design contract + native workbench implementation slice.  
**Scope reviewed:** all 10 currently accessible Ivan-VHS repositories, their current default-branch design documentation/assets, and visible active visual-design pull requests on 19 December 2026. This is a synthesis of the discoverable visual corpus, not a claim that every historical commit or every archived branch has been exhaustively replayed.

## Design thesis

OPlague becomes a precise **Hardware Evidence Workbench**: a technical instrument with a calm Alabaster workspace, a strong Imperial Blue frame, an explicit inspection route, and a contextual evidence/capability inspector. The interface combines the most useful graphic ideas discovered across the portfolio without flattening every product into one skin.

The canonical OPlague palette remains exactly five colors. No KUNGEN violet, Mora gold, Kaskad jade, Reaper burgundy, Pytyliki blue/red, or Ynifed raspberry is imported. Geometry, composition and information grammar are adapted; brand ownership stays local.

## Cross-repository synthesis

| Source system | What it contributes | OPlague adaptation | Not transferred |
|---|---|---|---|
| **DAK / Mora 2027** — [PR #690](https://github.com/Ivan-VHS/DAK/pull/690), [native orbit graphic #688](https://github.com/Ivan-VHS/DAK/pull/688) | Orbital survey rings, a single focal point, stable desktop chrome, layered depth, original vector geometry | Measured orbital/range motifs, a distinct title/context band, crisp opaque fallback surfaces | Mora's own black/gold tokens, wallpapers or desktop identity |
| **Kaskad — Jade / Technical Atlas** — [visual atlas #367](https://github.com/Ivan-VHS/Kaskad/pull/367), [native lattice graphic #402](https://github.com/Ivan-VHS/Kaskad/pull/402) | Typed nodes and edges, indexed reading plates, explicit claim/proof/evidence distinctions | Hardware/source relationship lattice, readable provenance links, uncertainty vocabulary | Jade/Obsidian palette; any implication that a colored node proves truth |
| **KUNGEN PRISM FIELD v3** — [Brandbook #58](https://github.com/Ivan-VHS/Kungen/pull/58) | Axis, 45° vector, point field, open horizon, measured arc, prism facets, seven-field editorial hierarchy | Axis/point-route geometry and Focus → Context → Passport → Route → Method → Check → Continuation | KUNGEN marks, karate diagrams, school language and all KUNGEN brand colors |
| **MEMENTO / RIFT Capsule** — [identity atlas #97](https://github.com/Ivan-VHS/MEMENTO/pull/97) | Record capsules, event chronology, revision threads and clear lifecycle labels | Compact event/revision capsules for evidence history when real records are connected | Sticker/task color semantics and any fabricated timeline events |
| **Reaper Studio / Warm Atelier** — [visual system](https://github.com/Ivan-VHS/Reaper/blob/main/docs/WARM_ATELIER_VISUAL_SYSTEM_V1.md), [Studio visual contract](https://github.com/Ivan-VHS/Reaper/blob/main/docs/REAPER_STUDIO_VISUAL_SYSTEM_V1.md) | Constructive grid, task-first workbench, stable tool panes, clear status/empty/error states, bounded motion | Dense but calm engineering hierarchy, persistent context, visible capability boundaries | Reaper editor identity, warm burgundy action palette or IDE-specific features |
| **SAM / Gatehouse** — [visual identity proposal](https://github.com/Ivan-VHS/SAM/blob/main/docs/VISUAL_IDENTITY_RENEWAL.md) | Gate states, queue lanes, dependency checkpoints and decision receipts | Staged verification checkpoints and a clear boundary between evidence and authorization | Merge-queue controls and any assertion of a completed policy decision |
| **VentuSample** — [Mora integration](https://github.com/Ivan-VHS/VentuSample/blob/main/docs/MORA_DESIGN_SYSTEM.md) | Instrument-like measurement groups, aligned parameter panels, legible numeric readouts | Tabular, unit-aware metric cards; measurements stay sourced from the native host | Waveform colors, audio meters or DSP signals |
| **Pytyliki** — [Dak Desktop design system](https://github.com/Ivan-VHS/Pytyliki/blob/main/docs/DAK_DESKTOP_DESIGN_SYSTEM.md) | 44 px control targets, high-DPI discipline, explicit focus and robust opaque native controls | Predictable 44 px actions, focus visibility and native scaling | Pytyliki's white-blue-red palette |
| **Ynifed — Decision Mesh** — [identity proposal](https://github.com/Ivan-VHS/Ynifed/blob/main/docs/VISUAL_IDENTITY_RENEWAL.md) | Provenance threads, linked alternatives, decision relationships and immutable record thinking | Source-to-record connections and traceable evidence continuation | Raspberry identity accent and decision lifecycle assumptions |
| **OPlague** — [current design branch](https://github.com/Ivan-VHS/OPlague/tree/design/oplague-imperial-blue-palette) | Five-color palette, hardware inventory, package metadata, local-first evidence | The canonical product identity, real host properties and read-only inspection semantics | Synthetic telemetry, fake device counts, unsupported privileged actions |

## OPlague color and type invariants

| Token | Value | Role |
|---|---|---|
| Imperial Blue | `#0A2463` | App frame, navigation, headings and primary action |
| Strawberry Red | `#FB3640` | Small attention marker / destructive outline only |
| Charcoal | `#605F5E` | Body text, supporting information and boundaries |
| Cerulean | `#247BA0` | Focus, route lines and non-text structural accents |
| Alabaster Grey | `#E2E2E2` | Work surface, panels and text on Imperial Blue |

Normal text pair checks: Imperial Blue on Alabaster Grey 11.22:1; Charcoal on Alabaster Grey 4.92:1. Cerulean (3.67:1) and Strawberry Red (2.84:1) are non-text accents only. Do not add portfolio colors to brand chrome.

Typography roles: Inter / system sans for controls, IBM Plex Sans for technical hierarchy, JetBrains Mono or IBM Plex Mono for identifiers, hashes, paths and tabular measurements. Display faces remain limited to short headings. Imported data and diagnostic strings use legible text and never shrink-to-fit.

## Composition and component architecture

- 4 px base spacing; 8 px primary rhythm; 12/16/24/32/48 px grouping steps.
- 12-column desktop grid, 44 px minimum for primary interaction targets, 6–8 px control radius and 12–16 px panel grouping radius.
- Three visual zones: persistent activity/navigation, dominant inspection workspace, contextual safety/provenance inspector.
- One focal task per view; one primary action per context; no nesting of decorative card into decorative card.
- Layered material is restricted to shell chrome. Evidence tables, device identifiers, logs and file contents remain opaque, crisp and scrollable.
- Motion guidance: 80–140 ms direct acknowledgement, 160–240 ms pane transition, 260–380 ms context transition. Reduced motion removes nonessential spatial transitions; Eco mode suppresses ambient effects. The design spec does not claim those animations are implemented in the current Slint host.
- SVG is self-contained and source-controlled. Native graphics are drawn from vector geometry; no remote images, font downloads or image backgrounds are required.

## Evidence model

The dashboard's seven-step route is a **static information map**, not a progress bar. Its labels are:

1. Scope
2. Origin
3. Parse
4. Normalize
5. Compare
6. Verify
7. Report

The evidence vocabulary strip is a legend only, explicitly labelled as such: Verified Source, Parsed Metadata, Candidate Match and Incomplete. It does not mark the current device as verified. Real records, if loaded, must carry their own status, source, timestamp/revision and evidence link.

## Implementation boundary

- Rust/Slint binds the actual inventory, PCI/USB counts, device list, warnings and host status exposed by `apps/desktop/src/main.rs`.
- Export invokes the existing local snapshot callback. Navigation dispatches only existing host callbacks.
- The native UI shown here currently exposes non-mutating inventory and inspection. The wider product is not globally defined as read-only: other surfaces may create local records and typed change plans. This Slint build does not claim to execute driver/device changes; no qualified privileged host broker is connected here.
- Unknown, candidate, partial, unsupported and verified remain distinct labels. Color is never the only status signal.
- SHA-256 is byte-integrity evidence, not proof of publisher identity. Signature metadata is shown only when supplied by the host inspection path.

## Audit notes

The reviewed corpus included DAK, Kaskad, Kungen, MEMENTO, OPlague, Pytyliki, Reaper, SAM, VentuSample and Ynifed. Current design sources and visible active visual PRs were reviewed. Some sibling-repository identities remain proposals or review branches, so this document adopts only their reusable geometry and interaction principles, not unverified implementation claims.

