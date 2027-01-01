# Unified 15-Language Font Assets

This directory is reserved for verified TTF/OTF/WOFF2 payloads.

No font binary is included in this audit commit. Do not add empty placeholders, rasterized specimens, or unverified font files here. Restore the original release archives and matching license/attribution files first, then verify every file against the canonical SHA-256 manifests and update `design-system/typography/registry.v1.json`.

Expected layout after asset restoration:

- `ttf/` — verified desktop/native files
- `otf/` — verified OpenType files, where applicable
- `woff2/` — web builds
- `licenses/` — OFL and upstream license notices
- `specimens/` — rendered language specimens

The current contract uses platform fallbacks until this directory contains verified font binaries.
