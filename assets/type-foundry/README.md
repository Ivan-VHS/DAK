# Duck Type Foundry 150

An original font collection for Duck: **150 TrueType (TTF) files and 150 matching WOFF2 files**, built from 25 original drawing systems with six cuts each.

## Original construction

All glyph outlines are constructed from scratch by `build_fonts.py`. The source defines original Latin and Cyrillic glyph skeletons and draws closed vector outlines using custom stroke expansion, curve, terminal, counter, serif, contrast and spacing primitives. It does not load, trace, transform or rename Noto Sans or another existing font. Each TTF contains its own outlines, character map, metrics and OpenType kerning pairs; WOFF2 files are built from those same outlines.

The 25 drawing systems span neo-grotesque, humanist, geometric, rounded, square-tech, condensed, extended, slab-serif, wedge-serif, Didone, oldstyle, monospaced, industrial, Art Deco, futurist, brutalist, calligraphic, organic, modular, soft display, blackletter, technical, editorial serif, brush display and constructivist directions. Every system has Feather, Light, Book, Medium, Heavy and Wide cuts.

## Cyrillic coverage

Includes Latin A–Z/a–z, Russian Cyrillic А–Я/а–я, selected Belarusian and Serbian extensions, and the Ukrainian letters **Ґґ Єє Іі Її** as separate glyphs. Digits, punctuation, common symbols, ₽ and ₴ are included. This is a Latin/Cyrillic collection, not complete Unicode coverage; use fallback fonts for other writing systems.

## Use in Duck

- Native desktop builds can bundle selected files from `fonts/` and register them with the platform font API.
- Web surfaces can import `duck-foundry-150.css`; it references only local files under `web/` and `fonts/`.
- Load only the cuts a surface uses. Do not load all 150 at startup.
- `font-profile.v1.json` is a suggested role map, not an automatic system-wide theme change.
- Until each surface passes visual, high-DPI and accessibility review, keep dense body text, code and accessibility-critical labels on a proven UI family.

To install system-wide fonts manually, open the OS font manager and add the selected TTF files from `fonts/`. For a per-user install, copy them into the user font directory and refresh the font cache.

## Build

Requirements: Python 3.10+, `fonttools[woff]` and Brotli support.

```sh
python -m pip install 'fonttools[woff]'
python build_fonts.py
```

The deterministic build emits 150 TTFs in `fonts/`, 150 WOFF2 files in `web/`, a JSON catalog, CSS, a searchable index and a role profile. The repository workflow checks font counts, Latin/Russian/Ukrainian glyph coverage, GPOS presence, unique outline signatures and ZIP CRC before publishing the release archive.

## Quality note

This is a first original vector foundry release for Duck, not a claim that 150 families already match the finish of mature commercial type systems. The collection has differentiated outlines and language coverage, but it still needs native-speaker proofing, broader editorial kerning, professional hinting, optical-size work, expanded language coverage and rendering/accessibility tests before any family becomes a system default.

The font software is distributed under the SIL Open Font License 1.1; see `OFL.txt`.
