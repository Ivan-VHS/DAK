#!/usr/bin/env python3
"""Structural checks for DAK Signal assets and default application integration."""
import json, struct
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
REPO = ROOT.parents[1]
DIST = ROOT / "dist"

def check(ok, message):
    if not ok:
        raise SystemExit("FAIL: " + message)

theme = json.loads((ROOT / "theme.json").read_text(encoding="utf-8"))
roles = theme["cursors"]
check(len(roles) == 16, "expected 16 cursor roles")
check(len({role["id"] for role in roles}) == 16, "role IDs must be unique")

for role in roles:
    cursor_file = DIST / "windows" / (role["id"] + ".cur")
    check(cursor_file.is_file(), "missing " + cursor_file.name)
    image = Image.open(cursor_file)
    check(image.format == "CUR" and image.size == (64, 64), "invalid CUR " + cursor_file.name)
    check(struct.unpack_from("<HHH", cursor_file.read_bytes(), 0) == (0, 2, 3),
          "CUR must contain all three declared sizes")
    for alias in role["aliases"]:
        xcursor = DIST / "linux" / "DAK-Signal" / "cursors" / alias
        check(xcursor.is_file() and xcursor.read_bytes()[:4] == b"Xcur",
              "invalid Xcursor alias " + alias)

for cursor_id in ("working", "busy"):
    data = (DIST / "windows" / (cursor_id + ".ani")).read_bytes()
    check(data[:4] == b"RIFF" and data[8:12] == b"ACON"
          and b"anih" in data and b"icon" in data, "invalid ANI " + cursor_id)

check((DIST / "linux" / "DAK-Signal" / "index.theme").is_file(),
      "missing Linux index.theme")

integration = json.loads((ROOT / "integration.v1.json").read_text(encoding="utf-8"))
check(integration["default"] is True, "default integration must be enabled")
check({"native-applications", "mora-web-applications", "mora-embedded-panels"}
      .issubset(set(integration["scope"])), "integration scope is incomplete")

stylesheet = ROOT / "web" / "cursors.css"
check(stylesheet.is_file(), "shared web cursor stylesheet is missing")
css = stylesheet.read_text(encoding="utf-8")
for role in [item["id"] for item in roles]:
    check(role in css, "web stylesheet is missing cursor role " + role)
mora_styles = (REPO / "mora" / "styles.css").read_text(encoding="utf-8")
check('cursors/web/cursors.css' in mora_styles,
      "Mora stylesheet does not import the shared cursor theme")

app_js = (REPO / "mora" / "app.js").read_text(encoding="utf-8")
check('data-cursor="move"' in app_js, "Mora app windows do not mark draggable titlebars")

windows_installer = (REPO / "mora" / "native" / "install_windows.ps1").read_text(encoding="utf-8")
linux_installer = (REPO / "mora" / "native" / "install_linux.sh").read_text(encoding="utf-8")
check("install-windows.ps1" in windows_installer and "$NoCursorApply" in windows_installer,
      "Mora Windows installer must activate cursors by default with an opt-out")
check("install-linux.sh" in linux_installer and "apply_cursors=1" in linux_installer,
      "Mora Linux installer must activate cursors by default with an opt-out")

print("PASS: 16 cursor roles, CUR/ANI/Xcursor assets, Mora web panels and default native-app integration.")
