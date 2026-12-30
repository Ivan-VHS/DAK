from __future__ import annotations

import json
from dataclasses import asdict, dataclass
from datetime import datetime, timezone
import uuid
from pathlib import Path
from typing import Any

from .settings import config_dir


@dataclass(frozen=True)
class StudyMarker:
    marker_id: str
    media_path: str
    position_seconds: float
    label: str
    created_at: str
    fps: float | None = None

    @property
    def frame_number(self) -> int | None:
        if not self.fps or self.fps <= 0:
            return None
        return round(self.position_seconds * self.fps)


class StudyMarkerStore:
    """Local-only frame marker store for technique study and replay review."""

    def __init__(self, path: Path | None = None) -> None:
        self.path = path or (config_dir() / "study" / "markers.v1.json")

    def _read(self) -> list[dict[str, Any]]:
        try:
            payload = json.loads(self.path.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError):
            return []
        rows = payload.get("markers", []) if isinstance(payload, dict) else []
        return [row for row in rows if isinstance(row, dict)] if isinstance(rows, list) else []

    def list_for_media(self, media_path: str) -> list[StudyMarker]:
        result: list[StudyMarker] = []
        for row in self._read():
            if row.get("media_path") != media_path:
                continue
            try:
                marker = StudyMarker(
                    marker_id=str(row["marker_id"]),
                    media_path=str(row["media_path"]),
                    position_seconds=max(0.0, float(row["position_seconds"])),
                    label=str(row.get("label", "Marker"))[:80],
                    created_at=str(row.get("created_at", "")),
                    fps=float(row["fps"]) if row.get("fps") else None,
                )
            except (KeyError, TypeError, ValueError):
                continue
            result.append(marker)
        return sorted(result, key=lambda marker: marker.position_seconds)

    def add(self, media_path: str, position_seconds: float, label: str, fps: float | None = None) -> StudyMarker:
        if not media_path:
            raise ValueError("Load a video before creating a marker")
        position = float(position_seconds)
        if position < 0:
            raise ValueError("Marker position cannot be negative")
        clean_label = str(label).strip()[:80]
        if not clean_label:
            clean_label = "Review marker"
        stamp = datetime.now(timezone.utc).isoformat()
        marker = StudyMarker(
            marker_id=f"m-{uuid.uuid4().hex}",
            media_path=media_path,
            position_seconds=position,
            label=clean_label,
            created_at=stamp,
            fps=float(fps) if fps and float(fps) > 0 else None,
        )
        rows = self._read()
        rows.append(asdict(marker))
        self._write(rows[-2000:])
        return marker

    def remove(self, marker_id: str) -> bool:
        rows = self._read()
        remaining = [row for row in rows if row.get("marker_id") != marker_id]
        if len(remaining) == len(rows):
            return False
        self._write(remaining)
        return True

    def export(self, media_path: str, destination: Path) -> int:
        rows = [asdict(marker) for marker in self.list_for_media(media_path)]
        destination = Path(destination)
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_text(json.dumps({"schema": "noi.review.v1", "media_path": media_path, "markers": rows}, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        return len(rows)

    def _write(self, rows: list[dict[str, Any]]) -> None:
        self.path.parent.mkdir(parents=True, exist_ok=True)
        temporary = self.path.with_suffix(".tmp")
        temporary.write_text(json.dumps({"schema": "noi.study-markers.v1", "markers": rows}, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        temporary.replace(self.path)
