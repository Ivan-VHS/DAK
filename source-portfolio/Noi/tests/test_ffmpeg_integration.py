from __future__ import annotations

import shutil
import subprocess

import pytest

from noi.lookdev import LENS_PROFILES, make_deinterlace_filter, make_lens_filters
from noi.mods import build_mod_filters, list_mods

FFMPEG = shutil.which("ffmpeg")
pytestmark = pytest.mark.skipif(FFMPEG is None, reason="FFmpeg CLI is not installed")


def _unwrap_lavfi(stage: str) -> str:
    assert stage.startswith("lavfi=[") and stage.endswith("]"), stage
    return stage[7:-1]


def _run_video_graph(label: str, graph: str) -> None:
    result = subprocess.run(
        [
            FFMPEG,
            "-hide_banner",
            "-loglevel",
            "error",
            "-f",
            "lavfi",
            "-i",
            "color=c=0x8090A0:s=96x64:r=1",
            "-vf",
            graph,
            "-frames:v",
            "1",
            "-f",
            "null",
            "-",
        ],
        capture_output=True,
        text=True,
        timeout=12,
        check=False,
    )
    assert result.returncode == 0, f"{label}: {result.stderr}\nFilter: {graph}"


def test_every_lens_profile_runs_through_ffmpeg():
    for name in LENS_PROFILES:
        stages = make_lens_filters(name)
        if stages:
            _run_video_graph(f"Lens profile {name}", _unwrap_lavfi(stages[0]))


def test_every_builtin_mod_runs_through_ffmpeg():
    for mod in list_mods():
        stages = build_mod_filters(mod)
        if stages:
            _run_video_graph(f"Mod {mod.mod_id}", ",".join(_unwrap_lavfi(stage) for stage in stages))


def test_live_deinterlace_profiles_run_through_ffmpeg():
    for name in ("Studio Motion Adaptive (BWDIF)", "Compatibility (YADIF)"):
        stages = make_deinterlace_filter(name)
        assert len(stages) == 1
        _run_video_graph(name, _unwrap_lavfi(stages[0]))


