#!/usr/bin/env python3
"""Verify release metadata, local Markdown references and source checksums."""
from __future__ import annotations

import hashlib
import json
import re
import sys
import zipfile
from pathlib import Path
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[1]
VERSION = "1.5.2"
CHECKSUMS = ROOT / "SHA256SUMS.txt"
REQUIRED = (
    "README.md",
    "BUILD_STATUS.md",
    "ARCHIVE_MANIFEST.json",
    "CHANGELOG.md",
    "Build-Noi-Windows.cmd",
    "packaging/windows/build_windows.ps1",
    "packaging/windows/Noi.iss",
    "scripts/verify_gui.py",
    "scripts/verify_ui_contract.py",
    "docs/COMPACT-CINECORE-UI.md",
    "docs/INTERACTION-PACT.md",
    "docs/VERIFICATION.md",
    "design/interaction-pact-2026.v1.json",
    "src/noi/ui_runtime.py",
    "src/noi/assets/interaction-pact-2026.v1.json",
    "reaper/noi_visual_interaction.rpr",
    "src/noi/assets/reaper/noi_visual_interaction.rpr",
    "docs/screenshots/Noi-1.5.2-compact-player.png",
    "docs/screenshots/Noi-1.5.2-tools-drawer.png",
    "docs/screenshots/Noi-1.5.2-look-drawer.png",
    "docs/screenshots/Noi-1.5.2-live-playback.png",
    "src/noi/assets/noi-cinema-atmosphere.png",
    "release/README.md",
    "release/Noi-1.5.2-amd64.deb",
    "release/noi_video_player-1.5.2-py3-none-any.whl",
)
LINK_RE = re.compile(r"!?\[[^\]]*\]\(([^)]+)\)")


def fail(message: str) -> None:
    print(f"FAIL: {message}", file=sys.stderr)
    raise SystemExit(1)


def project_files() -> list[Path]:
    ignored = {".git", ".pytest_cache", "__pycache__", ".ruff_cache", ".mypy_cache", ".venv", ".build-venv", "build", "dist"}
    items: list[Path] = []
    for path in ROOT.rglob("*"):
        if not path.is_file() or path.name == CHECKSUMS.name:
            continue
        rel = path.relative_to(ROOT)
        if any(part in ignored for part in rel.parts):
            continue
        if path.suffix.lower() in {".pyc", ".pyo", ".tmp", ".log"}:
            continue
        items.append(path)
    return sorted(items, key=lambda p: p.relative_to(ROOT).as_posix().lower())


def verify_links() -> int:
    checked = 0
    missing: list[str] = []
    for md in ROOT.rglob("*.md"):
        if any(part in {".git", ".pytest_cache", "__pycache__"} for part in md.relative_to(ROOT).parts):
            continue
        source = md.read_text(encoding="utf-8", errors="replace")
        for match in LINK_RE.finditer(source):
            raw = match.group(1).strip()
            if not raw:
                continue
            if raw.startswith("<") and ">" in raw:
                raw = raw[1:raw.index(">")]
            else:
                raw = raw.split()[0]
            parts = urlsplit(raw)
            if parts.scheme or parts.netloc or not parts.path:
                continue
            local_path = unquote(parts.path)
            if local_path.startswith("/"):
                continue
            target = (md.parent / local_path).resolve()
            checked += 1
            if ROOT.resolve() not in target.parents and target != ROOT.resolve():
                missing.append(f"{md.relative_to(ROOT)} -> path escapes project: {raw}")
            elif not target.exists():
                missing.append(f"{md.relative_to(ROOT)} -> missing: {raw}")
    if missing:
        fail("local Markdown references:\n" + "\n".join(missing[:80]))
    return checked


def main() -> None:
    for rel in REQUIRED:
        if not (ROOT / rel).is_file():
            fail(f"required release file missing: {rel}")

    project = (ROOT / "pyproject.toml").read_text(encoding="utf-8")
    init = (ROOT / "src/noi/__init__.py").read_text(encoding="utf-8")
    iss = (ROOT / "packaging/windows/Noi.iss").read_text(encoding="utf-8")
    ps1 = (ROOT / "packaging/windows/build_windows.ps1").read_text(encoding="utf-8")
    manifest = json.loads((ROOT / "ARCHIVE_MANIFEST.json").read_text(encoding="utf-8"))

    if not re.search(rf'^version\s*=\s*["\']{re.escape(VERSION)}["\']', project, re.M):
        fail("pyproject.toml version mismatch")
    if f'__version__ = "{VERSION}"' not in init:
        fail("noi.__version__ mismatch")
    if f'#define AppVersion "{VERSION}"' not in iss:
        fail("Inno Setup AppVersion mismatch")
    if f"Noi-Setup-{VERSION}-x64.exe" not in ps1:
        fail("Windows PowerShell script installer filename mismatch")
    if manifest.get("version") != VERSION:
        fail("ARCHIVE_MANIFEST version mismatch")

    markdown_links = verify_links()
    files = project_files()
    expected = {p.relative_to(ROOT).as_posix() for p in files}
    if not CHECKSUMS.is_file():
        fail("SHA256SUMS.txt is missing")

    recorded: dict[str, str] = {}
    for number, line in enumerate(CHECKSUMS.read_text(encoding="utf-8").splitlines(), start=1):
        if not line.strip():
            continue
        match = re.fullmatch(r"([0-9a-f]{64})  (.+)", line)
        if not match:
            fail(f"malformed checksum line {number}")
        digest, rel = match.groups()
        if rel.startswith("/") or ".." in Path(rel).parts:
            fail(f"unsafe checksum path on line {number}: {rel}")
        if rel in recorded:
            fail(f"duplicate checksum entry: {rel}")
        recorded[rel] = digest

    missing = sorted(expected - set(recorded))
    stale = sorted(set(recorded) - expected)
    if missing or stale:
        fail(f"SHA256SUMS inventory mismatch; missing={missing[:20]}, stale={stale[:20]}")

    mismatch = []
    for rel, digest in recorded.items():
        actual = hashlib.sha256((ROOT / rel).read_bytes()).hexdigest()
        if actual != digest:
            mismatch.append(rel)
    if mismatch:
        fail("SHA256 mismatch: " + ", ".join(mismatch[:40]))

    deb_path = ROOT / "release/Noi-1.5.2-amd64.deb"
    if deb_path.read_bytes()[:8] != b"!<arch>\n":
        fail("Debian package is not a valid ar archive")
    wheel_path = ROOT / "release/noi_video_player-1.5.2-py3-none-any.whl"
    try:
        with zipfile.ZipFile(wheel_path) as wheel:
            if wheel.testzip() is not None:
                fail("wheel contains a corrupt member")
            wheel_names = set(wheel.namelist())
            for required_member in ("noi/app.py", "noi/ffmpeg_player.py", "noi/assets/noi-cinema-atmosphere.png"):
                if required_member not in wheel_names:
                    fail(f"wheel is missing {required_member}")
            lut_count = sum(name.startswith("noi/assets/luts/") and name.endswith(".cube") for name in wheel_names)
            if lut_count != 150:
                fail(f"wheel contains {lut_count} LUTs, expected 150")
    except zipfile.BadZipFile:
        fail("Python wheel is not a valid ZIP archive")

    if manifest.get("counts", {}).get("python_tests") != 69:
        fail("manifest python_tests count is not 69")
    if manifest.get("verification", {}).get("ui_contract") != "32/32 passed":
        fail("manifest UI contract result is not current")

    print(json.dumps({
        "ok": True,
        "version": VERSION,
        "required_files": len(REQUIRED),
        "project_files_checksummed": len(recorded),
        "markdown_links_checked": markdown_links,
        "python_tests_recorded": manifest["counts"]["python_tests"],
        "sha256": "all matched",
    }, indent=2))


if __name__ == "__main__":
    main()
