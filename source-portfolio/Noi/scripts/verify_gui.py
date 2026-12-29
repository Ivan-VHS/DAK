from __future__ import annotations

import os
import shutil
import subprocess
import sys
import tkinter as tk
from pathlib import Path
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))

from noi.app import NoiApp  # noqa: E402
from noi.materials import MaterialButton, MaterialSurface, SignalScope  # noqa: E402
from noi.ecosystem import integration_report  # noqa: E402


def main() -> int:
    # Headless Linux CI should be able to run the exact same Tk integration test.
    # Some runners export DISPLAY=:0 even though no X server is listening, so
    # attempt Tk once and transparently retry inside Xvfb on connection failure.
    try:
        root = tk.Tk()
    except tk.TclError:
        if sys.platform.startswith("linux") and not os.environ.get("NOI_GUI_UNDER_XVFB"):
            xvfb_run = shutil.which("xvfb-run")
            if xvfb_run:
                env = os.environ.copy()
                env["NOI_GUI_UNDER_XVFB"] = "1"
                env.pop("DISPLAY", None)
                return subprocess.run(
                    [xvfb_run, "-a", "-s", "-screen 0 1600x900x24", sys.executable, str(Path(__file__).resolve())],
                    env=env,
                    check=False,
                ).returncode
        raise
    app = NoiApp(root)
    root.update_idletasks()
    root.update()

    window_ratio = root.winfo_width() / max(1, root.winfo_height())
    video_ratio = app.video_frame.winfo_width() / max(1, app.video_frame.winfo_height())
    deck_count = len(app._build_command_deck())
    primary_tabs = len(app.inspector_pages)
    secondary_tabs = len(app.more_tabs.tabs())
    header_navigation = len(app._header_nav_buttons)
    rail_actions = len(app._rail_buttons)
    placeholder_art = app._hero_master_image is not None
    material_surfaces = len(app._material_surfaces)
    material_buttons = all(isinstance(button, MaterialButton) for button in app._header_nav_buttons.values())
    material_scope = isinstance(app._scope_preview, SignalScope)
    # Verify the optional factual frame counter without touching the user's
    # persistent settings directory. The UI must add/remove it cleanly.
    frame_counter_toggle = False
    with tempfile.TemporaryDirectory(prefix="noi-gui-check-") as temp_dir:
        original_settings_path = app.settings.path
        app.settings.path = Path(temp_dir) / "settings.json"
        app.frame_counter_enabled = False
        app.settings.set("frame_counter_enabled", False)
        app.toggle_frame_counter()
        root.update_idletasks()
        root.update()
        enabled_ok = app.frame_counter_enabled and app.frame_counter_label.winfo_ismapped()
        app.toggle_frame_counter()
        root.update_idletasks()
        root.update()
        disabled_ok = (not app.frame_counter_enabled) and (not app.frame_counter_label.winfo_ismapped())
        frame_counter_toggle = bool(enabled_ok and disabled_ok)
        app.settings.path = original_settings_path
    report = integration_report()
    repositories = {item["repository"] for item in report["integrations"]}

    failures: list[str] = []
    if abs(window_ratio - 16 / 9) > 0.02:
        failures.append(f"window aspect ratio is {window_ratio:.4f}, expected 16:9")
    if abs(video_ratio - 16 / 9) > 0.02:
        failures.append(f"video aspect ratio is {video_ratio:.4f}, expected 16:9")
    if primary_tabs != 5:
        failures.append(f"expected 5 stacked inspector pages, found {primary_tabs}")
    if secondary_tabs != 5:
        failures.append(f"expected 5 Tools subpages, found {secondary_tabs}")
    if header_navigation != 6:
        failures.append(f"expected 6 compact top navigation workspaces, found {header_navigation}")
    if rail_actions != 7:
        failures.append(f"expected 7 contextual rail actions, found {rail_actions}")
    if not placeholder_art:
        failures.append("cinematic placeholder artwork was not loaded from packaged assets")
    if material_surfaces != 5:
        failures.append(f"expected 5 material panel surfaces, found {material_surfaces}")
    if not material_buttons:
        failures.append("workspace navigation is not using the custom animated material controls")
    if not material_scope:
        failures.append("scope design preview was not created")
    if not frame_counter_toggle:
        failures.append("optional source frame counter did not toggle on/off cleanly")
    # Drawer states must reflow the actual video/transport viewport and preserve
    # the source display aspect; no floating panel may cover transport controls.
    try:
        base_video_width = app.video_column.winfo_width()
        base_video_height = app.video_column.winfo_height()
        app.toggle_inspector()
        root.update_idletasks()
        root.update()
        inspector_ratio = app.video_frame.winfo_width() / max(1, app.video_frame.winfo_height())
        video_right = app.video_column.winfo_rootx() + app.video_column.winfo_width()
        transport_top = app.transport.winfo_rooty()
        inspector_left = app.inspector.winfo_rootx()
        inspector_bottom = app.inspector.winfo_rooty() + app.inspector.winfo_height()
        if abs(app.video_column.winfo_width() - base_video_width) > 1 or abs(app.video_column.winfo_height() - base_video_height) > 1:
            failures.append("inspector changed the full-bleed video viewport geometry")
        if abs(inspector_ratio - 16 / 9) > 0.02:
            failures.append(f"full-bleed video aspect is {inspector_ratio:.4f}, expected 16:9")
        if inspector_bottom > transport_top - 2:
            failures.append("inspector drawer overlaps the transport control zone")
        if inspector_left >= video_right:
            failures.append("inspector drawer is not floating over the video stage")
        app.toggle_queue_drawer()
        root.update_idletasks()
        root.update()
        if app.inspector_visible or not app.queue_visible:
            failures.append("queue and inspector drawers must be mutually exclusive")
        if abs(app.video_column.winfo_width() - base_video_width) > 1:
            failures.append("queue drawer changed the full-bleed video viewport geometry")
        app.toggle_queue_drawer()
        root.update_idletasks()
        root.update()
        if abs(app.video_column.winfo_width() - base_video_width) > 1:
            failures.append("closing drawers changed the full cinema viewport geometry")
    except Exception as exc:
        failures.append(f"drawer reflow interaction failed: {exc}")

    # Responsive compact mode must preserve the full video stage. Pinning the
    # inspector must keep expanded workspace navigation at the same breakpoint.
    try:
        app.settings.set("inspector_pinned", False)
        root.geometry("1120x630")
        root.update_idletasks()
        root.update()
        app._apply_responsive_layout()
        if app._responsive_mode != "compact":
            failures.append(f"expected compact chrome at 1120 dp, got {app._responsive_mode}")
        if not app.compact_workspace_button.winfo_ismapped():
            failures.append("compact workspace menu is not visible below breakpoint")
        if any(button.winfo_ismapped() for button in app._header_nav_buttons.values()):
            failures.append("expanded workspace tabs remain visible in compact mode")
        compact_video_geometry = (app.video_frame.winfo_width(), app.video_frame.winfo_height())

        app.toggle_inspector_pin()
        root.update_idletasks()
        root.update()
        if app._responsive_mode != "expanded":
            failures.append("pinning the inspector did not preserve expanded navigation")
        if not all(button.winfo_ismapped() for button in app._header_nav_buttons.values()):
            failures.append("expanded workspace navigation did not return while inspector pinned")
        if app.compact_workspace_button.winfo_ismapped():
            failures.append("compact workspace menu remained visible while pinned")
        if (app.video_frame.winfo_width(), app.video_frame.winfo_height()) != compact_video_geometry:
            failures.append("pinning inspector changed video stage geometry")
        app.toggle_inspector_pin()
        root.update_idletasks()
        root.update()
        if app._responsive_mode != "compact":
            failures.append("unpinning the inspector did not restore compact navigation")

        root.geometry("1440x810")
        root.update_idletasks()
        root.update()
        app._apply_responsive_layout()
        if app._responsive_mode != "expanded":
            failures.append("expanded navigation did not restore after widening the window")
    except Exception as exc:
        failures.append(f"responsive navigation interaction failed: {exc}")

    if deck_count < 92:
        failures.append(f"command deck has only {deck_count} entries")
    if app.queue_visible:
        failures.append("queue drawer should start hidden")
    if "Kungen" in repositories or "Potreby" in repositories:
        failures.append("removed products remain in the runtime integration inventory")
    if len(repositories) != 9:
        failures.append(f"expected 9 project records, found {len(repositories)}")

    app.close()
    if failures:
        for failure in failures:
            print(f"FAIL: {failure}")
        return 1

    print({
        "ok": True,
        "window_ratio": round(window_ratio, 5),
        "video_ratio": round(video_ratio, 5),
        "primary_pages": primary_tabs,
        "tools_subpages": secondary_tabs,
        "header_navigation": header_navigation,
        "tool_rail_actions": rail_actions,
        "placeholder_art": placeholder_art,
        "material_surfaces": material_surfaces,
        "material_navigation": material_buttons,
        "scope_preview": material_scope,
        "frame_counter_toggle": frame_counter_toggle,
        "command_actions": deck_count,
        "repositories": len(repositories),
        "queue_drawer_default": "hidden",
        "drawer_behavior": "floating-over-full-bleed-video",
        "responsive_mode": "compact-below-1180dp; inspector-pin-protects-expanded-mode",
    })
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
