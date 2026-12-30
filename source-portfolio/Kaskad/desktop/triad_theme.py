"""Shared native Tk triad system for compact Ivan-VHS workbenches."""
from __future__ import annotations

import json
import os
from pathlib import Path
import tkinter as tk
from tkinter import ttk
from typing import Any

THEME_OPTIONS = {
    "01 · Noir / signal yellow": "triad-1-volcanic-amber",
    "02 · Graphite / warm ochre": "triad-2-fjord-copper",
    "03 · Carbon / antique gold": "triad-3-pine-saffron",
    "04 · Paper / ochre": "triad-4-alpine-cobalt",
    "05 · Chalk / bronze": "triad-5-dune-terracotta",
    "06 · Alabaster / signal": "triad-6-eucalyptus-coral",
    "07 · Noir / soft gold": "triad-7-ocean-bioluminescence",
    "08 · Warm paper / brass": "triad-8-fig-nectar",
    "09 · Basalt / antique": "triad-9-basalt-moss",
}
THEME_LABELS = tuple(THEME_OPTIONS)
DEFAULT_THEME = "triad-1-volcanic-amber"

# Stable legacy IDs retain saved preferences; every preset now stays within the
# 2027 black / chalk / yellow-or-ochre palette.
TRIADS = {
    "triad-1-volcanic-amber": ("#050505", "#FFFFFF", "#FFD600"),
    "triad-2-fjord-copper": ("#101010", "#F5F5F2", "#E0B400"),
    "triad-3-pine-saffron": ("#0B0B0B", "#F0F0EE", "#CBA900"),
    "triad-4-alpine-cobalt": ("#F6F5F2", "#080808", "#D6A900"),
    "triad-5-dune-terracotta": ("#FFFFFF", "#121212", "#B88F24"),
    "triad-6-eucalyptus-coral": ("#EEEDE9", "#080808", "#D6B900"),
    "triad-7-ocean-bioluminescence": ("#050505", "#FFFFFF", "#FFE66E"),
    "triad-8-fig-nectar": ("#F6F5F2", "#080808", "#C5A14C"),
    "triad-9-basalt-moss": ("#080808", "#F5F5F2", "#A88931"),
}


def _mix(first: str, second: str, amount: float) -> str:
    left = [int(first[i:i + 2], 16) for i in (1, 3, 5)]
    right = [int(second[i:i + 2], 16) for i in (1, 3, 5)]
    return "#" + "".join(f"{round(a + (b-a)*amount):02X}" for a, b in zip(left, right))


def _luminance(value: str) -> float:
    values = [int(value[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    linear = [x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in values]
    return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2]


def _contrast_ink(value: str) -> str:
    def ratio(ink: str) -> float:
        first, second = sorted((_luminance(ink), _luminance(value)), reverse=True)
        return (first + 0.05) / (second + 0.05)
    return "#000000" if ratio("#000000") >= ratio("#FFFFFF") else "#FFFFFF"


def _palette(mode: str) -> dict[str, str]:
    dominant, structure, cta = TRIADS[mode]
    dark = _luminance(dominant) < 0.18
    surface = _mix(dominant, structure, 0.10)
    elevated = _mix(dominant, structure, 0.16)
    selection = _mix(dominant, cta, 0.25)
    ink = _contrast_ink(dominant)
    return {
        "page": dominant, "surface": surface, "elevated": elevated,
        "text": ink, "muted": _mix(ink, dominant, 0.30),
        "border": _mix(dominant, structure, 0.16),
        "cta": cta, "on_cta": _contrast_ink(cta),
        "focus": cta,
        "hover": _mix(cta, "#FFFFFF" if dark else "#000000", 0.08),
        "selection": selection, "selection_text": _contrast_ink(selection),
    }


def _settings_path(app_key: str) -> Path:
    if os.environ.get("APPDATA"):
        return Path(os.environ["APPDATA"]) / "Ivan-VHS" / app_key / "ui-settings.json"
    root = Path(os.environ.get("XDG_CONFIG_HOME", Path.home() / ".config"))
    return root / "ivan-vhs" / app_key.lower() / "ui-settings.json"


def load_theme(app_key: str, fallback: str = DEFAULT_THEME) -> str:
    try:
        data = json.loads(_settings_path(app_key).read_text(encoding="utf-8"))
        mode = data.get("mode") if isinstance(data, dict) else None
        return mode if mode in TRIADS else fallback
    except (OSError, ValueError, TypeError):
        return fallback


def save_theme(app_key: str, mode: str) -> None:
    path = _settings_path(app_key)
    temporary: Path | None = None
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        import tempfile
        with tempfile.NamedTemporaryFile("w", encoding="utf-8", prefix=f".{path.name}.",
                                         suffix=".tmp", dir=path.parent, delete=False) as stream:
            temporary = Path(stream.name)
            json.dump({"version": 1, "mode": mode}, stream, ensure_ascii=False)
            stream.write("\n")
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


def _walk(root: tk.Misc):
    for child in root.winfo_children():
        yield child
        yield from _walk(child)


def apply_theme(root: tk.Misc, app_key: str, mode: str | None = None) -> str:
    selected = mode if mode in TRIADS else load_theme(app_key)
    colors = _palette(selected)
    try:
        root.configure(background=colors["page"])
        root.option_add("*Text.background", colors["surface"])
        root.option_add("*Text.foreground", colors["text"])
        root.option_add("*Text.insertBackground", colors["text"])
        root.option_add("*Text.selectBackground", colors["selection"])
        root.option_add("*Text.selectForeground", colors["selection_text"])
    except tk.TclError:
        pass
    style = ttk.Style(root)
    try:
        if "clam" in style.theme_names():
            style.theme_use("clam")
    except tk.TclError:
        pass
    style.configure(".", background=colors["page"], foreground=colors["text"], font=("Segoe UI", 10))
    style.configure("TFrame", background=colors["page"])
    style.configure("TLabel", background=colors["page"], foreground=colors["text"])
    style.configure("TLabelframe", background=colors["surface"], bordercolor=colors["border"])
    style.configure("TLabelframe.Label", background=colors["surface"], foreground=colors["text"])
    style.configure("TButton", padding=(12, 8), background=colors["surface"],
                    foreground=colors["text"], bordercolor=colors["border"], focusthickness=2)
    style.map("TButton",
              background=[("pressed", colors["selection"]), ("active", colors["elevated"])],
              foreground=[("disabled", colors["muted"]), ("active", colors["text"])])
    style.configure("Primary.TButton", padding=(14, 9), background=colors["cta"],
                    foreground=colors["on_cta"], bordercolor=colors["cta"])
    style.map("Primary.TButton",
              background=[("pressed", colors["cta"]), ("active", colors["hover"])],
              foreground=[("disabled", colors["muted"]), ("!disabled", colors["on_cta"])])
    style.configure("TEntry", fieldbackground=colors["surface"], foreground=colors["text"],
                    bordercolor=colors["border"], padding=7)
    style.map("TEntry", bordercolor=[("focus", colors["focus"])])
    style.configure("TCombobox", fieldbackground=colors["surface"], background=colors["surface"],
                    foreground=colors["text"], bordercolor=colors["border"], padding=6)
    style.map("TCombobox", fieldbackground=[("readonly", colors["surface"])],
              selectbackground=[("readonly", colors["selection"])],
              selectforeground=[("readonly", colors["selection_text"])])
    style.configure("Treeview", rowheight=34, background=colors["surface"],
                    fieldbackground=colors["surface"], foreground=colors["text"],
                    bordercolor=colors["border"])
    style.map("Treeview", background=[("selected", colors["selection"])],
              foreground=[("selected", colors["selection_text"])])
    style.configure("Treeview.Heading", background=colors["elevated"],
                    foreground=colors["text"], padding=(8, 8))
    for widget in _walk(root):
        try:
            if isinstance(widget, tk.Text):
                widget.configure(background=colors["surface"], foreground=colors["text"],
                                 insertbackground=colors["text"], selectbackground=colors["selection"],
                                 selectforeground=colors["selection_text"], relief="flat",
                                 highlightthickness=1, highlightbackground=colors["border"],
                                 highlightcolor=colors["focus"])
            elif isinstance(widget, tk.Entry):
                widget.configure(background=colors["surface"], foreground=colors["text"],
                                 insertbackground=colors["text"], relief="flat",
                                 highlightthickness=1, highlightbackground=colors["border"],
                                 highlightcolor=colors["cta"])
        except tk.TclError:
            continue
    setattr(root, "_natural_theme", selected)
    save_theme(app_key, selected)
    return selected
