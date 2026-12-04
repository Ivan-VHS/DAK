"""Stamp the verified Seamvault source release manifest."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path

DIST = Path(__file__).resolve().parent / "dist"
RELEASE_CODE = "SV-100-OMEGA"


def main() -> int:
    manifest_path = DIST / "manifest.json"
    if not manifest_path.is_file():
        raise SystemExit("Run build.py before release.py.")
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    if manifest.get("version") != "1.0.0" or manifest.get("release_code") != RELEASE_CODE:
        raise SystemExit("Unsupported Seamvault release train.")
    if manifest.get("reference_conformance") != "SEAMVAULT_V1:PASS":
        raise SystemExit("Reference runtime conformance is missing.")
    if manifest.get("vm_conformance") != "SEAMVAULT_V1:PASS":
        raise SystemExit("VM conformance is missing.")
    payload = RELEASE_CODE + ":" + manifest["source_sha256"]
    seal = hashlib.sha256(payload.encode("utf-8")).hexdigest()[:16].upper()
    manifest["release_seal"] = seal
    manifest["release_status"] = "source-package-verified"
    manifest["release_boundary"] = (
        "No native binary, publisher signature, capsule author authentication or cloud sync is produced."
    )
    manifest_path.write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )
    print(f"SEAMVAULT_RELEASE:PASS code={RELEASE_CODE} seal={seal}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
