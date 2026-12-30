from __future__ import annotations
from typing import Any

def verify_artifact_receipt(expected: dict[str, Any], actual: dict[str, Any]) -> tuple[str, str]:
    """Compare a declared artifact identity, target and digest with a verified receipt."""
    if expected.get("artifact_id") != actual.get("artifact_id"):
        return "mismatch", "artifact identity differs"
    if expected.get("target_id") != actual.get("target_id"):
        return "mismatch", "target identity differs"
    if expected.get("digest") != actual.get("digest"):
        return "mismatch", "artifact digest differs"
    if actual.get("status") != "verified":
        return "pending", "artifact receipt is not verified"
    return "ok", "artifact receipt matches the declared build contract"
