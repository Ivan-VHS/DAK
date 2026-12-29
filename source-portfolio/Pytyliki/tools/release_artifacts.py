"""Reproducible release artifact inventory and integrity verifier.

The manifest contains relative paths, stable metadata and SHA-256 digests only.
It intentionally excludes timestamps, absolute paths and environment secrets.
"""
from __future__ import annotations

import argparse
from dataclasses import asdict, dataclass
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import stat
import tempfile
from typing import Iterable, Mapping, Sequence

SCHEMA = "pytyliki.release-artifacts.v1"
DEFAULT_MAX_FILES = 20_000
DEFAULT_MAX_FILE_BYTES = 2 * 1024 * 1024 * 1024
DEFAULT_MAX_TOTAL_BYTES = 20 * 1024 * 1024 * 1024
HASH_CHUNK_BYTES = 1024 * 1024


class ArtifactError(ValueError):
    """A release artifact set is unsafe, inconsistent or too large."""


@dataclass(frozen=True, slots=True)
class ArtifactPolicy:
    max_files: int = DEFAULT_MAX_FILES
    max_file_bytes: int = DEFAULT_MAX_FILE_BYTES
    max_total_bytes: int = DEFAULT_MAX_TOTAL_BYTES
    reject_symlinks: bool = True
    include_hidden: bool = False

    def __post_init__(self) -> None:
        for field_name in ("max_files", "max_file_bytes", "max_total_bytes"):
            value = getattr(self, field_name)
            if type(value) is not int or value <= 0:
                raise ArtifactError(f"{field_name} must be a positive integer")


@dataclass(frozen=True, slots=True)
class ArtifactRecord:
    path: str
    sha256: str
    byte_size: int
    executable: bool
    media_type: str

    def to_dict(self) -> dict[str, object]:
        return asdict(self)


@dataclass(frozen=True, slots=True)
class ArtifactManifest:
    schema: str
    project: str
    source_revision: str
    target: str
    toolchain: Mapping[str, str]
    artifacts: tuple[ArtifactRecord, ...]
    total_bytes: int
    artifact_set_sha256: str

    def to_dict(self) -> dict[str, object]:
        return {
            "schema": self.schema,
            "project": self.project,
            "source_revision": self.source_revision,
            "target": self.target,
            "toolchain": dict(sorted(self.toolchain.items())),
            "total_bytes": self.total_bytes,
            "artifact_set_sha256": self.artifact_set_sha256,
            "artifacts": [item.to_dict() for item in self.artifacts],
        }


@dataclass(frozen=True, slots=True)
class VerificationReport:
    valid: bool
    missing: tuple[str, ...]
    unexpected: tuple[str, ...]
    changed: tuple[str, ...]
    errors: tuple[str, ...]

    def to_dict(self) -> dict[str, object]:
        return {
            "valid": self.valid,
            "missing": list(self.missing),
            "unexpected": list(self.unexpected),
            "changed": list(self.changed),
            "errors": list(self.errors),
        }


def _text(value: object, field_name: str, limit: int = 256) -> str:
    if not isinstance(value, str):
        raise ArtifactError(f"{field_name} must be text")
    result = value.strip()
    if not result or len(result) > limit or "\x00" in result:
        raise ArtifactError(f"{field_name} must contain 1..{limit} characters")
    if any(ord(char) < 0x20 for char in result):
        raise ArtifactError(f"{field_name} contains a control character")
    return result


def _safe_relative(path: str) -> str:
    if not path or "\\" in path or path.startswith("/") or "\x00" in path:
        raise ArtifactError("artifact path must be relative POSIX path")
    candidate = PurePosixPath(path)
    if any(part in {"", ".", ".."} for part in candidate.parts):
        raise ArtifactError("artifact path contains an unsafe component")
    if candidate.as_posix() != path:
        raise ArtifactError("artifact path is not normalized")
    return path


def _canonical_json(value: object) -> bytes:
    try:
        return json.dumps(
            value, ensure_ascii=False, sort_keys=True,
            separators=(",", ":"), allow_nan=False,
        ).encode("utf-8")
    except (TypeError, ValueError) as exc:
        raise ArtifactError(f"manifest is not canonical JSON: {exc}") from exc


def _hash_file(path: Path, expected_size: int) -> str:
    digest = hashlib.sha256()
    read = 0
    try:
        with path.open("rb") as source:
            while True:
                chunk = source.read(HASH_CHUNK_BYTES)
                if not chunk:
                    break
                read += len(chunk)
                if read > expected_size:
                    raise ArtifactError(f"file grew while being hashed: {path.name}")
                digest.update(chunk)
    except OSError as exc:
        raise ArtifactError(f"cannot read artifact {path.name}: {exc}") from exc
    if read != expected_size:
        raise ArtifactError(f"file size changed while being hashed: {path.name}")
    return digest.hexdigest()


def _media_type(path: str) -> str:
    suffix = PurePosixPath(path).suffix.lower()
    known = {
        ".exe": "application/vnd.microsoft.portable-executable",
        ".dll": "application/vnd.microsoft.portable-executable",
        ".sys": "application/vnd.microsoft.portable-executable",
        ".so": "application/x-elf",
        ".elf": "application/x-elf",
        ".a": "application/x-archive",
        ".lib": "application/x-archive",
        ".zip": "application/zip",
        ".tar": "application/x-tar",
        ".gz": "application/gzip",
        ".json": "application/json",
        ".txt": "text/plain",
        ".md": "text/markdown",
        ".pdf": "application/pdf",
    }
    return known.get(suffix, "application/octet-stream")


def _walk_files(root: Path, policy: ArtifactPolicy) -> tuple[Path, ...]:
    result: list[Path] = []
    visited: set[tuple[int, int]] = set()

    def visit(directory: Path) -> None:
        try:
            metadata = directory.stat(follow_symlinks=False)
            identity = (metadata.st_dev, metadata.st_ino)
            if identity in visited:
                raise ArtifactError(f"directory cycle or alias detected: {directory.name}")
            visited.add(identity)
            entries = sorted(os.scandir(directory), key=lambda entry: entry.name.casefold())
        except OSError as exc:
            raise ArtifactError(f"cannot inspect release directory {directory.name}: {exc}") from exc

        for entry in entries:
            if not policy.include_hidden and entry.name.startswith("."):
                continue
            path = Path(entry.path)
            if entry.is_symlink():
                if policy.reject_symlinks:
                    raise ArtifactError(f"release tree contains a symbolic link: {entry.name}")
                continue
            if entry.is_dir(follow_symlinks=False):
                visit(path)
            elif entry.is_file(follow_symlinks=False):
                result.append(path)
                if len(result) > policy.max_files:
                    raise ArtifactError("release artifact count exceeds configured limit")

    visit(root)
    return tuple(result)


def collect_artifacts(
    root: str | Path,
    *,
    project: str,
    source_revision: str,
    target: str,
    toolchain: Mapping[str, str],
    policy: ArtifactPolicy = ArtifactPolicy(),
) -> ArtifactManifest:
    """Inventory one build output directory without following links."""
    root_path = Path(root).expanduser()
    try:
        resolved_root = root_path.resolve(strict=True)
    except OSError as exc:
        raise ArtifactError(f"release root does not exist: {exc}") from exc
    if not resolved_root.is_dir():
        raise ArtifactError("release root must be a directory")

    project_value = _text(project, "project", 128)
    revision_value = _text(source_revision, "source_revision", 128)
    target_value = _text(target, "target", 128)
    if not isinstance(toolchain, Mapping):
        raise ArtifactError("toolchain must be a mapping")
    normalized_toolchain: dict[str, str] = {}
    for key, value in toolchain.items():
        normalized_toolchain[_text(key, "toolchain key", 64)] = _text(
            value, "toolchain value", 128
        )

    records: list[ArtifactRecord] = []
    total_bytes = 0
    normalized_paths: set[str] = set()
    for absolute in _walk_files(resolved_root, policy):
        try:
            relative = absolute.relative_to(resolved_root).as_posix()
            relative = _safe_relative(relative)
            metadata = absolute.stat(follow_symlinks=False)
        except (OSError, ValueError) as exc:
            raise ArtifactError(f"artifact path cannot be normalized: {exc}") from exc
        if relative.casefold() in normalized_paths:
            raise ArtifactError(f"case-insensitive artifact path collision: {relative}")
        normalized_paths.add(relative.casefold())
        if not stat.S_ISREG(metadata.st_mode):
            raise ArtifactError(f"artifact is not a regular file: {relative}")
        if metadata.st_size > policy.max_file_bytes:
            raise ArtifactError(f"artifact exceeds per-file size limit: {relative}")
        total_bytes += metadata.st_size
        if total_bytes > policy.max_total_bytes:
            raise ArtifactError("release artifact set exceeds total byte limit")
        records.append(ArtifactRecord(
            path=relative,
            sha256=_hash_file(absolute, metadata.st_size),
            byte_size=metadata.st_size,
            executable=bool(metadata.st_mode & 0o111),
            media_type=_media_type(relative),
        ))

    records.sort(key=lambda item: item.path)
    if not records:
        raise ArtifactError("release artifact set is empty")
    identity = {
        "schema": SCHEMA,
        "project": project_value,
        "source_revision": revision_value,
        "target": target_value,
        "toolchain": dict(sorted(normalized_toolchain.items())),
        "artifacts": [item.to_dict() for item in records],
    }
    digest = hashlib.sha256(_canonical_json(identity)).hexdigest()
    return ArtifactManifest(
        schema=SCHEMA,
        project=project_value,
        source_revision=revision_value,
        target=target_value,
        toolchain=dict(sorted(normalized_toolchain.items())),
        artifacts=tuple(records),
        total_bytes=total_bytes,
        artifact_set_sha256=digest,
    )


def write_manifest(destination: str | Path, manifest: ArtifactManifest) -> None:
    """Write canonical JSON using an atomic replacement in the destination directory."""
    path = Path(destination).expanduser()
    path.parent.mkdir(parents=True, exist_ok=True)
    payload = _canonical_json(manifest.to_dict()) + b"\n"
    descriptor, temporary_name = tempfile.mkstemp(
        prefix=f".{path.name}.", suffix=".tmp", dir=str(path.parent)
    )
    temporary = Path(temporary_name)
    try:
        with os.fdopen(descriptor, "wb") as output:
            output.write(payload)
            output.flush()
            os.fsync(output.fileno())
        os.replace(temporary, path)
    except BaseException:
        temporary.unlink(missing_ok=True)
        raise


def load_manifest(source: str | Path) -> dict[str, object]:
    path = Path(source).expanduser()
    try:
        size = path.stat().st_size
        if size <= 0 or size > 32 * 1024 * 1024:
            raise ArtifactError("manifest file size is outside configured bounds")
        raw = path.read_bytes()
        value = json.loads(raw.decode("utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise ArtifactError(f"cannot decode artifact manifest: {exc}") from exc
    if not isinstance(value, dict) or value.get("schema") != SCHEMA:
        raise ArtifactError("unsupported release artifact manifest schema")
    return value


def verify_artifacts(
    root: str | Path,
    manifest: Mapping[str, object],
    *,
    policy: ArtifactPolicy = ArtifactPolicy(),
) -> VerificationReport:
    """Compare current files against an expected manifest; never modify the tree."""
    errors: list[str] = []
    expected: dict[str, Mapping[str, object]] = {}
    raw_entries = manifest.get("artifacts")
    if manifest.get("schema") != SCHEMA or not isinstance(raw_entries, list):
        raise ArtifactError("manifest has an unsupported schema or malformed artifact list")
    for item in raw_entries:
        if not isinstance(item, dict):
            raise ArtifactError("artifact manifest entry must be an object")
        relative = _safe_relative(item.get("path") if isinstance(item.get("path"), str) else "")
        if relative in expected:
            raise ArtifactError(f"manifest repeats artifact path: {relative}")
        digest = item.get("sha256")
        size = item.get("byte_size")
        if not isinstance(digest, str) or len(digest) != 64:
            raise ArtifactError(f"manifest has invalid digest for {relative}")
        if type(size) is not int or size < 0:
            raise ArtifactError(f"manifest has invalid byte size for {relative}")
        expected[relative] = item

    root_path = Path(root).expanduser().resolve(strict=True)
    actual_paths: set[str] = set()
    changed: list[str] = []
    for absolute in _walk_files(root_path, policy):
        relative = _safe_relative(absolute.relative_to(root_path).as_posix())
        actual_paths.add(relative)
        item = expected.get(relative)
        if item is None:
            continue
        try:
            metadata = absolute.stat(follow_symlinks=False)
            if not stat.S_ISREG(metadata.st_mode):
                errors.append(f"not a regular file: {relative}")
                continue
            if metadata.st_size > policy.max_file_bytes:
                errors.append(f"file exceeds size limit: {relative}")
                continue
            actual_digest = _hash_file(absolute, metadata.st_size)
            if metadata.st_size != item["byte_size"] or actual_digest != item["sha256"]:
                changed.append(relative)
        except (OSError, ArtifactError) as exc:
            errors.append(f"{relative}: {exc}")

    missing = tuple(sorted(set(expected) - actual_paths))
    unexpected = tuple(sorted(actual_paths - set(expected)))
    changed_values = tuple(sorted(changed))
    return VerificationReport(
        valid=not (missing or unexpected or changed_values or errors),
        missing=missing,
        unexpected=unexpected,
        changed=changed_values,
        errors=tuple(errors),
    )


def _parse_toolchain(values: Sequence[str]) -> dict[str, str]:
    result: dict[str, str] = {}
    for value in values:
        if "=" not in value:
            raise ArtifactError("toolchain values must use KEY=VALUE")
        key, item = value.split("=", 1)
        key = _text(key, "toolchain key", 64)
        item = _text(item, "toolchain value", 128)
        if key in result:
            raise ArtifactError(f"toolchain key is repeated: {key}")
        result[key] = item
    return result


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", required=True, help="Build output directory")
    parser.add_argument("--project", default="Pytyliki")
    parser.add_argument("--revision", required=True, help="Source commit or revision")
    parser.add_argument("--target", required=True, help="Build target triple or platform label")
    parser.add_argument("--toolchain", action="append", default=[], metavar="KEY=VALUE")
    parser.add_argument("--output", required=True, help="Output manifest path")
    parser.add_argument("--verify", action="store_true", help="Verify output against existing manifest")
    args = parser.parse_args(argv)
    try:
        if args.verify:
            report = verify_artifacts(args.root, load_manifest(args.output))
            print(json.dumps(report.to_dict(), ensure_ascii=False, indent=2))
            return 0 if report.valid else 1
        manifest = collect_artifacts(
            args.root,
            project=args.project,
            source_revision=args.revision,
            target=args.target,
            toolchain=_parse_toolchain(args.toolchain),
        )
        write_manifest(args.output, manifest)
        print(json.dumps(manifest.to_dict(), ensure_ascii=False, indent=2))
        return 0
    except ArtifactError as exc:
        print(f"artifact error: {exc}")
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
