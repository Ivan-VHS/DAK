#!/usr/bin/env python3
"""Verify the visible Ivan-VHS portfolio identity in public repository surfaces."""

from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BRAND = "Ivan-VHS"
README = ROOT / "README.md"
AGENTS = ROOT / "AGENTS.md"
PALETTE = ("#090A0C", "#FFD400", "#F5F2E9", "#A6A6A6")
# Construct the vendor strings so this guard does not flag its own source.
FORBIDDEN_VISIBLE_MARKS = ("Open" + "AI", "Chat" + "GPT", "CODEX-" + "66", "api." + "open" + "ai.com", "open" + "ai_" + "compatible", "OPEN" + "AI_" + "API_KEY")
FORBIDDEN_DOC_MARKS = ("Codex" + "No",)
FORBIDDEN_WORD_MARKS = ("GPT", "Whisper", "Sora")
EXCLUDED_PARTS = {
    ".git", ".venv", "venv", "node_modules", "vendor", "third_party",
    "third-party", "build", "dist", "target", "__pycache__",
}
# These provider files are protocol adapters and their regression fixtures;
# retain upstream API names without treating them as public first-party branding.
PROVIDER_INTEGRATION_FILES = frozenset({
    ".github/workflows/chatgpt-github-assistant.yml",
    ".github/workflows/chatgpt-github-fabric.yml",
    "tests/chatgpt_github_fabric.rpr",
    "integrations/chatgpt_github_fabric.rpr",
})


def public_surfaces() -> list[Path]:
    candidates = [README]
    for suffix in ("*.md", "*.markdown", "*.txt", "*.json", "*.yaml", "*.yml", "*.toml", "*.ini", "*.py", "*.c", "*.h", "*.cc", "*.cpp", "*.js", "*.mjs", "*.jsx", "*.ts", "*.tsx", "*.css", "*.svg", "*.html", "*.htm", "*.rpr", "*.sh"):
        candidates.extend(ROOT.rglob(suffix))
    result: list[Path] = []
    seen: set[Path] = set()
    for path in candidates:
        if not path.is_file() or any(part in EXCLUDED_PARTS for part in path.parts):
            continue
        resolved = path.resolve()
        if resolved not in seen:
            seen.add(resolved)
            result.append(path)
    return result


def verify() -> list[str]:
    errors: list[str] = []
    if not README.is_file():
        errors.append("README.md is missing")
        readme_text = ""
    else:
        readme_text = README.read_text(encoding="utf-8")
        if BRAND not in readme_text:
            errors.append("README.md must display the exact Ivan-VHS text wordmark")
        if "Ivan-VHS Portfolio Brand Standard v1" not in readme_text:
            errors.append("README.md must link to Ivan-VHS Portfolio Brand Standard v1")
        if "assets/ivan-vhs-brand.svg" in readme_text:
            errors.append("README.md must not reference the retired graphic brand lockup")

    if (ROOT / "assets" / "ivan-vhs-brand.svg").exists():
        errors.append("retired graphic brand lockup must remain removed")

    if not AGENTS.is_file():
        errors.append("AGENTS.md is missing")
    else:
        guidance = AGENTS.read_text(encoding="utf-8")
        if "## Ivan-VHS portfolio identity (mandatory)" not in guidance:
            errors.append("AGENTS.md must include the mandatory Ivan-VHS identity section")
        if "text-only" not in guidance.casefold():
            errors.append("AGENTS.md must define the text-only portfolio identity")
        if "assets/ivan-vhs-brand.svg" in guidance:
            errors.append("AGENTS.md must not require a retired graphic identity asset")

    for path in public_surfaces():
        # The verifier contains deliberately split detection tokens; never scan itself.
        if path.resolve() == Path(__file__).resolve():
            continue
        if path.relative_to(ROOT).as_posix() in PROVIDER_INTEGRATION_FILES:
            continue
        if path.name.upper().startswith(("LICENSE", "NOTICE", "COPYING", "COPYRIGHT", "PATENTS")):
            continue
        try:
            text = path.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError) as error:
            errors.append(f"{path.relative_to(ROOT)}: cannot read public surface: {error}")
            continue
        for mark in FORBIDDEN_VISIBLE_MARKS:
            if mark.casefold() in text.casefold():
                errors.append(
                    f"{path.relative_to(ROOT)}: external AI brand mark remains in a public-facing surface"
                )
        if path.suffix.casefold() in {".md", ".markdown", ".svg", ".html", ".htm"}:
            for mark in FORBIDDEN_DOC_MARKS:
                if mark.casefold() in text.casefold():
                    errors.append(f"{path.relative_to(ROOT)}: legacy public product label remains: {mark}")
        for mark in FORBIDDEN_WORD_MARKS:
            if re.search(rf"\b{re.escape(mark)}\b", text, flags=re.IGNORECASE):
                errors.append(
                    f"{path.relative_to(ROOT)}: external model/product name '{mark}' remains in a public-facing surface"
                )
    return errors


def main() -> int:
    errors = verify()
    if errors:
        for error in errors:
            print(f"FAIL: {error}", file=sys.stderr)
        return 1
    print("Ivan-VHS brand integrity: text-only wordmark, guidance and public surfaces verified.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
