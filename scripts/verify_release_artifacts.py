#!/usr/bin/env python3
"""Refuse publication unless every target artifact is production-flashable and verified."""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from pathlib import Path, PurePosixPath

SHA256_RE = re.compile(r"^[a-f0-9]{64}$")


def digest(path: Path) -> str:
    value = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            value.update(chunk)
    return value.hexdigest()


def safe_artifact(root: Path, raw: str) -> Path:
    relative = PurePosixPath(raw)
    if not raw or relative.is_absolute() or ".." in relative.parts:
        raise ValueError(f"unsafe relative artifact path: {raw!r}")
    unresolved = root / Path(*relative.parts)
    if unresolved.is_symlink():
        raise ValueError(f"symlink artifact is not allowed: {raw}")
    resolved = unresolved.resolve()
    resolved.relative_to(root.resolve())
    if not resolved.is_file():
        raise ValueError(f"artifact is missing or not a regular file: {raw}")
    return resolved


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("artifact_root", type=Path)
    args = parser.parse_args(argv)
    root = args.artifact_root.resolve()
    provenance_files = sorted(root.rglob("BUILD_PROVENANCE.json"))
    if not provenance_files:
        print("ERROR: no build provenance files found; refusing release", file=sys.stderr)
        return 1

    for provenance_path in provenance_files:
        try:
            provenance = json.loads(provenance_path.read_text(encoding="utf-8"))
            target = provenance["target"]
            if (target.get("flashable") is not True or
                    target.get("support_status") != "supported" or
                    target.get("signing_policy") not in ("oem_managed", "external_hsm")):
                raise ValueError(f"target {target.get('id', '?')} is not production flashable")
            checksum_path = provenance_path.parent / "SHA256SUMS"
            if not checksum_path.is_file() or checksum_path.is_symlink():
                raise ValueError(f"missing SHA256SUMS beside {provenance_path}")
            checksums: dict[str, str] = {}
            for line in checksum_path.read_text(encoding="utf-8").splitlines():
                if not line.strip():
                    continue
                parts = line.split("  ", 1)
                if len(parts) != 2 or SHA256_RE.fullmatch(parts[0]) is None:
                    raise ValueError(f"malformed SHA256SUMS line: {line!r}")
                expected, relative = parts
                if relative in checksums:
                    raise ValueError(f"duplicate checksum path: {relative}")
                artifact = safe_artifact(provenance_path.parent, relative)
                if digest(artifact) != expected:
                    raise ValueError(f"checksum mismatch: {relative}")
                checksums[relative] = expected

            for item in provenance.get("artifacts", []):
                relative = item["path"]
                artifact = safe_artifact(provenance_path.parent, relative)
                if artifact.stat().st_size != item["size_bytes"]:
                    raise ValueError(f"provenance size mismatch: {relative}")
                if digest(artifact) != item["sha256"]:
                    raise ValueError(f"provenance SHA-256 mismatch: {relative}")
                if checksums.get(PurePosixPath(relative).as_posix()) != item["sha256"]:
                    raise ValueError(f"artifact absent or changed in SHA256SUMS: {relative}")
            if checksums.get("BUILD_PROVENANCE.json") != digest(provenance_path):
                raise ValueError("BUILD_PROVENANCE.json is absent or changed in SHA256SUMS")
        except (OSError, UnicodeError, KeyError, TypeError, ValueError, json.JSONDecodeError) as exc:
            print(f"ERROR: release artifact verification failed: {exc}", file=sys.stderr)
            return 1

    print(f"Verified {len(provenance_files)} production-flashable target artifact set(s).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
