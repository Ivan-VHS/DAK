# VHS Type Foundry 150 integration

DAK is the single source of truth for the shared font family. After [DAK PR #563](https://github.com/Ivan-VHS/DAK/pull/563) is merged and its build workflow finishes, install the package into this repository:

```bash
python scripts/install_vhs_type_foundry.py --destination assets/type-foundry
```

The script downloads the ZIP from DAK, validates the 150-entry catalogue and exact 150 TTF + 150 WOFF2 counts, and installs local copies using Python's standard library. It fails clearly while the central package is not yet published.

Web applications should load the bundled `fonts.css` and use `.vhs-font-001` through `.vhs-font-150`. Qt can register selected TTFs with `QFontDatabase::addApplicationFont`; Win32 can use process-private `AddFontResourceExW(..., FR_PRIVATE, ...)`.

Use these display faces for logos, splash screens, prominent headings and short labels. Keep paragraphs, forms, code and dense navigation in a proven UI font. Load only faces actually used by the app. Test Cyrillic fallback, clipping and high-DPI scaling. Retain `OFL.txt` when redistributing the fonts. Native-speaker proofing and detailed kerning/hinting remain production QA tasks.
