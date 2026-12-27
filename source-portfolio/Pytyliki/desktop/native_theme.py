"""Native semantic palettes for the Pytyliki Tk/ttk workbench.

The palette is an implementation adapter for design-system/ivhs-color-system-v1.json.
Keep product data, benchmark values and hardware evidence outside the brand palette.
"""
from __future__ import annotations

PALETTES: dict[str, dict[str, str]] = {
    "dark": {
        "page": "#050505",
        "surface": "#141414",
        "raised": "#1F1F1F",
        "active": "#2E2E2E",
        "ink": "#080808",
        "text": "#FFFFFF",
        "secondary": "#E4E4E4",
        "muted": "#B8B8B8",
        "disabled": "#8D8D8D",
        "border": "#3A3A3A",
        "accent": "#FFD600",
        "hover": "#FFE66E",
        "accent_ink": "#080808",
        "focus": "#FFD600",
        "selection": "#514400",
        "selection_text": "#FFFFFF",
        "label_accent": "#FFD600",
        "warning": "#E3C36A",
        "warning_text": "#050505",
    },
    "paper": {
        "page": "#F6F5F2",
        "surface": "#FFFFFF",
        "raised": "#EEEDE9",
        "active": "#F4E28A",
        "ink": "#080808",
        "text": "#080808",
        "secondary": "#303030",
        "muted": "#555555",
        "disabled": "#686868",
        "border": "#D0CFCA",
        "accent": "#D6A900",
        "hover": "#F0C900",
        "accent_ink": "#080808",
        "focus": "#080808",
        "selection": "#F4E28A",
        "selection_text": "#080808",
        "label_accent": "#0A0A0A",
        "warning": "#D6B85D",
        "warning_text": "#050505",
    },
}

_TEXT_CONTRAST_PAIRS = (
    ("text", "page", 4.5),
    ("secondary", "surface", 4.5),
    ("muted", "surface", 4.5),
    ("disabled", "surface", 4.5),
    ("accent_ink", "accent", 4.5),
    ("accent_ink", "hover", 4.5),
    ("selection_text", "selection", 4.5),
    ("label_accent", "surface", 4.5),
    ("warning_text", "warning", 4.5),
    ("focus", "page", 3.0),
)


def _luminance(color: str) -> float:
    value = color.lstrip("#")
    if len(value) != 6:
        raise ValueError(f"Expected #RRGGBB color, got {color!r}")
    channels = [int(value[index:index + 2], 16) / 255 for index in (0, 2, 4)]

    def linear(channel: float) -> float:
        if channel <= 0.04045:
            return channel / 12.92
        return ((channel + 0.055) / 1.055) ** 2.4

    red, green, blue = (linear(channel) for channel in channels)
    return 0.2126 * red + 0.7152 * green + 0.0722 * blue


def contrast_ratio(foreground: str, background: str) -> float:
    """Return the WCAG contrast ratio for two #RRGGBB colors."""
    lighter, darker = sorted(
        (_luminance(foreground), _luminance(background)),
        reverse=True,
    )
    return (lighter + 0.05) / (darker + 0.05)


def palette_contrast_issues(palette: dict[str, str]) -> list[str]:
    """Return text/focus contrast violations for a semantic palette."""
    issues: list[str] = []
    for foreground, background, minimum in _TEXT_CONTRAST_PAIRS:
        if foreground not in palette or background not in palette:
            issues.append(f"missing token: {foreground}/{background}")
            continue
        ratio = contrast_ratio(palette[foreground], palette[background])
        if ratio < minimum:
            issues.append(
                f"{foreground}/{background} contrast {ratio:.2f}:1 is below {minimum:.1f}:1"
            )
    return issues


def palette_for(mode: str = "dark") -> dict[str, str]:
    """Return a validated copy of the requested native appearance palette."""
    selected = str(mode or "dark").strip().casefold()
    if selected not in PALETTES:
        raise ValueError("Theme must be 'dark' or 'paper'.")
    palette = dict(PALETTES[selected])
    issues = palette_contrast_issues(palette)
    if issues:
        raise ValueError("Native UI palette fails contrast checks: " + "; ".join(issues))
    return palette


__all__ = ["PALETTES", "contrast_ratio", "palette_contrast_issues", "palette_for"]
