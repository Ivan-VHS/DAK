# UTKA / Duck Ecosystem — Visual Implementation Map 2027

**Status:** implementation map for the Future Luminous Functionalism visual pass.  
**Scope:** application appearance, native/host UI surfaces and product-owned visual identity.  
**Boundary:** this document is a design and integration map; it is not evidence that every catalog entry is a complete executable application.

## Shared visual grammar

The products share interaction and quality rules, not one forced skin:

- 4 px base spacing scale, predictable 8 px layout rhythm and 44 px frequent action targets.
- Strong text hierarchy, tabular numeric alignment, clear focus rings and complete keyboard paths.
- Tactile edges, material contrast and shallow depth are used where they clarify a control.
- Opaque content surfaces remain the default for code, logs, measurements, formulas, waveforms and evidence. Glass is reserved for shell chrome and short-lived overlays.
- Status is communicated through text and shape as well as colour. Product data and safety severity are never recoloured as decoration.
- Reduced-motion, narrow-window and high-DPI behavior remain part of acceptance.

The shared IVHS Triad 22 supplies neutral and signal tokens. Product-owned palettes remain authoritative wherever they are already defined.

## Product-to-surface map

| Product / repository | Product-owned visual direction | Current implementation surface | 2027 integration |
|---|---|---|---|
| Duck OS / Mora — DAK | Boot Deck, industrial plates, black / chalk / boot yellow | Native Qt host desktop plus browser shell | Mora shell material layer and product-accented app preview frame |
| Reaper | Tactile Instrument / Industrial IDE, cassette-futurism details | Tk desktop IDE and semantic theme engine | Existing tactile theme retained; source/editor/log surfaces stay opaque |
| Pytyliki | Processor instrument / measurement workbench | Tk desktop UI backed by bounded native CLI | Profile/action rail, evidence console, read-only and safety boundary hierarchy |
| VentuSample | Lobster Noir, physical chassis, brushed metal, mechanical controls | Qt workstation and custom-painted material widgets | Existing material implementation retained; red Lobster palette remains product-owned |
| OPlague | Hardware evidence / controlled lifecycle workbench | Native Rust + Slint | Sharper tactile actions and evidence cards; inspection remains distinct from approved apply |
| SAM | Gatehouse / merge-policy control plane | Repository Control Center | Raised catalogue, filter states and action hierarchy; no fabricated live queue state |
| MEMENTO | RIFT archive / local-first record ledger | Native Qt desktop | Inset record/editor surfaces, raised lifecycle controls and readable selection states |
| Kaskad | Jade Atlas / mathematical research workbench | Tk exact finite K3 desktop | Jade/obsidian research palette and operand/result hierarchy |
| Ynifed | Local Decision Ledger / editorial archive | Tk + SQLite desktop | Timeline and revision surfaces use clearer ledger hierarchy and tactile controls |
| KUNGEN | Violet editorial learning system | MkDocs handbook and visual atlas | Learning-path cards and curriculum rail while preserving KUNGEN Violet / Horai / Raven |

## Mora app catalogue identity

The Mora catalogue contains built-in entries with different maturity levels. The app preview frame uses product-level accent tokens for orientation; it does not imply that a native service or backend is available.

Known product families retain their own visual accents where defined: VentuSample/Lobster Noir, Kaskad/Jade, KUNGEN/Violet, and the shared Mora black/white/yellow family. The remaining catalog cards use the shell accent until a product-owned identity is established.

The catalogue's maturity metadata remains authoritative. Entries marked `specified`, `partial`, `shell_policy_only`, `shell_snapshot_only`, or similar must keep those boundaries visible and must not be presented as complete system services.

## Important separation of concerns

- DAK's desktop and browser shell are host-side interfaces. They are not a running desktop session provided by the experimental kernel.
- Potreby is a project inside DAK, not a separate top-level repository. Its pixel-grid, character, frame-data and HUD contract remains independent.
- Reaper and VentuSample already had active product-owned UI systems that correspond to the visual concepts. They are preserved rather than overwritten with a generic portfolio theme.
- A rendered concept or a visual card is not proof of a running backend, real telemetry, completed tests, or privileged system capability.

## Acceptance checklist

- [ ] Build the native desktop target for each modified repository.
- [ ] Run the existing unit, UI and repository-quality checks.
- [ ] Verify 100%, 125%, 150% and 200% scaling where the platform supports it.
- [ ] Verify keyboard-only focus, contrast, localization expansion and reduced motion.
- [ ] Check that status values, measurements, waveform meaning, mathematical results and security severity retain their source semantics.
- [ ] Confirm product maturity labels remain visible wherever an application is still a concept or partial host prototype.
