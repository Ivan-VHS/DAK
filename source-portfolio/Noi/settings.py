from __future__ import annotations

import json
import logging
import os
from pathlib import Path
from typing import Any

APP_DIR_NAME = "Noi"


def config_dir() -> Path:
    """Return the platform-appropriate per-user configuration directory."""
    if os.name == "nt":
        base = Path(os.environ.get("APPDATA", Path.home() / "AppData" / "Roaming"))
    elif os.sys.platform == "darwin":
        base = Path.home() / "Library" / "Application Support"
    else:
        base = Path(os.environ.get("XDG_CONFIG_HOME", Path.home() / ".config"))
    path = base / APP_DIR_NAME
    path.mkdir(parents=True, exist_ok=True)
    return path


def setup_logging() -> Path:
    log_dir = config_dir() / "logs"
    log_dir.mkdir(parents=True, exist_ok=True)
    log_path = log_dir / "noi.log"
    logging.basicConfig(
        level=logging.INFO,
        format="%(asctime)s %(levelname)s %(name)s: %(message)s",
        handlers=[logging.FileHandler(log_path, encoding="utf-8"), logging.StreamHandler()],
        force=True,
    )
    return log_path


class Settings:
    DEFAULTS: dict[str, Any] = {
        "volume": 70,
        "muted": False,
        "speed": 1.0,
        "hwdec": "software",
        "interpolation": False,
        "contrast": 1.0,
        "brightness": 0.0,
        "saturation": 1.0,
        "sharpen": 0.0,
        "denoise": 0.0,
        "deband": False,
        "lut_category": "Majestic",
        "lut_name": "Crown",
        "lut_enabled": False,
        "lens_profile": "Off / Original",
        "upscale_profile": "Kalipso-Ult Auto",
        "deinterlace_profile": "Off / Auto",
        "shader_stack": [],
        "color_mode": "Native / Automatic",
        "focus_assist": "Off",
        "active_mod_id": "",
        "study_profile": "General Frame Review",
        "arrangement_profiles": {},
        "resume_playback": True,
        "last_file": "",
        "last_position": 0.0,
        "window_geometry": "1440x900",
        # UI preferences are versioned and migrated without discarding user layouts.
        "ui_config_version": 4,
        "frame_counter_enabled": False,
        "auto_hide_ui": True,
        "reduced_motion": None,  # None means follow the operating system.
        "high_contrast": None,   # None means follow the operating system.
        "pixel_shift_enabled": True,
        "recent_tools": [],
        "workspace_presets": {},
        "inspector_pinned": False,
    }

    def __init__(self, path: Path | None = None) -> None:
        self.path = path or (config_dir() / "settings.json")
        self.data = dict(self.DEFAULTS)
        self.load()

    def load(self) -> None:
        try:
            if self.path.exists():
                loaded = json.loads(self.path.read_text(encoding="utf-8"))
                if isinstance(loaded, dict):
                    self.data.update({k: v for k, v in loaded.items() if k in self.DEFAULTS})
                    version = int(self.data.get("ui_config_version", 1) or 1)
                    if version < 2:
                        # Additive migration: preserve all existing settings and arrangement profiles.
                        self.data.setdefault("auto_hide_ui", True)
                        self.data.setdefault("reduced_motion", None)
                        self.data.setdefault("high_contrast", None)
                        self.data.setdefault("pixel_shift_enabled", True)
                        self.data["ui_config_version"] = 2
                    if int(self.data.get("ui_config_version", 2) or 2) < 3:
                        # Add recent command history and named workspace snapshots
                        # without overwriting user-owned picture arrangements.
                        self.data.setdefault("recent_tools", [])
                        self.data.setdefault("workspace_presets", {})
                        self.data["ui_config_version"] = 3
                    if int(self.data.get("ui_config_version", 3) or 3) < 4:
                        # Add optional frame diagnostics without changing the default minimal OSD.
                        self.data.setdefault("frame_counter_enabled", False)
                        self.data["ui_config_version"] = 4
        except (OSError, json.JSONDecodeError) as exc:
            logging.getLogger(__name__).warning("Could not load settings: %s", exc)

    def save(self) -> None:
        self.path.parent.mkdir(parents=True, exist_ok=True)
        temporary = self.path.with_suffix(".json.tmp")
        temporary.write_text(json.dumps(self.data, indent=2, ensure_ascii=False), encoding="utf-8")
        temporary.replace(self.path)

    def get(self, key: str, default: Any = None) -> Any:
        return self.data.get(key, default)

    def set(self, key: str, value: Any) -> None:
        if key not in self.DEFAULTS:
            raise KeyError(f"Unknown setting: {key}")
        self.data[key] = value
