# OPlague — Brand identity v1

**Category:** Read-only device and driver-evidence workbench  
**Tagline:** Know what is connected. Understand what the evidence says. Change nothing by accident.  
**Essence:** Evidence before action; quiet confidence around untrusted hardware metadata.

## Positioning

OPlague helps technicians and hardware QA users inspect device identity and driver-package metadata before taking any separate maintenance action. The identity is calm, helpful and protective. It must not resemble malware, a repair utility or a destructive “cleaner”.

**Audiences:** IT support technicians and system administrators; repair and maintenance services; driver packagers and hardware QA teams.

**Promise:** put traceable evidence before device-changing action.

**Personality:** calm · careful · transparent · protective · non-alarmist.

The established product name is retained. Since the name can be read as threatening, always pair it with the functional descriptor in first-contact contexts. Treat audience reaction as an untested naming hypothesis; any rename requires owner review and a compatibility plan.

## Wordmark and symbol

The mark is an **open inspection shield with a magnifying lens**. The shield frames a device record; the lens resolves into a checkable evidence point. It signals scrutiny, not threat or repair. The primary lockup pairs the exact **OPlague** wordmark with “Read-only device and driver-evidence workbench”.

![OPlague brand lockup](../assets/identity/brand-lockup.svg)

Do not use skulls, plague marks, pathogens, malware warnings or destructive red overlays. Do not use shield imagery to imply security certification. The lockup identifies the product, not a certification body.

## Colour system

Teal is the primary interaction and inspection accent. Amber marks package boundaries, provenance and caution. Red is reserved for actual errors or rejection; a normal safety limit is not an alarm.

| Role | Dark | Light |
|---|---|---|
| canvas | #0C1820 | #F1F6F5 |
| surface | #13252E | #FFFFFF |
| elevated | #1B333D | #FFFFFF |
| text | #ECF5F4 | #172C31 |
| secondary | #C9DCDA | #3E555A |
| muted | #A9C0C3 | #62777A |
| border | #36545C | #D3E0DD |
| brand | #47B7A5 | #176F64 |
| onBrand | #08221F | #FFFFFF |
| brandSubtle | #173B37 | #DDEFEA |
| accent | #E4B65C | #875B13 |
| success | #68C39D | #25684D |
| warning | #E3B35D | #86520C |
| danger | #CF726E | #A23E3E |
| info | #79B7D8 | #236D97 |
| focus | #85DFCE | #176F64 |

Every state has readable text and a non-colour cue. Unknown data remains neutral; absence is not failure.

## Typography and composition

- UI and display: Inter / Segoe UI / Arial.
- Identifiers, hashes, file paths and commands: Cascadia Code / Consolas.
- Keep IDs and source paths copyable, left-aligned and untruncated where possible.
- Use the 4 px spacing base and 44 px minimum interactive targets where supported.
- Prefer clean inspection tables and evidence panels to decorative dashboards.

## Imagery and diagrams

Use device silhouettes, package anatomy, identifier relationships and provenance timelines. Show where a value came from. Do not visualise a candidate match as a green “approved” badge or imply that a package was executed.

## Voice and safety language

Say “inspect”, “read”, “candidate”, “source”, “bounded” and “unknown”. Avoid “repair”, “install”, “clean”, “fix automatically” and “certified” unless a separate capability genuinely exists and has its own contract. State that the application is read-only near every action that could be mistaken for a change.

## Claims that must remain bounded

- OPlague is not a driver installer or updater.
- Exact hardware-ID matches are candidate relationships, not compatibility certification.
- Imported packages are untrusted data and are not executed.
- Unavailable telemetry remains unknown, not zero.
- Visual changes cannot introduce mutation, payload loading or execution.

## Source of truth

[Brand tokens](brand-system.v1.json) · [Design map](DESIGN_MAP_V1.md) · [Map data](design-map.v1.json) · [Vector map](../assets/identity/design-map.svg) · [CSS tokens](../assets/identity/tokens.css).

The portfolio visual system retains shared geometry and accessibility rules; this file owns OPlague's product-specific trust palette and language.