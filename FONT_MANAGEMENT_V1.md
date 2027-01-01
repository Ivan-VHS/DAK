# DAK Font Management v1

DAK's typography manager installs real font files for the current user and keeps a manifest of files it owns.

## Commands

Run from a DAK checkout with Python 3.10+:

```bash
python scripts/tools/typography/font_manager.py install ./my-fonts
python scripts/tools/typography/font_manager.py install ./my-fonts --dry-run
python scripts/tools/typography/font_manager.py replace ./my-fonts
python scripts/tools/typography/font_manager.py status
python scripts/tools/typography/font_manager.py uninstall
```

The manager accepts TTF, OTF, TTC and OTC files up to 128 MiB each. It installs to the current user's font directory, refreshes the font cache where the platform exposes a supported command, and records SHA-256 hashes.

## Safety and integration

- Install is additive and refuses to overwrite files not recorded in its manifest.
- Replace only touches a previously managed file whose current hash still matches the manifest.
- Uninstall removes only unchanged, manager-owned files. Modified and untracked files are preserved.
- New files are staged and hash-verified before publication; a lock prevents concurrent operations.
- No fonts are downloaded or fabricated. Supply the original font files and retain their licence notices.
- This registers fonts for the current user; it does not overwrite operating-system fonts or rewrite every application's private typography preference. Restart applications with cached font lists. Mora and native DAK surfaces should resolve selected families via the shared typography registry and retain script-appropriate fallbacks.

## Verification

```bash
python -m unittest discover -s tests -p "test_font_manager.py" -v
```

---
> «Система становится цельной, когда каждый её слой говорит на одном ясном языке — от ядра до рабочего стола.»

> «Система стає цілісною, коли кожен її рівень говорить однією зрозумілою мовою — від ядра до робочого столу.»

> “A system becomes whole when every layer speaks one clear language — from kernel to desktop.”

> 「当每一层都以清晰一致的方式协作，从内核到桌面，系统才真正完整。」
