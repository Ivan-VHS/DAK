from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def _rgb(value: str) -> tuple[float, float, float]:
    text = value.strip().lstrip("#")
    if len(text) != 6:
        raise ValueError(f"invalid RGB token: {value!r}")
    channels = [int(text[index:index + 2], 16) / 255.0 for index in (0, 2, 4)]
    return tuple(channel / 12.92 if channel <= 0.04045 else ((channel + 0.055) / 1.055) ** 2.4 for channel in channels)


def _luminance(value: str) -> float:
    red, green, blue = _rgb(value)
    return 0.2126 * red + 0.7152 * green + 0.0722 * blue


def contrast_ratio(foreground: str, background: str) -> float:
    first, second = sorted((_luminance(foreground), _luminance(background)), reverse=True)
    return (first + 0.05) / (second + 0.05)


def verify() -> dict:
    tokens = json.loads((ROOT / "src/noi/assets/ui_tokens.json").read_text(encoding="utf-8"))
    covenant = json.loads((ROOT / "design/visual-covenant.v1.json").read_text(encoding="utf-8"))
    color_covenant = json.loads((ROOT / "design/color-covenant-2026.v1.json").read_text(encoding="utf-8"))
    interaction_pact = json.loads((ROOT / "design/interaction-pact-2026.v1.json").read_text(encoding="utf-8"))
    app_source = (ROOT / "src/noi/app.py").read_text(encoding="utf-8")
    colors = tokens["color"]
    metrics = tokens["metrics"]
    layers = tokens["layers"]
    failures: list[str] = []

    if tokens.get("schema") != "noi.ui-tokens.v2":
        failures.append("runtime color token schema is not ui-tokens.v2")
    if metrics.get("minimum_interaction_px") != 44:
        failures.append("minimum interaction target is not 44 px")
    if metrics.get("chrome_hide_delay_ms") != 2400:
        failures.append("chrome auto-hide delay is not 2400 ms")
    if metrics.get("toast_lifetime_ms") != 1800:
        failures.append("seek OSD lifetime is not 1800 ms")
    if metrics.get("minimum_spacing_px") != 8:
        failures.append("minimum control spacing is not 8 px")
    if tokens.get("playback_states") != ["error", "buffering", "paused", "playing"]:
        failures.append("playback state priority order is incorrect")
    if set(layers) != {"base", "overlay", "control"}:
        failures.append("the three render layers are not separately declared")
    if tokens.get("volume", {}).get("control_domain") != "perceptual-dB":
        failures.append("volume control is not declared in perceptual dB")
    if covenant.get("invariants", {}).get("audio_scope") != "playback-only":
        failures.append("Noi audio scope must remain playback-only")
    if "def _layout_main_drawers" not in app_source or "def _resize_video_surface" not in app_source:
        failures.append("responsive drawers or source-aspect fitting are missing")
    if "display_aspect" not in app_source:
        failures.append("source display-aspect handling is missing")
    color_rules = [rule for section in color_covenant.get("sections", []) for rule in section.get("rules", [])]
    if len(color_rules) != 50:
        failures.append(f"color covenant contains {len(color_rules)} rules, expected 50")
    allowed_statuses = {"implemented", "partial", "platform-limited", "not-enabled", "requires-hardware"}
    if any(rule.get("status") not in allowed_statuses for rule in color_rules):
        failures.append("color covenant has an unknown or missing implementation status")
    interaction_rules = interaction_pact.get("rules", [])
    if len(interaction_rules) != 50:
        failures.append(f"interaction pact contains {len(interaction_rules)} rules, expected 50")
    if len({rule.get("id") for rule in interaction_rules}) != 50:
        failures.append("interaction pact rule IDs are missing or duplicated")
    if any(rule.get("status") not in allowed_statuses for rule in interaction_rules):
        failures.append("interaction pact has an unknown or missing implementation status")

    pairs = {
        "body_on_canvas": (colors["text"], colors["canvas"]),
        "body_on_surface": (colors["text"], colors["surface"]),
        "muted_on_surface": (colors["text_muted"], colors["surface"]),
        "osd_on_surface": (colors["text"], colors["surface_raised"]),
    }
    ratios = {name: round(contrast_ratio(foreground, background), 2)
              for name, (foreground, background) in pairs.items()}
    for name, ratio in ratios.items():
        if ratio < 4.5:
            failures.append(f"WCAG AA contrast fails for {name}: {ratio}")

    return {
        "ok": not failures,
        "schema": tokens.get("schema"),
        "layers": list(layers),
        "minimum_hit_target_px": metrics.get("minimum_interaction_px"),
        "chrome_hide_delay_ms": metrics.get("chrome_hide_delay_ms"),
        "osd_lifetime_ms": metrics.get("toast_lifetime_ms"),
        "color_covenant_rules": len(color_rules),
        "interaction_pact_rules": len(interaction_rules),
        "interaction_pact_status": interaction_pact.get("summary", {}),
        "source_aspect_fit": "display_aspect" in app_source,
        "wcag_aa_contrast_ratios": ratios,
        "apca_real_display_audit": "pending calibrated display validation",
        "failures": failures,
    }


def main() -> int:
    report = verify()
    print(json.dumps(report, ensure_ascii=False, indent=2))
    return 0 if report["ok"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
