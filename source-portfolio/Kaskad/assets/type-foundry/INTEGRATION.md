# VHS Type Foundry 150

This repository consumes the canonical font collection from Ivan-VHS/DAK. After [DAK PR #563](https://github.com/Ivan-VHS/DAK/pull/563) is merged and the DAK build completes, run:

```bash
python scripts/install_vhs_type_foundry.py --destination assets/type-foundry
```

The standard-library installer downloads the ZIP, validates 150 catalogue entries, 150 TTF and 150 WOFF2 files, and installs the package locally. No runtime CDN is used.

For web screens, load bundled `fonts.css` and use `.vhs-font-001` … `.vhs-font-150`. For Qt, register selected local TTF files with `QFontDatabase::addApplicationFont`. For Win32, use process-private `AddFontResourceExW`. Package only the selected faces; keep dense text and controls in a tested UI font.

Test Cyrillic, fallback, clipping and DPI scaling in the actual app. Retain `OFL.txt` when redistributing the font software. Detailed kerning, hinting and native-speaker proofreading are still required before body-text use.
