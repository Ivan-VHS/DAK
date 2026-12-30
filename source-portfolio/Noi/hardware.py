from __future__ import annotations

import os
import platform
import shutil
import subprocess
from dataclasses import asdict, dataclass
from typing import Any


@dataclass(frozen=True)
class HardwareReport:
    os_name: str
    os_release: str
    architecture: str
    cpu_threads: int
    ffmpeg: str | None
    ffprobe: str | None
    ffplay: str | None
    ffmpeg_hwaccels: tuple[str, ...]
    nvidia_smi: str | None
    vulkaninfo: str | None

    def as_dict(self) -> dict[str, Any]:
        return asdict(self)


def _bounded_output(command: list[str], timeout: float = 1.5) -> str:
    try:
        result = subprocess.run(command, capture_output=True, text=True, timeout=timeout, check=False)
    except (OSError, subprocess.TimeoutExpired):
        return ""
    return result.stdout.strip() if result.returncode == 0 else ""


def collect_hardware_report() -> HardwareReport:
    """Read-only host inventory used by the Pytyliki and OPlague adapters."""
    ffmpeg = shutil.which("ffmpeg")
    accelerators: tuple[str, ...] = ()
    if ffmpeg:
        output = _bounded_output([ffmpeg, "-hide_banner", "-hwaccels"])
        accelerators = tuple(line.strip() for line in output.splitlines() if line.strip() and not line.startswith("Hardware acceleration"))
    return HardwareReport(
        os_name=platform.system(),
        os_release=platform.release(),
        architecture=platform.machine(),
        cpu_threads=os.cpu_count() or 1,
        ffmpeg=ffmpeg,
        ffprobe=shutil.which("ffprobe"),
        ffplay=shutil.which("ffplay.exe" if os.name == "nt" else "ffplay"),
        ffmpeg_hwaccels=accelerators,
        nvidia_smi=shutil.which("nvidia-smi"),
        vulkaninfo=shutil.which("vulkaninfo"),
    )
