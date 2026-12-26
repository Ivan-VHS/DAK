#!/usr/bin/env python3
"""Install or remove Duck Foundry 150 for the current user."""
from __future__ import annotations
import argparse
import ctypes
import os
import platform
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
FONT_DIR = ROOT / "fonts"
REG_KEY = r"Software\Microsoft\Windows NT\CurrentVersion\Fonts"


def get_fonts() -> list[Path]:
    fonts = sorted(p for p in FONT_DIR.glob("*") if p.is_file() and p.suffix.lower() in {".ttf", ".otf"})
    if len(fonts) != 150:
        raise RuntimeError(f"Expected 150 TTF/OTF files in {FONT_DIR}; found {len(fonts)}")
    return fonts


def install_path(system: str) -> Path:
    if system == "Windows":
        root = Path(os.environ.get("LOCALAPPDATA", str(Path.home())))
        return root / "Microsoft" / "Windows" / "Fonts" / "Duck Foundry 150"
    if system == "Darwin":
        return Path.home() / "Library" / "Fonts" / "Duck Foundry 150"
    return Path.home() / ".local" / "share" / "fonts" / "duck-foundry-150"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--uninstall", action="store_true")
    args = parser.parse_args()
    system = platform.system()
    fonts = get_fonts()
    target = install_path(system)

    if args.uninstall:
        if system == "Windows":
            import winreg
            with winreg.CreateKey(winreg.HKEY_CURRENT_USER, REG_KEY) as key:
                for font in fonts:
                    try:
                        winreg.DeleteValue(key, f"Duck Foundry {font.stem} (TrueType/OpenType)")
                    except FileNotFoundError:
                        pass
        if target.exists():
            shutil.rmtree(target)
        if system == "Linux":
            subprocess.run(["fc-cache", "-f", str(target.parent)], check=False)
        if system == "Windows":
            ctypes.windll.user32.SendMessageTimeoutW(0xFFFF, 0x001D, 0, 0, 1000, 1000, None)
        print(f"Removed Duck Foundry 150 from {target}")
        return 0

    target.mkdir(parents=True, exist_ok=True)
    for font in fonts:
        shutil.copy2(font, target / font.name)

    if system == "Windows":
        import winreg
        with winreg.CreateKey(winreg.HKEY_CURRENT_USER, REG_KEY) as key:
            for font in fonts:
                winreg.SetValueEx(key, f"Duck Foundry {font.stem} (TrueType/OpenType)", 0, winreg.REG_SZ, str(target / font.name))
                ctypes.windll.gdi32.AddFontResourceExW(str(target / font.name), 0, None)
        ctypes.windll.user32.SendMessageTimeoutW(0xFFFF, 0x001D, 0, 0, 1000, 1000, None)
    elif system == "Linux":
        subprocess.run(["fc-cache", "-f", str(target)], check=True)
    elif system != "Darwin":
        raise RuntimeError(f"Unsupported operating system: {system}")

    print(f"Installed {len(fonts)} fonts for the current user: {target}")
    print("Restart applications to refresh font lists.")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, RuntimeError) as exc:
        print(f"duck-foundry: {exc}", file=sys.stderr)
        raise SystemExit(1)
