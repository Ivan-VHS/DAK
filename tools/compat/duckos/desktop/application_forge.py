"""Confined, approval-gated materialization of Reaper Application Forge scaffolds."""
from __future__ import annotations

import hashlib
import os
import re
import shutil
import json
import subprocess
import tempfile
import uuid
from pathlib import Path
from typing import Any

MAX_FILES = 2048
MAX_TOTAL_BYTES = 8 * 1024 * 1024
MAX_FILE_BYTES = 1024 * 1024
MAX_EVIDENCE_MANIFEST_BYTES = 4 * 1024 * 1024
MAX_EVIDENCE_FILES = 8192
MAX_EVIDENCE_FILE_BYTES = 64 * 1024 * 1024
MAX_EVIDENCE_TOTAL_BYTES = 256 * 1024 * 1024
_ALLOWED_ARTIFACT_KINDS = {"contract", "source", "test", "docs", "ci", "build", "package"}
_ALLOWED_CHECK_KINDS = {"test", "build", "security", "performance", "accessibility", "offline", "package", "static-analysis"}
_ALLOWED_OUTCOMES = {"passed", "failed", "skipped", "unknown"}
_COMMIT_RE = re.compile(r"^[0-9a-f]{40}$")
_ID_RE = re.compile(r"^[a-z][a-z0-9._-]{0,63}$")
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


def scan_workspace(
    workspace_root: str | Path,
    *,
    evidence_manifest: str = ".reaper/application-forge-evidence.json",
) -> dict[str, Any]:
    """Build an inventory from a local Git workspace and its explicit evidence map.

    File hashes are recomputed from disk. CI/check records are accepted only as
    caller-reported metadata and remain unattested until a trusted verifier is
    integrated. The scanner is read-only and never follows symlinks.
    """
    root_input = Path(workspace_root).expanduser()
    if root_input.is_symlink():
        raise ScaffoldMaterializationError("workspace root must not be a symbolic link")
    try:
        root = root_input.resolve(strict=True)
    except OSError as error:
        raise ScaffoldMaterializationError(f"workspace root does not exist: {error}") from error
    if not root.is_dir():
        raise ScaffoldMaterializationError("workspace root must be an existing directory")

    try:
        git = subprocess.run(
            ["git", "-C", str(root), "rev-parse", "--verify", "HEAD"],
            capture_output=True,
            stdin=subprocess.DEVNULL,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=5,
            shell=False,
            check=False,
        )
    except (OSError, subprocess.TimeoutExpired) as error:
        raise ScaffoldMaterializationError(f"could not inspect local Git HEAD: {error}") from error
    head_commit = git.stdout.strip().lower() if git.returncode == 0 else None
    if head_commit is not None and not _COMMIT_RE.fullmatch(head_commit):
        raise ScaffoldMaterializationError("Git returned an invalid HEAD commit identifier")

    manifest_parts = _validated_relative_path(evidence_manifest)
    manifest_path = root.joinpath(*manifest_parts)
    current = root
    for part in manifest_parts:
        current = current / part
        if current.is_symlink():
            raise ScaffoldMaterializationError("evidence manifest path must not traverse symbolic links")
    if not manifest_path.exists():
        inventory = {"head_commit": head_commit, "artifacts": [], "checks": []}
        return {
            "schema": "dakos.application-forge.workspace-scan.v1",
            "workspace_root": str(root),
            "evidence_manifest": evidence_manifest,
            "manifest_present": False,
            "inventory": inventory,
            "trust_level": "locally-hashed-artifacts-caller-reported-checks",
            "warnings": [
                "Evidence map is absent; create .reaper/application-forge-evidence.json and link artifacts to requirement IDs.",
                "No CI attestation signature or runner identity was verified.",
            ],
        }
    if not manifest_path.is_file() or manifest_path.stat().st_size > MAX_EVIDENCE_MANIFEST_BYTES:
        raise ScaffoldMaterializationError("evidence manifest is not a regular file or exceeds 4 MiB")
    try:
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise ScaffoldMaterializationError(f"evidence manifest is invalid: {error}") from error
    if (
        not isinstance(manifest, dict)
        or manifest.get("schema") != "reaper.application-forge.evidence.v1"
        or manifest.get("version") != 1
        or set(manifest) - {"schema", "version", "artifacts", "checks"}
    ):
        raise ScaffoldMaterializationError("evidence manifest has an unsupported schema or fields")
    declared_artifacts = manifest.get("artifacts", [])
    declared_checks = manifest.get("checks", [])
    if not isinstance(declared_artifacts, list) or len(declared_artifacts) > MAX_EVIDENCE_FILES:
        raise ScaffoldMaterializationError(f"evidence manifest may contain at most {MAX_EVIDENCE_FILES} artifacts")
    if not isinstance(declared_checks, list) or len(declared_checks) > MAX_EVIDENCE_FILES:
        raise ScaffoldMaterializationError(f"evidence manifest may contain at most {MAX_EVIDENCE_FILES} checks")

    artifacts: list[dict[str, Any]] = []
    seen_paths: set[str] = set()
    total_bytes = 0
    for index, entry in enumerate(declared_artifacts):
        if not isinstance(entry, dict) or set(entry) - {"path", "kind", "requirement_ids"}:
            raise ScaffoldMaterializationError(f"evidence artifact {index} contains invalid fields")
        parts = _validated_relative_path(entry.get("path"))
        relative = "/".join(parts)
        if relative in seen_paths or relative == evidence_manifest:
            raise ScaffoldMaterializationError(f"duplicate or recursive evidence path: {relative}")
        seen_paths.add(relative)
        kind = entry.get("kind")
        if not isinstance(kind, str) or kind not in _ALLOWED_ARTIFACT_KINDS:
            raise ScaffoldMaterializationError(f"evidence artifact {relative} has an unsupported kind")
        requirement_ids = entry.get("requirement_ids", [])
        if (
            not isinstance(requirement_ids, list)
            or len(requirement_ids) > 512
            or any(not isinstance(item, str) or not _ID_RE.fullmatch(item) for item in requirement_ids)
            or len(set(requirement_ids)) != len(requirement_ids)
        ):
            raise ScaffoldMaterializationError(f"evidence artifact {relative} has invalid requirement IDs")
        candidate = root.joinpath(*parts)
        parent = root
        for part in parts:
            parent = parent / part
            if parent.is_symlink():
                raise ScaffoldMaterializationError(f"evidence artifact {relative} traverses a symbolic link")
        try:
            resolved = candidate.resolve(strict=True)
            resolved.relative_to(root)
        except (OSError, ValueError) as error:
            raise ScaffoldMaterializationError(f"evidence artifact {relative} escapes or is missing from the workspace") from error
        if not resolved.is_file():
            raise ScaffoldMaterializationError(f"evidence artifact {relative} is not a regular file")
        size = resolved.stat().st_size
        if size > MAX_EVIDENCE_FILE_BYTES:
            raise ScaffoldMaterializationError(f"evidence artifact {relative} exceeds 64 MiB")
        total_bytes += size
        if total_bytes > MAX_EVIDENCE_TOTAL_BYTES:
            raise ScaffoldMaterializationError("evidence files exceed the 256 MiB aggregate scan budget")
        digest = hashlib.sha256()
        try:
            flags = os.O_RDONLY
            if hasattr(os, "O_NOFOLLOW"):
                flags |= os.O_NOFOLLOW
            descriptor = os.open(resolved, flags)
            with os.fdopen(descriptor, "rb") as stream:
                while True:
                    block = stream.read(1024 * 1024)
                    if not block:
                        break
                    digest.update(block)
        except OSError as error:
            raise ScaffoldMaterializationError(f"could not hash evidence artifact {relative}: {error}") from error
        artifacts.append({
            "path": relative,
            "kind": kind,
            "sha256": digest.hexdigest(),
            "requirement_ids": requirement_ids,
        })

    checks: list[dict[str, Any]] = []
    seen_checks: set[str] = set()
    for index, entry in enumerate(declared_checks):
        allowed = {"id", "kind", "outcome", "commit_sha", "targets", "requirement_ids"}
        if not isinstance(entry, dict) or set(entry) - allowed:
            raise ScaffoldMaterializationError(f"evidence check {index} contains invalid fields")
        check_id, kind, outcome = entry.get("id"), entry.get("kind"), entry.get("outcome")
        if (
            not isinstance(check_id, str)
            or not check_id
            or len(check_id) > 96
            or check_id in seen_checks
            or not isinstance(kind, str)
            or kind not in _ALLOWED_CHECK_KINDS
            or not isinstance(outcome, str)
            or outcome not in _ALLOWED_OUTCOMES
        ):
            raise ScaffoldMaterializationError(f"evidence check {index} has an invalid id, kind or outcome")
        seen_checks.add(check_id)
        commit_sha = entry.get("commit_sha")
        if commit_sha is not None and (
            not isinstance(commit_sha, str) or not _COMMIT_RE.fullmatch(commit_sha)
        ):
            raise ScaffoldMaterializationError(f"evidence check {check_id} has an invalid commit SHA")
        targets, requirement_ids = entry.get("targets", []), entry.get("requirement_ids", [])
        for label, values, maximum in (("targets", targets, 32), ("requirement_ids", requirement_ids, 512)):
            if (
                not isinstance(values, list)
                or len(values) > maximum
                or any(not isinstance(value, str) or not value or len(value) > 128 for value in values)
                or len(set(values)) != len(values)
            ):
                raise ScaffoldMaterializationError(f"evidence check {check_id} has invalid {label}")
        checks.append({
            "id": check_id,
            "kind": kind,
            "outcome": outcome,
            "commit_sha": commit_sha,
            "targets": targets,
            "requirement_ids": requirement_ids,
        })

    return {
        "schema": "dakos.application-forge.workspace-scan.v1",
        "workspace_root": str(root),
        "evidence_manifest": evidence_manifest,
        "manifest_present": True,
        "inventory": {
            "head_commit": head_commit,
            "artifacts": artifacts,
            "checks": checks,
        },
        "scan_summary": {
            "artifacts_hashed": len(artifacts),
            "checks_loaded": len(checks),
            "bytes_hashed": total_bytes,
            "git_head_available": head_commit is not None,
        },
        "trust_level": "locally-hashed-artifacts-caller-reported-checks",
        "warnings": [
            "Artifact hashes were recomputed locally from regular files.",
            "Check outcomes remain caller-reported; no signed CI attestation or runner identity was verified.",
        ],
    }
