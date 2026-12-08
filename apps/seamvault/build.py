"""Build and verify the Seamvault Reaper source package."""

from __future__ import annotations

import hashlib
import json
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
REPO = ROOT.parents[1]
DIST = ROOT / "dist"
MARKER = "SEAMVAULT_V1:PASS"
SOURCES = [
    ROOT / "core" / "pact_core.rpr",
    ROOT / "core" / "vault_ledger.rpr",
    ROOT / "shell" / "desktop_shell.rpr",
    ROOT / "shell" / "mobile_shell.rpr",
    ROOT / "app" / "seamvault.rpr",
    ROOT / "tests" / "conformance.rpr",
]


def run_reaper(arguments: list[str], source: Path) -> str:
    env = os.environ.copy()
    runtime_path = env.get("REAPER_PYTHONPATH", str(REPO / "projects" / "reaper"))
    existing = env.get("PYTHONPATH", "")
    env["PYTHONPATH"] = os.pathsep.join(part for part in (runtime_path, existing) if part)
    command = [sys.executable, "-m", "reaper", *arguments, str(source)]
    result = subprocess.run(
        command, cwd=REPO, env=env, capture_output=True, text=True, check=False
    )
    if result.returncode:
        raise RuntimeError(
            f"Reaper failed for {source.relative_to(REPO)} "
            f"with arguments {arguments}:\n{result.stderr}\n{result.stdout}"
        )
    return result.stdout


def require_marker(output: str, source: Path) -> None:
    if MARKER not in output or "FAIL seamvault." in output:
        raise RuntimeError(
            f"Missing or failed conformance marker in {source.relative_to(REPO)}:\n{output}"
        )


def require_parity(reference: str, vm: str, source: Path) -> None:
    def markers(output: str) -> list[str]:
        return sorted(
            line.strip()
            for line in output.splitlines()
            if line.strip().startswith(("PASS seamvault.", "FAIL seamvault.", "SEAMVAULT_V1:"))
        )

    if markers(reference) != markers(vm):
        raise RuntimeError(
            f"Reference/VM conformance markers differ for {source.relative_to(REPO)}:\n"
            f"reference={markers(reference)}\nvm={markers(vm)}"
        )


def main() -> int:
    for source in SOURCES:
        if not source.is_file():
            raise SystemExit(f"Missing Seamvault source: {source}")
        run_reaper(["--check"], source)

    fixture = ROOT / "tests" / "conformance.rpr"
    reference_output = run_reaper([], fixture)
    vm_output = run_reaper(["--engine", "vm"], fixture)
    require_marker(reference_output, fixture)
    require_marker(vm_output, fixture)
    require_parity(reference_output, vm_output, fixture)

    entry = ROOT / "app" / "seamvault.rpr"
    entry_reference = run_reaper([], entry)
    entry_vm = run_reaper(["--engine", "vm"], entry)
    require_marker(entry_reference, entry)
    require_marker(entry_vm, entry)
    require_parity(entry_reference, entry_vm, entry)

    digest = hashlib.sha256()
    for source in SOURCES:
        digest.update(source.relative_to(REPO).as_posix().encode("utf-8"))
        digest.update(b"\0")
        digest.update(source.read_bytes())
        digest.update(b"\0")
    manifest = {
        "product": "Seamvault",
        "version": "1.0.0",
        "release_code": "SV-100-OMEGA",
        "maturity": "partial",
        "entry": entry.relative_to(REPO).as_posix(),
        "sources": [path.relative_to(REPO).as_posix() for path in SOURCES],
        "source_sha256": digest.hexdigest().upper(),
        "reference_conformance": MARKER,
        "vm_conformance": MARKER,
        "reference_vm_parity": True,
        "capsule_authentication": False,
        "native_binary": False,
        "generated_at": None,
    }
    DIST.mkdir(parents=True, exist_ok=True)
    (DIST / "manifest.json").write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )
    print(f"SEAMVAULT_BUILD:PASS source_sha256={manifest['source_sha256']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
