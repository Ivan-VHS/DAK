from __future__ import annotations

from dataclasses import dataclass


@dataclass(frozen=True)
class ColorMode:
    name: str
    fbo_format: str
    target_colorspace_hint: str
    description: str


COLOR_MODES: dict[str, ColorMode] = {
    "Native / Automatic": ColorMode(
        "Native / Automatic", "source", "system",
        "Preserves the decoded source format and lets FFmpeg, SDL and the operating system negotiate the display path.",
    ),
    "Noi 666 Extended Precision": ColorMode(
        "Noi 666 Extended Precision", "fp-path-dependent", "system",
        "666 is a product codename, not a bit-depth standard. The FFmpeg filter graph preserves source precision where supported; final SDL/display precision is negotiated by the FFmpeg build, GPU, driver and OS. This mode does not guarantee FP16 output.",
    ),
    "HDR Display Hint": ColorMode(
        "HDR Display Hint", "source", "hdr-if-supported",
        "Keeps source transfer and color metadata where the decoder and display path permit it. FFplay does not expose MPV's FBO or HDR negotiation controls; verify the actual display mode in the OS.",
    ),
}


def get_color_mode(name: str) -> ColorMode:
    return COLOR_MODES.get(name, COLOR_MODES["Native / Automatic"])


def color_properties(name: str) -> dict[str, str]:
    """FFplay has no MPV-style FBO IPC properties; return no fake settings."""
    get_color_mode(name)  # Validate the selected name and keep the public API stable.
    return {}
