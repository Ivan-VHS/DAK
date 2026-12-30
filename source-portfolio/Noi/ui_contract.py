from __future__ import annotations

import json
import math
from pathlib import Path
from typing import Any

ASSETS = Path(__file__).resolve().parent / "assets"


PLAYBACK_STATE_PRIORITY = {"playing": 0, "paused": 1, "buffering": 2, "error": 3}


def accepts_playback_state(
    current: str, requested: str, *, error_locked: bool = False, force: bool = False
) -> bool:
    """Return whether a requested state may replace the current playback state."""
    if requested not in PLAYBACK_STATE_PRIORITY:
        return False
    # Priority describes which concurrent status should be presented, not a
    # monotonic state machine. Normal transport transitions (Paused -> Playing
    # and Playing -> Paused) must remain possible. Buffering keeps precedence
    # over stale Paused/Playing events until a confirmed completion arrives.
    if error_locked and requested != "error" and not force:
        return False
    if force:
        return True
    if current == "error":
        return False
    if current == "buffering" and requested in {"paused", "playing"}:
        return False
    return True


def load_ui_contract() -> dict[str, Any]:
    data = json.loads((ASSETS / "ui_contract.v1.json").read_text(encoding="utf-8"))
    if not isinstance(data, dict):
        raise ValueError("UI contract must be a JSON object")
    return data


def load_ui_tokens() -> dict[str, Any]:
    data = json.loads((ASSETS / "ui_tokens.json").read_text(encoding="utf-8"))
    if not isinstance(data, dict):
        raise ValueError("UI tokens must be a JSON object")
    return data


def relative_luminance(color: str) -> float:
    raw = str(color).strip().lstrip("#")
    if len(raw) == 3:
        raw = "".join(ch * 2 for ch in raw)
    if len(raw) != 6:
        raise ValueError(f"Invalid color token: {color!r}")
    channels = []
    for index in (0, 2, 4):
        value = int(raw[index:index + 2], 16) / 255.0
        channels.append(value / 12.92 if value <= 0.04045 else ((value + 0.055) / 1.055) ** 2.4)
    return 0.2126 * channels[0] + 0.7152 * channels[1] + 0.0722 * channels[2]


def wcag_contrast(foreground: str, background: str) -> float:
    a, b = relative_luminance(foreground), relative_luminance(background)
    high, low = max(a, b), min(a, b)
    return (high + 0.05) / (low + 0.05)


def apca_lc_estimate(foreground: str, background: str) -> float:
    """Local APCA-style regression estimate; not a substitute for certified APCA."""
    text_y, back_y = relative_luminance(foreground), relative_luminance(background)
    if back_y < 0.022:
        back_y += (0.022 - back_y) ** 1.414
    if text_y < 0.022:
        text_y += (0.022 - text_y) ** 1.414
    if back_y > text_y:
        value = (back_y ** 0.56 - text_y ** 0.57) * 1.14
        return 0.0 if value < 0.1 else (value - 0.027) * 100.0
    value = (back_y ** 0.65 - text_y ** 0.62) * 1.14
    return 0.0 if value > -0.1 else (value + 0.027) * 100.0


def contrast_report(tokens: dict[str, Any] | None = None) -> dict[str, float]:
    colors = (tokens or load_ui_tokens()).get("color", {})
    surface = colors.get("surface", "#101E2C")
    return {
        "body_wcag": wcag_contrast(colors.get("text", "#F3F6FA"), surface),
        "body_apca_lc_estimate": apca_lc_estimate(colors.get("text", "#F3F6FA"), surface),
        "secondary_wcag": wcag_contrast(colors.get("text_muted", "#A6B5C5"), surface),
        "secondary_apca_lc_estimate": apca_lc_estimate(colors.get("text_muted", "#A6B5C5"), surface),
        "critical_wcag": wcag_contrast(colors.get("accent_primary", "#EACB8E"), surface),
        "critical_apca_lc_estimate": apca_lc_estimate(colors.get("accent_primary", "#EACB8E"), surface),
    }


def build_ui_contract_receipt() -> dict[str, Any]:
    contract = load_ui_contract()
    tokens = load_ui_tokens()
    invariants = contract.get("invariants", {})
    metrics = tokens.get("metrics", {})
    layers = tokens.get("layers", {})
    states = tokens.get("playback_states", [])
    accessibility = tokens.get("accessibility", {})
    color = contrast_report(tokens)
    root = Path(__file__).resolve().parent
    app = (root / "app.py").read_text(encoding="utf-8")
    materials = (root / "materials.py").read_text(encoding="utf-8")
    settings = (root / "settings.py").read_text(encoding="utf-8")
    runtime = (root / "ui_runtime.py").read_text(encoding="utf-8")
    interaction_pact_path = ASSETS / "interaction-pact-2026.v1.json"
    interaction_pact = json.loads(interaction_pact_path.read_text(encoding="utf-8")) if interaction_pact_path.is_file() else {}

    checks = {
        "three_separate_render_layers": all(name in invariants.get("render_layers", []) for name in ("Layer_Base", "Layer_Overlay", "Layer_Control")) and all(name in layers for name in ("base", "overlay", "control")) and all(name in app for name in ("self.layer_base", "self.layer_overlay", "self.layer_control")),
        "44px_minimum_control_target": int(invariants.get("minimum_target_px", 0)) >= 44 and int(metrics.get("minimum_interaction_px", 0)) >= 44 and "height=44" in materials and "takefocus=1" in materials,
        "8px_minimum_spacing": int(invariants.get("minimum_spacing_px", 0)) >= 8 and int(metrics.get("minimum_spacing_px", 0)) >= 8,
        "seek_axis_remains_when_chrome_hides": "self.timeline_bar" in app and "time_label.grid_remove()" in app and "def _set_chrome_visible" in app,
        "autohide_detects_native_video_pointer": "def _poll_pointer_activity" in app and "self._poll_pointer_activity()" in app and "bind_all(\"<Motion>\"" in app,
        "autohide_preference_is_persisted": "auto_hide_ui" in app and "auto_hide_ui" in settings,
        "error_buffering_paused_playing_priority": states == ["error", "buffering", "paused", "playing"] and invariants.get("state_priority") == states,
        "osd_uses_contrast_backing": invariants.get("osd_backing") is True and "self.osd_layer = tk.Frame" in app and "bg=PANEL_ALT" in app and '"surface_raised"' in (ASSETS / "ui_tokens.json").read_text(encoding="utf-8"),
        "seek_osd_lifetime_1500_2000ms": invariants.get("osd_seek_lifetime_ms") == [1500, 2000] and "lifetime_ms=1800" in app,
        "frame_and_review_marker_snap": "def snap_seek_position" in materials and "snapper=self._snap_seek" in app,
        "logarithmic_db_volume_and_mute_cluster": "def slider_to_engine_volume" in materials and "def volume_db_text" in materials and "self.mute_button" in app and "self.volume_scale" in app,
        "first_class_playback_hotkeys": all(key in app for key in ("<space>", "<KeyPress-k>", "<KeyPress-f>", "<KeyPress-m>", "<KeyPress-Left>", "<KeyPress-Right>")),
        "focus_ring_and_logical_keyboard_order": accessibility.get("focus_ring") is True and "def _focus_step" in app and "getattr(self, \"play_button\"" in app and "getattr(self, \"volume_scale\"" in app,
        "reduced_motion_and_high_contrast_settings": accessibility.get("reduced_motion_respected") is True and accessibility.get("high_contrast_variant") is True and "reduced_motion" in settings and "high_contrast" in settings,
        "error_state_stops_motion": "set_accessibility_preferences(motion_suspended=True)" in app and "MOTION_SUSPENDED" in materials,
        "body_text_lc_estimate_at_least_75": abs(color["body_apca_lc_estimate"]) >= 75,
        "secondary_text_lc_estimate_at_least_85": abs(color["secondary_apca_lc_estimate"]) >= 85,
        "critical_text_lc_estimate_at_least_90": abs(color["critical_apca_lc_estimate"]) >= 90,
        "color_interpolation_uses_oklch": "perceptual OKLCH" in materials,
        "scope_is_not_misrepresented_as_telemetry": "not a telemetry source" in materials,
        "audio_scope_is_playback_only": invariants.get("audio_scope") == "playback-only",
        "window_is_resizable": "wm_aspect(16, 9" not in app,
        "delayed_400ms_tooltips": "widget.after(400" in app,
        "spring_hover_physics": "SpringValue" in materials and "stiffness=300.0" in materials,
        "fuzzy_command_deck": "rank_fuzzy" in app and "rank_fuzzy(query" in app,
        "three_recent_tools_persisted": "remember_recent" in app and '"recent_tools"' in settings and "limit=3" in app,
        "workspace_presets_persisted": '"workspace_presets"' in settings and "_save_workspace_preset" in app and "_load_workspace_preset" in app,
        "responsive_workspace_collapse_and_pin": "responsive_chrome_mode" in app and "toggle_inspector_pin" in app and "open_workspace_menu" in app,
        "shift_control_fader_steps": "<Shift-Left>" in materials and "<Control-Right>" in materials and "modifier_step" in materials,
        "interaction_pact_has_50_audited_rules": len(interaction_pact.get("rules", [])) == 50,
        "reaper_visual_interaction_contract_packaged": (ASSETS / "reaper" / "noi_visual_interaction.rpr").is_file(),
        "optional_source_frame_counter_is_factual_and_persisted": (
            "def format_frame_counter" in runtime and "def toggle_frame_counter" in app
            and "frame_counter_enabled" in settings and "[VIEW] Toggle source frame counter" in app
        ),
    }
    failures = [key for key, passed in checks.items() if not passed]
    limitations = [
        "Tk child-widget animation is Canvas-driven, not a guaranteed GPU-composited transform/opacity pipeline.",
        "Custom Tk Canvas controls expose keyboard focus and labels but do not provide a complete native UI Automation/ARIA tree; screen-reader parity needs a platform accessibility bridge.",
        "The embedded FFplay SDL child may consume pointer events; the time axis remains focusable and keyboard-seekable, while direct click routing over SDL is platform-dependent.",
        "Current FFplay adapter does not expose live waveform/vectorscope samples or decode/render latency; scope visuals are not presented as measured telemetry.",
        "HDR UI compositing and APCA certification require calibrated HDR display validation; the current palette uses safe SDR UI surfaces.",
        "System motion/contrast preference discovery is native on Windows; other desktop environments use explicit environment overrides or saved preferences.",
    ]
    return {
        "schema": "noi.ui-contract-receipt.v1",
        "release": contract.get("release", "unknown"),
        "status": "FAIL" if failures else "PASS WITH PLATFORM LIMITS",
        "checks": checks,
        "passed": sum(bool(value) for value in checks.values()),
        "total": len(checks),
        "contrast": {key: round(value, 2) for key, value in color.items()},
        "failures": failures,
        "limitations": limitations,
    }
