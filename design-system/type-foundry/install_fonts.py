#!/usr/bin/env python3
"""Install IVHS Foundry 133 TTF cuts for the current user."""
from __future__ import annotations
import argparse, os, platform, shutil, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / "generated"

def windows_font_registry():
    import winreg
    return r"Software\Microsoft\Windows NT\CurrentVersion\Fonts"

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--uninstall", action="store_true")
    args = parser.parse_args()
    system = platform.system()
    if system == "Windows":
        destination = Path(os.environ.get("LOCALAPPDATA", Path.home())) / "Microsoft" / "Windows" / "Fonts" / "IVHS Foundry 133"
    elif system == "Darwin":
        destination = Path.home() / "Library" / "Fonts" / "IVHS Foundry 133"
    else:
        destination = Path.home() / ".local" / "share" / "fonts" / "IVHS Foundry 133"
    files = list(SOURCE.glob("*.ttf"))
    if args.uninstall:
        if system == "Windows":
            import winreg
            try:
                with winreg.OpenKey(winreg.HKEY_CURRENT_USER, windows_font_registry(), 0, winreg.KEY_SET_VALUE) as key:
                    for font in files:
                        try:
                            winreg.DeleteValue(key, f"{font.stem} (TrueType)")
                        except FileNotFoundError:
                            pass
            except FileNotFoundError:
                pass
        if destination.exists():
            shutil.rmtree(destination)
        print(f"Removed IVHS Foundry files from {destination}")
        return 0
    if len(files) != 133:
        print(f"Expected 133 TTF files in {SOURCE}; found {len(files)}.", file=sys.stderr)
        return 1
    destination.mkdir(parents=True, exist_ok=True)
    for source in files:
        shutil.copy2(source, destination / source.name)
    if system == "Windows":
        import ctypes, winreg
        with winreg.CreateKey(winreg.HKEY_CURRENT_USER, windows_font_registry()) as key:
            for source in files:
                winreg.SetValueEx(key, f"{source.stem} (TrueType)", 0, winreg.REG_SZ, str(destination / source.name))
        for source in files:
            ctypes.windll.gdi32.AddFontResourceExW(str(destination / source.name), 0x10, None)
        ctypes.windll.user32.SendMessageTimeoutW(0xFFFF, 0x001D, 0, 0, 0, 1000, None)
    elif system == "Darwin":
        subprocess.run(["atsutil", "databases", "-removeUser"], check=False)
    else:
        subprocess.run(["fc-cache", "-f", str(destination)], check=False)
    print(f"Installed {len(files)} IVHS Foundry fonts to {destination}. Restart applications.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
