from __future__ import annotations

import argparse
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))

import tkinter as tk  # noqa: E402
from PIL import ImageGrab  # noqa: E402
from noi.app import NoiApp  # noqa: E402


def main() -> int:
    parser = argparse.ArgumentParser(description="Capture the current Noi GUI window.")
    parser.add_argument("--output", default=str(ROOT / "docs/screenshots/Noi-latest.png"))
    parser.add_argument("--settle", type=float, default=1.2)
    parser.add_argument("--workspace", choices=("PLAYER", "IMAGE", "LOOK", "LENS", "MOTION", "TOOLS"), default="PLAYER")
    args = parser.parse_args()

    root = tk.Tk()
    app = NoiApp(root)
    if args.workspace != "PLAYER":
        root.after(200, lambda: app._navigate_header(args.workspace))
    root.update_idletasks()
    deadline = time.monotonic() + max(0.2, args.settle)
    while time.monotonic() < deadline:
        root.update()
        time.sleep(0.025)
    x, y = root.winfo_rootx(), root.winfo_rooty()
    width, height = root.winfo_width(), root.winfo_height()
    image = ImageGrab.grab(bbox=(x, y, x + width, y + height))
    output = Path(args.output)
    output.parent.mkdir(parents=True, exist_ok=True)
    image.save(output)
    app.close()
    print(f"{output} {image.size}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
