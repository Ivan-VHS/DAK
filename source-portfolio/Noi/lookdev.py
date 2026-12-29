from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
from typing import Iterable

ASSET_ROOT = Path(__file__).resolve().parent / "assets"
LUT_ROOT = ASSET_ROOT / "luts"
SHADER_ROOT = ASSET_ROOT / "shaders"

# Original Noi looks. Every name maps to a generated .cube transform; none of these
# files is a copy of a commercial stock LUT or a claim of film-stock certification.
LUT_CATEGORIES: dict[str, tuple[str, ...]] = {
    "Majestic": ("Crown", "Regal", "Monument", "Titanium", "Grand Hall", "Silver Screen", "Imperial Gold", "Velvet", "Majestic 65", "Finale"),
    "Emperor": ("Sovereign", "Obsidian", "Royal Blue", "Amber Throne", "Platinum", "Deep Velvet", "Dynasty", "Cobalt", "Gilded", "Emperor Master"),
    "Hit Maker": ("Chart Gold", "Street Luxe", "Chrome Flash", "Night Drive", "Video Classic", "Neon Club", "Heavyweight", "Platinum Rush", "Stage Light", "Hit Maker Master"),
    "IMAX Global": ("Large Format", "Clean 70", "Natural Detail", "Deep Field", "Wide Gamut", "Bright Screen", "Epic Contrast", "Neutral Print", "Monumental", "IMAX Reference"),
    "Paramount": ("Studio 01", "Studio 02", "Feature Film", "Prestige", "Blue Hour", "Warm Interior", "Soft Highlight", "Action Print", "Drama Print", "Paramount Master"),
    "Neo Modern": ("Neo Neutral", "Glass Skin", "Cool Concrete", "Modern Warm", "Clean Digital", "Soft Chrome", "Pastel Film", "Modern Noir", "Urban Slate", "Neo Modern Master"),
    "Makestic": ("Aurora", "Halo", "Opulence", "Satin", "Pearl", "Copper", "Velour", "Monarch", "Euphoria", "Makestic Signature"),
    "Kodak Film": ("2383 Warm", "2383 Cool", "5219 Day", "5219 Night", "Portra Soft", "Portra Rich", "Vision Warm", "Vision Neutral", "Print Fade", "Kodak Tribute"),
    "Fuji Film": ("3510 Soft", "3510 Rich", "Eterna", "Eterna Bleach", "Velvia Pop", "Pro 400H", "Classic Chrome", "Muted Green", "Fuji Night", "Fuji Tribute"),
    "Teal & Orange": ("Teal Gold", "Soft Teal", "Bold Teal", "Desert Heat", "Blue Steel", "Copper Sky", "Cyan Shadow", "Amber Skin", "Action Teal", "Teal Master"),
    "Monochrome": ("Silver", "Graphite", "Carbon", "Warm Print", "Cool Print", "Soft Matte", "Hard Noir", "Fine Grain", "Pearly B&W", "Monochrome Master"),
    "Vintage": ("Faded Print", "Sepia Light", "Sepia Deep", "Old Cinema", "Dusty Rose", "Golden Age", "Retro Warm", "Retro Cool", "Soft Archive", "Vintage Master"),
    "Portrait": ("Soft Skin", "Warm Skin", "Neutral Skin", "Golden Skin", "Rosy Skin", "Clean Beauty", "Window Light", "Studio Soft", "Muted Portrait", "Portrait Master"),
    "Night": ("Neon Night", "Blue Night", "Warm Night", "Moonlight", "City Rain", "Low Key", "Midnight", "Night Chrome", "Shadow Lift", "Night Master"),
    "Documentary": ("Natural 01", "Natural 02", "Field Neutral", "Overcast", "Earth Tone", "Greenland", "Desert", "Archive Scan", "Broadcast Safe", "Documentary Master"),
}


@dataclass(frozen=True)
class LensProfile:
    name: str
    description: str
    filters: tuple[str, ...] = ()


LENS_PROFILES: dict[str, LensProfile] = {
    "Off / Original": LensProfile("Off / Original", "No optical emulation; source pixels remain untouched."),
    "Majestic 65mm": LensProfile("Majestic 65mm", "Large-format character with restrained center detail and mild edge falloff.", ("unsharp=5:5:0.14:5:5:0", "vignette=angle=PI/5.6")),
    "IMAX 70mm": LensProfile("IMAX 70mm", "Clean large-format presentation; restrained edge sharpening, no fake grain.", ("unsharp=7:7:0.10:7:7:0",)),
    "Paramount Anamorphic": LensProfile("Paramount Anamorphic", "Subtle anamorphic chroma separation and gentle optical falloff.", ("chromashift=crh=1:cbh=-1", "vignette=angle=PI/5.1")),
    "Hit Maker Vintage Glass": LensProfile("Hit Maker Vintage Glass", "Warm vintage-glass softness with moderate corner falloff.", ("gblur=sigma=0.16", "unsharp=5:5:0.08:5:5:0", "vignette=angle=PI/4.8")),
    "Emperor Portrait Prime": LensProfile("Emperor Portrait Prime", "Soft portrait rendering with gentle detail retention.", ("gblur=sigma=0.12", "unsharp=5:5:0.17:5:5:0")),
    "Makestic Swirl": LensProfile("Makestic Swirl", "Stylized vintage-prime geometry and corner falloff.", ("lenscorrection=cx=0.5:cy=0.5:k1=-0.022:k2=0.004", "vignette=angle=PI/4.7")),
    "Vintage Helios": LensProfile("Vintage Helios", "Subtle barrel signature and soft radial falloff; not a physical lens simulation.", ("lenscorrection=cx=0.5:cy=0.5:k1=-0.016:k2=0", "vignette=angle=PI/4.9")),
    "Clean Broadcast": LensProfile("Clean Broadcast", "Neutral optical response for clean monitoring.", ("unsharp=5:5:0.08:5:5:0",)),
    "Soft Cinema": LensProfile("Soft Cinema", "Low-strength diffusion with preserved mid-frequency detail.", ("gblur=sigma=0.11", "unsharp=5:5:0.10:5:5:0")),
    "Anamorphic Blue Streak": LensProfile("Anamorphic Blue Streak", "A restrained blue horizontal flare approximation; use sparingly.", ("chromashift=crh=1:cbh=-1", "vignette=angle=PI/5.4")),
    "Vintage 16mm": LensProfile("Vintage 16mm", "Softened optical response; pair with a grain look for an authored film texture.", ("gblur=sigma=0.09", "vignette=angle=PI/4.4")),
    "Neutral Prime": LensProfile("Neutral Prime", "Near-neutral rendering with minimal contrast and color shift.", ("unsharp=5:5:0.04:5:5:0",)),
    # Soviet and late-20th-century lens character. These are filter-based looks,
    # not physically reconstructed depth, iris geometry or optical prescriptions.
    "Soviet · Helios 44-2 58mm": LensProfile("Soviet · Helios 44-2 58mm", "Biotar-inspired swirl, warm center and gentle corner falloff; an aesthetic approximation.", ("lenscorrection=cx=0.5:cy=0.5:k1=-0.018:k2=0.002", "vignette=angle=PI/4.9", "chromashift=crh=1:cbh=-1")),
    "Soviet · Helios 40-2 85mm": LensProfile("Soviet · Helios 40-2 85mm", "High-character portrait softness with stronger edge falloff and restrained glow.", ("gblur=sigma=0.12", "unsharp=5:5:0.11:5:5:0", "vignette=angle=PI/4.5")),
    "Soviet · Jupiter-9 85mm": LensProfile("Soviet · Jupiter-9 85mm", "Sonnar-inspired portrait rendering, gentle highlight bloom and moderate microcontrast.", ("gblur=sigma=0.08", "unsharp=5:5:0.10:5:5:0", "vignette=angle=PI/5.0")),
    "Soviet · Jupiter-37A 135mm": LensProfile("Soviet · Jupiter-37A 135mm", "Telephoto-inspired crisp center with mild edge shading.", ("unsharp=7:7:0.12:7:7:0", "vignette=angle=PI/5.8")),
    "Soviet · Mir-1B 37mm": LensProfile("Soviet · Mir-1B 37mm", "Wide vintage character with modest barrel signature and warm optical contrast.", ("lenscorrection=cx=0.5:cy=0.5:k1=-0.012:k2=0.001", "vignette=angle=PI/4.7")),
    "Soviet · Industar-61 L/Z 50mm": LensProfile("Soviet · Industar-61 L/Z 50mm", "Tessar-style clean detail with restrained edge definition.", ("unsharp=5:5:0.09:5:5:0", "vignette=angle=PI/5.7")),
    "Soviet · Industar-50-2 50mm": LensProfile("Soviet · Industar-50-2 50mm", "Compact Tessar-inspired rendering with soft contrast and fine grain-friendly detail.", ("gblur=sigma=0.045", "unsharp=5:5:0.08:5:5:0")),
    "Soviet · Zenitar-M 50mm": LensProfile("Soviet · Zenitar-M 50mm", "Punchy late-Soviet prime character with controlled contrast and edge falloff.", ("unsharp=5:5:0.13:5:5:0", "vignette=angle=PI/5.1")),
    "Soviet · Tair-11A 135mm": LensProfile("Soviet · Tair-11A 135mm", "Classic portrait/telephoto softness with delicate highlight diffusion.", ("gblur=sigma=0.055", "unsharp=7:7:0.09:7:7:0")),
    "Soviet · Vega-12B 90mm": LensProfile("Soviet · Vega-12B 90mm", "Medium-format inspired calm tonality and broad, soft edge rendering.", ("gblur=sigma=0.045", "vignette=angle=PI/5.5")),
    "Century Glass · Biotar 58mm": LensProfile("Century Glass · Biotar 58mm", "Early-20th-century swirl-inspired look; no depth-aware bokeh reconstruction.", ("lenscorrection=cx=0.5:cy=0.5:k1=-0.020:k2=0.003", "vignette=angle=PI/4.6")),
    "Century Glass · Sonnar 50mm": LensProfile("Century Glass · Sonnar 50mm", "Classic Sonnar-inspired central clarity and gentle halation approximation.", ("gblur=sigma=0.04", "unsharp=5:5:0.12:5:5:0")),
    "Century Glass · Petzval 85mm": LensProfile("Century Glass · Petzval 85mm", "Petzval-inspired edge falloff and swirl-adjacent distortion approximation.", ("lenscorrection=cx=0.5:cy=0.5:k1=-0.028:k2=0.006", "vignette=angle=PI/4.2")),
    "Century Glass · Soft Focus Portrait": LensProfile("Century Glass · Soft Focus Portrait", "Period portrait softness with retained facial edges.", ("gblur=sigma=0.10", "unsharp=5:5:0.15:5:5:0")),
}


# Stable machine identifiers map the GUI labels to the Reaper optics contract.
# This keeps display wording, localization and RPR source identifiers separate.
LENS_PROFILE_IDS: dict[str, str] = {
    "Off / Original": "off",
    "Majestic 65mm": "majestic-65mm",
    "IMAX 70mm": "imax-70mm",
    "Paramount Anamorphic": "paramount-anamorphic",
    "Hit Maker Vintage Glass": "hit-maker-vintage-glass",
    "Emperor Portrait Prime": "emperor-portrait-prime",
    "Makestic Swirl": "makestic-swirl",
    "Vintage Helios": "vintage-helios",
    "Clean Broadcast": "clean-broadcast",
    "Soft Cinema": "soft-cinema",
    "Anamorphic Blue Streak": "anamorphic-blue-streak",
    "Vintage 16mm": "vintage-16mm",
    "Neutral Prime": "neutral-prime",
    "Soviet · Helios 44-2 58mm": "soviet-helios-44-2",
    "Soviet · Helios 40-2 85mm": "soviet-helios-40-2",
    "Soviet · Jupiter-9 85mm": "soviet-jupiter-9",
    "Soviet · Jupiter-37A 135mm": "soviet-jupiter-37a",
    "Soviet · Mir-1B 37mm": "soviet-mir-1b",
    "Soviet · Industar-61 L/Z 50mm": "soviet-industar-61",
    "Soviet · Industar-50-2 50mm": "soviet-industar-50-2",
    "Soviet · Zenitar-M 50mm": "soviet-zenitar-m",
    "Soviet · Tair-11A 135mm": "soviet-tair-11a",
    "Soviet · Vega-12B 90mm": "soviet-vega-12b",
    "Century Glass · Biotar 58mm": "century-biotar-58",
    "Century Glass · Sonnar 50mm": "century-sonnar-50",
    "Century Glass · Petzval 85mm": "century-petzval-85",
    "Century Glass · Soft Focus Portrait": "century-soft-focus-portrait",
}

UPSCALE_PROFILES: dict[str, dict[str, str]] = {
    "Kalipso-Ult Auto": {"scale": "ewa_lanczossharp", "cscale": "ewa_lanczos", "dscale": "mitchell", "description": "Source-aware high-quality scaler selection; adapts to resolution and codec metadata."},
    "Native / Source": {"scale": "bilinear", "cscale": "bilinear", "dscale": "bilinear", "description": "Conventional display scaling without extra reconstruction."},
    "Smart Edge Adaptive": {"scale": "ewa_lanczossharp", "cscale": "ewa_lanczos", "dscale": "mitchell", "description": "High-quality EWA reconstruction with controlled ringing; not a neural model."},
    "Lanczos Studio": {"scale": "lanczos", "cscale": "ewa_lanczos", "dscale": "lanczos", "description": "Crisp Lanczos resampling for clean sources."},
    "Spline36 Cinema": {"scale": "spline36", "cscale": "spline36", "dscale": "spline36", "description": "Balanced spline reconstruction with lower edge ringing."},
    "Bicubic Smooth": {"scale": "bicubic", "cscale": "bicubic", "dscale": "bicubic", "description": "Softer reconstruction for noisy or over-sharpened sources."},
    "Anime Line Art": {"scale": "ewa_lanczossharp", "cscale": "ewa_lanczos", "dscale": "mitchell", "description": "Sharp reconstruction for line art; pair with the line-art shader."},
    "AI Video Scale (External)": {"scale": "ewa_lanczossharp", "cscale": "ewa_lanczos", "dscale": "mitchell", "description": "Uses the safe GPU scaler until a compatible local AI backend is installed."},
}

DEINTERLACE_PROFILES: dict[str, dict[str, str]] = {
    "Off / Auto": {"filter": "", "description": "Progressive sources pass through unchanged."},
    "Studio Motion Adaptive (BWDIF)": {"filter": "bwdif=mode=send_field:parity=auto:deint=interlaced", "description": "Built-in motion-adaptive, field-rate deinterlacing via FFmpeg BWDIF."},
    "Compatibility (YADIF)": {"filter": "yadif=mode=send_frame:parity=auto:deint=interlaced", "description": "Broad-compatibility deinterlacing at input frame rate."},
    "QTGMC Reference (VapourSynth)": {"filter": "", "description": "Optional offline reference path; requires VapourSynth plus QTGMC/havsfunc."},
}

SHADER_NAMES: dict[str, str] = {
    "noi_adaptive_sharpen.glsl": "Adaptive Detail",
    "noi_microcontrast.glsl": "Microcontrast",
    "noi_soft_halation.glsl": "Soft Halation",
    "noi_film_grain.glsl": "Fine Film Grain",
    "noi_vignette.glsl": "Cinema Vignette",
    "noi_chroma_fringe.glsl": "Optical Chroma Fringe",
    "noi_deband_dither.glsl": "Gradient Dither",
    "noi_highlight_rolloff.glsl": "Highlight Rolloff",
    "noi_local_contrast.glsl": "Local Contrast",
    "noi_line_art.glsl": "Line Art Edge Guard",
    "noi_shadow_recovery.glsl": "Shadow Detail",
    "noi_soft_diffusion.glsl": "Soft Diffusion",
}


def list_categories() -> list[str]:
    return list(LUT_CATEGORIES)


def list_luts(category: str) -> list[str]:
    return list(LUT_CATEGORIES.get(category, ()))


def slug(value: str) -> str:
    return "_".join("".join(char.lower() if char.isalnum() else " " for char in value).split())


def lut_path(category: str, name: str) -> Path:
    if category not in LUT_CATEGORIES or name not in LUT_CATEGORIES[category]:
        raise ValueError("Unknown built-in LUT selection")
    folder = slug(category)
    index = LUT_CATEGORIES[category].index(name) + 1
    return LUT_ROOT / folder / f"{index:02d}_{slug(name)}.cube"


def available_shaders() -> list[tuple[str, Path]]:
    return [(label, SHADER_ROOT / filename) for filename, label in SHADER_NAMES.items() if (SHADER_ROOT / filename).is_file()]


def make_lut_filter(path: Path) -> str:
    """Build a quoted FFmpeg lut3d stage for Noi's lavfi video filter graph."""
    if not path.is_file():
        raise FileNotFoundError(f"LUT not found: {path}")
    normalized = path.resolve().as_posix().replace("'", r"\'")
    if len(normalized) > 1 and normalized[1] == ":":
        normalized = normalized[0] + r"\:" + normalized[2:]
    return f"lavfi=[lut3d=file='{normalized}']"


def make_lens_filters(profile_name: str) -> list[str]:
    profile = LENS_PROFILES.get(profile_name, LENS_PROFILES["Off / Original"])
    if not profile.filters:
        return []
    return [f"lavfi=[{','.join(profile.filters)}]"]


def make_deinterlace_filter(profile_name: str) -> list[str]:
    selected = DEINTERLACE_PROFILES.get(profile_name, DEINTERLACE_PROFILES["Off / Auto"])
    graph = selected["filter"]
    return [f"lavfi=[{graph}]"] if graph else []


def upscale_properties(profile_name: str) -> dict[str, str]:
    selected = UPSCALE_PROFILES.get(profile_name, UPSCALE_PROFILES["Kalipso-Ult Auto"])
    return {f"options/{key}": selected[key] for key in ("scale", "cscale", "dscale")}


def category_for_name(name: str) -> str | None:
    return next((category for category, names in LUT_CATEGORIES.items() if name in names), None)


def iter_lut_files() -> Iterable[Path]:
    return LUT_ROOT.rglob("*.cube")


def validate_lut_file(path: Path) -> tuple[bool, str]:
    """Check the essential .cube structure without loading a color library."""
    try:
        lines = path.read_text(encoding="utf-8").splitlines()
    except OSError as exc:
        return False, str(exc)
    size = None
    values = 0
    for raw in lines:
        line = raw.strip()
        if not line or line.startswith("#") or line.startswith("TITLE") or line.startswith("DOMAIN_"):
            continue
        if line.startswith("LUT_3D_SIZE"):
            try:
                size = int(line.split()[1])
            except (IndexError, ValueError):
                return False, "Invalid LUT_3D_SIZE directive"
            continue
        parts = line.split()
        if len(parts) != 3:
            return False, f"Invalid RGB row: {line[:64]}"
        try:
            rgb = [float(part) for part in parts]
        except ValueError:
            return False, f"Non-numeric RGB row: {line[:64]}"
        if any(value < -0.05 or value > 1.05 for value in rgb):
            return False, "RGB value outside the tolerated range"
        values += 1
    if not size or values != size ** 3:
        return False, f"Expected {size ** 3 if size else 'a declared cube'} values, found {values}"
    return True, f"LUT_3D_SIZE {size}; {values} RGB entries"

FOCUS_SHADERS: dict[str, str] = {
    "Low": "noi_focus_peaking_soft.glsl",
    "Standard": "noi_focus_peaking.glsl",
    "Strong": "noi_focus_peaking_strong.glsl",
}


def resolve_focus_mode(mode: str, media_info=None) -> str:
    """Resolve Smart Focus from safe stream metadata; never claims AI scene analysis."""
    if mode != "Smart":
        return mode
    if media_info is None:
        return "Standard"
    codec = str(getattr(media_info, "video_codec", "")).lower()
    depth = str(getattr(media_info, "bit_depth", "8-bit"))
    interlaced = bool(getattr(media_info, "interlaced", False))
    resolution = str(getattr(media_info, "resolution", ""))
    if interlaced or codec in {"mpeg1video", "mpeg2video", "h263", "flv1"} or depth == "8-bit":
        return "Low"
    if "3840" in resolution or "4096" in resolution:
        return "Strong"
    return "Standard"


def focus_shader_path(mode: str, media_info=None) -> Path | None:
    selected = resolve_focus_mode(mode, media_info)
    filename = FOCUS_SHADERS.get(selected)
    path = SHADER_ROOT / filename if filename else None
    return path if path and path.is_file() else None
