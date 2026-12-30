"""Verify DuckCut source, Reaper contracts and a real FFmpeg render."""
from __future__ import annotations

import hashlib
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path
from typing import Iterable

APP_ROOT = Path(__file__).resolve().parent
REPO_ROOT = APP_ROOT.parents[1]
REAPER_ROOT = REPO_ROOT / "projects" / "reaper"
DIST_ROOT = APP_ROOT / "dist"
CONFORMANCE_MARKER = "DUCKCUT_V1:PASS"
SOURCE_FILES = (
    "application.contract.json",
    "README.md",
    "app.py",
    "app/duckcut.rpr",
    "core/project.rpr",
    "core/render.rpr",
    "shell/desktop_shell.rpr",
    "duckcut/__init__.py",
    "duckcut/model.py",
    "duckcut/project_store.py",
    "duckcut/rpr_bridge.py",
    "duckcut/media_engine.py",
    "duckcut/ui.py",
    "tests/conformance.rpr",
    "tests/test_project.py",
    "tests/test_rpr_bridge.py",
    "tests/test_media_engine.py",
    "tests/test_ffmpeg_integration.py",
    "build.py",
    "release.py",
    "launch-duckcut.cmd",
)
RPR_FILES = (
    "core/project.rpr",
    "core/render.rpr",
    "shell/desktop_shell.rpr",
    "app/duckcut.rpr",
    "tests/conformance.rpr",
)


def run(command: Iterable[str], *, env: dict[str, str], label: str) -> str:
    args = [str(item) for item in command]
    print(f"\n== {label} ==\n$ {' '.join(args)}", flush=True)
    result = subprocess.run(
        args, cwd=REPO_ROOT, env=env, text=True, encoding="utf-8",
        errors="replace", stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        check=False,
    )
    if result.stdout:
        print(result.stdout.rstrip(), flush=True)
    if result.returncode != 0:
        raise SystemExit(f"DuckCut build failed during: {label} (exit {result.returncode})")
    return result.stdout


def source_digest() -> str:
    digest = hashlib.sha256()
    for relative in SOURCE_FILES:
        path = APP_ROOT / relative
        if not path.is_file():
            raise SystemExit(f"DuckCut source file is missing: {relative}")
        digest.update(relative.encode("utf-8"))
        digest.update(b"\0")
        digest.update(path.read_bytes())
        digest.update(b"\0")
    return digest.hexdigest()


def main() -> int:
    if sys.version_info < (3, 10):
        raise SystemExit("DuckCut requires Python 3.10 or newer.")
    if not (REAPER_ROOT / "reaper" / "__main__.py").is_file():
        raise SystemExit("The DAK repository's projects/reaper reference runtime is missing.")

    env = os.environ.copy()
    python_paths = [str(APP_ROOT), str(REAPER_ROOT)]
    if env.get("PYTHONPATH"):
        python_paths.append(env["PYTHONPATH"])
    env["PYTHONPATH"] = os.pathsep.join(python_paths)

    run(
        [sys.executable, "-m", "unittest", "discover", "-s", str(APP_ROOT / "tests"), "-v"],
        env=env, label="DuckCut Python unit and media integration tests",
    )

    for relative in RPR_FILES:
        run(
            [sys.executable, "-m", "reaper", "--check", str(APP_ROOT / relative)],
            env=env, label=f"Reaper static check: {relative}",
        )

    for engine in ("treewalk", "vm"):
        conformance = run(
            [sys.executable, "-m", "reaper", "--engine", engine,
             str(APP_ROOT / "tests" / "conformance.rpr")],
            env=env, label=f"Reaper conformance: {engine}",
        )
        if CONFORMANCE_MARKER not in conformance or "FAIL duckcut." in conformance:
            raise SystemExit(f"DuckCut Reaper conformance did not pass in {engine} mode.")
        application = run(
            [sys.executable, "-m", "reaper", "--engine", engine,
             str(APP_ROOT / "app" / "duckcut.rpr")],
            env=env, label=f"DuckCut application admission: {engine}",
        )
        if "DUCKCUT_V1:READY" not in application:
            raise SystemExit(f"DuckCut application entry did not pass in {engine} mode.")

    ffmpeg_present = bool(shutil.which("ffmpeg") and shutil.which("ffprobe"))
    contract = json.loads((APP_ROOT / "application.contract.json").read_text(encoding="utf-8"))
    manifest = {
        "schema": "dak.duckcut.source-release.v1",
        "application_id": contract["id"],
        "name": contract["name"],
        "version": contract["version"],
        "source_sha256": source_digest(),
        "reference_conformance": CONFORMANCE_MARKER,
        "treewalk_conformance": "PASS",
        "vm_conformance": "PASS",
        "python_tests": "PASS",
        "ffmpeg_integration_available": ffmpeg_present,
        "release_boundary": (
            "Verified source package only; no signed installer, native executable bundle, "
            "publisher authentication or bundled FFmpeg binaries are produced."
        ),
    }
    DIST_ROOT.mkdir(parents=True, exist_ok=True)
    (DIST_ROOT / "manifest.json").write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )
    print("\nDUCKCUT_BUILD:PASS", flush=True)
    print(f"source_sha256={manifest['source_sha256']}", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
