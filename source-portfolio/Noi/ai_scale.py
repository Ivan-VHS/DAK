from __future__ import annotations

import json
import os
import shutil
import subprocess
from dataclasses import dataclass
from typing import Any

PROTOCOL = "noi.ai-scale.v1"


@dataclass(frozen=True)
class AiScaleBackend:
    available: bool
    executable: str | None = None
    provider: str = ""
    version: str = ""
    real_time: bool = False
    message: str = "No compatible local AI Video Scale backend is installed."


def discover_backend() -> AiScaleBackend:
    """Discover only a backend that explicitly advertises Noi's real-time protocol."""
    explicit = os.environ.get("NOI_AI_SCALE_BACKEND", "").strip()
    executable = explicit or shutil.which("noi-ai-scale")
    if not executable:
        return AiScaleBackend(False)
    try:
        result = subprocess.run(
            [executable, "--noi-capabilities"],
            capture_output=True,
            text=True,
            timeout=2.5,
            check=False,
        )
    except (OSError, subprocess.TimeoutExpired) as exc:
        return AiScaleBackend(False, executable=executable, message=f"Backend probe failed: {exc}")
    if result.returncode != 0:
        return AiScaleBackend(False, executable=executable, message="Backend did not return a successful capability probe.")
    try:
        payload: Any = json.loads(result.stdout)
    except json.JSONDecodeError:
        return AiScaleBackend(False, executable=executable, message="Backend returned invalid JSON capabilities.")
    if not isinstance(payload, dict) or payload.get("protocol") != PROTOCOL:
        return AiScaleBackend(False, executable=executable, message=f"Backend does not implement {PROTOCOL}.")
    realtime = bool(payload.get("real_time_video_frames"))
    if not realtime:
        return AiScaleBackend(False, executable=executable, message="Backend is present but does not advertise real-time frame processing.")
    return AiScaleBackend(
        True,
        executable=executable,
        provider=str(payload.get("provider", "External model backend")),
        version=str(payload.get("version", "unknown")),
        real_time=True,
        message="Compatible local AI Video Scale backend found.",
    )
