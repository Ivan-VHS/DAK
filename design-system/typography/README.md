# Unified Typography / 15 Language Profiles

This directory is the canonical font registry for the Ivan-VHS repositories.

## Scope

The target is exactly 15 locale profiles: English, Ukrainian, Russian, Spanish, French, German, Polish, Portuguese, Turkish, Italian, Arabic, Hindi, Simplified Chinese, Japanese and Korean.

The registry brings the earlier font projects under one contract without conflating their counts:
- VHS Type Foundry 150: 150 declared original display families.
- TYPGRAPHIC OMEGA 150: 150 families in 15 art-direction collections, two static styles per family.
- Duck Foundry 150: 150 font faces across 97 family names, with upstream-derived fonts and per-face license records.
- TYPGRAPHIC CORE OMEGA 133: 133 static cuts across seven named families.

## Current gate

The metadata and integration contract are committed, but the actual font binaries are not. The inspected cross-repository Library import archive contained 13,324 entries and zero TTF/OTF/WOFF/WOFF2 assets. Catalog entries, specimen pages and SHA-256 manifests are not font binaries.

Until the original binaries and their license notices are restored:
- use the system fallback stacks in `typography.css`;
- do not claim the custom families are installed or embedded;
- do not fabricate empty files or rename upstream families;
- keep custom font selection behind fallbacks;
- keep complex-script shaping enabled and test it with HarfBuzz on target platforms.

## Consumers

Every accessible GitHub repository receives `typography/integration.v1.json`, pointing to this registry and stylesheet. The DAK repository is the source of truth; consumers adapt the roles to their own UI rather than changing the shared source data.

## Validation

Run:

```bash
python scripts/validate_typography.py
python -m unittest tests.test_typography_registry
```

The default validation checks the 15-profile contract and reports missing binary assets as a blocking warning. Use `--strict-assets` in release CI once the binary release is restored.
