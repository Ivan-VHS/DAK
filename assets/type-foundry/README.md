# VHS Type Foundry — 150 original display families

Release 1.0.0 · 150 static families · TTF + WOFF2 · SIL Open Font License 1.1.

A bespoke type system for DAK and the connected application repositories. The collection translates humanist geometry, uptown/Dipset poster monumentality, neo-modern signal forms, chipmunk-soul bounce, East Coast punch, slab construction, lowrider curves, crunk blocks, stencil cuts, ritual-gothic contrast, Harlem lettering and analog warmth into original procedural outlines.

## Build
The repository workflow generates 150 TTF files and 150 WOFF2 companions, creates a searchable offline specimen, CSS @font-face declarations, catalog.json and a distributable ZIP. The generator is deterministic and validates 150 unique family hashes.

## Use
Use the fonts for branding, splash screens, README covers, headlines, section headings and short UI accents. Keep body copy, tables, code and accessibility-critical controls in a proven text family. Load only the required faces, not all 150 at startup.

Web: load fonts.css and use classes .vhs-font-001 through .vhs-font-150. Native desktop: add selected TTF files to the application bundle and register them privately with the platform font API. The archive README includes Qt, Win32 and Python examples.

## Coverage / QA
Includes ASCII Latin, digits, common punctuation and basic Cyrillic codepoints, including Ukrainian ҐЄІЇґєії. Some Cyrillic glyphs currently reuse close Latin skeletons; perform native-speaker proofreading and kerning, hinting, accessibility and high-DPI checks before public-facing production use. This is a static Regular display release, not a variable-font or full OpenType shaping release.

See OFL.txt for redistribution terms.