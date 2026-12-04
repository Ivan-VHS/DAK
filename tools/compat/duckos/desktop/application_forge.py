"""Confined, approval-gated materialization of Reaper Application Forge scaffolds."""
from __future__ import annotations

import hashlib
import os
import re
import shutil
import tempfile
import uuid
from pathlib import Path
from typing import Any

MAX_FILES = 2048
MAX_TOTAL_BYTES = 8 * 1024 * 1024
MAX_FILE_BYTES = 1024 * 1024
_NAME_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$")
_DIGEST_RE = re.compile(r"^[0-9a-f]{64}$")


class ScaffoldMaterializationError(ValueError):
    """Raised when a scaffold is invalid or explicit write approval is absent."""


def _validated_relative_path(value: Any) -> tuple[str, ...]:
    if not isinstance(value, str) or not value or len(value) > 512:
        raise ScaffoldMaterializationError("generated file path must be a non-empty relative POSIX path")
    if value.startswith(("/", "\\")) or "\\" in value or re.match(r"^[A-Za-z]:", value):
        raise ScaffoldMaterializationError("generated file path must be a relative POSIX path")
    parts = tuple(value.split("/"))
    if any(part in {"", ".", ".."} for part in parts):
        raise ScaffoldMaterializationError("generated file path contains an unsafe path component")
    if any(any(ord(char) < 32 for char in part) for part in parts):
        raise ScaffoldMaterializationError("generated file path contains a control character")
    return parts


def materialize_scaffold(
    scaffold: dict[str, Any],
    workspace_parent: str | Path,
    *,
    workspace_name: str,
    approved: bool = False,
) -> dict[str, Any]:
    """Publish a verified scaffold as a new workspace directory.

    The entire tree is built in a private sibling staging directory. A final
    same-filesystem directory rename publishes it only after all files pass
    validation and have been fsynced. Existing workspaces are never replaced.
    """
    if approved is not True:
        raise ScaffoldMaterializationError("explicit --approve-write approval is required")
    if not isinstance(scaffold, dict) or scaffold.get("schema") != "reaper.application-forge.scaffold.v1":
        raise ScaffoldMaterializationError("only a Reaper Application Forge scaffold can be materialized")
    if not isinstance(workspace_name, str) or not _NAME_RE.fullmatch(workspace_name) or workspace_name in {".", ".."}:
        raise ScaffoldMaterializationError("workspace name must be a simple 1-64 character folder name")
    try:
        parent = Path(workspace_parent).expanduser().resolve(strict=True)
    except OSError as error:
        raise ScaffoldMaterializationError(f"workspace parent does not exist: {error}") from error
    if not parent.is_dir():
        raise ScaffoldMaterializationError("workspace parent must be an existing directory")

    files = scaffold.get("files")
    if not isinstance(files, list) or not 1 <= len(files) <= MAX_FILES:
        raise ScaffoldMaterializationError(f"scaffold files must contain 1..{MAX_FILES} entries")
    validated: list[tuple[tuple[str, ...], bytes, str]] = []
    seen: set[str] = set()
    total_bytes = 0
    for index, item in enumerate(files):
        if not isinstance(item, dict):
            raise ScaffoldMaterializationError(f"scaffold file {index} must be an object")
        parts = _validated_relative_path(item.get("path"))
        relative = "/".join(parts)
        if relative in seen:
            raise ScaffoldMaterializationError(f"duplicate generated file path: {relative}")
        seen.add(relative)
        content = item.get("content")
        digest = item.get("sha256")
        if not isinstance(content, str):
            raise ScaffoldMaterializationError(f"generated file {relative} content must be text")
        if not isinstance(digest, str) or not _DIGEST_RE.fullmatch(digest):
            raise ScaffoldMaterializationError(f"generated file {relative} has an invalid SHA-256 digest")
        encoded = content.encode("utf-8")
        if len(encoded) > MAX_FILE_BYTES:
            raise ScaffoldMaterializationError(f"generated file {relative} exceeds {MAX_FILE_BYTES} bytes")
        actual_digest = hashlib.sha256(encoded).hexdigest()
        if actual_digest != digest:
            raise ScaffoldMaterializationError(f"generated file {relative} failed SHA-256 verification")
        total_bytes += len(encoded)
        if total_bytes > MAX_TOTAL_BYTES:
            raise ScaffoldMaterializationError(f"scaffold exceeds {MAX_TOTAL_BYTES} total bytes")
        validated.append((parts, encoded, actual_digest))

    stage: Path | None = None
    try:
        stage = Path(tempfile.mkdtemp(prefix=f".{workspace_name}.forge-stage-", dir=parent))
        for parts, encoded, _digest in validated:
            destination = stage.joinpath(*parts)
            destination.parent.mkdir(parents=True, exist_ok=True)
            flags = os.O_WRONLY | os.O_CREAT | os.O_EXCL
            if hasattr(os, "O_NOFOLLOW"):
                flags |= os.O_NOFOLLOW
            descriptor = os.open(destination, flags, 0o600)
            with os.fdopen(descriptor, "wb") as stream:
                stream.write(encoded)
                stream.flush()
                os.fsync(stream.fileno())

        published: Path | None = None
        for _attempt in range(8):
            candidate = parent / f"{workspace_name}-{uuid.uuid4().hex[:8]}"
            if candidate.exists() or candidate.is_symlink():
                continue
            try:
                os.rename(stage, candidate)
                published = candidate
                stage = None
                break
            except FileExistsError:
                continue
        if published is None:
            raise ScaffoldMaterializationError("could not allocate a unique output workspace name")

        return {
            "schema": "dakos.application-forge.materialization.v1",
            "workspace_path": str(published),
            "file_count": len(validated),
            "total_bytes": total_bytes,
            "files": [
                {"path": "/".join(parts), "sha256": digest, "bytes": len(encoded)}
                for parts, encoded, digest in validated
            ],
            "publish_mode": "staged-and-atomically-renamed",
            "approval": "explicit-user-confirmed",
            "generated_code_executed": False,
            "existing_workspace_overwritten": False,
        }
    except OSError as error:
        raise ScaffoldMaterializationError(f"could not materialize scaffold: {error}") from error
    finally:
        if stage is not None:
            shutil.rmtree(stage, ignore_errors=True)
