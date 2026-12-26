"""Stamp a DuckCut source release after the complete build gate passes."""
from __future__ import annotations

import hashlib
import json
from pathlib import Path

APP_ROOT = Path(__file__).resolve().parent
MANIFEST_PATH = APP_ROOT / "dist" / "manifest.json"
RELEASE_CODE = "DUCKCUT-010-OMEGA"


def main() -> int:
    if not MANIFEST_PATH.is_file():
        raise SystemExit("Run build.py before release.py.")
    manifest = json.loads(MANIFEST_PATH.read_text(encoding="utf-8"))
    if manifest.get("version") != "0.1.0" or manifest.get("application_id") != "duckcut-workbench":
        raise SystemExit("Unsupported DuckCut release manifest.")
    if manifest.get("reference_conformance") != "DUCKCUT_V1:PASS":
        raise SystemExit("Reaper conformance is missing.")
    if manifest.get("treewalk_conformance") != "PASS" or manifest.get("vm_conformance") != "PASS":
        raise SystemExit("Both Reaper execution engines must pass before release.")
    if manifest.get("python_tests") != "PASS":
        raise SystemExit("Python test suite is missing.")
    seal_source = RELEASE_CODE + ":" + manifest["source_sha256"]
    manifest["release_code"] = RELEASE_CODE
    manifest["release_seal"] = hashlib.sha256(seal_source.encode("utf-8")).hexdigest()[:20].upper()
    manifest["release_status"] = "source-package-verified"
    manifest["release_authenticity"] = "SHA-256 consistency seal only; not a digital signature"
    MANIFEST_PATH.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"DUCKCUT_RELEASE:PASS code={RELEASE_CODE} seal={manifest['release_seal']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
