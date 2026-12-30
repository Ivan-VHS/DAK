#!/usr/bin/env python3
"""Build the DAK Nexus Xcursor themes from the versioned vector cursor design.

The generator is intentionally local and deterministic. It writes conventional
Xcursor files so X11 clients and wlroots can use the same theme directories.
"""
from __future__ import annotations

import argparse
import ctypes
import ctypes.util
import math
import shutil
import struct
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw

THEMES = [
    ("Nexus", "#FFE600", "#FFFFFF", "#111111"),
    ("Noir", "#E9EDF2", "#FFFFFF", "#101114"),
    ("VHS", "#FFBD28", "#F7F0DA", "#17120B"),
    ("Dipset", "#FFC928", "#FFFFFF", "#120D08"),
    ("Matrix", "#61F36B", "#E8FFE8", "#071408"),
    ("Neon", "#FF48D2", "#FFF0FF", "#18061A"),
    ("Philly", "#B5F2FF", "#FFFFFF", "#0D1720"),
    ("Soviet", "#EA3434", "#FFE3A0", "#1B0808"),
    ("Elbrus", "#4EC5FF", "#E8F8FF", "#081521"),
    ("Minimal", "#E7E7E7", "#FFFFFF", "#111111"),
    ("Cinema", "#FFCB6B", "#FFF9E8", "#21170A"),
    ("Kung-Fu", "#FF8A27", "#FFF0D8", "#1C0B05"),
    ("Grime", "#C86BFF", "#FFF0FF", "#180B22"),
    ("Drill", "#FF3D4D", "#FFF2F3", "#18080A"),
    ("Ukraine", "#FFD83D", "#EAF4FF", "#0A1630"),
    ("DAK Gold", "#F5C400", "#FCFCFC", "#111111"),
]
ROLES = [
    ("arrow", (5, 4)), ("text", (24, 24)), ("busy", (24, 24)),
    ("link", (16, 8)), ("resize-diagonal", (24, 24)),
    ("precision", (24, 24)), ("forbidden", (24, 24)),
    ("move", (24, 24)), ("grab", (24, 24)), ("grabbing", (24, 24)),
    ("help", (5, 4)), ("resize-horizontal", (24, 24)),
    ("resize-vertical", (24, 24)), ("progress", (5, 4)),
]
ALIASES = {
    "left_ptr": "arrow", "default": "arrow", "top_left_arrow": "arrow",
    "text": "text", "xterm": "text", "vertical-text": "text",
    "wait": "busy", "busy": "busy", "progress": "progress",
    "pointer": "link", "hand2": "link", "alias": "link", "copy": "link",
    "context-menu": "help", "help": "help", "dnd-ask": "help",
    "nwse-resize": "resize-diagonal", "nesw-resize": "resize-diagonal",
    "ne-resize": "resize-diagonal", "nw-resize": "resize-diagonal",
    "se-resize": "resize-diagonal", "sw-resize": "resize-diagonal",
    "crosshair": "precision", "cell": "precision",
    "not-allowed": "forbidden", "no-drop": "forbidden",
    "move": "move", "all-scroll": "move", "all-resize": "move",
    "grab": "grab", "openhand": "grab", "grabbing": "grabbing",
    "closedhand": "grabbing",
    "ew-resize": "resize-horizontal", "e-resize": "resize-horizontal",
    "w-resize": "resize-horizontal", "col-resize": "resize-horizontal",
    "ns-resize": "resize-vertical", "n-resize": "resize-vertical",
    "s-resize": "resize-vertical", "row-resize": "resize-vertical",
    "zoom-in": "link", "zoom-out": "link",
}
SIZES = (24, 32, 48)
SUPERSAMPLE = 4


def rgba(value: str) -> tuple[int, int, int, int]:
    return tuple(bytes.fromhex(value.lstrip("#"))) + (255,)


def draw_icon(role: str, size: int, accent: str, fill: str, outline: str) -> Image.Image:
    scale = SUPERSAMPLE
    image = Image.new("RGBA", (size * scale, size * scale), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    a, f, o = rgba(accent), rgba(fill), rgba(outline)

    def points(coords):
        return [(round(x * scale), round(y * scale)) for x, y in coords]

    def line(coords, color, width=2):
        draw.line(points(coords), fill=color, width=max(1, round(width * scale)), joint="curve")

    def polygon(coords, color, stroke=o, width=3):
        draw.polygon(points(coords), fill=color)
        draw.line(points(coords + [coords[0]]), fill=stroke,
                  width=max(1, round(width * scale)), joint="curve")

    def ellipse(bounds, fill_color=None, stroke_color=o, width=2):
        box = tuple(round(v * scale) for v in bounds)
        draw.ellipse(box, fill=fill_color, outline=stroke_color,
                     width=max(1, round(width * scale)) if stroke_color else 1)

    if role in ("arrow", "help", "progress"):
        polygon([(5, 4), (5, 40), (14, 30), (22, 45), (30, 41), (22, 27), (38, 27)], f, o, 3.6)
        line([(7, 8), (7, 27)], a, 2)
        ellipse((4.8, 2.8, 9.2, 7.2), a, o, 1)
        if role == "help":
            ellipse((29, 2, 46, 19), a, o, 2)
            line([(34, 7), (35, 4), (39, 4), (41, 7), (40, 10), (37, 12), (37, 14)], o, 2)
            ellipse((36, 16, 38, 18), o, o, 1)
        elif role == "progress":
            for index in range(12):
                angle = math.radians(index * 30)
                start = (37 + math.cos(angle) * 3, 37 + math.sin(angle) * 3)
                end = (37 + math.cos(angle) * 8, 37 + math.sin(angle) * 8)
                shade = tuple(a[:3]) + (min(255, 70 + index * 15),)
                line([start, end], shade, 3)
    elif role == "text":
        line([(14, 7), (34, 7)], o, 4); line([(14, 41), (34, 41)], o, 4)
        line([(24, 5), (24, 43)], o, 4)
        line([(14, 7), (34, 7)], f, 1.8); line([(14, 41), (34, 41)], f, 1.8)
        line([(24, 5), (24, 43)], f, 1.8); ellipse((20, 20, 28, 28), a, o, 1.2)
    elif role == "busy":
        ellipse((5, 5, 43, 43), None, f, 1.5)
        for index in range(12):
            angle = math.radians(index * 30 - 90)
            start = (24 + math.cos(angle) * 12, 24 + math.sin(angle) * 12)
            end = (24 + math.cos(angle) * 19, 24 + math.sin(angle) * 19)
            shade = tuple(a[:3]) + (min(255, 60 + index * 16),)
            line([start, end], shade, 4)
    elif role in ("link", "grab", "grabbing"):
        if role == "grabbing":
            shape = [(9, 24), (14, 16), (19, 15), (24, 19), (28, 17),
                     (34, 21), (41, 28), (41, 36), (35, 45), (17, 44), (10, 36)]
        else:
            shape = [(12, 25), (7, 21), (4, 24), (6, 30), (16, 44), (34, 45),
                     (42, 39), (43, 26), (40, 22), (36, 24), (35, 18), (31, 16),
                     (28, 19), (27, 13), (23, 11), (20, 14), (20, 6), (16, 4), (13, 7)]
        polygon(shape, f, o, 3.4)
        if role == "grabbing":
            line([(15, 27), (22, 23), (30, 25)], a, 2)
        else:
            line([(16, 24), (16, 9)], a, 2); line([(24, 23), (24, 16)], a, 2)
            line([(32, 25), (32, 21)], a, 2)
    elif role == "resize-diagonal":
        line([(10, 38), (38, 10)], o, 6); line([(10, 38), (38, 10)], f, 2.4)
        line([(10, 26), (10, 38), (22, 38)], a, 2.2)
        line([(26, 10), (38, 10), (38, 22)], a, 2.2)
        ellipse((20.5, 20.5, 27.5, 27.5), a, o, 1)
    elif role == "precision":
        line([(24, 2), (24, 46)], o, 5); line([(2, 24), (46, 24)], o, 5)
        line([(24, 2), (24, 46)], f, 2); line([(2, 24), (46, 24)], f, 2)
        ellipse((10, 10, 38, 38), None, f, 2.3); ellipse((10, 10, 38, 38), None, a, 1.5)
        ellipse((20, 20, 28, 28), a, o, 1)
    elif role == "forbidden":
        ellipse((4, 4, 44, 44), None, o, 5); ellipse((4, 4, 44, 44), None, a, 2.8)
        line([(11, 11), (37, 37)], o, 7); line([(11, 11), (37, 37)], f, 2.5)
    elif role == "move":
        line([(24, 8), (24, 40)], o, 5); line([(8, 24), (40, 24)], o, 5)
        line([(24, 8), (24, 40)], f, 2); line([(8, 24), (40, 24)], f, 2)
        polygon([(24, 3), (18, 12), (30, 12)], a, o, 1.2)
        polygon([(24, 45), (18, 36), (30, 36)], a, o, 1.2)
        polygon([(3, 24), (12, 18), (12, 30)], a, o, 1.2)
        polygon([(45, 24), (36, 18), (36, 30)], a, o, 1.2)
        ellipse((20, 20, 28, 28), f, o, 1)
    elif role in ("resize-horizontal", "resize-vertical"):
        if role == "resize-horizontal":
            line([(6, 24), (42, 24)], o, 5); line([(6, 24), (42, 24)], f, 2)
            polygon([(3, 24), (12, 17), (12, 31)], a, o, 1.2)
            polygon([(45, 24), (36, 17), (36, 31)], a, o, 1.2)
        else:
            line([(24, 6), (24, 42)], o, 5); line([(24, 6), (24, 42)], f, 2)
            polygon([(24, 3), (17, 12), (31, 12)], a, o, 1.2)
            polygon([(24, 45), (17, 36), (31, 36)], a, o, 1.2)
    else:
        raise ValueError(role)

    return image.resize((size, size), Image.Resampling.LANCZOS)


def xcursor_image_chunk(image: Image.Image, hotspot, nominal_size: int) -> bytes:
    width, height = image.size
    pixels = bytearray()
    for red, green, blue, alpha in image.getdata():
        pixels.extend(struct.pack("<I", (alpha << 24) | (red << 16) | (green << 8) | blue))
    return struct.pack("<IIIIIIIII", 36, 0xFFFD0002, nominal_size, 1,
                       width, height, hotspot[0], hotspot[1], 0) + pixels


def build_cursor_file(role: str, hotspot, palette) -> bytes:
    chunks = []
    for size in SIZES:
        point = (min(size - 1, round(hotspot[0] * size / 48)),
                 min(size - 1, round(hotspot[1] * size / 48)))
        chunks.append(xcursor_image_chunk(draw_icon(role, size, *palette), point, size))
    header = struct.pack("<4sIII", b"Xcur", 16, 0x00010000, len(chunks))
    offset = 16 + 12 * len(chunks)
    toc = bytearray()
    for size, chunk in zip(SIZES, chunks):
        toc.extend(struct.pack("<III", 0xFFFD0002, size, offset))
        offset += len(chunk)
    return header + toc + b"".join(chunks)


def theme_folder(name: str) -> str:
    return "DAK-Gold" if name == "DAK Gold" else "DAK-" + name


def validate_with_libxcursor(sample: Path) -> None:
    library_name = ctypes.util.find_library("Xcursor")
    if not library_name:
        return
    library = ctypes.CDLL(library_name)
    library.XcursorFilenameLoadImage.argtypes = [ctypes.c_char_p, ctypes.c_int]
    library.XcursorFilenameLoadImage.restype = ctypes.c_void_p
    library.XcursorImageDestroy.argtypes = [ctypes.c_void_p]
    image = library.XcursorFilenameLoadImage(str(sample).encode(), 24)
    if not image:
        raise RuntimeError("libXcursor rejected generated Xcursor data: " + str(sample))
    library.XcursorImageDestroy(image)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", type=Path, default=Path("/usr/share/icons"))
    args = parser.parse_args()
    args.output_dir.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory(prefix="dak-xcursor-") as temporary:
        root = Path(temporary)
        for theme, accent, fill, outline in THEMES:
            theme_dir = root / theme_folder(theme)
            cursors = theme_dir / "cursors"
            cursors.mkdir(parents=True)
            (theme_dir / "index.theme").write_text(
                "[Icon Theme]\\nName=DAK " + theme + " Cursor Theme\\n"
                "Comment=DAK Nexus pointer theme\\nInherits=Adwaita\\n"
                "Directories=cursors\\n\\n[cursors]\\nSize=24\\nContext=Cursors\\nType=Fixed\\n",
                encoding="utf-8",
            )
            palette = (accent, fill, outline)
            for role, hotspot in ROLES:
                (cursors / role).write_bytes(build_cursor_file(role, hotspot, palette))
            for alias, role in ALIASES.items():
                link = cursors / alias
                if link.exists() or link.is_symlink():
                    link.unlink()
                link.symlink_to(role)

        for generated in root.iterdir():
            destination = args.output_dir / generated.name
            shutil.copytree(generated, destination, dirs_exist_ok=True)
        validate_with_libxcursor(root / "DAK-Nexus" / "cursors" / "left_ptr")

    print("Installed 16 DAK Xcursor themes with 14 roles and 3 raster sizes into", args.output_dir)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
