"""Cross-repository evidence intake with strict provenance and no implicit trust.

The gateway stores bounded evidence envelopes from known ecosystem producers.
Producer identity and commit references are assertions until independently
verified against an external signed attestation. Records never grant runtime
capabilities or authorize actions.
"""
from __future__ import annotations

import hashlib
import json
import re
import sqlite3
from datetime import datetime, timezone
from pathlib import PurePosixPath
from pathlib import Path
from typing import Any, Mapping

SCHEMA = "ivhs.evidence-envelope.v1"
MAX_ENVELOPE_BYTES = 256 * 1024
MAX_PAYLOAD_BYTES = 192 * 1024
MAX_EVENTS = 100_000
ZERO = "0" * 64
_SHA = re.compile(r"^[0-9a-f]{64}$")
_COMMIT = re.compile(r"^[0-9a-f]{40}$")
_EVENT = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._:-]{2,127}$")
_PRODUCERS = {
    "kaskad": "Ivan-VHS/Kaskad",
    "reaper": "Ivan-VHS/Reaper",
    "pytyliki": "Ivan-VHS/Pytyliki",
    "dak": "Ivan-VHS/DAK",
    "oplague": "Ivan-VHS/OPlague",
    "ventusample": "Ivan-VHS/VentuSample",
}
_CONTRACTS = {
    "lco-observation.v1", "crystalline-pact-sasv.v1",
    "digital-necropolis.archive.v1", "digital-necropolis.agent.v1",
    "kaskad.research-ledger.v1", "pytyliki.preservation-record.v1",
    "oplague.replica-fixity.v1", "oplague.sensor-evidence.v1",
    "ventusample.media-preservation.v1", "ventusample.lco-sonification.v1",
    "reaper.digital-estate-policy.v1", "reaper.life-continuity-workflow.v1",
}
_KINDS = {"observation", "measurement", "research-evidence", "preservation-manifest",
          "fixity-report", "policy-decision", "workflow-result", "media-derivative",
          "audit-report", "compatibility-report"}
_FORBIDDEN_KEYS = {
    "password", "secret", "token", "api_key", "private_key", "authorization",
    "email", "phone", "phone_number", "full_name", "person_name", "date_of_birth",
    "birth_date", "patient_id", "medical_record_number", "national_id", "ssn",
    "passport_number", "home_address", "street_address", "biometric", "genome_sequence",
}

class EvidenceGatewayError(ValueError):
    """Evidence envelope is malformed or conflicts with an existing event."""


def _canonical(value: Any) -> bytes:
    try:
        return json.dumps(value, ensure_ascii=False, sort_keys=True,
                          separators=(",", ":"), allow_nan=False).encode("utf-8")
    except (TypeError, ValueError) as error:
        raise EvidenceGatewayError("envelope must be finite JSON-compatible data") from error


def _text(value: Any, field: str, limit: int) -> str:
    if not isinstance(value, str):
        raise EvidenceGatewayError(f"{field} must be text")
    value = value.strip()
    if not value or len(value) > limit or "\x00" in value:
        raise EvidenceGatewayError(f"{field} is empty or exceeds {limit} characters")
    return value


def _reject_sensitive_fields(value: Any) -> None:
    if isinstance(value, dict):
        for key, item in value.items():
            if str(key).lower() in _FORBIDDEN_KEYS:
                raise EvidenceGatewayError(f"payload contains a prohibited credential-like field: {key}")
            _reject_sensitive_fields(item)
    elif isinstance(value, list):
        for item in value:
            _reject_sensitive_fields(item)


def _safe_path(value: Any) -> str:
    raw = _text(value, "artifact.path", 240)
    path = PurePosixPath(raw)
    if path.is_absolute() or "\\" in raw or any(part in {"", ".", ".."} for part in path.parts):
        raise EvidenceGatewayError("artifact.path must be a traversal-free relative POSIX path")
    return path.as_posix()


def _timestamp(value: Any, field: str) -> str:
    raw = _text(value, field, 64)
    try:
        parsed = datetime.fromisoformat(raw[:-1] + "+00:00" if raw.endswith("Z") else raw)
    except ValueError as error:
        raise EvidenceGatewayError(f"{field} must be ISO-8601") from error
    if parsed.tzinfo is None or parsed.utcoffset() is None:
        raise EvidenceGatewayError(f"{field} must include a timezone")
    return parsed.astimezone(timezone.utc).isoformat().replace("+00:00", "Z")


class EvidenceGateway:
    """Durable SQLite receipt ledger; every accepted submission stays unverified."""

    def __init__(self, root: str | Path) -> None:
        self.root = Path(root).expanduser().resolve()
        self.root.mkdir(parents=True, exist_ok=True)
        self.database = self.root / "evidence-gateway.sqlite3"
        self._initialize()

    def _connect(self):
        db = sqlite3.connect(self.database, timeout=10.0)
        db.row_factory = sqlite3.Row
        db.execute("PRAGMA foreign_keys=ON")
        db.execute("PRAGMA busy_timeout=10000")
        return db

    def _initialize(self) -> None:
        with self._connect() as db:
            db.execute("PRAGMA journal_mode=WAL")
            db.executescript("""
            CREATE TABLE IF NOT EXISTS evidence_events(
              event_id TEXT PRIMARY KEY,
              producer_id TEXT NOT NULL,
              repository TEXT NOT NULL,
              contract_id TEXT NOT NULL,
              commit_sha TEXT NOT NULL,
              artifact_path TEXT NOT NULL,
              artifact_sha256 TEXT NOT NULL,
              evidence_kind TEXT NOT NULL,
              created_at_utc TEXT NOT NULL,
              envelope_json TEXT NOT NULL,
              envelope_sha256 TEXT NOT NULL,
              trust_level TEXT NOT NULL CHECK(trust_level='producer_asserted_unverified'),
              signature_status TEXT NOT NULL CHECK(signature_status='not_verified'),
              accepted_at_utc TEXT NOT NULL
            );
            CREATE INDEX IF NOT EXISTS evidence_by_producer
              ON evidence_events(producer_id, accepted_at_utc);
            CREATE INDEX IF NOT EXISTS evidence_by_contract
              ON evidence_events(contract_id, accepted_at_utc);
            CREATE TABLE IF NOT EXISTS evidence_audit(
              sequence INTEGER PRIMARY KEY AUTOINCREMENT,
              event_id TEXT NOT NULL,
              envelope_sha256 TEXT NOT NULL,
              previous_sha256 TEXT NOT NULL,
              event_sha256 TEXT NOT NULL
            );
            """)
    
    def _append_audit(self, db: sqlite3.Connection, event_id: str, envelope_sha256: str) -> None:
        row = db.execute("SELECT event_sha256 FROM evidence_audit ORDER BY sequence DESC LIMIT 1").fetchone()
        previous = row["event_sha256"] if row else ZERO
        digest = hashlib.sha256(f"{previous}\n{event_id}\n{envelope_sha256}".encode()).hexdigest()
        db.execute("INSERT INTO evidence_audit(event_id,envelope_sha256,previous_sha256,event_sha256) VALUES(?,?,?,?)",
                   (event_id, envelope_sha256, previous, digest))

    def submit(self, envelope: Mapping[str, Any]) -> dict[str, Any]:
        if not isinstance(envelope, Mapping):
            raise EvidenceGatewayError("envelope must be an object")
        raw = dict(envelope)
        allowed = {"schema", "event_id", "producer_id", "repository", "contract_id",
                   "commit_sha", "artifact", "evidence_kind", "created_at_utc", "payload"}
        required = allowed
        if set(raw) != required:
            raise EvidenceGatewayError("envelope has missing or unknown fields")
        if raw["schema"] != SCHEMA:
            raise EvidenceGatewayError("unsupported evidence envelope schema")
        event_id = _text(raw["event_id"], "event_id", 128)
        if not _EVENT.fullmatch(event_id):
            raise EvidenceGatewayError("event_id has invalid format")
        producer = _text(raw["producer_id"], "producer_id", 32)
        if producer not in _PRODUCERS or raw["repository"] != _PRODUCERS[producer]:
            raise EvidenceGatewayError("producer_id and repository are not a registered pair")
        contract = _text(raw["contract_id"], "contract_id", 128)
        if contract not in _CONTRACTS:
            raise EvidenceGatewayError("contract_id is not in the cross-repository allow-list")
        commit = _text(raw["commit_sha"], "commit_sha", 40)
        if not _COMMIT.fullmatch(commit):
            raise EvidenceGatewayError("commit_sha must be a full 40-character Git SHA")
        artifact = raw["artifact"]
        if not isinstance(artifact, dict) or set(artifact) != {"path", "sha256"}:
            raise EvidenceGatewayError("artifact must contain exactly path and sha256")
        artifact_path = _safe_path(artifact["path"])
        artifact_sha = _text(artifact["sha256"], "artifact.sha256", 64)
        if not _SHA.fullmatch(artifact_sha):
            raise EvidenceGatewayError("artifact.sha256 must be lowercase SHA-256")
        kind = _text(raw["evidence_kind"], "evidence_kind", 48)
        if kind not in _KINDS:
            raise EvidenceGatewayError("unsupported evidence_kind")
        created = _timestamp(raw["created_at_utc"], "created_at_utc")
        payload = raw["payload"]
        if not isinstance(payload, (dict, list)):
            raise EvidenceGatewayError("payload must be a JSON object or array")
        _reject_sensitive_fields(payload)
        payload_bytes = _canonical(payload)
        if len(payload_bytes) > MAX_PAYLOAD_BYTES:
            raise EvidenceGatewayError("payload exceeds the configured size limit")
        normalized = {
            "schema": SCHEMA, "event_id": event_id, "producer_id": producer,
            "repository": _PRODUCERS[producer], "contract_id": contract,
            "commit_sha": commit, "artifact": {"path": artifact_path, "sha256": artifact_sha},
            "evidence_kind": kind, "created_at_utc": created, "payload": payload,
        }
        encoded = _canonical(normalized)
        if len(encoded) > MAX_ENVELOPE_BYTES:
            raise EvidenceGatewayError("envelope exceeds the configured size limit")
        envelope_sha = hashlib.sha256(encoded).hexdigest()
        accepted = datetime.now(timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z")
        with self._connect() as db:
            old = db.execute("SELECT envelope_sha256 FROM evidence_events WHERE event_id=?", (event_id,)).fetchone()
            if old:
                if old["envelope_sha256"] == envelope_sha:
                    return self.get(event_id)
                raise EvidenceGatewayError("event_id already exists with different evidence content")
            count = db.execute("SELECT COUNT(*) AS n FROM evidence_events").fetchone()["n"]
            if count >= MAX_EVENTS:
                raise EvidenceGatewayError("evidence event limit reached")
            db.execute("""INSERT INTO evidence_events(
              event_id,producer_id,repository,contract_id,commit_sha,artifact_path,
              artifact_sha256,evidence_kind,created_at_utc,envelope_json,envelope_sha256,
              trust_level,signature_status,accepted_at_utc
            ) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?)""", (
                event_id, producer, _PRODUCERS[producer], contract, commit, artifact_path,
                artifact_sha, kind, created, encoded.decode("utf-8"), envelope_sha,
                "producer_asserted_unverified", "not_verified", accepted,
            ))
            self._append_audit(db, event_id, envelope_sha)
        return self.get(event_id)

    def get(self, event_id: str) -> dict[str, Any]:
        key = _text(event_id, "event_id", 128)
        with self._connect() as db:
            row = db.execute("SELECT * FROM evidence_events WHERE event_id=?", (key,)).fetchone()
        if row is None:
            raise EvidenceGatewayError(f"unknown evidence event: {key}")
        envelope = json.loads(row["envelope_json"])
        return {
            "event": envelope,
            "event_sha256": row["envelope_sha256"],
            "trust_level": row["trust_level"],
            "signature_status": row["signature_status"],
            "accepted_at_utc": row["accepted_at_utc"],
            "authorizes_actions": False,
        }

    def list(self, *, producer_id: str | None = None, contract_id: str | None = None,
             limit: int = 100) -> list[dict[str, Any]]:
        if isinstance(limit, bool) or not isinstance(limit, int) or not 1 <= limit <= 1000:
            raise EvidenceGatewayError("limit must be in 1..1000")
        if producer_id is not None and producer_id not in _PRODUCERS:
            raise EvidenceGatewayError("unknown producer_id")
        if contract_id is not None and contract_id not in _CONTRACTS:
            raise EvidenceGatewayError("unknown contract_id")
        where, args = [], []
        if producer_id is not None:
            where.append("producer_id=?"); args.append(producer_id)
        if contract_id is not None:
            where.append("contract_id=?"); args.append(contract_id)
        clause = " WHERE " + " AND ".join(where) if where else ""
        with self._connect() as db:
            rows = db.execute("SELECT event_id FROM evidence_events" + clause +
                              " ORDER BY accepted_at_utc DESC,event_id LIMIT ?",
                              (*args, limit)).fetchall()
        return [self.get(row["event_id"]) for row in rows]

    def verify_audit_chain(self) -> dict[str, Any]:
        with self._connect() as db:
            rows = db.execute("SELECT * FROM evidence_audit ORDER BY sequence").fetchall()
        previous = ZERO
        for sequence, row in enumerate(rows, 1):
            if row["sequence"] != sequence or row["previous_sha256"] != previous:
                return {"valid": False, "events": len(rows), "failed_sequence": sequence}
            expected = hashlib.sha256(f"{previous}\n{row['event_id']}\n{row['envelope_sha256']}".encode()).hexdigest()
            if expected != row["event_sha256"]:
                return {"valid": False, "events": len(rows), "failed_sequence": sequence}
            previous = expected
        return {"valid": True, "events": len(rows), "head_sha256": previous}
