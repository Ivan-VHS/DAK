"""Read-only metric deltas between validated OPlague device snapshots."""
from __future__ import annotations

from collections.abc import Mapping
from datetime import datetime, timedelta
from typing import Any

from tools.federation import SNAPSHOT_SCHEMA, _validated_metrics, _validated_snapshot


def _capture_time(snapshot: Mapping[str, Any], label: str) -> datetime:
    value = snapshot.get("captured_utc")
    if not isinstance(value, str):
        raise TypeError(f"{label}.captured_utc must be date-time text")
    try:
        captured = datetime.fromisoformat(value.replace("Z", "+00:00"))
    except ValueError as error:
        raise ValueError(f"{label}.captured_utc must be ISO 8601") from error
    if captured.tzinfo is None or captured.utcoffset() is None:
        raise ValueError(f"{label}.captured_utc must include a timezone")
    if captured.utcoffset() != timedelta(0):
        raise ValueError(f"{label}.captured_utc must be normalized to UTC")
    return captured


def build_snapshot_delta(
    before: Mapping[str, Any],
    after: Mapping[str, Any],
) -> dict[str, Any]:
    """Compare two integrity-checked snapshots without exposing device identities.

    Metric deltas are descriptive only. A positive delta is not inherently
    good or bad: the meaning depends on the metric and its collection context.
    """
    _validated_snapshot(before, "before")
    _validated_snapshot(after, "after")
    before_metrics = _validated_metrics(before, "before")
    after_metrics = _validated_metrics(after, "after")
    before_time = _capture_time(before, "before")
    after_time = _capture_time(after, "after")
    if after_time <= before_time:
        raise ValueError("after snapshot must be captured later than before snapshot")

    before_sha = before.get("snapshot_sha256")
    after_sha = after.get("snapshot_sha256")
    if not isinstance(before_sha, str) or not isinstance(after_sha, str):
        raise ValueError("snapshots must carry validated SHA-256 digests")
    if set(before_metrics) != set(after_metrics):
        raise ValueError("snapshot metric dimensions must match")

    metrics: dict[str, dict[str, float | str | None]] = {}
    changed: list[str] = []
    for name in sorted(before_metrics):
        previous = before_metrics[name]
        current = after_metrics[name]
        delta = current - previous
        relative = (delta / previous * 100.0) if previous != 0.0 else None
        direction = "unchanged" if delta == 0.0 else ("increased" if delta > 0.0 else "decreased")
        metrics[name] = {
            "before": previous,
            "after": current,
            "delta": delta,
            "relative_change_percent": relative,
            "direction": direction,
        }
        if delta != 0.0:
            changed.append(name)

    return {
        "schema": "oplage.snapshot-delta.v1",
        "mode": "read_only",
        "before": {
            "captured_utc": before_time.isoformat().replace("+00:00", "Z"),
            "snapshot_sha256": before_sha,
        },
        "after": {
            "captured_utc": after_time.isoformat().replace("+00:00", "Z"),
            "snapshot_sha256": after_sha,
        },
        "metrics": metrics,
        "changed_metrics": changed,
        "semantics": (
            "Metric deltas are descriptive. They do not establish device health, "
            "driver authenticity, compatibility, safety or a recommended action."
        ),
    }
