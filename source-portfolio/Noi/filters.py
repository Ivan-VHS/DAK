from __future__ import annotations

from dataclasses import dataclass


def _clamp(value: float, low: float, high: float) -> float:
    return max(low, min(high, float(value)))


def _fmt(value: float) -> str:
    return f"{value:.3f}".rstrip("0").rstrip(".")


@dataclass(frozen=True)
class PictureSettings:
    contrast: float = 1.0
    brightness: float = 0.0
    saturation: float = 1.0
    sharpen: float = 0.0
    denoise: float = 0.0
    deband: bool = False

    def normalized(self) -> "PictureSettings":
        return PictureSettings(
            contrast=_clamp(self.contrast, 0.5, 1.8),
            brightness=_clamp(self.brightness, -0.2, 0.2),
            saturation=_clamp(self.saturation, 0.0, 2.0),
            sharpen=_clamp(self.sharpen, 0.0, 1.5),
            denoise=_clamp(self.denoise, 0.0, 1.0),
            deband=bool(self.deband),
        )


def build_video_filters(settings: PictureSettings) -> list[str]:
    """Build conservative FFmpeg/libavfilter stages for Noi's FFplay video-filter graph."""
    s = settings.normalized()
    filters: list[str] = []

    if any((abs(s.contrast - 1.0) > 0.001, abs(s.brightness) > 0.001, abs(s.saturation - 1.0) > 0.001)):
        filters.append(
            "lavfi=[eq="
            f"contrast={_fmt(s.contrast)}:"
            f"brightness={_fmt(s.brightness)}:"
            f"saturation={_fmt(s.saturation)}]"
        )

    if s.denoise > 0.001:
        # Keep temporal strength modest to reduce motion smearing.
        spatial = 1.0 + (s.denoise * 3.0)
        temporal = 1.0 + (s.denoise * 2.0)
        filters.append(
            "lavfi=[hqdn3d="
            f"{_fmt(spatial)}:{_fmt(spatial * 0.75)}:"
            f"{_fmt(temporal)}:{_fmt(temporal * 0.75)}]"
        )

    if s.sharpen > 0.001:
        amount = _fmt(s.sharpen)
        filters.append(f"lavfi=[unsharp=5:5:{amount}:5:5:0.0]")

    if s.deband:
        filters.append("lavfi=[deband=1thr=0.02:2thr=0.02:3thr=0.02:4thr=0.02]")

    return filters


def make_focus_filter(mode: str, media_info=None) -> list[str]:
    """Return a real FFmpeg edge-colour overlay for focus inspection.

    This is focus peaking, not autofocus or focus reconstruction. Thresholds
    are deliberately bounded and the source frame remains the input image.
    """
    selected = str(mode or "Off")
    if selected == "Off":
        return []
    thresholds = {
        "Smart": (0.20, 0.075),
        "Low": (0.30, 0.12),
        "Standard": (0.20, 0.06),
        "Strong": (0.12, 0.035),
    }
    high, low = thresholds.get(selected, thresholds["Standard"])
    if media_info is not None and selected == "Smart":
        # Softer thresholds for older/noisier sources to reduce false positives.
        bit_depth = getattr(media_info, "bit_depth", None)
        if isinstance(bit_depth, int) and bit_depth <= 8:
            high, low = 0.24, 0.09
    return [f"edgedetect=mode=colormix:high={high:.3f}:low={low:.3f}:planes=y"]


def preset(name: str) -> PictureSettings:
    presets = {
        "Source": PictureSettings(),
        "Cinema": PictureSettings(contrast=1.06, brightness=-0.005, saturation=1.04, sharpen=0.12, denoise=0.08, deband=True),
        "Anime": PictureSettings(contrast=1.04, saturation=1.02, sharpen=0.55, denoise=0.05, deband=True),
        "Sport": PictureSettings(contrast=1.08, saturation=1.08, sharpen=0.25, denoise=0.08),
        "Night": PictureSettings(contrast=1.04, brightness=0.025, saturation=0.96, denoise=0.28, deband=True),
    }
    return presets.get(name, presets["Source"])
