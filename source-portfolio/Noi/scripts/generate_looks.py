#!/usr/bin/env python3
"""Generate Noi's original 150-look .cube library and Noi GLSL shader assets."""
from __future__ import annotations

import argparse
import json
import math
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from noi.lookdev import LUT_CATEGORIES, LUT_ROOT, SHADER_NAMES, SHADER_ROOT, lut_path  # noqa: E402

SIZE = 17

# contrast, saturation, temperature, shadow tint (RGB), highlight tint (RGB), shoulder
STYLES: dict[str, tuple[float, float, float, tuple[float, float, float], tuple[float, float, float], float]] = {
    "Majestic": (1.085, 1.07, 0.012, (0.006, 0.010, 0.018), (0.020, 0.010, -0.006), 0.10),
    "Emperor": (1.13, 1.04, 0.018, (0.004, 0.012, 0.028), (0.030, 0.015, -0.006), 0.16),
    "Hit Maker": (1.16, 1.16, 0.020, (0.000, 0.012, 0.026), (0.040, 0.018, -0.010), 0.08),
    "IMAX Global": (1.045, 1.045, 0.000, (0.002, 0.003, 0.006), (0.010, 0.010, 0.010), 0.07),
    "Paramount": (1.105, 1.08, 0.010, (-0.002, 0.010, 0.018), (0.028, 0.014, -0.006), 0.13),
    "Neo Modern": (1.035, 1.025, -0.004, (0.004, 0.006, 0.012), (0.004, 0.005, 0.008), 0.05),
    "Makestic": (1.08, 1.10, 0.028, (0.008, 0.004, 0.014), (0.035, 0.020, -0.010), 0.12),
    "Kodak Film": (1.06, 1.045, 0.026, (0.010, 0.002, -0.006), (0.028, 0.016, 0.004), 0.20),
    "Fuji Film": (1.045, 1.06, -0.012, (-0.004, 0.012, 0.014), (0.010, 0.018, 0.008), 0.12),
    "Teal & Orange": (1.14, 1.19, 0.006, (-0.012, 0.010, 0.024), (0.045, 0.014, -0.018), 0.10),
    "Monochrome": (1.13, 0.0, 0.000, (0.002, 0.002, 0.002), (0.006, 0.006, 0.006), 0.14),
    "Vintage": (0.96, 0.90, 0.020, (0.012, 0.004, -0.006), (0.020, 0.012, 0.002), 0.23),
    "Portrait": (1.025, 1.015, 0.014, (0.004, 0.004, 0.002), (0.016, 0.010, 0.006), 0.18),
    "Night": (1.12, 1.10, -0.020, (-0.006, 0.000, 0.026), (0.012, 0.012, 0.028), 0.09),
    "Documentary": (1.025, 0.98, 0.004, (0.002, 0.006, 0.002), (0.008, 0.008, 0.004), 0.13),
}

# Variants are deliberately restrained. The last slot is a polished signature variant,
# not an instruction to clip highlights or crush shadows.
VARIANTS = (
    (0.72, 0.80, -0.012, 0.70),
    (0.84, 0.90, -0.006, 0.82),
    (0.93, 0.96, 0.000, 0.90),
    (1.00, 1.00, 0.000, 1.00),
    (1.06, 1.03, 0.004, 1.06),
    (1.11, 1.06, 0.006, 1.10),
    (1.15, 1.09, 0.008, 1.13),
    (0.98, 0.88, 0.012, 1.18),
    (1.08, 1.12, -0.006, 0.96),
    (1.04, 1.04, 0.002, 1.04),
)


def clamp(value: float) -> float:
    return max(0.0, min(1.0, value))


def grade(category: str, variant: int, r: float, g: float, b: float) -> tuple[float, float, float]:
    contrast, saturation, temperature, shadow_tint, highlight_tint, shoulder = STYLES[category]
    v_contrast, v_sat, v_temp, tint_strength = VARIANTS[variant]
    contrast = 1.0 + (contrast - 1.0) * v_contrast
    saturation *= v_sat
    temperature += v_temp
    rgb = [r, g, b]

    # Filmic contrast around a slightly raised toe.
    pivot = 0.46
    rgb = [((channel - pivot) * contrast) + pivot for channel in rgb]
    luma = 0.2126 * rgb[0] + 0.7152 * rgb[1] + 0.0722 * rgb[2]
    # Saturation around Rec.709 luma.
    rgb = [luma + (channel - luma) * saturation for channel in rgb]
    # Color-temperature shift is intentionally small and independent of display calibration.
    rgb[0] += temperature
    rgb[2] -= temperature * 0.82

    shadow_weight = clamp((0.58 - luma) / 0.58) ** 1.4
    highlight_weight = clamp((luma - 0.38) / 0.62) ** 1.2
    for i in range(3):
        rgb[i] += shadow_tint[i] * shadow_weight * tint_strength
        rgb[i] += highlight_tint[i] * highlight_weight * tint_strength

    # Gentle shoulder compresses the top end without hard clipping.
    for i in range(3):
        if rgb[i] > 0.78:
            excess = rgb[i] - 0.78
            rgb[i] = 0.78 + excess / (1.0 + shoulder * excess * 5.0)
        # A soft toe keeps near-black separation.
        if rgb[i] < 0.08:
            rgb[i] = 0.08 - (0.08 - rgb[i]) * (1.0 - min(0.35, shoulder))

    if category == "Monochrome":
        y = 0.2126 * rgb[0] + 0.7152 * rgb[1] + 0.0722 * rgb[2]
        if variant in (3, 4):
            rgb = [y * 1.015, y, y * 0.975]
        elif variant == 5:
            rgb = [y * 1.025, y * 1.005, y * 0.965]
        else:
            rgb = [y, y, y]
    elif category == "Vintage":
        y = 0.2126 * rgb[0] + 0.7152 * rgb[1] + 0.0722 * rgb[2]
        rgb[0] += 0.018 * y
        rgb[1] += 0.006 * y
        rgb[2] -= 0.012 * y
    elif category in {"Teal & Orange", "Hit Maker"}:
        y = 0.2126 * rgb[0] + 0.7152 * rgb[1] + 0.0722 * rgb[2]
        warm = clamp((y - 0.36) / 0.58)
        cool = 1.0 - warm
        rgb[0] += 0.012 * warm
        rgb[1] += 0.004 * warm
        rgb[2] += 0.010 * cool

    # Mild toe/shoulder gamma shaping, preserving a bounded legal cube.
    for i in range(3):
        rgb[i] = clamp(rgb[i])
        rgb[i] = clamp((rgb[i] ** (1.0 / 1.025)) if rgb[i] > 0 else 0.0)
    return rgb[0], rgb[1], rgb[2]


def write_cube(category: str, name: str, variant: int) -> Path:
    path = lut_path(category, name)
    path.parent.mkdir(parents=True, exist_ok=True)
    lines = [
        f'TITLE "Noi {category} - {name}"',
        f"# Original Noi color transform. Category: {category}. Variant: {variant + 1}/10.",
        "# Normalized Rec.709 display-referred look; calibrate your display separately.",
        f"LUT_3D_SIZE {SIZE}",
        "DOMAIN_MIN 0.0 0.0 0.0",
        "DOMAIN_MAX 1.0 1.0 1.0",
    ]
    # .cube order: red varies fastest, then green, then blue.
    for blue in range(SIZE):
        b = blue / (SIZE - 1)
        for green in range(SIZE):
            g = green / (SIZE - 1)
            for red in range(SIZE):
                r = red / (SIZE - 1)
                out = grade(category, variant, r, g, b)
                lines.append(f"{out[0]:.6f} {out[1]:.6f} {out[2]:.6f}")
    path.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
    return path


SHADERS: dict[str, str] = {
    "noi_adaptive_sharpen.glsl": r'''//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Adaptive Detail — restrained edge-aware sharpening
vec4 hook() {
    vec2 p = HOOKED_pos;
    vec2 px = HOOKED_pt;
    vec4 c = HOOKED_tex(p);
    vec3 n = (HOOKED_tex(p + vec2(px.x, 0.0)).rgb + HOOKED_tex(p - vec2(px.x, 0.0)).rgb
            + HOOKED_tex(p + vec2(0.0, px.y)).rgb + HOOKED_tex(p - vec2(0.0, px.y)).rgb) * 0.25;
    float edge = clamp(length(c.rgb - n) * 3.0, 0.0, 1.0);
    vec3 outc = c.rgb + (c.rgb - n) * (0.16 * edge);
    return vec4(clamp(outc, 0.0, 1.0), c.a);
}
''',
    "noi_microcontrast.glsl": r'''//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Microcontrast — subtle local contrast
vec4 hook() {
    vec2 p = HOOKED_pos;
    vec2 px = HOOKED_pt;
    vec4 c = HOOKED_tex(p);
    vec3 avg = (HOOKED_tex(p + px).rgb + HOOKED_tex(p - px).rgb
              + HOOKED_tex(p + vec2(px.x, -px.y)).rgb + HOOKED_tex(p - vec2(px.x, -px.y)).rgb) * 0.25;
    return vec4(clamp(c.rgb + (c.rgb - avg) * 0.08, 0.0, 1.0), c.a);
}
''',
    "noi_soft_halation.glsl": r'''//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Soft Halation — restrained highlight bloom approximation
vec4 hook() {
    vec2 p = HOOKED_pos;
    vec2 px = HOOKED_pt * 2.0;
    vec4 c = HOOKED_tex(p);
    vec3 blur = (HOOKED_tex(p + vec2(px.x, 0.0)).rgb + HOOKED_tex(p - vec2(px.x, 0.0)).rgb
               + HOOKED_tex(p + vec2(0.0, px.y)).rgb + HOOKED_tex(p - vec2(0.0, px.y)).rgb) * 0.25;
    float hi = smoothstep(0.62, 0.98, dot(blur, vec3(0.2126, 0.7152, 0.0722)));
    return vec4(clamp(c.rgb + blur * hi * 0.025, 0.0, 1.0), c.a);
}
''',
    "noi_film_grain.glsl": r'''//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Fine Film Grain — very fine static texture
vec4 hook() {
    vec4 c = HOOKED_tex(HOOKED_pos);
    vec2 q = floor(HOOKED_pos / HOOKED_pt);
    float n = fract(sin(dot(q, vec2(12.9898, 78.233))) * 43758.5453) - 0.5;
    return vec4(clamp(c.rgb + n * 0.012, 0.0, 1.0), c.a);
}
''',
    "noi_vignette.glsl": r'''//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Cinema Vignette — subtle lens falloff
vec4 hook() {
    vec4 c = HOOKED_tex(HOOKED_pos);
    vec2 d = HOOKED_pos - vec2(0.5);
    float v = smoothstep(0.98, 0.22, dot(d, d) * 1.8);
    return vec4(c.rgb * mix(0.92, 1.0, v), c.a);
}
''',
    "noi_chroma_fringe.glsl": r'''//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Optical Chroma Fringe — minimal RGB edge split
vec4 hook() {
    vec2 p = HOOKED_pos;
    vec2 d = (p - vec2(0.5)) * HOOKED_pt * 0.55;
    vec4 center = HOOKED_tex(p);
    float r = HOOKED_tex(p + d).r;
    float b = HOOKED_tex(p - d).b;
    return vec4(r, center.g, b, center.a);
}
''',
    "noi_deband_dither.glsl": r'''//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Gradient Dither — low amplitude banding decorrelation
vec4 hook() {
    vec4 c = HOOKED_tex(HOOKED_pos);
    vec2 q = floor(HOOKED_pos / HOOKED_pt);
    float n = fract(sin(dot(q, vec2(39.3468, 11.135))) * 24634.6345) - 0.5;
    return vec4(clamp(c.rgb + n / 1024.0, 0.0, 1.0), c.a);
}
''',
    "noi_highlight_rolloff.glsl": r'''//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Highlight Rolloff — soft peak compression
vec4 hook() {
    vec4 c = HOOKED_tex(HOOKED_pos);
    vec3 x = max(c.rgb, vec3(0.0));
    vec3 excess = max(x - vec3(0.78), vec3(0.0));
    x = min(x, vec3(0.78)) + excess / (vec3(1.0) + excess * 1.7);
    return vec4(clamp(x, 0.0, 1.0), c.a);
}
''',
    "noi_local_contrast.glsl": r'''//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Local Contrast — controlled midtone density
vec4 hook() {
    vec2 p = HOOKED_pos;
    vec2 px = HOOKED_pt * 2.0;
    vec4 c = HOOKED_tex(p);
    vec3 avg = (HOOKED_tex(p + vec2(px.x,0.0)).rgb + HOOKED_tex(p - vec2(px.x,0.0)).rgb
              + HOOKED_tex(p + vec2(0.0,px.y)).rgb + HOOKED_tex(p - vec2(0.0,px.y)).rgb) * 0.25;
    vec3 y = vec3(dot(c.rgb, vec3(0.2126,0.7152,0.0722)));
    vec3 detail = (c.rgb - avg) * 0.06;
    return vec4(clamp(c.rgb + detail * smoothstep(0.04,0.35,y),0.0,1.0),c.a);
}
''',
    "noi_line_art.glsl": r'''//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Line Art Edge Guard — dark contour preservation
vec4 hook() {
    vec2 p = HOOKED_pos;
    vec2 px = HOOKED_pt;
    vec4 c = HOOKED_tex(p);
    float y = dot(c.rgb, vec3(0.2126,0.7152,0.0722));
    float n = dot(HOOKED_tex(p + px).rgb, vec3(0.2126,0.7152,0.0722));
    float edge = smoothstep(0.07,0.22,abs(y-n));
    vec3 outc = mix(c.rgb, min(c.rgb,vec3(y)), edge * 0.08);
    return vec4(outc,c.a);
}
''',
    "noi_shadow_recovery.glsl": r'''//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Shadow Detail — restrained shadow lift
vec4 hook() {
    vec4 c = HOOKED_tex(HOOKED_pos);
    float y = dot(c.rgb, vec3(0.2126,0.7152,0.0722));
    float lift = (1.0 - smoothstep(0.02,0.34,y)) * 0.018;
    return vec4(clamp(c.rgb + lift,0.0,1.0),c.a);
}
''',
    "noi_soft_diffusion.glsl": r'''//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Soft Diffusion — restrained highlight diffusion
vec4 hook() {
    vec2 p = HOOKED_pos;
    vec2 px = HOOKED_pt * 1.4;
    vec4 c = HOOKED_tex(p);
    vec3 blur = (HOOKED_tex(p + vec2(px.x,0.0)).rgb + HOOKED_tex(p - vec2(px.x,0.0)).rgb
               + HOOKED_tex(p + vec2(0.0,px.y)).rgb + HOOKED_tex(p - vec2(0.0,px.y)).rgb) * 0.25;
    float y = dot(blur,vec3(0.2126,0.7152,0.0722));
    float m = smoothstep(0.60,0.98,y) * 0.018;
    return vec4(clamp(c.rgb + blur * m,0.0,1.0),c.a);
}
''',
}


def generate() -> dict[str, object]:
    generated = []
    for category, names in LUT_CATEGORIES.items():
        for index, name in enumerate(names):
            generated.append({"category": category, "name": name, "path": str(write_cube(category, name, index).relative_to(ROOT))})
    SHADER_ROOT.mkdir(parents=True, exist_ok=True)
    for filename, content in SHADERS.items():
        (SHADER_ROOT / filename).write_text(content, encoding="utf-8", newline="\n")
    manifest = {
        "schema": "noi.lookdev-library.v1",
        "generated_by": "scripts/generate_looks.py",
        "cube_size": SIZE,
        "categories": len(LUT_CATEGORIES),
        "luts": len(generated),
        "shaders": len(SHADERS),
        "entries": generated,
    }
    (ROOT / "src/noi/assets/lookdev_manifest.v1.json").write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )
    return manifest


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="validate generated library without modifying it")
    args = parser.parse_args()
    if args.check:
        missing = [str(lut_path(c, n).relative_to(ROOT)) for c, names in LUT_CATEGORIES.items() for n in names if not lut_path(c, n).is_file()]
        missing += [str((SHADER_ROOT / name).relative_to(ROOT)) for name in SHADERS if not (SHADER_ROOT / name).is_file()]
        if missing:
            print("Missing look assets:\n" + "\n".join(missing))
            return 1
        print(f"Look library present: {sum(map(len, LUT_CATEGORIES.values()))} LUTs, {len(SHADERS)} shaders")
        return 0
    manifest = generate()
    print(f"Generated {manifest['luts']} LUTs across {manifest['categories']} categories and {manifest['shaders']} shaders.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
