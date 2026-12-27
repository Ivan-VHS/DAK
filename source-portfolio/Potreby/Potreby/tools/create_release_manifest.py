#!/usr/bin/env python3
"""Create and verify a deterministic, file-hash-bound Potreby release manifest."""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from pathlib import Path, PurePosixPath
from typing import Any

SCHEMA = "potreby.release.v1"
VERSION_RE = re.compile(r"^v?\d+\.\d+\.\d+(?:[+-][0-9A-Za-z.-]+)?$")
COMMIT_RE = re.compile(r"^(?:[0-9a-f]{40}|[0-9a-f]{64})$")


class ManifestError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def safe_relative_path(value: str) -> bool:
    path = PurePosixPath(value)
    return bool(value) and not path.is_absolute() and ".." not in path.parts and "\\" not in value


def inventory(directory: Path, manifest_name: str) -> list[dict[str, Any]]:
    files: list[dict[str, Any]] = []
    root = directory.resolve()
    for path in sorted(directory.rglob("*")):
        if path.name == manifest_name and path.is_file() and not path.is_symlink():
            continue
        if path.is_symlink():
            raise ManifestError(f"release package must not contain symlinks: {path}")
        if not path.is_file():
            continue
        try:
            path.resolve(strict=True).relative_to(root)
        except (OSError, ValueError) as error:
            raise ManifestError(f"release path escapes package root: {path}") from error
        relative = path.relative_to(directory).as_posix()
        if not safe_relative_path(relative):
            raise ManifestError(f"unsafe release path: {relative}")
        files.append({"path": relative, "size": path.stat().st_size, "sha256": sha256_file(path)})
    if not files:
        raise ManifestError("release directory contains no files")
    return files


def create_manifest(directory: Path, version: str, commit: str,
                    platform: str, compiler: str, manifest_name: str,
                    ref: str = "refs/heads/main") -> dict[str, Any]:
    if not VERSION_RE.fullmatch(version):
        raise ManifestError("version must be a semantic version, optionally v-prefixed")
    if not COMMIT_RE.fullmatch(commit):
        raise ManifestError("source commit must be a 40- or 64-character lowercase hex ID")
    if platform != "linux-x86_64":
        raise ManifestError("this release manifest schema currently accepts linux-x86_64 only")
    if not compiler.strip() or not ref.startswith(("refs/heads/", "refs/tags/")):
        raise ManifestError("compiler and a branch/tag source ref are required")
    return {
        "schema": SCHEMA,
        "project": "Potreby",
        "version": version.removeprefix("v"),
        "source": {
            "repository": "Ivan-VHS/Potreby",
            "ref": ref,
            "commit": commit,
        },
        "build": {"platform": platform, "compiler": compiler, "configuration": "Release"},
        "files": inventory(directory, manifest_name),
    }


def validate_manifest(directory: Path, manifest_path: Path) -> None:
    try:
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise ManifestError(f"cannot read manifest: {error}") from error
    if not isinstance(manifest, dict) or manifest.get("schema") != SCHEMA:
        raise ManifestError("unexpected release manifest schema")
    if manifest.get("project") != "Potreby":
        raise ManifestError("manifest project must be Potreby")
    if not VERSION_RE.fullmatch(str(manifest.get("version", ""))):
        raise ManifestError("manifest version is invalid")
    source = manifest.get("source")
    if not isinstance(source, dict) or source.get("repository") != "Ivan-VHS/Potreby":
        raise ManifestError("manifest source repository is invalid")
    if not str(source.get("ref", "")).startswith(("refs/heads/", "refs/tags/")):
        raise ManifestError("manifest source ref is invalid")
    if not COMMIT_RE.fullmatch(str(source.get("commit", ""))):
        raise ManifestError("manifest source commit is invalid")
    build = manifest.get("build")
    if (not isinstance(build, dict) or build.get("configuration") != "Release" or
            build.get("platform") != "linux-x86_64" or
            not isinstance(build.get("compiler"), str) or not build["compiler"].strip()):
        raise ManifestError("manifest build metadata is invalid for a Linux x86_64 Release")
    listed = manifest.get("files")
    if not isinstance(listed, list) or not listed:
        raise ManifestError("manifest file inventory must be a non-empty array")

    expected = inventory(directory, manifest_path.name)
    if listed != expected:
        raise ManifestError("release file inventory, sizes or SHA-256 digests do not match")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--directory", type=Path, required=True)
    parser.add_argument("--manifest", type=Path, default=Path("RELEASE-MANIFEST.json"))
    parser.add_argument("--version")
    parser.add_argument("--commit")
    parser.add_argument("--platform")
    parser.add_argument("--compiler")
    parser.add_argument("--ref", default="refs/heads/main")
    parser.add_argument("--verify", action="store_true")
    args = parser.parse_args()
    directory = args.directory.resolve()
    manifest_path = args.manifest if args.manifest.is_absolute() else directory / args.manifest
    try:
        if args.verify:
            validate_manifest(directory, manifest_path)
        else:
            required = (args.version, args.commit, args.platform, args.compiler)
            if any(value is None for value in required):
                parser.error("--version, --commit, --platform and --compiler are required")
            manifest = create_manifest(directory, args.version, args.commit,
                                       args.platform, args.compiler, manifest_path.name, args.ref)
            manifest_path.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
                                     encoding="utf-8")
            validate_manifest(directory, manifest_path)
    except (OSError, ManifestError) as error:
        print(f"release manifest error: {error}", file=sys.stderr)
        return 1
    print(f"Potreby release manifest {'verified' if args.verify else 'created'}: {manifest_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
