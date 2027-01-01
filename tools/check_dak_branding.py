#!/usr/bin/env python3
"""Guard public DAK surfaces against reintroduction of the retired OS brand."""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PUBLIC_SURFACES = (
    "README.md",
    "README.ru.md",
    "README.uk.md",
    "README.zh-CN.md",
    "ARCHITECTURE.md",
    "desktop/index.html",
    "desktop/dak-control-center.html",
    "desktop/dak-os-boot.html",
    "desktop/dak-os-select.html",
    "desktop/dak-calendar.html",
    "desktop/dak-files.html",
    "desktop/dak-guard.html",
    "desktop/dak-package-manager.html",
    "desktop/dak-validator.html",
    "design-system/DAK_MORA_SURFACE_STANDARD_2027.md",
    "docs/DAK_OS_MONOLITH_BUILD.md",
    "docs/DAK_PLATFORM_FOUNDATIONS.md",
)

# Deliberately case-sensitive: lowercase structural-typing terminology and
# independent names such as DuckMedia are not OS-brand references.
RETIRED_BRAND = re.compile(
    r"\bDuck\b|\bDUCK\s+OS\b|\bDuckOS\b|\bDuckBridge\b"
)

def main() -> int:
    failures: list[str] = []
    for relative in PUBLIC_SURFACES:
        path = ROOT / relative
        if not path.is_file():
            failures.append(f"{relative}: missing public surface")
            continue
        text = path.read_text(encoding="utf-8")
        for match in RETIRED_BRAND.finditer(text):
            line = text.count("\n", 0, match.start()) + 1
            failures.append(f"{relative}:{line}: retired OS brand token {match.group(0)!r}")

    if failures:
        print("\n".join(failures), file=sys.stderr)
        return 1

    print(f"DAK_BRAND_CANON:PASS ({len(PUBLIC_SURFACES)} public surfaces)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
