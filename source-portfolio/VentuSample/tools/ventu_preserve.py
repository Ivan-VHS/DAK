"""Offline, non-destructive media preservation manifest and verifier.

Original inputs are read only. Copies are stored by SHA-256 under the archive
root. The manifest is portable: object paths are relative and deterministic.
"""
from __future__ import annotations
import argparse
import hashlib
import json
import os
import shutil
import tempfile
from pathlib import Path, PurePosixPath
from typing import Any

SCHEMA = "ventusample.media-preservation.v1"
MAX_FILE_BYTES = 1024 * 1024 * 1024

class PreservationError(ValueError):
    """Invalid source, archive manifest, or integrity state."""

def _safe_relative(value: str) -> str:
    path = PurePosixPath(value.replace("\\", "/"))
    if path.is_absolute() or not path.parts or any(part in {"", ".", ".."} for part in path.parts):
        raise PreservationError("manifest path must be relative and traversal-free")
    return path.as_posix()

def _media_type(path: Path, prefix: bytes) -> str:
    suffix = path.suffix.lower()
    if len(prefix) >= 12 and prefix[:4] == b"RIFF" and prefix[8:12] == b"WAVE":
        return "audio/wav"
    if prefix.startswith(b"fLaC"):
        return "audio/flac"
    if prefix.startswith(b"OggS"):
        return "application/ogg"
    if prefix.startswith(b"ID3") or (len(prefix) >= 2 and prefix[0] == 0xFF and prefix[1] & 0xE0 == 0xE0):
        return "audio/mpeg"
    if prefix.startswith(b"\x89PNG\r\n\x1a\n"):
        return "image/png"
    if prefix.startswith(b"\xff\xd8\xff"):
        return "image/jpeg"
    if prefix.startswith(b"%PDF-"):
        return "application/pdf"
    fallback = {
        ".wav":"audio/wav", ".flac":"audio/flac", ".mp3":"audio/mpeg",
        ".ogg":"audio/ogg", ".aiff":"audio/aiff", ".aif":"audio/aiff",
        ".png":"image/png", ".jpg":"image/jpeg", ".jpeg":"image/jpeg",
        ".pdf":"application/pdf", ".txt":"text/plain", ".json":"application/json",
    }
    return fallback.get(suffix, "application/octet-stream")

def _hash_file(path: Path) -> tuple[str, int, bytes]:
    digest = hashlib.sha256()
    total = 0
    prefix = b""
    with path.open("rb") as source:
        while chunk := source.read(1024 * 1024):
            total += len(chunk)
            if total > MAX_FILE_BYTES:
                raise PreservationError(f"file exceeds {MAX_FILE_BYTES} byte limit: {path.name}")
            if len(prefix) < 32:
                prefix += chunk[:32-len(prefix)]
            digest.update(chunk)
    return digest.hexdigest(), total, prefix

def create_manifest(source_root: Path, archive_root: Path, relative_paths: list[str]) -> dict[str, Any]:
    source_root = source_root.expanduser().resolve(strict=True)
    if not source_root.is_dir():
        raise PreservationError("source_root must be a directory")
    archive_root = archive_root.expanduser().resolve()
    objects_root = archive_root / "objects"
    temp_root = archive_root / "tmp"
    objects_root.mkdir(parents=True, exist_ok=True)
    temp_root.mkdir(parents=True, exist_ok=True)
    records = []
    seen = set()
    for raw in sorted(relative_paths):
        relative = _safe_relative(raw)
        if relative in seen:
            raise PreservationError(f"duplicate input path: {relative}")
        seen.add(relative)
        source = source_root.joinpath(*PurePosixPath(relative).parts)
        if source.is_symlink():
            raise PreservationError(f"symbolic links are not accepted: {relative}")
        try:
            resolved = source.resolve(strict=True)
        except OSError as error:
            raise PreservationError(f"source is missing: {relative}") from error
        if source_root not in resolved.parents or not resolved.is_file():
            raise PreservationError(f"source must be a regular file under source_root: {relative}")
        descriptor, temp_name = tempfile.mkstemp(prefix="media-", dir=temp_root)
        temp = Path(temp_name)
        digest = hashlib.sha256()
        total = 0
        prefix = b""
        try:
            with os.fdopen(descriptor, "wb") as output, resolved.open("rb") as input_file:
                while chunk := input_file.read(1024 * 1024):
                    total += len(chunk)
                    if total > MAX_FILE_BYTES:
                        raise PreservationError(f"file exceeds byte limit: {relative}")
                    if len(prefix) < 32:
                        prefix += chunk[:32-len(prefix)]
                    digest.update(chunk)
                    output.write(chunk)
                output.flush()
                os.fsync(output.fileno())
            sha = digest.hexdigest()
            object_relative = f"objects/{sha[:2]}/{sha}"
            object_path = archive_root / object_relative
            object_path.parent.mkdir(parents=True, exist_ok=True)
            if object_path.is_symlink():
                raise PreservationError("content object path is a symbolic link")
            if object_path.exists():
                existing_sha, existing_size, _ = _hash_file(object_path)
                if existing_sha != sha or existing_size != total:
                    raise PreservationError("existing content-addressed object failed fixity")
                temp.unlink(missing_ok=True)
            else:
                os.replace(temp, object_path)
            records.append({
                "path": relative, "object_path": object_relative,
                "sha256": sha, "byte_size": total,
                "media_type": _media_type(resolved, prefix),
                "source_modified": False,
            })
        finally:
            temp.unlink(missing_ok=True)
    return {
        "schema": SCHEMA,
        "version": 1,
        "preservation_mode": "content_addressed_copy",
        "source_root_label": "user_selected_source_root",
        "source_modified": False,
        "records": records,
    }

def write_manifest(manifest: dict[str, Any], destination: Path) -> None:
    destination = destination.expanduser()
    destination.parent.mkdir(parents=True, exist_ok=True)
    serialized = json.dumps(manifest, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False) + "\n"
    descriptor, name = tempfile.mkstemp(prefix=destination.name + ".", dir=destination.parent)
    temp = Path(name)
    try:
        with os.fdopen(descriptor, "w", encoding="utf-8", newline="\n") as output:
            output.write(serialized)
            output.flush()
            os.fsync(output.fileno())
        os.replace(temp, destination)
    finally:
        temp.unlink(missing_ok=True)

def verify_manifest(archive_root: Path, manifest: dict[str, Any]) -> dict[str, Any]:
    if not isinstance(manifest, dict) or manifest.get("schema") != SCHEMA or manifest.get("version") != 1:
        raise PreservationError("unsupported preservation manifest")
    records = manifest.get("records")
    if not isinstance(records, list) or len(records) > 100_000:
        raise PreservationError("records must be a bounded list")
    root = archive_root.expanduser().resolve(strict=True)
    results = []
    seen = set()
    for record in records:
        if not isinstance(record, dict) or set(record) != {
            "path", "object_path", "sha256", "byte_size", "media_type", "source_modified"
        }:
            raise PreservationError("record has missing or unknown fields")
        source_path = _safe_relative(record["path"])
        object_rel = _safe_relative(record["object_path"])
        if source_path in seen:
            raise PreservationError(f"duplicate source path: {source_path}")
        seen.add(source_path)
        expected_sha = record["sha256"]
        expected_size = record["byte_size"]
        if not isinstance(expected_sha, str) or len(expected_sha) != 64 or any(c not in "0123456789abcdef" for c in expected_sha):
            raise PreservationError("invalid SHA-256 digest")
        if isinstance(expected_size, bool) or not isinstance(expected_size, int) or not 0 <= expected_size <= MAX_FILE_BYTES:
            raise PreservationError("invalid byte_size")
        if record["source_modified"] is not False:
            raise PreservationError("source_modified must remain false")
        candidate = root.joinpath(*PurePosixPath(object_rel).parts)
        if candidate.is_symlink():
            results.append({"path":source_path,"status":"FAIL","reason":"object_is_symlink"})
            continue
        resolved = candidate.resolve()
        if root not in resolved.parents or not resolved.is_file():
            results.append({"path":source_path,"status":"FAIL","reason":"object_missing_or_outside_archive"})
            continue
        actual_sha, actual_size, _ = _hash_file(resolved)
        matches = actual_sha == expected_sha and actual_size == expected_size
        results.append({"path":source_path,"status":"PASS" if matches else "FAIL",
                        "sha256_matches":actual_sha == expected_sha,
                        "size_matches":actual_size == expected_size})
    return {"schema":SCHEMA,"valid":all(item["status"] == "PASS" for item in results),
            "checked":len(results),"results":results}

def preserve_media(
    source_root: Path,
    archive_root: Path,
    relative_paths: list[str],
    manifest_destination: Path,
    *,
    verify: bool = True,
) -> dict[str, Any]:
    """Run a complete offline preservation pass with one call.

    The workflow validates disjoint source/archive roots, creates
    content-addressed copies, atomically writes a portable manifest, and
    optionally verifies every archived object before reporting integrity.
    The original source tree is never used as an output location.
    """
    if not isinstance(verify, bool):
        raise TypeError("verify must be a boolean")
    source = source_root.expanduser().resolve(strict=True)
    if not source.is_dir():
        raise PreservationError("source_root must be a directory")

    archive = archive_root.expanduser().resolve()
    manifest_path = manifest_destination.expanduser().resolve()
    if archive == source or source in archive.parents:
        raise PreservationError("archive_root must not be inside source_root")
    if manifest_path == source or source in manifest_path.parents:
        raise PreservationError("manifest destination must not be inside source_root")

    manifest = create_manifest(source, archive, relative_paths)
    write_manifest(manifest, manifest_path)

    verification = verify_manifest(archive, manifest) if verify else None
    verified = verification["valid"] if verification is not None else None
    return {
        "schema": "ventusample.preservation-run.v1",
        "source_modified": False,
        "archive_root": archive.as_posix(),
        "manifest_path": manifest_path.as_posix(),
        "record_count": len(manifest["records"]),
        "verification_requested": verify,
        "verified": verified,
        "integrity": (
            "verified" if verified is True
            else "failed" if verified is False
            else "not_requested"
        ),
        "verification": verification,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="ventu-preserve")
    sub = parser.add_subparsers(dest="command", required=True)
    create = sub.add_parser("create")
    create.add_argument("--source-root", required=True, type=Path)
    create.add_argument("--archive-root", required=True, type=Path)
    create.add_argument("--manifest", required=True, type=Path)
    create.add_argument("paths", nargs="+")
    verify = sub.add_parser("verify")
    verify.add_argument("--archive-root", required=True, type=Path)
    verify.add_argument("--manifest", required=True, type=Path)
    args = parser.parse_args(argv)
    try:
        if args.command == "create":
            report = create_manifest(args.source_root, args.archive_root, args.paths)
            write_manifest(report, args.manifest)
            result = {"created":True,"records":len(report["records"]),"manifest":str(args.manifest)}
        else:
            data = json.loads(args.manifest.read_text(encoding="utf-8"))
            result = verify_manifest(args.archive_root, data)
        print(json.dumps(result, ensure_ascii=False, sort_keys=True))
        return 0 if result.get("valid", result.get("created", False)) else 2
    except (OSError, json.JSONDecodeError, PreservationError) as error:
        parser.exit(2, f"ventu-preserve: {error}\n")

if __name__ == "__main__":
    raise SystemExit(main())

