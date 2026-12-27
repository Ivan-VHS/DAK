"""MORA Light/Dark semantic theme for the OPlague read-only workbench."""
from __future__ import annotations

import ctypes
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import tkinter as tk
from tkinter import font as tkfont
from tkinter import ttk
from typing import Iterator

THEME_ENV = "OPLAGUE_UI_THEME"

# Shared 2026 visual-system geometry in logical Tk points.
VISUAL_SPACING_SCALE_PX: tuple[int, ...] = (4, 8, 12, 16, 24, 32, 48)
MINIMUM_INTERACTIVE_TARGET_PX = 44
FOCUS_RING_WIDTH_PX = 2
MATERIAL_BLUR_DEFAULT_PX = 0
MOTION_FEEDBACK_MS = (90, 140)
MOTION_PANEL_MS = (180, 240)
MOTION_CONTEXT_MS = (180, 260)
ECO_VISUALS_MAX_MS = 80

# Tk font sizes are points (not percentages); keep every surface within a
# legible desktop scale so a 760x520 workbench never inherits oversized text.
BASE_FONT_PT = 10
TITLE_FONT_PT = 22
SECTION_FONT_PT = 12
LABEL_FRAME_FONT_PT = 11
MONO_FONT_PT = 10


def spacing_px(index: int) -> int:
    """Return one bounded spacing token by zero-based scale index."""
    if isinstance(index, bool) or not isinstance(index, int) or index < 0:
        raise ValueError("spacing index must be a non-negative integer")
    return VISUAL_SPACING_SCALE_PX[min(index, len(VISUAL_SPACING_SCALE_PX) - 1)]

_DARK_PALETTE: dict[str, str] = {
    "bg":"#050505", "surface":"#141414", "elevated":"#1F1F1F",
    "fg":"#FFFFFF", "secondary":"#E4E4E4", "muted":"#B8B8B8",
    "heading":"#FFFFFF", "blue":"#FFD600", "blue_hover":"#FFE66E", "on_blue":"#080808",
    "red":"#9E5048", "red_hover":"#87443D", "on_red":"#FFFFFF",
    "border":"#3A3A3A", "focus":"#FFD600", "selection":"#514400",
    "selection_fg":"#FFFFFF", "disabled":"#8D8D8D", "log":"#050505", "log_text":"#FFFFFF",
    "success":"#8EAA82", "warning":"#E3C36A", "error":"#D1847B", "info":"#9CB6C7",
    "brand":"#FFD600", "brand_hover":"#FFE66E", "on_brand":"#080808", "on_brand_hover":"#080808",
    "brand_secondary":"#2E2E2E", "on_brand_secondary":"#FFFFFF",
    "page":"#050505", "surface_alt":"#1F1F1F", "text":"#FFFFFF",
    "accent":"#FFD600", "accent_hover":"#FFE66E", "danger":"#9E5048",
    "editor":"#141414", "editor_text":"#FFFFFF", "mode":"dark",
}
_LIGHT_PALETTE: dict[str, str] = {
    "bg":"#F6F5F2", "surface":"#FFFFFF", "elevated":"#EEEDE9",
    "fg":"#080808", "secondary":"#303030", "muted":"#555555",
    "heading":"#080808", "blue":"#D6A900", "blue_hover":"#F0C900", "on_blue":"#080808",
    "red":"#87433D", "red_hover":"#71362F", "on_red":"#FFFFFF",
    "border":"#D0CFCA", "focus":"#080808", "selection":"#F4E28A",
    "selection_fg":"#080808", "disabled":"#686868", "log":"#FFFFFF", "log_text":"#080808",
    "success":"#456B40", "warning":"#765D16", "error":"#87433D", "info":"#45647B",
    "brand":"#D6A900", "brand_hover":"#F0C900", "on_brand":"#080808", "on_brand_hover":"#080808",
    "brand_secondary":"#E4E3DE", "on_brand_secondary":"#080808",
    "page":"#F6F5F2", "surface_alt":"#EEEDE9", "text":"#080808",
    "accent":"#D6A900", "accent_hover":"#F0C900", "danger":"#87433D",
    "editor":"#FFFFFF", "editor_text":"#080808", "mode":"light",
}

# Legacy theme identifiers remain aliases only; the supported appearance contract is Light/Dark.
PALETTES: dict[str, dict[str, str]] = {
    "dark": _DARK_PALETTE,
    "light": _LIGHT_PALETTE,
    "dak": {
        "bg": "#050505", "surface": "#141414", "elevated": "#1F1F1F",
        "fg": "#FFFFFF", "secondary": "#E4E4E4", "muted": "#B8B8B8",
        "heading": "#FFFFFF", "blue": "#FFD600", "blue_hover": "#FFE66E", "on_blue": "#080808",
        "red": "#9E5048", "red_hover": "#87443D", "on_red": "#FFFFFF",
        "border": "#3A3A3A", "focus": "#FFD600", "selection": "#514400",
        "selection_fg": "#FFFFFF", "disabled": "#8D8D8D", "log": "#050505",
        "log_text": "#FFFFFF", "mode": "dak",
        "success": "#8EAA82", "warning": "#E3C36A", "error": "#D1847B", "info": "#9CB6C7",
        "brand": "#FFD600", "brand_hover": "#FFE66E", "on_brand": "#080808", "on_brand_hover": "#080808",
        "brand_secondary": "#2E2E2E", "on_brand_secondary": "#FFFFFF",
        "page": "#050505", "surface_alt": "#1F1F1F", "text": "#FFFFFF",
        "accent": "#FFD600", "accent_hover": "#FFE66E", "danger": "#9E5048",
        "editor": "#141414", "editor_text": "#FFFFFF",
        "glass": "#141414", "glass_elevated": "#1F1F1F",
        "glass_border": "#3A3A3A", "gold_glint": "#FFD600",
        "gold_soft": "#2E2E2E", "progress_track": "#2E2E2E",
    },
}


def contrast_ratio(foreground: str, background: str) -> float:
    """Return WCAG contrast ratio for two #RRGGBB colors."""
    def luminance(value: str) -> float:
        raw = value.lstrip("#")
        if len(raw) != 6:
            raise ValueError(f"Expected #RRGGBB color, got {value!r}")
        channels = [int(raw[i:i + 2], 16) / 255 for i in (0, 2, 4)]
        linear = [
            channel / 12.92 if channel <= 0.04045
            else ((channel + 0.055) / 1.055) ** 2.4
            for channel in channels
        ]
        return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2]

    first, second = sorted((luminance(foreground), luminance(background)), reverse=True)
    return (first + 0.05) / (second + 0.05)



def _install_semantic_status_tokens() -> None:
    """Keep DAK status colors muted and reserve the brand accent for interaction."""
    PALETTES["dak"].update({
        "success": "#8EAA82",
        "warning": "#E3C36A",
        "error": "#D1847B",
        "info": "#9CB6C7",
        "brand": "#FFD600",
        "brand_hover": "#FFE66E",
        "on_brand": "#080808",
        "on_brand_hover": "#080808",
        "brand_secondary": "#2E2E2E",
        "on_brand_secondary": "#FFFFFF",
    })

_install_semantic_status_tokens()


def palette_contrast_issues(palette: dict[str, str]) -> list[str]:
    """Check text-bearing pairs; status hues are reserved for icons and boundaries."""
    text_pairs = (
        ("fg", "bg"), ("fg", "surface"), ("muted", "bg"),
        ("heading", "bg"), ("on_blue", "blue"), ("on_red", "red"),
        ("selection_fg", "selection"), ("success", "bg"),
        ("warning", "bg"), ("error", "bg"), ("info", "bg"),
        ("on_brand", "brand"), ("on_brand_secondary", "brand_secondary"),
    )
    issues: list[str] = []
    for foreground, background in text_pairs:
        if foreground not in palette or background not in palette:
            issues.append(f"missing token: {foreground}/{background}")
        elif contrast_ratio(palette[foreground], palette[background]) < 4.5:
            issues.append(f"{foreground}/{background} below 4.5:1")
    for foreground, background in (("focus", "bg"), ("focus", "surface")):
        if foreground not in palette or background not in palette:
            issues.append(f"missing token: {foreground}/{background}")
        elif contrast_ratio(palette[foreground], palette[background]) < 3.0:
            issues.append(f"{foreground}/{background} below 3:1")
    for signal in ("warning", "error", "info"):
        if signal not in palette or "bg" not in palette:
            issues.append(f"missing signal token: {signal}/bg")
        elif contrast_ratio(palette[signal], palette["bg"]) < 3.0:
            issues.append(f"{signal}/bg below 3:1")
    return issues



def set_dpi_awareness() -> None:
    """Request Per-Monitor V2 DPI awareness before creating the Tk root."""
    if os.name != "nt":
        return
    try:
        setter = getattr(ctypes.windll.user32, "SetProcessDpiAwarenessContext", None)
        if setter is not None:
            setter(ctypes.c_void_p(-4))
        else:
            ctypes.windll.user32.SetProcessDPIAware()
    except (AttributeError, OSError):
        return


def _settings_path() -> Path:
    if os.environ.get("APPDATA"):
        return Path(os.environ["APPDATA"]) / "OPlague" / "ui-settings.json"
    root = Path(os.environ.get("XDG_CONFIG_HOME", Path.home() / ".config"))
    return root / "oplague" / "ui-settings.json"


def _normalize_theme_mode(mode: str, *, system_dark: bool | None = None) -> str:
    requested = str(mode or "").strip().casefold()
    if requested in {"dark", "dak", "night", "amber"}:
        return "dark"
    if requested in {"light", "dawn", "sunset"}:
        return "light"
    if requested == "system":
        return "dark" if (_system_dark() if system_dark is None else system_dark) else "light"
    raise ValueError("Theme must be MORA Light or MORA Dark")


def load_preferred_theme() -> str:
    """Read the MORA theme hand-off first, then the user's last explicit choice."""
    for variable in ("MORA_THEME_MODE", THEME_ENV):
        inherited = os.environ.get(variable, "").strip().casefold()
        if inherited in {"light", "dark"}:
            return inherited

    try:
        payload = json.loads(_settings_path().read_text(encoding="utf-8"))
        mode = str(payload.get("mode", "dark")) if isinstance(payload, dict) else "dark"
        return _normalize_theme_mode(mode)
    except (OSError, ValueError, TypeError, json.JSONDecodeError):
        return "dark"


def _save_preferred_theme(mode: str) -> None:
    """Persist the selected MORA appearance with same-directory atomic replacement."""
    if str(mode or "").casefold() not in {"system", "light", "dark", "amber", "dak"}:
        raise ValueError("Theme mode must be one of: system, light, dark, amber, dak")

    canonical = _normalize_theme_mode(mode)
    temporary: Path | None = None
    try:
        path = _settings_path()
        path.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.NamedTemporaryFile(
            mode="w",
            encoding="utf-8",
            prefix=f".{path.name}.",
            suffix=".tmp",
            dir=path.parent,
            delete=False,
        ) as stream:
            temporary = Path(stream.name)
            json.dump({"version": 1, "mode": canonical}, stream, ensure_ascii=False, indent=2)
            stream.write(chr(10))
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, path)
        temporary = None
    except OSError:
        return
    finally:
        if temporary is not None:
            try:
                temporary.unlink(missing_ok=True)
            except OSError:
                pass

def _system_dark() -> bool:
    if sys.platform == "win32":
        try:
            import winreg
            with winreg.OpenKey(
                winreg.HKEY_CURRENT_USER,
                r"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
            ) as key:
                value, _ = winreg.QueryValueEx(key, "AppsUseLightTheme")
                return int(value) == 0
        except (OSError, ImportError, ValueError):
            return False
    if sys.platform == "darwin":
        try:
            result = subprocess.run(
                ["defaults", "read", "-g", "AppleInterfaceStyle"],
                capture_output=True, text=True, timeout=1, check=False,
            )
            return result.stdout.strip().casefold() == "dark"
        except (OSError, subprocess.SubprocessError):
            return False
    gtk_theme = os.environ.get("GTK_THEME", "").casefold()
    return gtk_theme.endswith(":dark") or "-dark" in gtk_theme


def palette_for(mode: str | None = None, *, system_dark: bool | None = None) -> dict[str, str]:
    """Return semantic MORA tokens for exactly one of the two supported modes."""
    requested = mode if mode is not None else load_preferred_theme()
    selected = _normalize_theme_mode(requested, system_dark=system_dark)
    result = dict(PALETTES[selected])
    issues = palette_contrast_issues(result)
    if issues:
        raise ValueError("MORA palette fails WCAG AA text contrast: " + "; ".join(issues))
    return result


def _walk(widget: tk.Misc) -> Iterator[tk.Misc]:
    for child in widget.winfo_children():
        yield child
        yield from _walk(child)


def apply_ui_theme(root: tk.Misc, mode: str | None = None) -> dict[str, str]:
    """Apply a complete theme atomically to ttk and classic Tk data widgets."""
    colors = palette_for(mode)
    root._oplague_theme_mode = colors["mode"]  # type: ignore[attr-defined]
    style = ttk.Style(root)
    try:
        installed = {family.casefold(): family for family in tkfont.families(root)}
    except tk.TclError:
        installed = {}
    try:
        default_ui_font = tkfont.nametofont("TkDefaultFont", root).cget("family")
        default_mono_font = tkfont.nametofont("TkFixedFont", root).cget("family")
    except tk.TclError:
        default_ui_font, default_mono_font = "Arial", "Courier New"
    ui_font = next(
        (installed[name.casefold()] for name in (
            "Segoe UI Variable", "Segoe UI Semibold", "Segoe UI",
            "Inter", "Noto Sans", "DejaVu Sans", "Arial",
        ) if name.casefold() in installed),
        default_ui_font,
    )
    mono_font = next(
        (installed[name.casefold()] for name in (
            "Cascadia Mono", "Consolas", "DejaVu Sans Mono", "Liberation Mono",
        ) if name.casefold() in installed),
        default_mono_font,
    )
    display_font = ui_font
    section_font = ui_font
    try:
        if "clam" in style.theme_names() and style.theme_use() != "clam":
            style.theme_use("clam")
    except tk.TclError:
        pass

    try:
        root.configure(background=colors["bg"])
        root.option_add("*Font", (ui_font, 11))
        root.option_add("*Text.background", colors["surface"])
        root.option_add("*Text.foreground", colors["fg"])
        root.option_add("*Text.insertBackground", colors["fg"])
        root.option_add("*Text.selectBackground", colors["selection"])
        root.option_add("*Text.selectForeground", colors["selection_fg"])
    except tk.TclError:
        pass

    style.configure(".", font=(ui_font, 11), background=colors["bg"], foreground=colors["fg"])
    style.configure("TFrame", background=colors["bg"])
    edge_light = "#62656A"
    edge_shadow = "#080808"
    style.configure(
        "Panel.TFrame", background=colors["surface"], borderwidth=1,
        bordercolor=colors["border"], lightcolor=edge_light,
        darkcolor=edge_shadow, relief="raised",
    )
    style.configure(
        "Card.TFrame", background=colors["elevated"], borderwidth=1,
        bordercolor=colors["border"], lightcolor=edge_light,
        darkcolor=edge_shadow, relief="raised",
    )
    style.configure(
        "Workbench.TFrame", background=colors["surface"], borderwidth=2,
        bordercolor=colors["border"], lightcolor=edge_light,
        darkcolor=edge_shadow, relief="sunken",
    )
    style.configure(
        "Inset.TFrame", background=colors["bg"], borderwidth=1,
        bordercolor=colors["border"], lightcolor=edge_shadow,
        darkcolor=edge_light, relief="sunken",
    )
    style.configure(
        "Toolbar.TFrame", background=colors["elevated"], borderwidth=1,
        bordercolor=colors["border"], lightcolor=edge_light,
        darkcolor=edge_shadow, relief="raised",
    )
    style.configure(
        "Status.TFrame", background=colors["elevated"], borderwidth=1,
        bordercolor=colors["border"], lightcolor=edge_shadow,
        darkcolor=edge_light, relief="sunken",
    )
    style.configure("TLabel", background=colors["bg"], foreground=colors["fg"])
    style.configure("Title.TLabel", background=colors["bg"], foreground=colors["heading"], font=(display_font, 24, "bold"))
    style.configure("Section.TLabel", background=colors["bg"], foreground=colors["heading"], font=(section_font, 16, "bold"), padding=(4, 5))
    style.configure("Muted.TLabel", background=colors["bg"], foreground=colors["muted"])
    for status_name in ("Success", "Warning", "Error", "Info"):
        token = status_name.lower()
        style.configure(
            f"Status.{status_name}.TLabel",
            background=colors["surface"], foreground=colors["fg"], padding=(6, 3),
        )
    style.configure(
        "TButton", padding=(14, 13), focuscolor=colors["focus"],
        foreground=colors["fg"], background=colors["surface"],
        bordercolor=colors["border"], lightcolor=edge_light,
        darkcolor=edge_shadow, borderwidth=1, relief="raised", focusthickness=2,
    )
    style.map(
        "TButton",
        foreground=[("disabled", colors["disabled"]), ("pressed", colors["selection_fg"]), ("active", colors["fg"])],
        background=[("disabled", colors["elevated"]), ("pressed", colors["selection"]), ("active", colors["elevated"])],
        relief=[("pressed", "sunken"), ("!pressed", "raised")],
    )
    style.configure(
        "Primary.TButton", padding=(spacing_px(4), spacing_px(3)), foreground=colors["on_brand"],
        background=colors["brand"], bordercolor=colors["brand"],
        lightcolor=colors["brand_hover"], darkcolor=colors["brand_secondary"],
        borderwidth=1, relief="raised",
    )
    style.map(
        "Primary.TButton",
        foreground=[("disabled", colors["disabled"]), ("pressed", colors["on_brand"]), ("active", colors["on_brand_hover"])],
        background=[("disabled", colors["elevated"]), ("pressed", colors["brand"]), ("active", colors["brand_hover"])],
        relief=[("pressed", "sunken"), ("!pressed", "raised")],
    )
    style.configure(
        "Danger.TButton", padding=(14, 13), foreground=colors["fg"],
        background=colors["surface"], bordercolor=colors["red"],
        lightcolor=colors["surface"], darkcolor=colors["red"],
    )
    style.map(
        "Danger.TButton",
        foreground=[("disabled", colors["disabled"]), ("!disabled", colors["fg"])],
        background=[("disabled", colors["elevated"]), ("pressed", colors["selection"]), ("active", colors["surface"])],
    )
    style.configure(
        "TEntry", fieldbackground=colors["surface"], foreground=colors["fg"],
        bordercolor=colors["border"], lightcolor=colors["border"],
        darkcolor=colors["border"], padding=(spacing_px(2), spacing_px(2)),
    )
    style.map("TEntry", fieldbackground=[("focus", colors["surface"])], bordercolor=[("focus", colors["focus"])])
    style.configure("TNotebook", background=colors["bg"], borderwidth=0, tabmargins=(0, spacing_px(1), 0, 0))
    style.configure(
        "TNotebook.Tab", padding=(16, 13), background=colors["elevated"],
        foreground=colors["secondary"], borderwidth=0,
    )
    style.map(
        "TNotebook.Tab",
        background=[("selected", colors["surface"]), ("active", colors["surface_alt"])],
        foreground=[("selected", colors["fg"]), ("active", colors["fg"])],
    )
    style.configure("TLabelframe", background=colors["surface"], bordercolor=colors["border"])
    style.configure("TLabelframe.Label", background=colors["surface"], foreground=colors["heading"], font=(section_font, 14, "bold"))
    style.configure(
        "Treeview", rowheight=MINIMUM_INTERACTIVE_TARGET_PX, background=colors["surface"],
        fieldbackground=colors["surface"], foreground=colors["fg"],
        bordercolor=colors["border"], relief="sunken", borderwidth=1,
    )
    style.map(
        "Treeview",
        background=[("selected", colors["selection"])],
        foreground=[("selected", colors["selection_fg"])],
    )
    style.configure(
        "Treeview.Heading", padding=(9, 9), background=colors["elevated"],
        foreground=colors["fg"], relief="flat", font=(ui_font, 11, "bold"),
    )
    style.configure("TSeparator", background=colors["border"])
    style.configure("Horizontal.TProgressbar", background=colors["brand"], troughcolor=colors["elevated"], bordercolor=colors["border"], lightcolor=colors["brand_hover"], darkcolor=colors["brand_secondary"])
    style.configure(
        "TCombobox",
        fieldbackground=colors["surface"], background=colors["elevated"],
        foreground=colors["fg"], bordercolor=colors["border"],
        arrowcolor=colors["brand"], padding=(9, 7),
    )
    style.map(
        "TCombobox",
        fieldbackground=[("readonly", colors["surface"]), ("focus", colors["surface"])],
        foreground=[("readonly", colors["fg"]), ("disabled", colors["disabled"])],
        bordercolor=[("focus", colors["focus"])],
    )
    style.configure(
        "TSpinbox",
        fieldbackground=colors["surface"], background=colors["elevated"],
        foreground=colors["fg"], bordercolor=colors["border"],
        arrowcolor=colors["brand"], padding=(8, 7),
    )
    style.map(
        "TSpinbox",
        fieldbackground=[("readonly", colors["surface"]), ("focus", colors["surface"])],
        foreground=[("disabled", colors["disabled"])],
        bordercolor=[("focus", colors["focus"])],
    )
    for widget_style in ("TCheckbutton", "TRadiobutton"):
        style.configure(
            widget_style, background=colors["bg"], foreground=colors["fg"],
            padding=(5, 6), focuscolor=colors["focus"],
        )
        style.map(
            widget_style,
            background=[("active", colors["bg"])],
            foreground=[("disabled", colors["disabled"]), ("active", colors["heading"])],
            indicatorcolor=[("selected", colors["brand"]), ("active", colors["elevated"])],
        )
    style.configure(
        "TScale", background=colors["bg"], troughcolor=colors["elevated"],
        bordercolor=colors["border"], lightcolor=colors["brand"],
        darkcolor=colors["border"],
    )
    style.configure(
        "TScrollbar", background=colors["elevated"],
        troughcolor=colors["bg"], bordercolor=colors["border"],
        arrowcolor=colors["secondary"],
    )
    style.configure(
        "Toolbar.TButton", padding=(12, 10), foreground=colors["fg"],
        background=colors["elevated"], bordercolor=colors["border"],
    )
    style.map(
        "Toolbar.TButton",
        background=[("pressed", colors["selection"]), ("active", colors["surface_alt"])],
        foreground=[("disabled", colors["disabled"]), ("active", colors["heading"])],
    )

    for widget in _walk(root):
        try:
            if isinstance(widget, tk.Text):
                widget.configure(
                    background=colors["editor"], foreground=colors["editor_text"],
                    insertbackground=colors["editor_text"], selectbackground=colors["selection"],
                    selectforeground=colors["selection_fg"], highlightbackground=colors["border"],
                    highlightcolor=colors["focus"], highlightthickness=1, relief="flat", borderwidth=1,
                    font=(mono_font, 12),
                )
            elif isinstance(widget, tk.Listbox):
                widget.configure(
                    background=colors["surface"], foreground=colors["fg"],
                    selectbackground=colors["selection"], selectforeground=colors["selection_fg"],
                    highlightbackground=colors["border"], highlightcolor=colors["focus"],
                    highlightthickness=1, relief="flat", borderwidth=1,
                    font=(mono_font, 11),
                )
            elif isinstance(widget, tk.Entry):
                widget.configure(
                    background=colors["editor"], foreground=colors["editor_text"],
                    insertbackground=colors["editor_text"], selectbackground=colors["selection"],
                    selectforeground=colors["selection_fg"], highlightbackground=colors["border"],
                    highlightcolor=colors["focus"], relief="flat",
                )
            elif isinstance(widget, tk.Menu):
                widget.configure(
                    background=colors["surface"], foreground=colors["fg"],
                    activebackground=colors["selection"], activeforeground=colors["selection_fg"],
                    relief="flat", borderwidth=0,
                )
        except tk.TclError:
            continue

    root._oplague_native_backdrop = apply_native_backdrop(root)  # type: ignore[attr-defined]
    _save_preferred_theme(colors["mode"])
    return colors



def native_backdrop_policy(platform_name: str | None = None) -> str:
    """Use Windows Mica for the shell; all other hosts retain opaque surfaces."""
    import sys
    return "mica" if (platform_name or sys.platform) == "win32" else "opaque"


def apply_native_backdrop(root: tk.Misc) -> bool:
    """Request DWM Mica for the top-level window; unsupported hosts stay opaque."""
    if native_backdrop_policy() != "mica":
        return False
    try:
        root.update_idletasks()
        handle = root.winfo_id()
        dwmapi = ctypes.WinDLL("dwmapi", use_last_error=True)
        set_attribute = dwmapi.DwmSetWindowAttribute
        set_attribute.argtypes = (
            ctypes.c_void_p, ctypes.c_uint, ctypes.c_void_p, ctypes.c_uint,
        )
        set_attribute.restype = ctypes.c_long
        backdrop_type = ctypes.c_int(2)  # DWMSBT_MAINWINDOW
        result = set_attribute(
            ctypes.c_void_p(handle), 38, ctypes.byref(backdrop_type),
            ctypes.sizeof(backdrop_type),
        )
        return result == 0
    except (AttributeError, OSError, tk.TclError, TypeError, ValueError):
        return False


# Premium shell materials and task chrome. These are not semantic status colors.
MATERIAL_TOKENS: dict[str, str | int] = {
    "chassis": "#050505",
    "frame": "#141414",
    "frame_edge": "#3A3A3A",
    "surface_glass": "#141414",
    "surface_opaque": "#141414",
    "surface_raised": "#1F1F1F",
    "metal_edge": "#666666",
    "specular": "rgba(255, 255, 255, .05)",
    "target_min_px": MINIMUM_INTERACTIVE_TARGET_PX,
    "focus_ring_px": FOCUS_RING_WIDTH_PX,
    "softkey_height_px": 44,
}
