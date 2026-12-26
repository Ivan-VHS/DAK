# Duck Foundry 150

A curated Cyrillic-ready font collection for Duck OS and Mora.

- 150 unique TTF/OTF font binaries.
- 97 internal family names.
- 69 sans-serif, 60 serif, and 21 monospace faces.
- Verified Latin, Russian Cyrillic (including Ё/ё), and Ukrainian letters (І/і, Ї/ї, Є/є, Ґ/ґ).
- Original font binaries are retained byte-for-byte; individual upstream licences remain applicable.

## Asset archive

The companion `Duck-Foundry-150.zip` contains the actual 150 font files, the complete machine-readable catalog with SHA-256 hashes, the searchable preview gallery, CSS adapter, installer, per-font licence notices, and verification tooling.

Import the archive into this directory from the Duck repository root. The importer validates every font SHA-256 and rejects unsafe archive paths before copying assets:

```bash
python design-system/type-foundry/duck-foundry-150/tools/import_duck_foundry.py /path/to/Duck-Foundry-150.zip --dry-run
python design-system/type-foundry/duck-foundry-150/tools/import_duck_foundry.py /path/to/Duck-Foundry-150.zip
```

It populates `fonts/`, `licenses/`, `font-catalog.v1.json`, `font-preview.html`, and `duck-foundry-150.css` in the source tree.

## Install

```bash
python install_fonts.py
```

Remove:

```bash
python install_fonts.py --uninstall
```

The installer targets the current user on Windows, Linux, and macOS. Restart applications after installation.

## Verify

```bash
python -m pip install fonttools
python tools/verify_fonts.py
```

The verifier checks the 150-file catalog, SHA-256 integrity, and required Cyrillic glyph coverage.

## Mora

The browser shell imports the local CSS from `mora/styles.css`. The native Qt shell scans the source, per-user and system font directories at startup. CMake packages the available font files into `share/fonts/duck-foundry-150` when the asset directory is populated.

Import `duck-foundry-150.css` locally after Mora's base typography rules. The archive defines semantic stacks for interface, reading, and technical text. No runtime font CDN is used.

## Accurate scope

This is a curated set of 150 real font files across 97 internal family names. Multiple weights, italics, and width cuts are separate binaries; they are not presented as 150 independently invented type families. This directory is a user-space resource pack, not a claim that Duck's kernel font rasterizer or shaping engine is complete.
