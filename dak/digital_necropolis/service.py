"""SQLite-backed content-addressed archive with fixity and directive gates.

The service is deliberately local-first and dependency-free. Metadata lives in
SQLite; immutable content objects are addressed by SHA-256. Events form a
hash-chained audit log. A derivative persona is only a disclosed manifest and
a capability profile: this module never executes a model.
"""
from __future__ import annotations

import hashlib
import json
import os
import re
import shutil
import sqlite3
import tempfile
import uuid
from contextlib import contextmanager
from dataclasses import asdict, dataclass
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Iterator, Mapping

_SCHEMA = "digital-necropolis.archive.v1"
_ZERO_HASH = "0" * 64
_ID = re.compile(r"^[a-zA-Z0-9][a-zA-Z0-9._-]{2,63}$")
_SHA256 = re.compile(r"^[0-9a-f]{64}$")
_PURPOSES = {
    "preservation", "memorial", "research", "persona_approximation",
    "estate_administration",
}
_MODALITIES = {"file_archive", "text", "image", "audio", "video", "structured_data", "derivative_agent"}
_PERSONA_CAPABILITIES = {"archive.search", "archive.read_metadata", "response.draft"}
_MAX_LABEL = 160
_MAX_MEDIA_TYPE = 128


class ArchiveError(ValueError):
    """Invalid archive data, state transition, or storage operation."""


class AuthorizationError(ArchiveError):
    """A directive does not authorize the requested purpose or modality."""


class IntegrityError(ArchiveError):
    """A stored object does not match its registered digest and size."""


def _now() -> str:
    return datetime.now(timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z")


def _canonical(value: Any) -> str:
    return json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False)


def _identifier(value: Any, field: str) -> str:
    if not isinstance(value, str) or not _ID.fullmatch(value):
        raise ArchiveError(f"{field} must be a 3..64 character opaque identifier")
    return value


def _bounded_text(value: Any, field: str, limit: int) -> str:
    if not isinstance(value, str):
        raise ArchiveError(f"{field} must be text")
    value = value.strip()
    if not value or len(value) > limit or "\x00" in value:
        raise ArchiveError(f"{field} is empty or exceeds {limit} characters")
    return value


@dataclass(frozen=True, slots=True)
class DigitalDirective:
    """Explicit purpose and modality grant for one pseudonymous digital estate."""

    directive_id: str
    permitted_purposes: tuple[str, ...]
    prohibited_purposes: tuple[str, ...] = ()
    allowed_modalities: tuple[str, ...] = ("file_archive",)
    third_party_data_authorized: bool = False
    allow_persona_approximation: bool = False
    version: int = 1

    def __post_init__(self) -> None:
        _identifier(self.directive_id, "directive_id")
        if isinstance(self.version, bool) or self.version != 1:
            raise ArchiveError("only directive version 1 is supported")
        for name, values, allowed in (
            ("permitted_purposes", self.permitted_purposes, _PURPOSES),
            ("prohibited_purposes", self.prohibited_purposes, _PURPOSES),
            ("allowed_modalities", self.allowed_modalities, _MODALITIES),
        ):
            if not isinstance(values, tuple) or len(values) > 16 or len(set(values)) != len(values):
                raise ArchiveError(f"{name} must be a unique tuple of at most 16 entries")
            if any(not isinstance(item, str) or item not in allowed for item in values):
                raise ArchiveError(f"{name} contains an unsupported value")
        if set(self.permitted_purposes) & set(self.prohibited_purposes):
            raise ArchiveError("a purpose cannot be both permitted and prohibited")
        if not isinstance(self.third_party_data_authorized, bool):
            raise ArchiveError("third_party_data_authorized must be boolean")
        if not isinstance(self.allow_persona_approximation, bool):
            raise ArchiveError("allow_persona_approximation must be boolean")
        if self.allow_persona_approximation and "persona_approximation" not in self.permitted_purposes:
            raise ArchiveError("persona_approximation flag requires the matching permitted purpose")
        if self.allow_persona_approximation and "derivative_agent" not in self.allowed_modalities:
            raise ArchiveError("persona_approximation requires derivative_agent modality")

    @classmethod
    def from_mapping(cls, value: Mapping[str, Any]) -> "DigitalDirective":
        required = {"directive_id", "permitted_purposes"}
        allowed = required | {
            "prohibited_purposes", "allowed_modalities", "third_party_data_authorized",
            "allow_persona_approximation", "version",
        }
        if not isinstance(value, Mapping) or not required.issubset(value) or set(value) - allowed:
            raise ArchiveError("directive has missing or unknown fields")
        return cls(
            directive_id=value["directive_id"],
            permitted_purposes=tuple(value["permitted_purposes"]),
            prohibited_purposes=tuple(value.get("prohibited_purposes", ())),
            allowed_modalities=tuple(value.get("allowed_modalities", ("file_archive",))),
            third_party_data_authorized=value.get("third_party_data_authorized", False),
            allow_persona_approximation=value.get("allow_persona_approximation", False),
            version=value.get("version", 1),
        )

    def permits(self, purpose: str, modality: str, *, includes_third_party_data: bool = False) -> bool:
        return (
            purpose in self.permitted_purposes
            and purpose not in self.prohibited_purposes
            and modality in self.allowed_modalities
            and (not includes_third_party_data or self.third_party_data_authorized)
            and (purpose != "persona_approximation" or self.allow_persona_approximation)
        )


@dataclass(frozen=True, slots=True)
class FixityReport:
    asset_id: str
    expected_sha256: str
    actual_sha256: str | None
    expected_bytes: int
    actual_bytes: int | None
    matches: bool


class DigitalNecropolisService:
    """Local-first archive service with explicit directives and verifiable copies."""

    def __init__(self, root: str | Path, *, max_asset_bytes: int = 256 * 1024 * 1024) -> None:
        if isinstance(max_asset_bytes, bool) or not isinstance(max_asset_bytes, int) or max_asset_bytes <= 0:
            raise ArchiveError("max_asset_bytes must be a positive integer")
        self.root = Path(root).expanduser().resolve()
        self.objects = self.root / "objects"
        self.temporary = self.root / "tmp"
        self.database = self.root / "archive.sqlite3"
        self.max_asset_bytes = max_asset_bytes
        self.objects.mkdir(parents=True, exist_ok=True)
        self.temporary.mkdir(parents=True, exist_ok=True)
        self._initialize()

    @contextmanager
    def _connect(self) -> Iterator[sqlite3.Connection]:
        connection = sqlite3.connect(self.database, timeout=10.0)
        connection.row_factory = sqlite3.Row
        connection.execute("PRAGMA foreign_keys=ON")
        connection.execute("PRAGMA busy_timeout=10000")
        try:
            yield connection
            connection.commit()
        except Exception:
            connection.rollback()
            raise
        finally:
            connection.close()

    def _initialize(self) -> None:
        with self._connect() as db:
            db.execute("PRAGMA journal_mode=WAL")
            db.executescript(
                """
                CREATE TABLE IF NOT EXISTS estates (
                    estate_id TEXT PRIMARY KEY,
                    directive_json TEXT NOT NULL,
                    status TEXT NOT NULL CHECK(status IN ('active','revoked')),
                    created_at TEXT NOT NULL
                );
                CREATE TABLE IF NOT EXISTS assets (
                    asset_id TEXT PRIMARY KEY,
                    estate_id TEXT NOT NULL REFERENCES estates(estate_id),
                    label TEXT NOT NULL,
                    media_type TEXT NOT NULL,
                    purpose TEXT NOT NULL,
                    modality TEXT NOT NULL,
                    sha256 TEXT NOT NULL,
                    byte_size INTEGER NOT NULL,
                    relative_path TEXT NOT NULL,
                    provenance_json TEXT NOT NULL,
                    status TEXT NOT NULL CHECK(status IN ('active','erased')),
                    created_at TEXT NOT NULL
                );
                CREATE INDEX IF NOT EXISTS assets_estate_status ON assets(estate_id,status);
                CREATE INDEX IF NOT EXISTS assets_digest ON assets(sha256,status);
                CREATE TABLE IF NOT EXISTS personas (
                    persona_id TEXT PRIMARY KEY,
                    estate_id TEXT NOT NULL REFERENCES estates(estate_id),
                    manifest_json TEXT NOT NULL,
                    status TEXT NOT NULL CHECK(status IN ('registered','revoked')),
                    created_at TEXT NOT NULL
                );
                CREATE TABLE IF NOT EXISTS audit_events (
                    sequence INTEGER PRIMARY KEY AUTOINCREMENT,
                    event_type TEXT NOT NULL,
                    payload_json TEXT NOT NULL,
                    previous_sha256 TEXT NOT NULL,
                    event_sha256 TEXT NOT NULL
                );
                """
            )

    def _append_event(self, db: sqlite3.Connection, event_type: str, payload: Mapping[str, Any]) -> None:
        previous = db.execute(
            "SELECT event_sha256 FROM audit_events ORDER BY sequence DESC LIMIT 1"
        ).fetchone()
        previous_hash = previous["event_sha256"] if previous else _ZERO_HASH
        payload_json = _canonical(dict(payload))
        material = f"{previous_hash}\n{event_type}\n{payload_json}".encode("utf-8")
        digest = hashlib.sha256(material).hexdigest()
        db.execute(
            "INSERT INTO audit_events(event_type,payload_json,previous_sha256,event_sha256) VALUES(?,?,?,?)",
            (event_type, payload_json, previous_hash, digest),
        )

    def create_estate(self, estate_id: str, directive: DigitalDirective | Mapping[str, Any]) -> None:
        estate_id = _identifier(estate_id, "estate_id")
        policy = directive if isinstance(directive, DigitalDirective) else DigitalDirective.from_mapping(directive)
        with self._connect() as db:
            if db.execute("SELECT 1 FROM estates WHERE estate_id=?", (estate_id,)).fetchone():
                raise ArchiveError(f"estate already exists: {estate_id}")
            db.execute(
                "INSERT INTO estates(estate_id,directive_json,status,created_at) VALUES(?,?,?,?)",
                (estate_id, _canonical(asdict(policy)), "active", _now()),
            )
            self._append_event(db, "estate.created", {
                "estate_id": estate_id, "directive_id": policy.directive_id,
                "directive_sha256": hashlib.sha256(_canonical(asdict(policy)).encode()).hexdigest(),
            })

    def _estate(self, db: sqlite3.Connection, estate_id: str, *, require_active: bool = True) -> tuple[sqlite3.Row, DigitalDirective]:
        row = db.execute("SELECT * FROM estates WHERE estate_id=?", (estate_id,)).fetchone()
        if row is None:
            raise ArchiveError(f"unknown estate: {estate_id}")
        if require_active and row["status"] != "active":
            raise AuthorizationError("estate directive is revoked; mutating operations are disabled")
        raw = json.loads(row["directive_json"])
        policy = DigitalDirective.from_mapping(raw)
        return row, policy

    def ingest_file(
        self,
        estate_id: str,
        source: str | Path,
        *,
        label: str,
        media_type: str,
        purpose: str = "preservation",
        modality: str = "file_archive",
        includes_third_party_data: bool = False,
        provenance: Mapping[str, Any] | None = None,
        asset_id: str | None = None,
    ) -> dict[str, Any]:
        estate_id = _identifier(estate_id, "estate_id")
        label = _bounded_text(label, "label", _MAX_LABEL)
        media_type = _bounded_text(media_type, "media_type", _MAX_MEDIA_TYPE)
        identifier = _identifier(asset_id or uuid.uuid4().hex, "asset_id")
        if purpose not in _PURPOSES or modality not in _MODALITIES:
            raise ArchiveError("unsupported purpose or modality")
        if not isinstance(includes_third_party_data, bool):
            raise ArchiveError("includes_third_party_data must be boolean")
        metadata = dict(provenance or {})
        allowed_provenance = {"source_ref", "rights_ref", "captured_at_utc", "tool_id"}
        if set(metadata) - allowed_provenance:
            raise ArchiveError("provenance contains unknown fields")
        for key, value in metadata.items():
            metadata[key] = _bounded_text(value, f"provenance.{key}", 256)

        source_path = Path(source).expanduser()
        if source_path.is_symlink():
            raise ArchiveError("symbolic-link sources are not accepted")
        try:
            source_path = source_path.resolve(strict=True)
        except OSError as error:
            raise ArchiveError(f"source cannot be resolved: {error}") from error
        if not source_path.is_file():
            raise ArchiveError("source must be a regular file")

        with self._connect() as db:
            _, policy = self._estate(db, estate_id)
            if not policy.permits(purpose, modality, includes_third_party_data=includes_third_party_data):
                raise AuthorizationError("directive does not authorize this purpose, modality, or data class")
            if db.execute("SELECT 1 FROM assets WHERE asset_id=?", (identifier,)).fetchone():
                raise ArchiveError(f"asset already exists: {identifier}")

        descriptor, temporary_name = tempfile.mkstemp(prefix="ingest-", dir=self.temporary)
        temporary_path = Path(temporary_name)
        digest = hashlib.sha256()
        byte_size = 0
        try:
            with os.fdopen(descriptor, "wb") as target, source_path.open("rb") as source_file:
                while True:
                    chunk = source_file.read(1024 * 1024)
                    if not chunk:
                        break
                    byte_size += len(chunk)
                    if byte_size > self.max_asset_bytes:
                        raise ArchiveError("asset exceeds configured byte limit")
                    digest.update(chunk)
                    target.write(chunk)
                target.flush()
                os.fsync(target.fileno())
            sha256 = digest.hexdigest()
            relative_path = f"objects/{sha256[:2]}/{sha256}"
            object_path = self.root / relative_path
            object_path.parent.mkdir(parents=True, exist_ok=True)
            if object_path.exists() and object_path.is_symlink():
                raise IntegrityError("content-addressed object path is a symbolic link")
            if object_path.exists():
                existing = hashlib.sha256(object_path.read_bytes()).hexdigest()
                if existing != sha256:
                    raise IntegrityError("existing content-addressed object is corrupt")
                temporary_path.unlink(missing_ok=True)
            else:
                os.replace(temporary_path, object_path)

            created_at = _now()
            with self._connect() as db:
                _, policy = self._estate(db, estate_id)
                if not policy.permits(purpose, modality, includes_third_party_data=includes_third_party_data):
                    raise AuthorizationError("directive changed during ingest")
                db.execute(
                    """INSERT INTO assets(
                        asset_id,estate_id,label,media_type,purpose,modality,sha256,
                        byte_size,relative_path,provenance_json,status,created_at
                    ) VALUES(?,?,?,?,?,?,?,?,?,?,?,?)""",
                    (identifier, estate_id, label, media_type, purpose, modality, sha256,
                     byte_size, relative_path, _canonical(metadata), "active", created_at),
                )
                self._append_event(db, "asset.ingested", {
                    "asset_id": identifier, "estate_id": estate_id,
                    "sha256": sha256, "byte_size": byte_size, "media_type": media_type,
                })
            return self.get_asset(identifier)
        finally:
            temporary_path.unlink(missing_ok=True)

    def get_asset(self, asset_id: str) -> dict[str, Any]:
        asset_id = _identifier(asset_id, "asset_id")
        with self._connect() as db:
            row = db.execute("SELECT * FROM assets WHERE asset_id=?", (asset_id,)).fetchone()
        if row is None:
            raise ArchiveError(f"unknown asset: {asset_id}")
        result = dict(row)
        result["provenance"] = json.loads(result.pop("provenance_json"))
        result.pop("relative_path")
        return result

    def list_assets(self, estate_id: str) -> list[dict[str, Any]]:
        estate_id = _identifier(estate_id, "estate_id")
        with self._connect() as db:
            self._estate(db, estate_id, require_active=False)
            rows = db.execute(
                "SELECT asset_id FROM assets WHERE estate_id=? AND status='active' ORDER BY created_at,asset_id",
                (estate_id,),
            ).fetchall()
        return [self.get_asset(row["asset_id"]) for row in rows]

    def _asset_path(self, row: sqlite3.Row) -> Path:
        path = self.root / row["relative_path"]
        if path.is_symlink():
            raise IntegrityError("archive object is a symbolic link")
        resolved = path.resolve()
        if self.objects not in resolved.parents:
            raise IntegrityError("archive object path escaped the object store")
        return resolved

    def verify_asset(self, asset_id: str) -> FixityReport:
        asset_id = _identifier(asset_id, "asset_id")
        with self._connect() as db:
            row = db.execute("SELECT * FROM assets WHERE asset_id=?", (asset_id,)).fetchone()
        if row is None or row["status"] != "active":
            raise ArchiveError(f"active asset not found: {asset_id}")
        path = self._asset_path(row)
        if not path.is_file():
            return FixityReport(asset_id, row["sha256"], None, row["byte_size"], None, False)
        digest = hashlib.sha256()
        size = 0
        with path.open("rb") as source:
            for chunk in iter(lambda: source.read(1024 * 1024), b""):
                digest.update(chunk)
                size += len(chunk)
        actual = digest.hexdigest()
        return FixityReport(
            asset_id, row["sha256"], actual, row["byte_size"], size,
            actual == row["sha256"] and size == row["byte_size"],
        )

    def restore_asset(self, asset_id: str, destination: str | Path) -> Path:
        report = self.verify_asset(asset_id)
        if not report.matches:
            raise IntegrityError(f"asset {asset_id} failed SHA-256 or size verification")
        with self._connect() as db:
            row = db.execute("SELECT * FROM assets WHERE asset_id=?", (asset_id,)).fetchone()
        assert row is not None
        source = self._asset_path(row)
        target = Path(destination).expanduser()
        target.parent.mkdir(parents=True, exist_ok=True)
        flags = os.O_WRONLY | os.O_CREAT | os.O_EXCL
        if hasattr(os, "O_NOFOLLOW"):
            flags |= os.O_NOFOLLOW
        try:
            descriptor = os.open(target, flags, 0o600)
        except FileExistsError as error:
            raise ArchiveError("restore destination already exists; refusing to overwrite") from error
        try:
            with os.fdopen(descriptor, "wb") as output, source.open("rb") as input_file:
                shutil.copyfileobj(input_file, output, length=1024 * 1024)
                output.flush()
                os.fsync(output.fileno())
        except Exception:
            target.unlink(missing_ok=True)
            raise
        try:
            self.verify_restored_file(target, report.expected_sha256, report.expected_bytes)
        except Exception:
            target.unlink(missing_ok=True)
            raise
        with self._connect() as db:
            self._append_event(db, "asset.restored", {
                "asset_id": asset_id, "sha256": report.expected_sha256,
                "byte_size": report.expected_bytes,
            })
        return target

    @staticmethod
    def verify_restored_file(path: str | Path, expected_sha256: str, expected_bytes: int) -> None:
        digest = hashlib.sha256()
        size = 0
        with Path(path).open("rb") as source:
            for chunk in iter(lambda: source.read(1024 * 1024), b""):
                digest.update(chunk)
                size += len(chunk)
        if digest.hexdigest() != expected_sha256 or size != expected_bytes:
            raise IntegrityError("restored copy failed post-write verification")

    def erase_asset(self, asset_id: str) -> None:
        asset_id = _identifier(asset_id, "asset_id")
        with self._connect() as db:
            row = db.execute("SELECT * FROM assets WHERE asset_id=?", (asset_id,)).fetchone()
            if row is None:
                raise ArchiveError(f"unknown asset: {asset_id}")
            if row["status"] == "erased":
                return
            _, policy = self._estate(db, row["estate_id"], require_active=False)
            if row["purpose"] not in policy.permitted_purposes and row["purpose"] not in policy.prohibited_purposes:
                raise AuthorizationError("directive does not define this asset's retention purpose")
            db.execute("UPDATE assets SET status='erased' WHERE asset_id=?", (asset_id,))
            remaining = db.execute(
                "SELECT COUNT(*) AS n FROM assets WHERE sha256=? AND status='active'",
                (row["sha256"],),
            ).fetchone()["n"]
            self._append_event(db, "asset.erased", {
                "asset_id": asset_id, "sha256": row["sha256"],
                "object_retained_for_shared_copy": bool(remaining),
            })
        if not remaining:
            object_path = self.root / row["relative_path"]
            if object_path.is_symlink():
                object_path.unlink(missing_ok=True)
            elif object_path.is_file():
                object_path.unlink(missing_ok=True)

    def revoke_estate(self, estate_id: str) -> None:
        estate_id = _identifier(estate_id, "estate_id")
        with self._connect() as db:
            row, _ = self._estate(db, estate_id, require_active=False)
            if row["status"] == "revoked":
                return
            db.execute("UPDATE estates SET status='revoked' WHERE estate_id=?", (estate_id,))
            db.execute("UPDATE personas SET status='revoked' WHERE estate_id=?", (estate_id,))
            self._append_event(db, "estate.revoked", {"estate_id": estate_id})

    def create_persona_manifest(
        self,
        estate_id: str,
        persona_id: str,
        *,
        model_source_ref: str,
        capabilities: tuple[str, ...] = ("archive.read_metadata", "response.draft"),
    ) -> dict[str, Any]:
        estate_id = _identifier(estate_id, "estate_id")
        persona_id = _identifier(persona_id, "persona_id")
        model_source_ref = _identifier(model_source_ref, "model_source_ref")
        if not isinstance(capabilities, tuple) or len(set(capabilities)) != len(capabilities):
            raise ArchiveError("capabilities must be a unique tuple")
        if any(capability not in _PERSONA_CAPABILITIES for capability in capabilities):
            raise AuthorizationError("persona requested an unsupported capability")
        with self._connect() as db:
            _, policy = self._estate(db, estate_id)
            if not policy.permits("persona_approximation", "derivative_agent"):
                raise AuthorizationError("directive does not authorize derivative persona approximation")
            if db.execute("SELECT 1 FROM personas WHERE persona_id=?", (persona_id,)).fetchone():
                raise ArchiveError(f"persona already exists: {persona_id}")
            manifest = {
                "schema": "digital-necropolis.agent.v1",
                "persona_id": persona_id,
                "source_estate_id": estate_id,
                "model_source_ref": model_source_ref,
                "capabilities": sorted(capabilities),
                "disclosure": "This is a derivative AI approximation, not the original person.",
                "continuity_claim": "not_claimed",
                "root_access": False,
                "host_filesystem_access": False,
                "device_access": False,
                "network_egress": "deny",
                "external_actions_require_human_approval": True,
                "runtime_executed": False,
            }
            db.execute(
                "INSERT INTO personas(persona_id,estate_id,manifest_json,status,created_at) VALUES(?,?,?,?,?)",
                (persona_id, estate_id, _canonical(manifest), "registered", _now()),
            )
            self._append_event(db, "persona.registered", {
                "persona_id": persona_id, "estate_id": estate_id,
                "manifest_sha256": hashlib.sha256(_canonical(manifest).encode()).hexdigest(),
            })
        return manifest

    def get_persona_manifest(self, persona_id: str) -> dict[str, Any]:
        persona_id = _identifier(persona_id, "persona_id")
        with self._connect() as db:
            row = db.execute("SELECT * FROM personas WHERE persona_id=?", (persona_id,)).fetchone()
        if row is None:
            raise ArchiveError(f"unknown persona: {persona_id}")
        result = json.loads(row["manifest_json"])
        result["registration_status"] = row["status"]
        result["created_at"] = row["created_at"]
        return result

    def revoke_persona(self, persona_id: str) -> None:
        persona_id = _identifier(persona_id, "persona_id")
        with self._connect() as db:
            row = db.execute("SELECT * FROM personas WHERE persona_id=?", (persona_id,)).fetchone()
            if row is None:
                raise ArchiveError(f"unknown persona: {persona_id}")
            if row["status"] == "revoked":
                return
            db.execute("UPDATE personas SET status='revoked' WHERE persona_id=?", (persona_id,))
            self._append_event(db, "persona.revoked", {
                "persona_id": persona_id,
                "estate_id": row["estate_id"],
            })

    def authorize_persona_action(self, persona_id: str, capability: str) -> bool:
        """Authorize only a read/draft capability; never execute the action."""
        persona_id = _identifier(persona_id, "persona_id")
        if capability not in _PERSONA_CAPABILITIES:
            raise AuthorizationError("capability is outside the non-executing persona allow-list")
        with self._connect() as db:
            row = db.execute("SELECT * FROM personas WHERE persona_id=?", (persona_id,)).fetchone()
            if row is None or row["status"] != "registered":
                raise AuthorizationError("persona is absent or revoked")
            manifest = json.loads(row["manifest_json"])
        if capability not in manifest["capabilities"]:
            raise AuthorizationError("persona manifest does not grant this capability")
        return True

    def verify_audit_chain(self) -> dict[str, Any]:
        with self._connect() as db:
            rows = db.execute("SELECT * FROM audit_events ORDER BY sequence").fetchall()
        previous = _ZERO_HASH
        for expected_sequence, row in enumerate(rows, start=1):
            if row["sequence"] != expected_sequence or row["previous_sha256"] != previous:
                return {"valid": False, "events": len(rows), "failed_sequence": expected_sequence}
            material = f"{previous}\n{row['event_type']}\n{row['payload_json']}".encode("utf-8")
            digest = hashlib.sha256(material).hexdigest()
            if digest != row["event_sha256"]:
                return {"valid": False, "events": len(rows), "failed_sequence": expected_sequence}
            previous = digest
        return {"valid": True, "events": len(rows), "head_sha256": previous}
