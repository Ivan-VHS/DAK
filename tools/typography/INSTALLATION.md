# Unified typography builder

The DAK repository is the canonical package owner. The compressed, reproducible builder source is stored at `tools/typography/build_multilingual_foundry.py.gz.b64`. Decode it with:

```bash
base64 -d tools/typography/build_multilingual_foundry.py.gz.b64 | gzip -dc > /tmp/build_multilingual_foundry.py
python -m venv .venv
.venv/bin/pip install -r tools/typography/requirements.txt
.venv/bin/python /tmp/build_multilingual_foundry.py --output build/unified-15-language-foundry
```

Install the Ubuntu source-font packages from `font-source-packages.txt` first. The builder resolves font file paths by their exact family and style using Fontconfig where package paths differ.

The package contains 15 locale families, 50 actual style/region face records, 46 physical native font files and 44 WOFF2 files. Three CJK regional faces are selected by face index from the full Noto CJK Regular/Bold TTC collections. Preserve the TTC files and their collection indices when embedding.

Verify or copy a built package with `install_fonts.py`. Its verifier checks the 15 locales, face inventory, SHA-256 hashes and upstream notices.
