"""Deterministic, read-only OPlague evidence envelopes for the PytyRe bridge.

The module serializes already-inspected metadata. It never opens device nodes,
reads package payloads, installs drivers, or turns finite observations into proof.
"""
from __future__ import annotations

import hashlib
import json
import math
import re
from collections.abc import Mapping, Sequence
from typing import Any

SCHEMA = "pytyre.oplage-evidence.v1"
MAX_RECORDS = 20_000
MAX_METRICS_PER_RECORD = 128
MAX_SOURCE_BYTES = 512 * 1024 * 1024
_MAX_TEXT = 768
_HASH = re.compile(r"^[0-9a-f]{64}$")
_REVISION = re.compile(r"^(?:[0-9a-f]{40}|[0-9a-f]{64})$")
_TOKEN = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._:-]{0,127}$")
_RECORD_KINDS = {"device", "driver", "measurement"}
_RECORD_STATES = {"observed", "unknown", "assumption", "finite_check"}
_METRIC_STATES = {"known", "unknown", "approximate"}


def _text(value: Any, field: str, limit: int = _MAX_TEXT) -> str:
    if not isinstance(value, str):
        raise TypeError(f"{field} must be text")
    if not value or len(value) > limit or value != value.strip():
        raise ValueError(f"{field} must contain 1..{limit} trimmed characters")
    if any(ord(ch) < 0x20 or ord(ch) == 0x7F for ch in value):
        raise ValueError(f"{field} contains a control character")
    return value


def _integer(value: Any, field: str, minimum: int, maximum: int) -> int:
    if isinstance(value, bool) or not isinstance(value, int):
        raise TypeError(f"{field} must be an integer")
    if value < minimum or value > maximum:
        raise ValueError(f"{field} is outside its allowed range")
    return value


def _source_path(value: Any) -> str:
    path = _text(value, "source_path")
    if path.startswith(("/", "\\")) or "\\" in path or ":" in path:
        raise ValueError("source_path must be a relative POSIX path")
    parts = path.split("/")
    if any(part in {"", ".", ".."} for part in parts):
        raise ValueError("source_path contains an unsafe path component")
    return path


def _metric_value(value: Any, field: str) -> str:
    if isinstance(value, bool) or value is None:
        raise TypeError(f"{field} must be a finite number or bounded text")
    if isinstance(value, int):
        rendered = str(value)
    elif isinstance(value, float):
        if not math.isfinite(value):
            raise ValueError(f"{field} must be finite")
        rendered = format(value, ".17g")
    elif isinstance(value, str):
        rendered = _text(value, field, 96)
    else:
        raise TypeError(f"{field} must be a finite number or bounded text")
    if not rendered or len(rendered) > 96:
        raise ValueError(f"{field} is too large")
    return rendered


def _normalize_metric(metric: Any) -> dict[str, str]:
    if not isinstance(metric, Mapping):
        raise TypeError("metric records must be mappings")
    metric_id = _text(metric.get("id"), "metric.id", 128)
    if not _TOKEN.fullmatch(metric_id):
        raise ValueError("metric.id contains unsupported characters")
    state = _text(metric.get("state"), "metric.state", 16)
    if state not in _METRIC_STATES:
        raise ValueError(f"unsupported metric state: {state}")
    unit = metric.get("unit", "1")
    unit = _text(unit, "metric.unit", 32)
    value = metric.get("value")
    if state == "unknown":
        if value not in (None, ""):
            raise ValueError("unknown metrics must not carry a value")
        rendered = ""
    else:
        rendered = _metric_value(value, "metric.value")
    return {"id": metric_id, "state": state, "value": rendered, "unit": unit}


def _normalize_record(record: Any) -> dict[str, Any]:
    if not isinstance(record, Mapping):
        raise TypeError("evidence records must be mappings")
    record_id = _text(record.get("record_id"), "record_id", 128)
    if not _TOKEN.fullmatch(record_id):
        raise ValueError("record_id contains unsupported characters")
    kind = _text(record.get("kind"), "kind", 16)
    state = _text(record.get("state"), "state", 24)
    if kind not in _RECORD_KINDS:
        raise ValueError(f"unsupported evidence kind: {kind}")
    if state not in _RECORD_STATES:
        raise ValueError(f"unsupported evidence state: {state}")
    subject_id = _text(record.get("subject_id"), "subject_id", 256)

    metrics = record.get("metrics", ())
    if not isinstance(metrics, (list, tuple)):
        raise TypeError("metrics must be a list or tuple")
    if len(metrics) > MAX_METRICS_PER_RECORD:
        raise ValueError(f"record exceeds {MAX_METRICS_PER_RECORD} metrics")
    normalized = sorted((_normalize_metric(item) for item in metrics), key=lambda x: x["id"])
    metric_ids = [item["id"] for item in normalized]
    if len(set(metric_ids)) != len(metric_ids):
        raise ValueError("duplicate metric id in evidence record")

    return {
        "record_id": record_id,
        "kind": kind,
        "subject_id": subject_id,
        "state": state,
        "metrics": normalized,
    }


def build_manifest(
    records: Sequence[Mapping[str, Any]],
    *,
    repository: str,
    revision: str,
    source_path: str,
    source_sha256: str,
    source_size: int,
    observed_at_ns: int,
) -> dict[str, Any]:
    """Build a stable envelope from a frozen, read-only inspection snapshot."""
    repository = _text(repository, "repository", 128)
    if repository.count("/") != 1:
        raise ValueError("repository must use owner/name form")
    revision = _text(revision, "revision", 64)
    if not _REVISION.fullmatch(revision):
        raise ValueError("revision must be a 40- or 64-character lowercase hex hash")
    source_path = _source_path(source_path)
    source_sha256 = _text(source_sha256, "source_sha256", 64)
    if not _HASH.fullmatch(source_sha256):
        raise ValueError("source_sha256 must be a lowercase SHA-256 digest")
    source_size = _integer(source_size, "source_size", 0, MAX_SOURCE_BYTES)
    observed_at_ns = _integer(observed_at_ns, "observed_at_ns", 1, 2**63 - 1)

    if not isinstance(records, (list, tuple)):
        raise TypeError("records must be a list or tuple")
    if len(records) > MAX_RECORDS:
        raise ValueError(f"manifest exceeds {MAX_RECORDS} records")

    normalized = sorted((_normalize_record(record) for record in records), key=lambda x: x["record_id"])
    record_ids = [item["record_id"] for item in normalized]
    if len(set(record_ids)) != len(record_ids):
        raise ValueError("duplicate evidence record_id")

    body = {
        "schema": SCHEMA,
        "version": 1,
        "repository": repository,
        "revision": revision,
        "source": {
            "path": source_path,
            "sha256": source_sha256,
            "size_bytes": source_size,
        },
        "observed_at_ns": observed_at_ns,
        "mode": "read_only_snapshot",
        "epistemic_boundary": "observations_and_bounded_checks_only",
        "universal_proof": False,
        "device_mutation": False,
        "records": normalized,
    }
    canonical = json.dumps(body, ensure_ascii=False, sort_keys=True,
                           separators=(",", ":"), allow_nan=False)
    return {**body, "manifest_sha256": hashlib.sha256(canonical.encode("utf-8")).hexdigest()}


def canonical_json(manifest: Mapping[str, Any]) -> str:
    """Serialize a previously built manifest with stable key and separator order."""
    if not isinstance(manifest, Mapping) or manifest.get("schema") != SCHEMA:
        raise ValueError("manifest must be a PytyRe OPlague evidence v1 record")
    expected = manifest.get("manifest_sha256")
    body = {key: value for key, value in manifest.items() if key != "manifest_sha256"}
    canonical = json.dumps(body, ensure_ascii=False, sort_keys=True,
                           separators=(",", ":"), allow_nan=False)
    digest = hashlib.sha256(canonical.encode("utf-8")).hexdigest()
    if expected != digest:
        raise ValueError("manifest digest does not match its canonical content")
    return json.dumps(manifest, ensure_ascii=False, sort_keys=True,
                      separators=(",", ":"), allow_nan=False)
