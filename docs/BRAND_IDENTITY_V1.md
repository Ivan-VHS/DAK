# Duck — Brand identity v1

**Product name:** Duck  
**Repository name:** DAK  
**Category:** Experimental operating-system foundation  
**Tagline:** Build the foundation before the spectacle.  
**Essence:** A layered operating-system project whose kernel, policy, host desktop and evidence stay distinct.

## Naming and positioning

The public operating-system name is **Duck**. **DAK** remains the GitHub repository name and must not be expanded into a competing operating-system brand. Use “Duck” in product-facing copy; use “DAK repository” for source layout, CI and project administration.

Duck is an experimental OS foundation for systems developers who want kernel, policy, desktop and local-first architecture to advance through explicit contracts and verifiable layers.

**Audiences:** OS and kernel developers; systems-language and runtime developers; desktop and platform designers.

**Promise:** make each operating-system layer understandable, bounded and independently checkable.

**Personality:** grounded · layered · inventive · approachable · verifiable.

## Wordmark and symbol

The mark is a **layered boot arch** built from three system layers, finished with a small forward-facing golden notch. The Duck signature is subtle, not a cartoon mascot; the geometry represents boot, kernel and host separation. The lockup uses the exact **Duck** wordmark and descriptor “Experimental operating-system foundation”.

![Duck brand lockup](../assets/identity/brand-lockup.svg)

Use DAK only in repository/engineering contexts. Do not create a second DAK product mark or claim the host desktop is part of the booted kernel.

## Colour system

Imperial gold is the primary action and focus colour. Muted jade marks system flow and trusted service connections; blue identifies information links and platform evidence.

| Role | Dark | Light |
|---|---|---|
| canvas | #10171D | #F4F1E8 |
| surface | #19232B | #FFFEFA |
| elevated | #22313B | #FFFFFF |
| text | #F2F0E8 | #202A30 |
| secondary | #D3D7D2 | #435058 |
| muted | #B0B9BC | #69777D |
| border | #3B4C55 | #D8D2C2 |
| brand | #D9B65B | #805F17 |
| onBrand | #202018 | #FFFFFF |
| brandSubtle | #3A311D | #F1E8CF |
| accent | #65A28E | #276A59 |
| success | #79C49A | #28684A |
| warning | #E2B65B | #85540C |
| danger | #E07C73 | #A23F37 |
| info | #7DA9CE | #2D6891 |
| focus | #E9CC7C | #805F17 |

## Typography and composition

- UI: Segoe UI / Inter / Arial.
- Display: Aptos Display / Inter.
- System logs, identifiers, paths and commands: Cascadia Code / Consolas.
- Use tabular numerals for counters, memory, offsets and timing. Keep technical IDs copyable.
- Use a 4 px spacing base and 44 px minimum targets where supported. Prefer structured layers and calm panels over decorative cockpit density.

## Imagery and diagram language

Use boot-stage stacks, system topology, capability flows, release matrices and genuine desktop captures. Architecture diagrams must preserve the distinction between firmware, kernel, reference policy, host-native desktop and browser preview.

## Voice and claim discipline

Name the layer that owns a capability. State the platform, firmware mode, test scope and implementation status. Separate a reference contract from a native mechanism, and host services from kernel services.

## Claims that must remain bounded

- Duck is an experimental OS foundation, not a complete daily-driver operating system.
- Stage 1 boot evidence is limited to documented x86_64 and firmware configurations.
- Reaper policy contracts and host desktop capabilities are distinct from kernel-enforced mechanisms.
- The browser demo is a reference preview, not the native compositor.
- Visual work does not change kernel, boot, driver, security or service behaviour.

## Source of truth

[Brand tokens](brand-system.v1.json) · [Design map](DESIGN_MAP_V1.md) · [Map data](design-map.v1.json) · [Vector map](../assets/identity/design-map.svg) · [CSS tokens](../assets/identity/tokens.css).

The repository's DAK product communication standard remains authoritative for status claims; this document establishes the Duck visual identity.