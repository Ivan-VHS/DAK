import json
from pathlib import Path

from noi.study import StudyMarkerStore


def test_review_markers_round_trip_and_export(tmp_path: Path):
    store = StudyMarkerStore(tmp_path / "markers.json")
    first = store.add("/media/clip.mp4", 12.5, "Impact", 50.0)
    second = store.add("/media/clip.mp4", 18.0, "Recovery", 50.0)
    assert first.frame_number == 625
    markers = store.list_for_media("/media/clip.mp4")
    assert [item.label for item in markers] == ["Impact", "Recovery"]
    report = tmp_path / "review.json"
    assert store.export("/media/clip.mp4", report) == 2
    payload = json.loads(report.read_text(encoding="utf-8"))
    assert payload["schema"] == "noi.review.v1"
    assert len(payload["markers"]) == 2
    assert store.remove(first.marker_id)
    assert [item.marker_id for item in store.list_for_media("/media/clip.mp4")] == [second.marker_id]
