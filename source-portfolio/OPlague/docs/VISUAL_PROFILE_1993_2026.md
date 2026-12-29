# OPlague visual profile — 1993–2026

**Scope:** Native Slint desktop workbench, read-only device inventory, bounded driver package inspection, compatibility evidence and UI illustrations.

## Product identity

OPlague should feel like an inspection instrument, not a repair utility. The visual language combines the precision of 1993 engineering tables, the compact panel logic of a 2003 desktop utility, the responsive hierarchy of 2016 interfaces and 2026 accessibility / evidence provenance.

- Graphite and slate are the primary surfaces.
- Cyan identifies navigation, focus and active inspection context.
- Amber identifies caution, unknown state and user attention.
- Green marks validated, sourced evidence only.
- Red is reserved for explicit failure / destructive risk language.
- Monospace is reserved for identifiers, hashes, schema versions and timestamps. Use UI sans for explanations.
- Use hard-edged instrument panels and small chamfered corners; keep text surfaces opaque and calm.
- Touch and keyboard interaction must expose the same selected/focused state.

## Read-only interaction model

- The top-level chrome continuously identifies the local session and READ ONLY mode.
- Device inventory, package metadata, candidate matching and reports remain separate work areas.
- Empty, unsupported, stale, malformed and successful states must be distinguishable in text.
- Do not add a fictional install, repair, flash or driver-load action to the visual language.
- Candidate hardware-ID matches are review leads, not compatibility certifications.
- Illustrations are not real screenshots; no fabricated device IDs, telemetry or report hashes.

## Era synthesis

| Era | Retained idea | Modern treatment |
|---|---|---|
| 1993 | instrument grids, explicit metadata columns, status labels | clear grouping and evidence provenance |
| 2003 | compact navigation, persistent context and tactile commands | restrained square controls, readable 44 px interaction targets |
| 2016 | responsive panels and progressive disclosure | layout adapts without hiding security boundaries |
| 2026 | accessible states, auditability and calm depth | textual status, clear focus, reduced motion and local-only semantics |

The native source of the desktop window is `apps/desktop/ui/app.slint`; `apps/desktop/build.rs` compiles that file. This profile does not re-skin the non-canonical root `ui/app.slint` mirror.
