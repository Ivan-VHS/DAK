"""Typed validation and canonical sealing for user-space continuity archives.

This module manages digital objects only. It never controls hardware, cryogenic
equipment, medical workflows, or human participation decisions.
"""
from __future__ import annotations

import hashlib
import re
from collections.abc import Mapping, Sequence
from dataclasses import dataclass
from datetime import datetime
from typing import Any

from .common import ServiceError, canonical_json, require_text, utc_now

ARCHIVE_SCHEMA = "dak.continuity-archive.v1"
_SHA256 = re.compile(r"^[a-f0-9]{64}$")
_CONTENT_KINDS = {
    "document", "dataset", "source_code", "model_artifact",
    "media", "configuration", "software_image", "scientific_record", "other",
}
_MEDIA_TYPES = {"disk", "ssd", "tape", "optical", "object_store", "offline_cold", "paper", "other"}
_ACCESS_CLASSES = {"public", "internal", "restricted", "sealed"}
_MAX_COPIES = 64
_MAX_OBJECT_BYTES = 1 << 40


@dataclass(frozen=True, slots=True)
class ArchiveCopy:
    """One replica located in an explicitly named failure domain."""

    copy_id: str
    failure_domain: str
    media_type: str
    location_ref: str
    integrity_state: str = "not_checked"
    last_verified_utc: str | None = None
    encryption_key_ref: str | None = None

    def as_record(self) -> dict[str, Any]:
        return {
            "copy_id": self.copy_id,
            "failure_domain": self.failure_domain,
            "media_type": self.media_type,
            "location_ref": self.location_ref,
            "integrity_state": self.integrity_state,
            "last_verified_utc": self.last_verified_utc,
            **({"encryption_key_ref": self.encryption_key_ref} if self.encryption_key_ref else {}),
        }


def _is_utc_timestamp(value: object) -> bool:
    if not isinstance(value, str) or not value:
        return False
    try:
        parsed = datetime.fromisoformat(value.replace("Z", "+00:00"))
    except ValueError:
        return False
    return parsed.tzinfo is not None and parsed.utcoffset() is not None and parsed.utcoffset().total_seconds() == 0


def _require_sha256(value: object, label: str) -> str:
    if not isinstance(value, str) or not _SHA256.fullmatch(value):
        raise ServiceError(f"{label} must be a lowercase 64-character SHA-256 digest")
    return value


def _validate_copy(record: object, index: int) -> dict[str, Any]:
    if not isinstance(record, Mapping):
        raise ServiceError(f"copies[{index}] must be an object")
    copy_id = require_text(record.get("copy_id"), f"copies[{index}].copy_id", 160)
    failure_domain = require_text(record.get("failure_domain"), f"copies[{index}].failure_domain", 160)
    media_type = require_text(record.get("media_type"), f"copies[{index}].media_type", 40)
    location_ref = require_text(record.get("location_ref"), f"copies[{index}].location_ref", 512)
    integrity_state = require_text(record.get("integrity_state"), f"copies[{index}].integrity_state", 32)
    if media_type not in _MEDIA_TYPES:
        raise ServiceError(f"copies[{index}].media_type is unsupported")
    if integrity_state not in {"verified", "failed", "not_checked", "unknown"}:
        raise ServiceError(f"copies[{index}].integrity_state is unsupported")
    verified = record.get("last_verified_utc")
    if verified is not None and not _is_utc_timestamp(verified):
        raise ServiceError(f"copies[{index}].last_verified_utc must be an offset-aware timestamp")
    result = {
        "copy_id": copy_id,
        "failure_domain": failure_domain,
        "media_type": media_type,
        "location_ref": location_ref,
        "integrity_state": integrity_state,
        "last_verified_utc": verified,
    }
    key_ref = record.get("encryption_key_ref")
    if key_ref is not None:
        result["encryption_key_ref"] = require_text(key_ref, f"copies[{index}].encryption_key_ref", 160)
    return result


def validate_archive_manifest(manifest: object) -> dict[str, Any]:
    """Validate archive semantics beyond JSON shape and return a normalized copy.

    Accepted objects need at least two verified replicas in distinct failure
    domains. A schema-valid hash alone does not prove source truth or durability.
    """
    if not isinstance(manifest, Mapping):
        raise ServiceError("archive manifest must be an object")
    if manifest.get("schema") != ARCHIVE_SCHEMA:
        raise ServiceError("unsupported archive schema")

    archive_id = require_text(manifest.get("archive_id"), "archive_id", 160)
    obj = manifest.get("object")
    ingest = manifest.get("ingest")
    copies_raw = manifest.get("copies")
    policy = manifest.get("policy")
    audit = manifest.get("audit_head")
    if not isinstance(obj, Mapping) or not isinstance(ingest, Mapping):
        raise ServiceError("object and ingest must be objects")
    if not isinstance(policy, Mapping) or not isinstance(audit, Mapping):
        raise ServiceError("policy and audit_head must be objects")
    if not isinstance(copies_raw, Sequence) or isinstance(copies_raw, (str, bytes)) or not copies_raw:
        raise ServiceError("copies must be a non-empty array")
    if len(copies_raw) > _MAX_COPIES:
        raise ServiceError("copies exceeds the configured limit")

    object_id = require_text(obj.get("object_id"), "object.object_id", 160)
    content_kind = require_text(obj.get("content_kind"), "object.content_kind", 40)
    if content_kind not in _CONTENT_KINDS:
        raise ServiceError("object.content_kind is unsupported")
    size_bytes = obj.get("size_bytes")
    if type(size_bytes) is not int or size_bytes < 0 or size_bytes > _MAX_OBJECT_BYTES:
        raise ServiceError("object.size_bytes is outside the supported bound")
    content_hash = _require_sha256(obj.get("sha256"), "object.sha256")
    format_id = require_text(obj.get("format_id"), "object.format_id", 160)

    ingested_at = ingest.get("ingested_at_utc")
    if not _is_utc_timestamp(ingested_at):
        raise ServiceError("ingest.ingested_at_utc must be an offset-aware timestamp")
    source_ref = require_text(ingest.get("source_ref"), "ingest.source_ref", 512)
    validation_state = require_text(ingest.get("validation_state"), "ingest.validation_state", 32)
    if validation_state not in {"accepted", "quarantined", "rejected", "pending"}:
        raise ServiceError("ingest.validation_state is unsupported")
    original_preserved = ingest.get("original_preserved")
    if type(original_preserved) is not bool:
        raise ServiceError("ingest.original_preserved must be boolean")

    copies = [_validate_copy(item, index) for index, item in enumerate(copies_raw)]
    copy_ids = [item["copy_id"] for item in copies]
    if len(copy_ids) != len(set(copy_ids)):
        raise ServiceError("copy_id values must be unique")
    failure_domains = [item["failure_domain"] for item in copies]
    if validation_state == "accepted":
        if len(copies) < 2 or len(set(failure_domains)) < 2:
            raise ServiceError("accepted archive objects require two independent failure domains")
        if any(item["integrity_state"] != "verified" or not item["last_verified_utc"] for item in copies):
            raise ServiceError("accepted archive objects require verified replicas with verification timestamps")
        if not original_preserved:
            raise ServiceError("accepted archive objects must preserve the original bytes")

    access_class = require_text(policy.get("access_class"), "policy.access_class", 32)
    if access_class not in _ACCESS_CLASSES:
        raise ServiceError("policy.access_class is unsupported")
    retention_id = require_text(policy.get("retention_policy_id"), "policy.retention_policy_id", 160)
    rights_ref = require_text(policy.get("consent_or_rights_ref"), "policy.consent_or_rights_ref", 160)
    rpo = policy.get("rpo_seconds")
    rto = policy.get("rto_seconds")
    if type(rpo) is not int or rpo < 0 or type(rto) is not int or rto < 1:
        raise ServiceError("RPO must be a non-negative integer and RTO must be positive")

    event_id = require_text(audit.get("event_id"), "audit_head.event_id", 160)
    event_hash = _require_sha256(audit.get("event_sha256"), "audit_head.event_sha256")
    chain_hash = _require_sha256(audit.get("chain_sha256"), "audit_head.chain_sha256")

    dependencies = obj.get("dependencies", [])
    if not isinstance(dependencies, list) or len(dependencies) > 4096:
        raise ServiceError("object.dependencies must be a bounded array")
    normalized_dependencies = [require_text(item, "object.dependencies[]", 512) for item in dependencies]
    if len(normalized_dependencies) != len(set(normalized_dependencies)):
        raise ServiceError("object.dependencies must be unique")

    return {
        "schema": ARCHIVE_SCHEMA,
        "archive_id": archive_id,
        "object": {
            "object_id": object_id,
            "content_kind": content_kind,
            "size_bytes": size_bytes,
            "sha256": content_hash,
            "format_id": format_id,
            "dependencies": normalized_dependencies,
        },
        "ingest": {
            "ingested_at_utc": ingested_at,
            "source_ref": source_ref,
            "validation_state": validation_state,
            "original_preserved": original_preserved,
        },
        "copies": copies,
        "policy": {
            "access_class": access_class,
            "retention_policy_id": retention_id,
            "consent_or_rights_ref": rights_ref,
            "rpo_seconds": rpo,
            "rto_seconds": rto,
        },
        "audit_head": {
            "event_id": event_id,
            "event_sha256": event_hash,
            "chain_sha256": chain_hash,
        },
    }


def seal_digital_object(
    content: bytes,
    *,
    archive_id: str,
    object_id: str,
    content_kind: str,
    format_id: str,
    source_ref: str,
    copies: Sequence[ArchiveCopy],
    access_class: str = "internal",
    retention_policy_id: str = "default-v1",
    rights_ref: str = "rights-review-pending",
    rpo_seconds: int = 0,
    rto_seconds: int = 3600,
) -> dict[str, Any]:
    """Build a pending/quarantined manifest from bytes; acceptance is separate."""
    if not isinstance(content, bytes):
        raise ServiceError("content must be bytes")
    content_hash = hashlib.sha256(content).hexdigest()
    event = {
        "event_id": f"ingest:{object_id}",
        "event_type": "object.ingested",
        "recorded_at_utc": utc_now(),
        "object_sha256": content_hash,
        "source_ref": require_text(source_ref, "source_ref", 512),
    }
    event_hash = hashlib.sha256(canonical_json(event)).hexdigest()
    chain_hash = hashlib.sha256(("0" * 64 + event_hash).encode("ascii")).hexdigest()
    manifest = {
        "schema": ARCHIVE_SCHEMA,
        "archive_id": require_text(archive_id, "archive_id", 160),
        "object": {
            "object_id": require_text(object_id, "object_id", 160),
            "content_kind": require_text(content_kind, "content_kind", 40),
            "size_bytes": len(content),
            "sha256": content_hash,
            "format_id": require_text(format_id, "format_id", 160),
            "dependencies": [],
        },
        "ingest": {
            "ingested_at_utc": utc_now(),
            "source_ref": source_ref,
            "validation_state": "quarantined",
            "original_preserved": False,
        },
        "copies": [item.as_record() for item in copies],
        "policy": {
            "access_class": access_class,
            "retention_policy_id": retention_policy_id,
            "consent_or_rights_ref": rights_ref,
            "rpo_seconds": rpo_seconds,
            "rto_seconds": rto_seconds,
        },
        "audit_head": {
            "event_id": event["event_id"],
            "event_sha256": event_hash,
            "chain_sha256": chain_hash,
        },
    }
    return validate_archive_manifest(manifest)
