from __future__ import annotations

import ctypes
import json
import logging
import math
import os
import queue
import re
import subprocess
import sys
import time
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, simpledialog, ttk
from typing import Any

from . import APP_NAME, __version__
from .ai_scale import discover_backend
from .ecosystem import integration_report, integration_statuses
from .color_pipeline import COLOR_MODES, get_color_mode
from .filters import PictureSettings, preset
from .lookdev import (
    DEINTERLACE_PROFILES, LENS_PROFILES, SHADER_NAMES, UPSCALE_PROFILES,
    available_shaders, list_categories, list_luts, lut_path,
)
from .media_probe import MediaInfo, probe_media
from .studio_fabric import build_visual_lab_function, format_timecode
from .mods import build_mod_filters, import_mod, list_mods, remove_user_mod
from .ffmpeg_player import FFmpegPlayer, find_ffplay
from .settings import Settings, setup_logging
from .ui_contract import accepts_playback_state
from .study import StudyMarkerStore
from .materials import (
    MaterialButton, MaterialSurface, SignalScope, SeekCanvas, FaderCanvas,
    engine_volume_to_slider, slider_to_engine_volume, volume_db_text,
    snap_seek_position, set_accessibility_preferences,
)
from .ui_runtime import format_frame_counter, rank_fuzzy, remember_recent, responsive_chrome_mode

try:
    from PIL import Image, ImageOps, ImageTk
except ImportError:  # pragma: no cover - a bundled Pillow dependency is used in release builds
    Image = ImageOps = ImageTk = None

LOG = logging.getLogger(__name__)

# Single source of truth: versioned semantic roles, loaded from packaged tokens.
def _load_ui_token_document() -> dict[str, Any]:
    token_path = Path(__file__).resolve().parent / "assets" / "ui_tokens.json"
    try:
        payload = json.loads(token_path.read_text(encoding="utf-8"))
        if payload.get("schema") == "noi.ui-tokens.v2":
            return payload
    except (OSError, json.JSONDecodeError, TypeError):
        LOG.warning("UI token file is unavailable; using the safe built-in palette")
    return {
        "schema": "noi.ui-tokens.v2",
        "color": {
            "canvas": "#0A0A0C", "surface": "#121214", "surface_raised": "#19191C",
            "surface_hover": "#252529", "border": "#343438", "border_emphasis": "#6B5A3A",
            "text": "#ECE9E1", "text_muted": "#E3DFD5", "text_subtle": "#928D84",
            "accent_primary": "#F7E5B7", "accent_hover": "#FFE2A4", "accent_ink": "#171512", "accent_metal": "#C5A059",
            "signal_cyan": "#8DAEC0", "state_success": "#84B99F", "state_warning": "#D8A95D",
            "state_pending": "#8DAEC0", "state_error": "#E27C75", "video_base": "#070709",
            "shadow": "#030304", "shadow_soft": "#08080A", "focus": "#FFE2A4", "selection": "#47391F",
        },
        "metrics": {"chrome_hide_delay_ms": 2400, "toast_lifetime_ms": 1800,
                     "minimum_interaction_px": 44},
    }


DESIGN_TOKENS = _load_ui_token_document()
UI_TOKENS = DESIGN_TOKENS["color"]
BG = UI_TOKENS["canvas"]
PANEL = UI_TOKENS["surface"]
PANEL_ALT = UI_TOKENS["surface_raised"]
PANEL_SOFT = UI_TOKENS["surface_hover"]
LINE = UI_TOKENS["border"]
GLASS_EDGE = UI_TOKENS["border_emphasis"]
GLASS_GLINT = UI_TOKENS["accent_metal"]
TEXT = UI_TOKENS["text"]
MUTED = UI_TOKENS["text_muted"]
CYAN = UI_TOKENS["state_pending"]
VIOLET = UI_TOKENS["state_pending"]
AMBER = UI_TOKENS["state_warning"]
ACCENT = UI_TOKENS["accent_primary"]
METAL_GOLD = UI_TOKENS["accent_metal"]
RED = UI_TOKENS["state_error"]
GREEN = UI_TOKENS["state_success"]
SHADOW = UI_TOKENS["shadow"]
SHADOW_SOFT = UI_TOKENS["shadow_soft"]
VIDEO_BG = UI_TOKENS["video_base"]

def _round_rect_points(x1: float, y1: float, x2: float, y2: float, radius: float) -> list[float]:
    r = max(2.0, min(radius, (x2-x1)/2, (y2-y1)/2))
    return [x1+r,y1,x2-r,y1,x2,y1,x2,y1+r,x2,y2-r,x2,y2,x2-r,y2,x1+r,y2,x1,y2,x1,y2-r,x1,y1+r,x1,y1]


VIDEO_TYPES = (
    ("Video", "*.mkv *.mp4 *.m4v *.mov *.avi *.webm *.wmv *.flv *.ts *.m2ts *.mpg *.mpeg *.ogv *.3gp *.vob *.rmvb *.y4m"),
    ("All files", "*.*"),
)
SUBTITLE_TYPES = (("Subtitles", "*.srt *.ass *.ssa *.vtt *.sup *.sub"), ("All files", "*.*"))


def enable_windows_dpi_awareness() -> None:
    """Request per-monitor DPI awareness before Tk creates native windows."""
    if os.name != "nt":
        return
    try:
        ctypes.windll.shcore.SetProcessDpiAwareness(2)  # PER_MONITOR_AWARE
    except Exception:
        try:
            ctypes.windll.user32.SetProcessDPIAware()
        except Exception:
            LOG.debug("Could not set Windows DPI awareness", exc_info=True)


def apply_native_glass_backdrop(root: tk.Tk) -> None:
    """Ask Windows 11 for a dark Mica backdrop and rounded outer corners.

    Noi's content panels remain deliberately opaque smoked-glass surfaces so
    text and controls stay crisp. Mica is a subtle desktop backdrop, not a
    promise of per-pixel Acrylic blur inside every child widget.
    """
    if os.name != "nt":
        return
    try:
        user32 = ctypes.windll.user32
        hwnd = user32.GetAncestor(ctypes.c_void_p(root.winfo_id()), 2)  # GA_ROOT
        if not hwnd:
            return
        dwm = ctypes.windll.dwmapi.DwmSetWindowAttribute
        dwm.argtypes = [ctypes.c_void_p, ctypes.c_uint, ctypes.c_void_p, ctypes.c_uint]
        dwm.restype = ctypes.c_long
        dark = ctypes.c_int(1)
        backdrop = ctypes.c_int(2)  # DWMSBT_MAINWINDOW (Mica)
        corners = ctypes.c_int(2)  # DWMWCP_ROUND
        dwm(hwnd, 20, ctypes.byref(dark), ctypes.sizeof(dark))
        dwm(hwnd, 38, ctypes.byref(backdrop), ctypes.sizeof(backdrop))
        dwm(hwnd, 33, ctypes.byref(corners), ctypes.sizeof(corners))
    except Exception:
        LOG.debug("Native Mica backdrop is unavailable; using the cross-platform glass theme", exc_info=True)


class NoiApp:
    def __init__(self, root: tk.Tk, initial_files: list[str] | None = None) -> None:
        setup_logging()
        self.root = root
        self.settings = Settings()
        self.player: FFmpegPlayer | None = None
        self.engine_error = ""
        self.queue: list[str] = []
        self.current_index = -1
        self.current_path = ""
        self.duration = 0.0
        self.position = 0.0
        self.is_seeking = False
        self.is_fullscreen = False
        self.pending_filter_job: str | None = None
        self.last_track_list: list[dict[str, Any]] = []
        self.audio_track_map: dict[str, int | str] = {}
        self.subtitle_track_map: dict[str, int | str] = {}
        self._event_queue: queue.Queue[dict[str, Any]] = queue.Queue()
        self._closing = False
        self._resume_pending = 0.0
        self._last_ui_update = 0.0
        self._media_info_queue: queue.Queue[MediaInfo] = queue.Queue()
        self.current_media_info: MediaInfo | None = None
        self.last_visual_plan: dict[str, Any] = {}
        self.study_store = StudyMarkerStore()
        self.mods_cache = []
        self._hero_phase = 0.0
        self._hero_sweep_id: int | None = None
        self._hero_glow_id: int | None = None
        self._scope_preview: SignalScope | None = None
        self._material_surfaces: list[MaterialSurface] = []
        self._playback_state = "idle"
        self._playback_error_locked = False
        self._chrome_visible = True
        self._chrome_hide_job: str | None = None
        self._osd_hide_job: str | None = None
        self._osd_generation = 0
        self._last_action_at: dict[str, float] = {}
        self._last_inspector_page_key = "IMAGE"
        self.frame_counter_enabled = bool(self.settings.get("frame_counter_enabled", False))
        self._tooltip_windows: list[tk.Toplevel] = []
        self._responsive_job: str | None = None
        self._responsive_mode = "expanded"
        self._last_activity_at = time.monotonic()
        self._last_pointer_xy: tuple[int, int] | None = None
        self._reduced_motion = self._detect_reduced_motion()
        self._high_contrast = self._detect_high_contrast()
        set_accessibility_preferences(reduced_motion=self._reduced_motion, high_contrast=self._high_contrast)
        self._apply_high_contrast_palette()
        self._create_window()
        self._create_menu()
        self._create_layout()
        self.root.bind("<Configure>", self._schedule_responsive_layout, add="+")
        self._bind_keys()
        self._set_picture_controls_from_settings()
        self.root.protocol("WM_DELETE_WINDOW", self.close)
        self.root.after(180, lambda: apply_native_glass_backdrop(self.root))
        self.root.after(350, self.initialize_player)
        self.root.after(120, self._tick)
        self.root.after(80, self._animate_materials)
        if initial_files:
            self.root.after(800, lambda: self.add_to_queue(initial_files, play=True))

    # ---------- window and layout ----------
    def _create_window(self) -> None:
        self.root.title(f"{APP_NAME} — Signal Cinema {__version__}")
        screen_w = max(1024, int(self.root.winfo_screenwidth()))
        screen_h = max(576, int(self.root.winfo_screenheight()))
        self.ui_scale = max(1.0, min(2.0, min(screen_w / 3840.0, screen_h / 2160.0)))
        try:
            dpi = float(self.root.winfo_fpixels("1i"))
            # Tk point fonts otherwise remain physically tiny on high-resolution
            # displays whose desktop scaling is configured at 100%.
            logical_scale = max(dpi / 72.0, (4.0 / 3.0) * self.ui_scale)
            self.root.tk.call("tk", "scaling", logical_scale)
        except (tk.TclError, ValueError, TypeError):
            pass

        # The default window is centered and strictly 16:9, including on UHD/8K desktops.
        max_w = int(screen_w * 0.92)
        max_h = int(screen_h * 0.90)
        width = min(max_w, int(max_h * 16 / 9))
        height = int(width * 9 / 16)
        if width < 1080:
            width = min(screen_w - 32, 1080)
            height = int(width * 9 / 16)
        x = max(0, (screen_w - width) // 2)
        y = max(0, (screen_h - height) // 2)
        saved_geometry = str(self.settings.get("window_geometry", ""))
        match = re.match(r"^(\d+)x(\d+)(?:[+-]\d+[+-]\d+)?$", saved_geometry)
        if match:
            saved_w, saved_h = int(match.group(1)), int(match.group(2))
            if saved_w >= 1080 and saved_h >= 608 and abs(saved_w / saved_h - 16 / 9) < 0.015:
                width = min(saved_w, max_w)
                height = int(width * 9 / 16)
                x = max(0, (screen_w - width) // 2)
                y = max(0, (screen_h - height) // 2)
        self.root.geometry(f"{width}x{height}+{x}+{y}")
        self.root.minsize(1120, 630)
        # Keep the launch geometry cinematic, but let the user resize freely.
        # The media viewport owns source aspect handling independently of the window.
        self.root.configure(bg=BG)
        self.root.option_add("*Font", ("Segoe UI", 10))
        self.root.option_add("*Background", BG)

        self._style = ttk.Style(self.root)
        try:
            self._style.theme_use("clam")
        except tk.TclError:
            pass
        px = self._px
        self._style.configure("TFrame", background=BG)
        self._style.configure("Panel.TFrame", background=PANEL)
        self._style.configure("Alt.TFrame", background=PANEL_ALT)
        self._style.configure("TLabel", background=BG, foreground=TEXT)
        self._style.configure("Muted.TLabel", background=BG, foreground=MUTED)
        self._style.configure("Panel.TLabel", background=PANEL, foreground=TEXT)
        self._style.configure("Subtle.Panel.TLabel", background=PANEL, foreground=MUTED)
        self._style.configure("Accent.TButton", background=ACCENT, foreground=UI_TOKENS["accent_ink"], padding=(px(14), px(9)), borderwidth=0, font=("Segoe UI Semibold", 10))
        self._style.map("Accent.TButton", background=[("active", UI_TOKENS["accent_hover"]), ("disabled", LINE)])
        self._style.configure("Ghost.TButton", background=PANEL_ALT, foreground=TEXT, padding=(px(11), px(8)), borderwidth=0, font=("Segoe UI", 9))
        self._style.map("Ghost.TButton", background=[("active", PANEL_SOFT)])
        self._style.configure("TNotebook", background=PANEL, borderwidth=0, tabmargins=(px(5), px(5), px(5), 0))
        self._style.configure("TNotebook.Tab", background=PANEL_ALT, foreground=MUTED, padding=(px(7), px(8)), borderwidth=0, font=("Segoe UI Semibold", 8))
        self._style.map("TNotebook.Tab", background=[("selected", PANEL_SOFT), ("active", PANEL_ALT)], foreground=[("selected", ACCENT), ("active", TEXT)])
        self._style.configure(
            "TCombobox", fieldbackground=PANEL_ALT, background=PANEL_ALT, foreground=TEXT,
            selectbackground=PANEL_ALT, selectforeground=TEXT, arrowcolor=ACCENT, bordercolor=LINE,
            lightcolor=LINE, darkcolor=LINE, padding=(px(9), px(12)), relief="flat",
        )
        self._style.map(
            "TCombobox", fieldbackground=[("readonly", PANEL_ALT), ("disabled", PANEL)],
            background=[("active", PANEL_SOFT), ("readonly", PANEL_ALT), ("disabled", PANEL)],
            foreground=[("readonly", TEXT), ("disabled", MUTED)],
            selectbackground=[("readonly", PANEL_ALT)], selectforeground=[("readonly", TEXT)],
            arrowcolor=[("active", CYAN), ("disabled", MUTED)],
        )
        self._style.configure("TEntry", fieldbackground=PANEL_ALT, foreground=TEXT, insertcolor=TEXT, bordercolor=LINE, padding=px(8))
        self._style.map("TEntry", fieldbackground=[("readonly", PANEL_ALT), ("disabled", PANEL)])
        self._style.configure("Horizontal.TScale", background=PANEL, troughcolor="#303943", sliderthickness=px(16))
        self._style.configure("Vertical.TScrollbar", background=PANEL_ALT, troughcolor=PANEL, arrowcolor=MUTED, bordercolor=PANEL)
        self._style.configure("TScrollbar", background=PANEL_ALT, troughcolor=PANEL, arrowcolor=MUTED, bordercolor=PANEL, relief="flat")
        self._style.map("TScrollbar", background=[("active", PANEL_SOFT)])
        self._style.configure("TCheckbutton", background=PANEL, foreground=TEXT, indicatorcolor=PANEL_ALT)
        self._style.map("TCheckbutton", foreground=[("active", ACCENT)], indicatorcolor=[("selected", ACCENT)])

    def _px(self, value: float) -> int:
        return max(1, int(round(value * getattr(self, "ui_scale", 1.0))))

    def _create_menu(self) -> None:
        menu = tk.Menu(self.root, bg=PANEL, fg=TEXT, activebackground=PANEL_SOFT, activeforeground=CYAN, tearoff=False)
        file_menu = tk.Menu(menu, tearoff=False, bg=PANEL, fg=TEXT, activebackground=PANEL_SOFT, activeforeground=CYAN)
        file_menu.add_command(label="Open file…", accelerator="Ctrl+O", command=self.open_files)
        file_menu.add_command(label="Open URL…", accelerator="Ctrl+U", command=self.open_url)
        file_menu.add_command(label="Add subtitles…", accelerator="Ctrl+Shift+S", command=self.add_subtitle)
        file_menu.add_separator()
        file_menu.add_command(label="Take screenshot", accelerator="S", command=self.screenshot)
        file_menu.add_separator()
        file_menu.add_command(label="Quit", accelerator="Alt+F4", command=self.close)
        menu.add_cascade(label="File", menu=file_menu)

        playback = tk.Menu(menu, tearoff=False, bg=PANEL, fg=TEXT, activebackground=PANEL_SOFT, activeforeground=CYAN)
        playback.add_command(label="Play / Pause", accelerator="Space", command=self.toggle_pause)
        playback.add_command(label="Previous frame", accelerator=",", command=lambda: self.command(["frame-back-step"]))
        playback.add_command(label="Next frame", accelerator=".", command=lambda: self.command(["frame-step"]))
        playback.add_command(label="Toggle fullscreen", accelerator="F", command=self.toggle_fullscreen)
        playback.add_command(label="A–B loop", accelerator="L", command=self.toggle_ab_loop)
        menu.add_cascade(label="Playback", menu=playback)

        view = tk.Menu(menu, tearoff=False, bg=PANEL, fg=TEXT, activebackground=PANEL_SOFT, activeforeground=CYAN)
        view.add_command(label="Command palette…", accelerator="Ctrl+K", command=self.open_command_palette)
        view.add_command(label="Toggle inspector", accelerator="I", command=self.toggle_inspector)
        view.add_command(label="Reset picture filters", command=self.reset_picture)
        menu.add_cascade(label="View", menu=view)
        # Keep the product surface clean; the searchable Command Deck owns the full action inventory.
        self.root.configure(menu="")

    def _create_layout(self) -> None:
        """Build the CINECORE playback workspace: full-bleed stage, tactile tool shelf and transport."""
        px = self._px
        self.root.grid_columnconfigure(0, weight=1)
        for row in range(4):
            self.root.grid_rowconfigure(row, weight=0)
        self.root.grid_rowconfigure(0, weight=1)

        # Header: a restrained, premium navigation bar with a machined edge.
        self.header_shadow = tk.Frame(self.root, bg=BG, height=px(60), highlightthickness=0, bd=0)
        self.header = tk.Frame(self.root, bg=BG, height=px(60),
                               highlightbackground=BG, highlightthickness=0, bd=0, relief="flat")
        self.header_material = MaterialSurface(self.header, "header")
        self._material_surfaces.append(self.header_material)
        self.header.place_forget()
        self.header_shadow.place_forget()
        self.header.grid_propagate(False)
        self.header.grid_columnconfigure(0, weight=0)
        self.header.grid_columnconfigure(1, weight=1)
        self.header.grid_columnconfigure(2, weight=0)

        topbar = tk.Frame(self.header, bg=PANEL, height=px(58))
        topbar.grid(row=0, column=0, sticky="nsew", padx=px(12), pady=px(2))
        topbar.grid_columnconfigure(1, weight=1)

        brand = tk.Frame(topbar, bg=PANEL)
        brand.grid(row=0, column=0, sticky="w", padx=(px(3), px(18)))
        mark = tk.Canvas(brand, width=px(42), height=px(42), bg=PANEL, highlightthickness=0, bd=0)
        mark.pack(side="left", padx=(0, px(9)))
        mark.create_oval(px(3), px(3), px(39), px(39), outline=MUTED, width=max(2, px(2)))
        mark.create_arc(px(8), px(8), px(34), px(34), start=35, extent=110,
                        style="arc", outline=TEXT, width=max(1, px(1)))
        mark.create_polygon(px(13), px(28), px(21), px(11), px(29), px(28),
                            fill=MUTED, outline="")
        mark.create_line(px(11), px(31), px(31), px(31), fill=LINE, width=max(1, px(1)))
        brand_copy = tk.Frame(brand, bg=PANEL)
        brand_copy.pack(side="left")
        tk.Label(brand_copy, text="CINECORE 2027", fg=TEXT, bg=PANEL,
                 font=("Segoe UI Semibold", 15, "bold")).pack(anchor="w")
        tk.Label(brand_copy, text="NOI  /  SIGNAL CINEMA", fg=MUTED, bg=PANEL,
                 font=("Consolas", 7, "bold")).pack(anchor="w", pady=(0, px(1)))

        nav = tk.Frame(topbar, bg=PANEL)
        nav.grid(row=0, column=1, sticky="")
        # Compact, task-oriented workspaces. Every advanced function remains in
        # the inspector/Command Deck; the main playback screen is not a button wall.
        nav_specs = ["PLAYER", "IMAGE", "LOOK", "LENS", "MOTION", "TOOLS"]
        nav_widths = {
            "PLAYER": 68, "IMAGE": 64, "LOOK": 62, "LENS": 58,
            "MOTION": 70, "TOOLS": 64,
        }
        self._header_nav_buttons = {}
        for key in nav_specs:
            button = MaterialButton(
                nav, key, lambda name=key: self._navigate_header(name),
                width=px(nav_widths[key]), height=px(44),
                active=(key == "PLAYER"), font=("Segoe UI Semibold", 8),
                radius=px(8), background=PANEL, variant="tab",
            )
            button.pack(side="left", padx=px(1))
            self._header_nav_buttons[key] = button
        self._workspace_nav = nav
        self.compact_workspace_button = MaterialButton(
            nav, "WORKSPACES  ▾", self.open_workspace_menu,
            width=px(138), height=px(44), font=("Segoe UI Semibold", 8),
            radius=px(8), background=PANEL, variant="tab",
        )
        self.compact_workspace_button.pack_forget()
        self._header_nav_active = "PLAYER"
        self._mark_header_nav("PLAYER")

        right_head = tk.Frame(topbar, bg=PANEL)
        right_head.grid(row=0, column=2, sticky="e", padx=(px(8), 0))
        self.privacy_badge = tk.Label(
            right_head, text="● LOCAL", bg="#192A29", fg=GREEN,
            padx=px(7), pady=px(6), font=("Consolas", 7, "bold"),
            highlightthickness=1, highlightbackground="#365A50",
        )
        self.privacy_badge.pack(side="left", padx=(0, px(7)))
        self.queue_action = MaterialButton(right_head, "☷", self.toggle_queue_drawer,
                                           width=px(44), height=px(44), font=("Segoe UI Symbol", 13),
                                           radius=px(8), background=PANEL)
        self.queue_action.pack(side="left", padx=px(2))
        self.command_toggle = MaterialButton(right_head, "⌕", self.open_command_palette,
                                             width=px(44), height=px(44), font=("Segoe UI Symbol", 15),
                                             radius=px(8), background=PANEL)
        self.command_toggle.pack(side="left", padx=px(2))
        self.inspector_toggle = MaterialButton(right_head, "◫", self.toggle_inspector,
                                               width=px(44), height=px(44), font=("Segoe UI Symbol", 13),
                                               radius=px(8), background=PANEL)
        self.inspector_toggle.pack(side="left", padx=px(2))
        self.fullscreen_toggle = MaterialButton(right_head, "⛶", self.toggle_fullscreen,
                                                width=px(44), height=px(44), font=("Segoe UI Symbol", 13),
                                                radius=px(8), background=PANEL)
        self.fullscreen_toggle.pack(side="left", padx=(px(2), px(1)))

        # Media metadata strip: source identity, optional frame counter and factual stream badges.
        self.meta_strip = tk.Frame(self.root, bg=PANEL, height=px(36),
                                   highlightbackground=LINE, highlightthickness=1, bd=0)
        self.meta_strip.place_forget()
        self.meta_strip.grid_propagate(False)
        self.meta_strip.grid_columnconfigure(0, weight=1)
        self.meta_strip.grid_columnconfigure(1, weight=0)
        source_left = tk.Frame(self.meta_strip, bg=PANEL)
        source_left.grid(row=0, column=0, sticky="w", padx=px(12), pady=px(4))
        tk.Label(source_left, text="▣", fg=TEXT, bg=PANEL, font=("Segoe UI Symbol", 14)).pack(side="left", padx=(0, px(8)))
        self.file_label = tk.Label(source_left, text="NO MEDIA LOADED  ·  OPEN A FILM TO BEGIN",
                                   fg=TEXT, bg=PANEL, font=("Segoe UI Semibold", 9), anchor="w")
        self.file_label.pack(side="left")
        self.frame_counter_label = tk.Label(
            self.meta_strip, text="FRAME — / —", bg=PANEL_ALT, fg=MUTED,
            font=("Consolas", 8, "bold"), padx=px(9), pady=px(4),
            highlightthickness=1, highlightbackground=LINE,
        )
        self.frame_counter_label.grid(row=0, column=1, sticky="e", padx=(0, px(6)), pady=px(4))
        if not self.frame_counter_enabled:
            self.frame_counter_label.grid_remove()
        self.header_badges = tk.Frame(self.meta_strip, bg=PANEL)
        self.header_badges.grid(row=0, column=2, sticky="e", padx=px(9), pady=px(4))
        self.resolution_badge = self._badge(self.header_badges, "SOURCE  —", TEXT)
        self.resolution_badge.pack(side="left", padx=px(3), pady=px(2))
        self.hdr_badge = self._badge(self.header_badges, "SDR / HDR  —", MUTED)
        self.hdr_badge.pack(side="left", padx=px(3), pady=px(2))
        self.fps_badge = self._badge(self.header_badges, "FPS  —", CYAN)
        self.fps_badge.pack(side="left", padx=px(3), pady=px(2))
        self.hw_badge = self._badge(self.header_badges, "DECODE  —", GREEN)
        self.hw_badge.pack(side="left", padx=px(3), pady=px(2))

        # Main columns remain available for the queue and inspector, but both are hidden by default.
        self.main = tk.Frame(self.root, bg=BG)
        self.main.grid(row=0, column=0, sticky="nsew", padx=0, pady=0)
        self.main.grid_rowconfigure(0, weight=1)
        self.main.grid_columnconfigure(0, weight=0, minsize=0)
        self.main.grid_columnconfigure(1, weight=1, minsize=px(500))
        self.main.grid_columnconfigure(2, weight=0, minsize=0)

        self.tool_rail_shadow = tk.Frame(self.main, bg=SHADOW, highlightthickness=0, bd=0)
        self.tool_rail_shadow.grid(row=0, column=0, sticky="nsew", padx=(px(2), px(7)), pady=(px(3), 0))
        self.tool_rail = tk.Frame(self.main, bg=PANEL, width=px(76),
                                  highlightbackground=LINE, highlightthickness=1, bd=0, relief="flat")
        self.tool_rail_material = MaterialSurface(self.tool_rail, "rail")
        self._material_surfaces.append(self.tool_rail_material)
        self.tool_rail.grid(row=0, column=0, sticky="nsw", padx=(0, px(8)), pady=(0, px(3)))
        self.tool_rail.grid_propagate(False)
        self._build_tool_rail()
        self.tool_rail.grid_remove()
        self.tool_rail_shadow.grid_remove()

        self.sidebar_shadow = tk.Frame(self.main, bg=SHADOW, highlightthickness=0, bd=0)
        self.sidebar_shadow.grid(row=0, column=0, sticky="nsew", padx=(px(2), px(7)), pady=(px(3), 0))
        self.sidebar = tk.Frame(self.main, bg=PANEL, width=px(290),
                                highlightbackground=GLASS_EDGE, highlightthickness=1, bd=0, relief="flat")
        self.sidebar.grid(row=0, column=0, sticky="nsw", padx=(0, px(8)), pady=(0, px(3)))
        self.sidebar.grid_propagate(False)
        self._build_sidebar()
        self.sidebar.grid_remove()
        self.sidebar_shadow.grid_remove()
        self.queue_visible = False

        self.video_column = tk.Frame(self.main, bg=BG)
        self.video_column.grid(row=0, column=1, sticky="nsew")
        self.video_column.grid_columnconfigure(0, weight=1)
        self.video_column.grid_rowconfigure(0, weight=1)

        self.video_stage = tk.Frame(self.video_column, bg=VIDEO_BG, highlightthickness=0)
        self.video_stage.grid(row=0, column=0, sticky="nsew")
        self.video_shadow = tk.Frame(self.video_stage, bg=SHADOW, highlightthickness=0, bd=0)
        self.video_frame = tk.Frame(self.video_stage, bg=VIDEO_BG, highlightbackground=LINE,
                                    highlightthickness=1, bd=0, relief="flat")
        self.video_frame.grid_rowconfigure(0, weight=1)
        self.video_frame.grid_columnconfigure(0, weight=1)
        self.video_placeholder = tk.Frame(self.video_frame, bg=VIDEO_BG)
        self.video_placeholder.grid(row=0, column=0, sticky="nsew")
        self.video_placeholder.grid_rowconfigure(0, weight=1)
        self.video_placeholder.grid_columnconfigure(0, weight=1)
        self.hero_canvas = tk.Canvas(self.video_placeholder, bg=VIDEO_BG, highlightthickness=0, bd=0)
        self.hero_canvas.grid(row=0, column=0, sticky="nsew")
        self._hero_master_image = None
        self._hero_scaled_image = None
        self._hero_pillow_image = None
        hero_path = Path(__file__).resolve().parent / "assets" / "noi-cinema-atmosphere.png"
        if not hero_path.is_file():
            hero_path = Path(__file__).resolve().parent / "assets" / "noi-cinema-placeholder.png"
        try:
            if hero_path.is_file() and Image is not None:
                self._hero_pillow_image = Image.open(hero_path).convert("RGB")
                self._hero_master_image = self._hero_pillow_image
            elif hero_path.is_file():
                self._hero_master_image = tk.PhotoImage(file=str(hero_path))
        except Exception:
            LOG.warning("Could not load cinema placeholder artwork", exc_info=True)
        self.hero_canvas.bind("<Configure>", self._draw_cinema_placeholder)
        self.hero_canvas.bind("<Button-1>", self._placeholder_click)
        self.video_stage.bind("<Configure>", self._resize_video_surface)

        # Inspector is an optional studio drawer, never a permanent tax on the movie frame.
        self.inspector_shadow = tk.Frame(self.main, bg=SHADOW, highlightthickness=0, bd=0)
        self.inspector_shadow.grid(row=0, column=2, sticky="nsew", padx=(px(9), 0), pady=(px(3), 0))
        self.inspector = tk.Frame(self.main, bg=PANEL, width=px(348),
                                  highlightbackground=LINE, highlightthickness=1, bd=0, relief="flat")
        self.inspector_material = MaterialSurface(self.inspector, "inspector")
        self._material_surfaces.append(self.inspector_material)
        self.inspector.grid(row=0, column=2, sticky="nse", padx=(px(7), 0), pady=(0, px(3)))
        self.inspector.grid_propagate(False)
        self._build_inspector()
        self.inspector.grid_remove()
        self.inspector_shadow.grid_remove()
        self.inspector_visible = False

        # Layer_Overlay is independent from Layer_Base: OSD and time navigation
        # never enter the decoder/compositor pipeline and remain available when chrome hides.
        self.timeline_bar = tk.Frame(self.video_column, bg=BG, height=px(44), bd=0, highlightthickness=0)
        self.timeline_bar.place_forget()
        self.timeline_bar.grid_propagate(False)
        self._build_timeline()

        self.osd_layer = tk.Frame(self.video_stage, bg=PANEL_ALT, highlightthickness=1,
                                  highlightbackground=LINE, bd=0)
        self.osd_label = tk.Label(self.osd_layer, text="", bg=PANEL_ALT, fg=TEXT,
                                 padx=px(16), pady=px(9), font=("Segoe UI Semibold", 10, "bold"))
        self.osd_label.pack()
        self.osd_layer.place_forget()
        self.osd_layer.lift()
        self.layer_base = self.video_frame
        self.layer_overlay = self.osd_layer
        self.layer_control = self.root

        # A single compact horizontal control shelf consolidates the best concepts.
        self.studio_dock_shadow = tk.Frame(self.video_column, bg=BG, height=px(64), highlightthickness=0, bd=0)
        self.studio_dock = tk.Frame(self.video_column, bg=BG, height=px(64),
                                    highlightbackground=BG, highlightthickness=0, bd=0)
        self.studio_dock_material = MaterialSurface(self.studio_dock, "dock")
        self._material_surfaces.append(self.studio_dock_material)
        self.studio_dock.grid_propagate(False)
        self._build_cinema_dock()

        self.transport_shadow = tk.Frame(self.video_column, bg=BG, highlightthickness=0)
        self.transport = tk.Frame(self.video_column, bg=BG, height=px(76),
                                  highlightbackground=BG, highlightthickness=0, bd=0, relief="flat")
        self.transport_material = MaterialSurface(self.transport, "transport")
        self._material_surfaces.append(self.transport_material)
        self.transport.grid_propagate(False)
        self._build_transport()

        self.statusbar = tk.Frame(self.root, bg=BG, height=px(22))
        self.statusbar.place_forget()
        self.statusbar.grid_columnconfigure(0, weight=1)
        self.status_text = tk.Label(self.statusbar,
                                    text="NOI  /  CINECORE 2027     •     LOCAL DECODE     •     NO TELEMETRY",
                                    bg=BG, fg=MUTED, font=("Consolas", 7), anchor="w")
        self.status_text.grid(row=0, column=0, sticky="w")
        self.engine_hint = self.status_text
        self.detail_text = tk.Label(self.statusbar, text="STANDBY", bg=BG, fg=CYAN,
                                     font=("Consolas", 7, "bold"), anchor="e")
        self.detail_text.grid(row=0, column=1, sticky="e")
        # The movie remains a full-window 16:9 base. Header, metadata, timeline
        # and transport are independently placed control-layer surfaces.
        for widget in (self.header_shadow, self.header, self.meta_strip, self.statusbar,
                       self.timeline_bar, self.studio_dock_shadow, self.studio_dock,
                       self.transport_shadow, self.transport):
            try:
                widget.place_forget()
            except tk.TclError:
                pass
        self._chrome_visible = False
        self.root.bind("<Button-1>", lambda _event: self.root.focus_set(), add="+")
        # One activity stream resets the auto-hide clock, including pointer motion over controls.
        self.root.bind_all("<Motion>", self._on_user_activity, add="+")
        self.root.bind_all("<ButtonPress>", self._on_user_activity, add="+")
        self.root.bind_all("<KeyPress>", self._on_user_activity, add="+")
        self.video_stage.bind("<Enter>", self._on_user_activity, add="+")
        self.video_stage.bind("<Motion>", self._on_user_activity, add="+")
        self._set_chrome_visible(True)

    def _build_cinema_dock(self) -> None:
        px = self._px
        top_glint = tk.Frame(self.studio_dock, bg="#E4D0A4", height=1)
        top_glint.pack(fill="x", padx=px(9), pady=(px(3), 0))
        inner = tk.Frame(self.studio_dock, bg=PANEL)
        inner.pack(fill="both", expand=True, padx=px(8), pady=(px(2), px(3)))
        inner.grid_rowconfigure(0, weight=1)
        inner.grid_columnconfigure(0, weight=1)
        self.dock_buttons = {}
        groups = [
            [("AI", "✦", "SCALE", self.picture_tab), ("FPS", "◈", "MOTION", self.motion_tab),
             ("LUT", "◇", "CUBE", self.look_tab), ("SHADERS", "⌘", "GLSL", self.look_tab)],
            [("HDR", "H", "HDR10+", self.picture_tab), ("DOLBY", "◧", "VISION", self.picture_tab),
             ("TONE", "∿", "MAP", self.picture_tab)],
            [("DENOISE", "✣", "AI", self.picture_tab), ("DEBLOCK", "▦", "AUTO", self.picture_tab),
             ("SHARPEN", "△", "CAS", self.picture_tab)],
            [("WAVE", "∿", "FORM", self.info_tab), ("RGB", "▥", "PARADE", self.info_tab),
             ("SCOPE", "◎", "VECTOR", self.info_tab)],
            [("A/B", "A/B", "COMPARE", None), ("GPU", "▣", "STATS", self.info_tab)],
        ]
        column = 0
        for group_index, group in enumerate(groups):
            group_frame = tk.Frame(inner, bg=PANEL)
            group_frame.grid(row=0, column=column, sticky="nsew", padx=(px(2), px(2)))
            for item_index, (key, glyph, sub, target) in enumerate(group):
                if key == "A/B":
                    action = self.toggle_ab_loop
                else:
                    action = lambda k=key, t=target: self._dock_action(k, t)
                btn = MaterialButton(
                    group_frame, f"{glyph}\n{sub}", action,
                    width=px(62), height=px(53),
                    accent=(key in {"AI", "HDR", "A/B"}),
                    active=False,
                    font=("Segoe UI Symbol", 9), radius=px(12), background=PANEL,
                    variant="glass",
                )
                btn.pack(side="left", padx=px(1), pady=px(1))
                self.dock_buttons[key] = btn
                self._attach_tooltip(btn, {
                    "AI": "Open AI scaling controls", "FPS": "Motion and frame-rate tools",
                    "LUT": "Look and LUT library", "SHADERS": "Shader stack",
                    "HDR": "HDR and tone-mapping controls", "DOLBY": "HDR output profile controls",
                    "TONE": "Color-management and tone-map controls", "DENOISE": "Noise reduction",
                    "DEBLOCK": "Compression artifact reduction", "SHARPEN": "Edge detail controls",
                    "WAVE": "Waveform and signal monitoring", "RGB": "RGB parade scope",
                    "SCOPE": "Vectorscope monitor", "A/B": "Toggle A/B playback comparison",
                    "GPU": "Backend and performance diagnostics",
                }[key])
            column += 1
            if group_index < len(groups) - 1:
                divider = tk.Frame(inner, bg="#5D6873", width=1)
                divider.grid(row=0, column=column, sticky="ns", padx=px(4), pady=px(8))
                column += 1
        self._dock_column_count = column

    def _dock_action(self, key: str, target: tk.Widget | None) -> None:
        if target is not None:
            self._activate_inspector_tab(target)
        nav_key = {
            "AI": "MOTION", "FPS": "MOTION", "LUT": "LOOK", "SHADERS": "LOOK",
            "HDR": "IMAGE", "DOLBY": "IMAGE", "TONE": "IMAGE", "DENOISE": "IMAGE",
            "DEBLOCK": "IMAGE", "SHARPEN": "IMAGE", "WAVE": "TOOLS",
            "RGB": "TOOLS", "SCOPE": "TOOLS", "GPU": "TOOLS",
        }.get(key)
        if nav_key:
            self._mark_header_nav(nav_key)

    def _navigate_header(self, key: str) -> None:
        targets = {
            "IMAGE": self.picture_tab,
            "LOOK": self.look_tab,
            "LENS": self.optics_tab,
            "MOTION": self.motion_tab,
            "TOOLS": self.more_tab,
        }
        self._mark_header_nav(key)
        if key == "PLAYER":
            if self.inspector_visible:
                self.toggle_inspector()
            return
        target = targets.get(key)
        if target is not None:
            self._activate_inspector_tab(target)

    def open_workspace_menu(self) -> None:
        menu = tk.Menu(self.root, tearoff=False, bg=PANEL, fg=TEXT,
                       activebackground=PANEL_SOFT, activeforeground=CYAN)
        for key in ("PLAYER", "IMAGE", "LOOK", "LENS", "MOTION", "TOOLS"):
            menu.add_command(label=key.title(), command=lambda value=key: self._navigate_header(value))
        try:
            menu.tk_popup(self.compact_workspace_button.winfo_rootx(),
                          self.compact_workspace_button.winfo_rooty() + self.compact_workspace_button.winfo_height())
        finally:
            menu.grab_release()

    def _schedule_responsive_layout(self, event=None) -> None:
        if event is not None and getattr(event, "widget", None) is not self.root:
            return
        if self._closing:
            return
        if self._responsive_job is not None:
            try:
                self.root.after_cancel(self._responsive_job)
            except tk.TclError:
                pass
        self._responsive_job = self.root.after(90, self._apply_responsive_layout)

    def _apply_responsive_layout(self) -> None:
        self._responsive_job = None
        if self._closing or not hasattr(self, "_header_nav_buttons"):
            return
        width_dp = self.root.winfo_width() / max(1.0, self.ui_scale)
        pinned = bool(self.settings.get("inspector_pinned", False))
        mode = responsive_chrome_mode(width_dp, pinned=pinned)
        if mode == self._responsive_mode:
            return
        self._responsive_mode = mode
        if mode == "compact":
            for button in self._header_nav_buttons.values():
                button.pack_forget()
            self.compact_workspace_button.pack(side="left", padx=self._px(2))
        else:
            self.compact_workspace_button.pack_forget()
            for button in self._header_nav_buttons.values():
                button.pack(side="left", padx=self._px(1))
        if hasattr(self, "inspector_visible") and self.inspector_visible:
            self._layout_main_drawers()

    def toggle_inspector_pin(self) -> None:
        pinned = not bool(self.settings.get("inspector_pinned", False))
        self.settings.set("inspector_pinned", pinned)
        self.settings.save()
        self.inspector_pin_button.set_active(pinned)
        # Re-resolve from actual window width; pinning protects the inspector
        # width but does not force it open or prevent manual dismissal.
        self._apply_responsive_layout()
        if self.inspector_visible:
            self._layout_main_drawers()
        self._show_osd("INSPECTOR  ·  " + ("PINNED" if pinned else "AUTO WIDTH"), kind="info")

    def _mark_header_nav(self, key: str) -> None:
        self._header_nav_active = key
        for name, button in getattr(self, "_header_nav_buttons", {}).items():
            active = name == key
            if hasattr(button, "set_active"):
                button.set_active(active)

    def _draw_cinema_placeholder(self, event=None) -> None:
        canvas = getattr(self, "hero_canvas", None)
        if canvas is None:
            return
        w = max(1, canvas.winfo_width())
        h = max(1, canvas.winfo_height())
        canvas.delete("all")
        self._hero_sweep_id = None
        self._hero_glow_id = None
        self._hero_star_ids = []
        self._hero_play_rect = None
        source = getattr(self, "_hero_pillow_image", None)
        if source is not None and ImageOps is not None and ImageTk is not None:
            try:
                fitted = ImageOps.fit(source, (w, h), method=Image.Resampling.LANCZOS, centering=(0.5, 0.53))
                self._hero_scaled_image = ImageTk.PhotoImage(fitted)
                canvas.create_image(w / 2, h / 2, image=self._hero_scaled_image, anchor="center")
            except Exception:
                self._hero_scaled_image = None
        elif getattr(self, "_hero_master_image", None) is not None:
            try:
                source = self._hero_master_image
                factor = max(1, int(math.ceil(source.width() / max(1, w))))
                self._hero_scaled_image = source.subsample(factor, factor) if factor > 1 else source
                canvas.create_image(w / 2, h / 2, image=self._hero_scaled_image, anchor="center")
            except tk.TclError:
                self._hero_scaled_image = None
        if self._hero_scaled_image is None:
            top, bottom = (12, 30, 49), (2, 6, 12)
            for i in range(80):
                t = i / 79
                rgb = tuple(round(top[c] * (1-t) + bottom[c] * t) for c in range(3))
                color = "#%02x%02x%02x" % rgb
                canvas.create_rectangle(0, int(h*i/80), w, int(h*(i+1)/80)+1, fill=color, outline=color)
            canvas.create_polygon(0,h*.77,w*.18,h*.56,w*.34,h*.72,w*.5,h*.22,w*.67,h*.68,w*.84,h*.56,w,h*.75,w,h,0,h,
                                  fill="#13273B", outline="")

        # The empty state is artwork first: no permanent status clutter, no
        # patterned veils and no simulated codec/GPU telemetry.
        canvas.create_line(0, 1, w, 1, fill="#D7BD8A", width=1)
        canvas.create_line(0, h-2, w, h-2, fill="#03070D", width=2)

        cx = w * 0.5
        # A restrained orbital crown and a serif Noi lockup echo the cinema concepts
        # without reproducing third-party studio marks.
        cy = h * 0.36
        rx = min(w * 0.18, h * 0.34)
        ry = min(h * 0.16, w * 0.15)
        canvas.create_arc(cx-rx, cy-ry, cx+rx, cy+ry, start=18, extent=144,
                          style="arc", outline="#E8C98F", width=max(1, self._px(1)))
        for index in range(13):
            angle = math.radians(18 + index * 12)
            sx = cx + math.cos(angle) * rx
            sy = cy - math.sin(angle) * ry
            size = max(6, self._px(7 if index % 2 else 8))
            star = canvas.create_text(sx, sy, text="✦", fill="#F2D7A5",
                                      font=("Segoe UI Symbol", size, "bold"))
            self._hero_star_ids.append(star)
        canvas.create_text(cx + 1, h*.245 + 1, text="NOI", fill="#08111C",
                           font=("Georgia", max(26, int(h*.075)), "bold italic"))
        canvas.create_text(cx, h*.245, text="NOI", fill="#F5EAD5",
                           font=("Georgia", max(26, int(h*.075)), "bold italic"))
        canvas.create_text(cx, h*.345, text="C I N E M A   P L A Y E R", fill="#E3E9EF",
                           font=("Consolas", max(8, self._px(9)), "bold"))

        # Large, optically right-shifted play seal; the visible glyph is 24 px,
        # while the real pointer target stays comfortably above 44 × 44 px.
        radius = max(self._px(34), min(w, h) * .052)
        py = h * .56
        canvas.create_oval(cx-radius-self._px(9), py-radius-self._px(9),
                           cx+radius+self._px(9), py+radius+self._px(9),
                           outline="#E8C98F", width=1)
        self._hero_glow_id = canvas.create_oval(cx-radius, py-radius, cx+radius, py+radius,
                                                outline="#F6D69C", width=max(2, self._px(2)))
        canvas.create_oval(cx-radius+self._px(5), py-radius+self._px(5),
                           cx+radius-self._px(5), py+radius-self._px(5),
                           fill="#0B1725", outline="#F7E4BC", width=1)
        optical_shift = self._px(1.5)
        tri = [cx-radius*.28 + optical_shift, py-radius*.42,
               cx+radius*.48 + optical_shift, py,
               cx-radius*.28 + optical_shift, py+radius*.42]
        canvas.create_polygon(tri, fill="#FFF8EB", outline="#F1D6A2", width=1)
        self._hero_play_rect = (cx-radius-self._px(12), py-radius-self._px(12),
                                cx+radius+self._px(12), py+radius+self._px(12))
        canvas.create_text(cx, py+radius+self._px(22), text="OPEN A FILM   ·   CTRL + O",
                           fill="#F3E5C9", font=("Consolas", max(8, self._px(8)), "bold"))

    def _animate_materials(self) -> None:
        if self._closing or self._playback_state == "error":
            return
        if not self._reduced_motion:
            self._hero_phase = (self._hero_phase + 0.013) % 1.0
            if hasattr(self, "play_button") and self._playback_state in {"idle", "paused"}:
                self.play_button.set_pulse(0.5 + 0.5 * math.sin(self._hero_phase * math.tau * 1.7))
        canvas = getattr(self, "hero_canvas", None)
        if canvas is not None and not self.current_path:
            try:
                width, height = max(1, canvas.winfo_width()), max(1, canvas.winfo_height())
                if self._hero_sweep_id is not None:
                    x = -24 + (width + 48) * self._hero_phase
                    canvas.coords(self._hero_sweep_id, x, height*.12, x, height*.88)
                if self._hero_glow_id is not None:
                    pulse = 1.0 + 3.0 * (0.5 + 0.5 * math.sin(self._hero_phase * math.tau * 1.35))
                    cx, cy = width*.5, height*.56
                    base = max(self._px(34), min(width, height) * .052)
                    canvas.coords(self._hero_glow_id, cx-base-pulse, cy-base-pulse,
                                  cx+base+pulse, cy+base+pulse)
                stars = getattr(self, "_hero_star_ids", [])
                if stars:
                    lit = int(self._hero_phase * len(stars)) % len(stars)
                    for index, star_id in enumerate(stars):
                        canvas.itemconfigure(star_id, fill="#FFF0C9" if index == lit else "#D9BD8F")
            except tk.TclError:
                pass
        self.root.after(120 if self._reduced_motion else 54, self._animate_materials)

    def _placeholder_click(self, event) -> None:
        rect = getattr(self, "_hero_play_rect", None)
        if rect and rect[0] <= event.x <= rect[2] and rect[1] <= event.y <= rect[3]:
            self.open_files()

    def _header_button(self, parent: tk.Widget, text: str, command) -> MaterialButton:
        return MaterialButton(parent, text, command, width=self._px(112), height=self._px(36),
                              font=("Segoe UI Semibold", 8), radius=self._px(8), background=PANEL)

    def _build_tool_rail(self) -> None:
        tk.Frame(self.tool_rail, bg=GLASS_GLINT, height=1).pack(fill="x", padx=self._px(9), pady=(self._px(7), self._px(5)))
        rail_items = [
            ("▣", "OPEN", self.open_files, "Open media files"),
            ("☷", "QUEUE", self.toggle_queue_drawer, "Show playback queue"),
            ("✦", "LOOK", lambda: self._activate_inspector_tab(self.look_tab), "LUT library and shader stack"),
            ("◈", "IMAGE", lambda: self._activate_inspector_tab(self.picture_tab), "Picture controls"),
            ("◇", "LENS", lambda: self._activate_inspector_tab(self.optics_tab), "Optics and lens profiles"),
            ("◌", "MOTION", lambda: self._activate_inspector_tab(self.motion_tab), "Motion and frame review"),
            ("•••", "TOOLS", lambda: self._activate_inspector_tab(self.more_tab), "Tracks, mods and diagnostics"),
        ]
        self._rail_buttons = {}
        for index, (glyph, label, command, tooltip) in enumerate(rail_items):
            if index in (1, 4):
                tk.Frame(self.tool_rail, bg=LINE, height=1).pack(fill="x", padx=self._px(12), pady=self._px(5))
            button = MaterialButton(self.tool_rail, f"{glyph}\n{label}", command,
                                    width=self._px(62), height=self._px(58),
                                    accent=(label == "OPEN"), active=(label == "OPEN"),
                                    font=("Segoe UI Symbol", 8), radius=self._px(8),
                                    background=PANEL, variant="rail")
            button.pack(fill="x", padx=self._px(5), pady=self._px(2))
            self._rail_buttons[label] = button
            if label == "QUEUE":
                self.queue_toggle = button
            self._attach_tooltip(button, tooltip)
        tk.Frame(self.tool_rail, bg=LINE, height=1).pack(fill="x", padx=self._px(10), pady=self._px(6))
        self._rail_footer = tk.Label(self.tool_rail, text="⌘K", bg=PANEL, fg=MUTED, font=("Consolas", 9, "bold"))
        self._rail_footer.pack(side="bottom", pady=self._px(12))

    def _badge(self, parent: tk.Widget, text: str, color: str) -> tk.Label:
        return tk.Label(parent, text=text, fg=color, bg=PANEL, padx=8, pady=4,
                        font=("Consolas", 7, "bold"), highlightthickness=1, highlightbackground=LINE)

    def _section_title(self, parent: tk.Widget, title: str, right: str = "") -> tk.Frame:
        row = tk.Frame(parent, bg=PANEL)
        tk.Label(row, text=title, fg=TEXT, bg=PANEL, font=("Segoe UI Semibold", 10, "bold")).pack(side="left")
        if right:
            tk.Label(row, text=right, fg=MUTED, bg=PANEL, font=("Consolas", 8)).pack(side="right")
        return row

    def _build_sidebar(self) -> None:
        top = tk.Frame(self.sidebar, bg=PANEL)
        top.pack(fill="x", padx=self._px(14), pady=(self._px(16), self._px(10)))
        heading = tk.Frame(top, bg=PANEL)
        heading.pack(fill="x")
        tk.Label(heading, text="YOUR QUEUE", bg=PANEL, fg=TEXT, font=("Segoe UI Semibold", 13, "bold")).pack(side="left")
        tk.Button(heading, text="×", command=self.toggle_queue_drawer, bg=PANEL, fg=MUTED, activebackground=PANEL_SOFT, activeforeground=TEXT, relief="flat", bd=0, font=("Segoe UI", 16), cursor="hand2").pack(side="right")
        actions = tk.Frame(self.sidebar, bg=PANEL)
        actions.pack(fill="x", padx=self._px(12), pady=(0, self._px(12)))
        ttk.Button(actions, text="＋  Add media", style="Accent.TButton", command=self.open_files).pack(fill="x", pady=self._px(3))
        small = tk.Frame(actions, bg=PANEL)
        small.pack(fill="x", pady=(self._px(4), 0))
        ttk.Button(small, text="Open URL", style="Ghost.TButton", command=self.open_url).pack(side="left", fill="x", expand=True, padx=(0, self._px(3)))
        ttk.Button(small, text="Clear", style="Ghost.TButton", command=self.clear_queue).pack(side="left", fill="x", expand=True, padx=(self._px(3), 0))
        tk.Label(self.sidebar, text="UP NEXT", bg=PANEL, fg=MUTED, font=("Consolas", 8, "bold")).pack(anchor="w", padx=self._px(14), pady=(self._px(7), self._px(6)))
        list_wrap = tk.Frame(self.sidebar, bg=PANEL)
        list_wrap.pack(fill="both", expand=True, padx=self._px(9), pady=(0, self._px(8)))
        self.queue_list = tk.Listbox(list_wrap, bg=PANEL, fg=TEXT, selectbackground="#3E370D", selectforeground="#F8F6E9", activestyle="none", relief="flat", highlightthickness=0, borderwidth=0, font=("Segoe UI", 9), exportselection=False)
        self.queue_list.pack(side="left", fill="both", expand=True)
        scroll = ttk.Scrollbar(list_wrap, orient="vertical", command=self.queue_list.yview)
        scroll.pack(side="right", fill="y")
        self.queue_list.configure(yscrollcommand=scroll.set)
        self.queue_list.bind("<Double-Button-1>", self._play_selected)
        self.queue_list.bind("<Delete>", self.remove_selected)
        bottom = tk.Frame(self.sidebar, bg=PANEL)
        bottom.pack(fill="x", padx=self._px(14), pady=(self._px(5), self._px(14)))
        tk.Label(bottom, text="LOCAL FIRST", fg=GREEN, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        tk.Label(bottom, text="No account · No ads · No analytics", fg=MUTED, bg=PANEL, font=("Segoe UI", 8)).pack(anchor="w", pady=(self._px(3), 0))

    def _build_inspector(self) -> None:
        tk.Frame(self.inspector, bg=GLASS_GLINT, height=1).pack(fill="x", padx=self._px(8), pady=(self._px(5), 0))
        heading = tk.Frame(self.inspector, bg=PANEL)
        heading.pack(fill="x", padx=self._px(15), pady=(self._px(13), self._px(2)))
        title_copy = tk.Frame(heading, bg=PANEL)
        title_copy.pack(side="left", fill="x", expand=True)
        self.inspector_title = tk.Label(title_copy, text="IMAGE CONTROL", bg=PANEL, fg=TEXT,
                                        font=("Segoe UI Semibold", 12, "bold"))
        self.inspector_title.pack(anchor="w")
        self.inspector_subtitle = tk.Label(title_copy, text="SHAPE THE FRAME  /  MASTER THE LOOK", bg=PANEL, fg=MUTED,
                                           font=("Consolas", 7, "bold"))
        self.inspector_subtitle.pack(anchor="w", pady=(self._px(2), 0))
        self.inspector_status = tk.Label(heading, text="READY", bg=PANEL, fg=GREEN, font=("Consolas", 8, "bold"))
        self.inspector_status.pack(side="right", anchor="n")
        self.inspector_pin_button = MaterialButton(
            heading, "PIN", self.toggle_inspector_pin, width=self._px(44), height=self._px(30),
            font=("Segoe UI Semibold", 7), radius=self._px(7), background=PANEL,
            active=bool(self.settings.get("inspector_pinned", False)), variant="tab",
        )
        self.inspector_pin_button.pack(side="right", padx=(0, self._px(8)))

        # The six workspaces are already present in the global header. Repeating
        # the same tabs inside the inspector wasted vertical space and made the
        # compact shell feel like two nested navigation systems. Use a stacked
        # page host instead; only genuinely contextual Tools subpages keep tabs.
        self.inspector_content = tk.Frame(self.inspector, bg=PANEL)
        self.inspector_content.pack(fill="both", expand=True, padx=self._px(8), pady=(0, self._px(8)))
        self.inspector_content.grid_rowconfigure(0, weight=1)
        self.inspector_content.grid_columnconfigure(0, weight=1)
        self.picture_tab = tk.Frame(self.inspector_content, bg=PANEL)
        self.look_tab = tk.Frame(self.inspector_content, bg=PANEL)
        self.optics_tab = tk.Frame(self.inspector_content, bg=PANEL)
        self.motion_tab = tk.Frame(self.inspector_content, bg=PANEL)
        self.more_tab = tk.Frame(self.inspector_content, bg=PANEL)
        self.inspector_pages = [self.picture_tab, self.look_tab, self.optics_tab, self.motion_tab, self.more_tab]
        for page in self.inspector_pages:
            page.grid(row=0, column=0, sticky="nsew")

        self.more_tabs = ttk.Notebook(self.more_tab)
        self.more_tabs.pack(fill="both", expand=True, padx=self._px(3), pady=self._px(3))
        self.mods_tab = tk.Frame(self.more_tabs, bg=PANEL)
        self.study_tab = tk.Frame(self.more_tabs, bg=PANEL)
        self.audio_tab = tk.Frame(self.more_tabs, bg=PANEL)
        self.ecosystem_tab = tk.Frame(self.more_tabs, bg=PANEL)
        self.info_tab = tk.Frame(self.more_tabs, bg=PANEL)
        self.more_tabs.add(self.mods_tab, text="MODS")
        self.more_tabs.add(self.study_tab, text="REVIEW")
        self.more_tabs.add(self.audio_tab, text="TRACKS")
        self.more_tabs.add(self.ecosystem_tab, text="SYSTEM")
        self.more_tabs.add(self.info_tab, text="INFO")

        self._build_picture_tab()
        self._build_look_tab()
        self._build_optics_tab()
        self._build_motion_tab()
        self._build_mods_tab()
        self._build_study_tab()
        self._build_audio_tab()
        self._build_ecosystem_tab()
        self._build_info_tab()
        self.picture_tab.tkraise()

    def _show_inspector_page(self, page: tk.Widget) -> None:
        if page in getattr(self, "inspector_pages", ()):
            page.tkraise()

    def _activate_inspector_tab(self, widget: tk.Widget) -> None:
        if not self.inspector_visible:
            self.toggle_inspector()
        try:
            if widget in (self.mods_tab, self.study_tab, self.audio_tab, self.ecosystem_tab, self.info_tab):
                self._show_inspector_page(self.more_tab)
                self.more_tabs.select(widget)
            else:
                self._show_inspector_page(widget)
        except tk.TclError:
            LOG.debug("Could not select inspector page", exc_info=True)
        rail_target = {
            self.look_tab: "LOOK",
            self.picture_tab: "IMAGE",
            self.optics_tab: "LENS",
            self.motion_tab: "MOTION",
            self.more_tab: "TOOLS",
            self.mods_tab: "TOOLS",
            self.study_tab: "TOOLS",
            self.audio_tab: "TOOLS",
            self.ecosystem_tab: "TOOLS",
            self.info_tab: "TOOLS",
        }.get(widget, "IMAGE")
        self._last_inspector_page_key = {
            self.picture_tab: "IMAGE",
            self.look_tab: "LOOK",
            self.optics_tab: "LENS",
            self.motion_tab: "MOTION",
            self.more_tab: "TOOLS",
            self.mods_tab: "MODS",
            self.study_tab: "REVIEW",
            self.audio_tab: "TRACKS",
            self.ecosystem_tab: "SYSTEM",
            self.info_tab: "INFO",
        }.get(widget, rail_target)
        for name, button in getattr(self, "_rail_buttons", {}).items():
            button.set_active(name == rail_target or name == "OPEN")
        inspector_copy = {
            self.picture_tab: ("IMAGE CONTROL", "ADJUST THE FRAME  /  SOURCE-SAFE FILTERS"),
            self.look_tab: ("LOOK LIBRARY", "LUTS  /  SHADERS  /  POWER ARRANGEMENTS"),
            self.optics_tab: ("OPTICS & FOCUS", "LENS CHARACTER  /  MANUAL FOCUS ASSIST"),
            self.motion_tab: ("MOTION LAB", "CADENCE  /  UPSCALE  /  DEINTERLACING"),
            self.more_tab: ("TOOLS & STREAMS", "ADVANCED PLAYBACK UTILITIES  /  LOCAL ONLY"),
            self.audio_tab: ("AUDIO & SUBTITLES", "STREAM SELECTION  /  A/V SYNCHRONIZATION"),
            self.mods_tab: ("MOD MANAGER", "SAFE DATA-ONLY FILTER PACKAGES"),
            self.study_tab: ("FRAME REVIEW", "LOCAL MARKERS  /  SNAPSHOTS"),
            self.ecosystem_tab: ("SYSTEM STATUS", "LOCAL INTEGRATIONS  /  DIAGNOSTICS"),
            self.info_tab: ("STREAM INFORMATION", "CONTAINER  /  CODEC  /  FRAME METADATA"),
        }.get(widget)
        if inspector_copy and hasattr(self, "inspector_title"):
            self.inspector_title.configure(text=inspector_copy[0])
            self.inspector_subtitle.configure(text=inspector_copy[1])
        header_target = {
            self.look_tab: "LOOK",
            self.picture_tab: "IMAGE",
            self.optics_tab: "LENS",
            self.motion_tab: "MOTION",
            self.audio_tab: "TOOLS",
            self.more_tab: "TOOLS",
            self.mods_tab: "TOOLS",
            self.study_tab: "TOOLS",
            self.ecosystem_tab: "TOOLS",
            self.info_tab: "TOOLS",
        }.get(widget)
        if header_target:
            self._mark_header_nav(header_target)

    def toggle_queue_drawer(self) -> None:
        opening = not self.queue_visible
        if opening and self.inspector_visible:
            self.inspector_visible = False
            self.inspector.place_forget()
            self.inspector_shadow.place_forget()
            self.inspector_toggle.set_active(False)
        self.queue_visible = opening
        self._layout_main_drawers()
        self.queue_action.set_active(self.queue_visible)
        self._on_user_activity()

    def _layout_main_drawers(self) -> None:
        """Fluidly reflow the video column for cinema, queue, and inspector states."""
        if not hasattr(self, "video_column"):
            return
        manager = self.video_column.winfo_manager()
        if manager != "grid":
            self.video_column.place_forget()
            self.video_column.grid(row=0, column=1, sticky="nsew")
        # Queue and inspector are floating drawers. The video surface keeps
        # the same geometry underneath them, so opening tools never crops a film.

        if self.queue_visible:
            queue_width = self._px(250 if self._responsive_mode == "compact" else 286)
            self.sidebar_shadow.place(relx=0.0, rely=0.17, relheight=0.62,
                                       width=queue_width + self._px(8), x=self._px(5), y=self._px(5))
            self.sidebar.place(relx=0.0, rely=0.17, relheight=0.62, width=queue_width)
            self.sidebar_shadow.lower(self.sidebar)
            self.sidebar.lift()
        else:
            self.sidebar.place_forget()
            self.sidebar_shadow.place_forget()

        if self.inspector_visible:
            inspector_width = self._px(
                318 if self._responsive_mode == "expanded" or bool(self.settings.get("inspector_pinned", False)) else 270
            )
            self.inspector_shadow.place(relx=1.0, rely=0.13, anchor="ne", relheight=0.64,
                                        width=inspector_width + self._px(10), x=self._px(5), y=self._px(5))
            self.inspector.place(relx=1.0, rely=0.13, anchor="ne", relheight=0.64,
                                 width=inspector_width)
            self.inspector_shadow.lower(self.inspector)
            self.inspector.lift()
        else:
            self.inspector.place_forget()
            self.inspector_shadow.place_forget()

        self._sync_contextual_dock()
        self.root.update_idletasks()
        self._resize_video_surface()

    def _scrollable_content(self, parent: tk.Widget) -> tk.Frame:
        shell = tk.Frame(parent, bg=PANEL)
        shell.pack(fill="both", expand=True)
        canvas = tk.Canvas(shell, bg=PANEL, highlightthickness=0, borderwidth=0)
        scroll = ttk.Scrollbar(shell, orient="vertical", command=canvas.yview)
        inner = tk.Frame(canvas, bg=PANEL)
        window = canvas.create_window((0, 0), window=inner, anchor="nw")
        inner.bind("<Configure>", lambda _e: canvas.configure(scrollregion=canvas.bbox("all")))
        canvas.bind("<Configure>", lambda event: canvas.itemconfigure(window, width=event.width))
        canvas.configure(yscrollcommand=scroll.set)
        canvas.pack(side="left", fill="both", expand=True)
        scroll.pack(side="right", fill="y")
        canvas.bind_all("<MouseWheel>", lambda event: canvas.yview_scroll(int(-event.delta / 120), "units"), add="+")
        return inner

    def _build_look_tab(self) -> None:
        pad = self._scrollable_content(self.look_tab)
        pad.configure(padx=self._px(14), pady=self._px(14))
        tk.Label(pad, text="NOI LOOK LIBRARY", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        tk.Label(pad, text="150 LUT looks  ·  15 categories", fg=TEXT, bg=PANEL,
                 font=("Segoe UI Semibold", 10, "bold"), wraplength=self._px(270),
                 justify="left").pack(anchor="w", pady=(4, 12))
        tk.Label(pad, text="CATEGORY", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        self.lut_category_var = tk.StringVar(value=str(self.settings.get("lut_category", "Majestic")))
        self.lut_category_box = ttk.Combobox(pad, textvariable=self.lut_category_var, values=list_categories(), state="readonly")
        self.lut_category_box.pack(fill="x", pady=(4, 10))
        self.lut_category_box.bind("<<ComboboxSelected>>", self._on_lut_category_changed)
        tk.Label(pad, text="ACTIVE LOOK", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        self.lut_var = tk.StringVar(value=str(self.settings.get("lut_name", "Crown")))
        self.lut_box = ttk.Combobox(pad, textvariable=self.lut_var, state="readonly")
        self.lut_box.pack(fill="x", pady=(4, 6))
        self.lut_box.bind("<<ComboboxSelected>>", lambda _e: self._update_lut_description())
        self.lut_description = tk.Label(pad, text="Select a look to preview its description.", fg=MUTED, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8))
        self.lut_description.pack(anchor="w", pady=(2, 9))
        button_row = tk.Frame(pad, bg=PANEL)
        button_row.pack(fill="x", pady=(0, 16))
        ttk.Button(button_row, text="Apply LUT", style="Accent.TButton", command=self._apply_lut).pack(side="left", fill="x", expand=True, padx=(0, 4))
        ttk.Button(button_row, text="Clear", style="Ghost.TButton", command=self._clear_lut).pack(side="left", fill="x", expand=True, padx=(4, 0))

        tk.Label(pad, text="POWER ARRANGEMENT PRO", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w", pady=(2, 5))
        tk.Label(pad, text="Store three complete picture-pipeline states — A / B / C — and recall them instantly.", fg=TEXT, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8)).pack(anchor="w", pady=(0, 7))
        self._build_arrangement_controls(pad)

        tk.Label(pad, text="GLSL SHADER LIBRARY", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w", pady=(15, 0))
        tk.Label(pad, text="Select assets for the upcoming Noi GPU compositor", fg=TEXT, bg=PANEL, font=("Segoe UI", 9)).pack(anchor="w", pady=(4, 8))
        self.shader_vars: dict[str, tk.BooleanVar] = {}
        saved_stack = set(self.settings.get("shader_stack", []))
        for label, path in available_shaders():
            filename = path.name
            variable = tk.BooleanVar(value=filename in saved_stack)
            self.shader_vars[filename] = variable
            ttk.Checkbutton(pad, text=label, variable=variable, command=self._apply_shader_stack).pack(anchor="w", pady=2)
        ttk.Button(pad, text="Clear shader stack", style="Ghost.TButton", command=self._clear_shader_stack).pack(fill="x", pady=(10, 4))
        self.shader_status = tk.Label(pad, text="GLSL assets are not executed by the FFplay renderer. FFmpeg equivalents are used where available.", fg=MUTED, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8))
        self.shader_status.pack(anchor="w", pady=(8, 0))
        self._on_lut_category_changed()

    def _build_arrangement_controls(self, parent: tk.Widget) -> None:
        row = tk.Frame(parent, bg=PANEL)
        row.pack(fill="x", pady=(0, 6))
        for slot in ("A", "B", "C"):
            cell = tk.Frame(row, bg=PANEL)
            cell.pack(side="left", fill="x", expand=True, padx=(0, 4) if slot != "C" else 0)
            ttk.Button(cell, text=f"SAVE {slot}", style="Ghost.TButton", command=lambda s=slot: self._save_arrangement(s)).pack(fill="x", pady=(0, 3))
            ttk.Button(cell, text=f"LOAD {slot}", style="Accent.TButton", command=lambda s=slot: self._load_arrangement(s)).pack(fill="x")

    def _capture_arrangement(self) -> dict[str, Any]:
        return {
            "picture": {key: float(variable.get()) for key, variable in self.picture_vars.items()},
            "deband": bool(self.deband_var.get()),
            "lut_category": self.lut_category_var.get(),
            "lut_name": self.lut_var.get(),
            "lut_enabled": bool(self.settings.get("lut_enabled", False)),
            "lens_profile": self.lens_var.get(),
            "upscale_profile": self.upscale_var.get(),
            "deinterlace_profile": self.deinterlace_var.get(),
            "color_mode": self.color_mode_var.get(),
            "focus_assist": self.focus_var.get(),
            "active_mod_id": str(self.settings.get("active_mod_id", "")),
            "shader_stack": [name for name, variable in self.shader_vars.items() if variable.get()],
        }

    def _save_arrangement(self, slot: str) -> None:
        profiles = self.settings.get("arrangement_profiles", {})
        profiles = dict(profiles) if isinstance(profiles, dict) else {}
        profiles[slot] = self._capture_arrangement()
        self.settings.set("arrangement_profiles", profiles)
        self.settings.save()
        self.detail_text.configure(text=f"POWER ARRANGEMENT · SLOT {slot} SAVED", fg=GREEN)

    def _load_arrangement(self, slot: str) -> None:
        profiles = self.settings.get("arrangement_profiles", {})
        profile = profiles.get(slot) if isinstance(profiles, dict) else None
        if not isinstance(profile, dict):
            messagebox.showinfo("Power Arrangement Pro", f"Slot {slot} is empty. Save a picture setup first.", parent=self.root)
            return
        picture = profile.get("picture", {})
        for key, variable in self.picture_vars.items():
            if key in picture:
                try:
                    value = float(picture[key])
                except (TypeError, ValueError):
                    continue
                variable.set(value)
                self.settings.set(key, value)
                self._format_picture_value(key, value)
        self.deband_var.set(bool(profile.get("deband", False)))
        self.settings.set("deband", bool(profile.get("deband", False)))
        self.lut_category_var.set(str(profile.get("lut_category", self.lut_category_var.get())))
        self._on_lut_category_changed()
        selected_lut = str(profile.get("lut_name", self.lut_var.get()))
        if selected_lut in list_luts(self.lut_category_var.get()):
            self.lut_var.set(selected_lut)
        self.settings.set("lut_category", self.lut_category_var.get())
        self.settings.set("lut_name", self.lut_var.get())
        self.settings.set("lut_enabled", bool(profile.get("lut_enabled", False)))
        self.lens_var.set(str(profile.get("lens_profile", "Off / Original")))
        self.upscale_var.set(str(profile.get("upscale_profile", "Kalipso-Ult Auto")))
        self.deinterlace_var.set(str(profile.get("deinterlace_profile", "Off / Auto")))
        self.color_mode_var.set(str(profile.get("color_mode", "Native / Automatic")))
        self.focus_var.set(str(profile.get("focus_assist", "Off")))
        valid_mod_ids = {item.mod_id for item in self.mods_cache}
        selected_mod_id = str(profile.get("active_mod_id", ""))
        if selected_mod_id not in valid_mod_ids:
            selected_mod_id = ""
        self.settings.set("active_mod_id", selected_mod_id)
        self.settings.set("focus_assist", self.focus_var.get())
        self.settings.set("lens_profile", self.lens_var.get())
        self.settings.set("upscale_profile", self.upscale_var.get())
        self.settings.set("deinterlace_profile", self.deinterlace_var.get())
        self.settings.set("color_mode", self.color_mode_var.get())
        shader_names = set(profile.get("shader_stack", []))
        for name, variable in self.shader_vars.items():
            variable.set(name in shader_names)
        self.settings.set("shader_stack", sorted(shader_names.intersection(self.shader_vars)))
        self._update_lut_description()
        self._update_lens_description()
        self._update_motion_descriptions()
        focus_descriptions = {
            "Off": "Focus overlay disabled.",
            "Smart": "Metadata-aware strength selection; no AI autofocus or detail reconstruction.",
            "Low": "Live FFmpeg edge-colour peaking with a high threshold; best for clean detail.",
            "Standard": "Live FFmpeg edge-colour peaking for manual focus inspection.",
            "Strong": "Live FFmpeg edge-colour peaking with a lower threshold for critical focus checks.",
        }
        self.focus_description.configure(text=focus_descriptions.get(self.focus_var.get(), "Focus assist"))
        if hasattr(self, "mods_list"):
            self.mods_list.selection_clear(0, "end")
            selected_index = next((i for i, item in enumerate(self.mods_cache) if item.mod_id == selected_mod_id), None)
            if selected_index is not None:
                self.mods_list.selection_set(selected_index)
                self.mods_list.see(selected_index)
        self._apply_video_pipeline()
        self.settings.save()
        self.detail_text.configure(text=f"POWER ARRANGEMENT · SLOT {slot} LOADED", fg=CYAN)

    def _build_optics_tab(self) -> None:
        pad = self._scrollable_content(self.optics_tab)
        pad.configure(padx=self._px(14), pady=self._px(14))
        tk.Label(pad, text="OPTICAL CHARACTER", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        tk.Label(pad, text="Lens signature emulation", fg=TEXT, bg=PANEL, font=("Segoe UI Semibold", 11, "bold")).pack(anchor="w", pady=(4, 12))
        self.lens_var = tk.StringVar(value=str(self.settings.get("lens_profile", "Off / Original")))
        self.lens_box = ttk.Combobox(pad, textvariable=self.lens_var, values=list(LENS_PROFILES), state="readonly")
        self.lens_box.pack(fill="x", pady=(0, 8))
        self.lens_box.bind("<<ComboboxSelected>>", lambda _e: self._update_lens_description())
        self.lens_description = tk.Label(pad, text="", fg=MUTED, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8))
        self.lens_description.pack(anchor="w", pady=(4, 12))
        ttk.Button(pad, text="Apply optical profile", style="Accent.TButton", command=self._apply_lens).pack(fill="x", pady=4)
        ttk.Button(pad, text="Return to original optics", style="Ghost.TButton", command=self._clear_lens).pack(fill="x", pady=4)
        tk.Label(pad, text="These are tasteful filter-based approximations (softness, chroma shift, vignette and distortion), not recovered lens metadata or a physically exact optical simulation.", fg=MUTED, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8)).pack(anchor="w", pady=(14, 0))
        self._update_lens_description()

    def _build_picture_tab(self) -> None:
        tab = self.picture_tab
        pad = tk.Frame(tab, bg=PANEL)
        pad.pack(fill="both", expand=True, padx=12, pady=12)
        tk.Label(pad, text="QUICK PRESET", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        self.preset_var = tk.StringVar(value="Source")
        self.preset_box = ttk.Combobox(pad, textvariable=self.preset_var, values=["Source", "Cinema", "Anime", "Sport", "Night"], state="readonly")
        self.preset_box.pack(fill="x", pady=(5, 14))
        self.preset_box.bind("<<ComboboxSelected>>", self._apply_preset)
        self.picture_vars: dict[str, tk.DoubleVar] = {}
        self.picture_scales: dict[str, ttk.Scale] = {}
        self.picture_value_labels: dict[str, tk.Label] = {}
        controls = [
            ("contrast", "Contrast", 0.5, 1.8),
            ("brightness", "Brightness", -0.2, 0.2),
            ("saturation", "Saturation", 0.0, 2.0),
            ("sharpen", "Adaptive sharpen", 0.0, 1.5),
            ("denoise", "Denoise", 0.0, 1.0),
        ]
        for key, title, low, high in controls:
            self._add_slider(pad, key, title, low, high)
        self.deband_var = tk.BooleanVar(value=bool(self.settings.get("deband", False)))
        ttk.Checkbutton(pad, text="Banding reduction", variable=self.deband_var, command=self._schedule_filter_update).pack(anchor="w", pady=(8, 3))
        tk.Label(pad, text="FOCUS ASSIST", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w", pady=(14, 0))
        self.focus_var = tk.StringVar(value=str(self.settings.get("focus_assist", "Off")))
        focus_box = ttk.Combobox(pad, textvariable=self.focus_var, values=["Off", "Smart", "Low", "Standard", "Strong"], state="readonly")
        focus_box.pack(fill="x", pady=(5, 4))
        focus_box.bind("<<ComboboxSelected>>", lambda _e: self._apply_focus_assist())
        self.focus_description = tk.Label(pad, text="FFmpeg edge-colour peaking for manual focus inspection; it does not refocus or reconstruct missing detail.", fg=MUTED, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8))
        self.focus_description.pack(anchor="w", pady=(2, 4))
        tk.Label(pad, text="FFmpeg filters · restrained defaults", fg=MUTED, bg=PANEL, font=("Segoe UI", 8)).pack(anchor="w", pady=(12, 0))
        ttk.Button(pad, text="Reset image", style="Ghost.TButton", command=self.reset_picture).pack(fill="x", pady=(10, 0))

    def _add_slider(self, parent: tk.Widget, key: str, title: str, low: float, high: float) -> None:
        row = tk.Frame(parent, bg=PANEL)
        row.pack(fill="x", pady=6)
        top = tk.Frame(row, bg=PANEL)
        top.pack(fill="x")
        tk.Label(top, text=title, fg=TEXT, bg=PANEL, font=("Segoe UI", 9)).pack(side="left")
        value_label = tk.Label(top, text="", fg=CYAN, bg=PANEL, font=("Consolas", 8))
        value_label.pack(side="right")
        variable = tk.DoubleVar(value=float(self.settings.get(key, 0.0)))
        scale = ttk.Scale(row, from_=low, to=high, variable=variable, command=lambda value, k=key: self._on_picture_value(k, value))
        scale.pack(fill="x", pady=(3, 0))
        self.picture_vars[key] = variable
        self.picture_scales[key] = scale
        self.picture_value_labels[key] = value_label
        self._format_picture_value(key, variable.get())

    def _build_motion_tab(self) -> None:
        pad = self._scrollable_content(self.motion_tab)
        pad.configure(padx=self._px(14), pady=self._px(14))
        tk.Label(pad, text="FRAME PACING", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        self.interpolation_var = tk.BooleanVar(value=bool(self.settings.get("interpolation", False)))
        ttk.Checkbutton(pad, text="Display-resample synchronization", variable=self.interpolation_var, command=self._toggle_interpolation).pack(anchor="w", pady=(9, 6))
        tk.Label(pad, text="Uses the FFmpeg minterpolate filter with optical-flow analysis. It is not an AI RIFE/SVP model.", fg=MUTED, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8)).pack(anchor="w", pady=(0, 14))

        tk.Label(pad, text="HARDWARE DECODER", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        self.hwdec_var = tk.StringVar(value=str(self.settings.get("hwdec", "software")))
        hw = ttk.Combobox(pad, textvariable=self.hwdec_var, values=["software", "auto", "d3d11va", "videotoolbox", "vaapi", "vulkan"], state="readonly")
        hw.pack(fill="x", pady=(5, 7))
        hw.bind("<<ComboboxSelected>>", lambda _e: self._set_hwdec())
        tk.Label(pad, text="Hardware decode is opt-in per device. Software decode is the safe default; CUDA, D3D11VA, VideoToolbox and VA-API depend on the FFmpeg build and GPU driver.", fg=MUTED, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8)).pack(anchor="w", pady=(0, 14))

        tk.Label(pad, text="KALIPSO-ULT SMART SCALE", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        self.upscale_var = tk.StringVar(value=str(self.settings.get("upscale_profile", "Kalipso-Ult Auto")))
        self.upscale_box = ttk.Combobox(pad, textvariable=self.upscale_var, values=list(UPSCALE_PROFILES), state="readonly")
        self.upscale_box.pack(fill="x", pady=(5, 5))
        self.upscale_box.bind("<<ComboboxSelected>>", lambda _e: self._apply_upscale())
        self.upscale_description = tk.Label(pad, text="", fg=MUTED, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8))
        self.upscale_description.pack(anchor="w", pady=(2, 12))

        tk.Label(pad, text="DEINTERLACING", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        self.deinterlace_var = tk.StringVar(value=str(self.settings.get("deinterlace_profile", "Off / Auto")))
        self.deinterlace_box = ttk.Combobox(pad, textvariable=self.deinterlace_var, values=list(DEINTERLACE_PROFILES), state="readonly")
        self.deinterlace_box.pack(fill="x", pady=(5, 5))
        self.deinterlace_box.bind("<<ComboboxSelected>>", lambda _e: self._apply_deinterlace())
        self.deinterlace_description = tk.Label(pad, text="", fg=MUTED, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8))
        self.deinterlace_description.pack(anchor="w", pady=(2, 12))

        tk.Label(pad, text="COLOR PIPELINE", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        self.color_mode_var = tk.StringVar(value=str(self.settings.get("color_mode", "Native / Automatic")))
        self.color_mode_box = ttk.Combobox(pad, textvariable=self.color_mode_var, values=list(COLOR_MODES), state="readonly")
        self.color_mode_box.pack(fill="x", pady=(5, 5))
        self.color_mode_box.bind("<<ComboboxSelected>>", lambda _e: self._apply_color_mode())
        self.color_mode_description = tk.Label(pad, text="", fg=MUTED, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8))
        self.color_mode_description.pack(anchor="w", pady=(2, 12))

        tk.Label(pad, text="AI VIDEO SCALE", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        self.ai_scale_status = tk.Label(pad, text="Checking local model runtime…", fg=CYAN, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8))
        self.ai_scale_status.pack(anchor="w", pady=(5, 5))
        ttk.Button(pad, text="Re-scan AI backend", style="Ghost.TButton", command=self._refresh_ai_scale_status).pack(fill="x", pady=(0, 10))
        tk.Label(pad, text="Noi uses the selected FFmpeg reconstruction scaler as a safe fallback. Real-time neural inference requires a local backend implementing noi.ai-scale.v1; no model is bundled or falsely advertised as active.", fg=MUTED, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8)).pack(anchor="w", pady=(0, 12))
        ttk.Button(pad, text="Reset motion settings", style="Ghost.TButton", command=self._reset_motion).pack(fill="x", pady=(4, 0))
        self._update_motion_descriptions()
        self._refresh_ai_scale_status()

    def _build_audio_tab(self) -> None:
        pad = tk.Frame(self.audio_tab, bg=PANEL)
        pad.pack(fill="both", expand=True, padx=12, pady=12)
        tk.Label(pad, text="AUDIO TRACK", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        self.audio_track_var = tk.StringVar(value="Auto")
        self.audio_track_box = ttk.Combobox(pad, textvariable=self.audio_track_var, values=["Auto"], state="readonly")
        self.audio_track_box.pack(fill="x", pady=(5, 12))
        self.audio_track_box.bind("<<ComboboxSelected>>", self._select_audio_track)
        tk.Label(pad, text="SUBTITLE TRACK", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        self.subtitle_track_var = tk.StringVar(value="Off")
        self.subtitle_track_box = ttk.Combobox(pad, textvariable=self.subtitle_track_var, values=["Off"], state="readonly")
        self.subtitle_track_box.pack(fill="x", pady=(5, 12))
        self.subtitle_track_box.bind("<<ComboboxSelected>>", self._select_subtitle_track)
        ttk.Button(pad, text="＋  Load subtitle file", style="Ghost.TButton", command=self.add_subtitle).pack(fill="x", pady=3)
        tk.Label(
            pad,
            text="Playback-only controls: FFplay owns the selected audio stream, volume and A/V clock. Audio production and mastering live in VentuSample, outside Noi.",
            fg=MUTED, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8),
        ).pack(anchor="w", pady=(4, 6))
        tk.Label(pad, text="SYNC", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w", pady=(14, 0))
        self.audio_delay_var = tk.DoubleVar(value=0.0)
        self.audio_delay_label = tk.Label(pad, text="0.00 s", fg=CYAN, bg=PANEL, font=("Consolas", 8))
        self.audio_delay_label.pack(anchor="e")
        delay = ttk.Scale(pad, from_=-5.0, to=5.0, variable=self.audio_delay_var, command=self._audio_delay_changed)
        delay.pack(fill="x")
        ttk.Button(pad, text="Reset audio sync", style="Ghost.TButton", command=lambda: self._set_audio_delay(0.0)).pack(fill="x", pady=(8, 0))

    def _build_mods_tab(self) -> None:
        pad = self._scrollable_content(self.mods_tab)
        pad.configure(padx=self._px(14), pady=self._px(14))
        tk.Label(pad, text="NOI MOD DECK", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        tk.Label(pad, text="33 safe data-only add-ons", fg=TEXT, bg=PANEL, font=("Segoe UI Semibold", 11, "bold")).pack(anchor="w", pady=(4, 9))
        tk.Label(pad, text="Packages contain bounded FFmpeg filter recipes only. No executable scripts, DLLs, network hooks or arbitrary shaders are loaded.", fg=MUTED, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8)).pack(anchor="w", pady=(0, 9))
        wrap = tk.Frame(pad, bg=PANEL)
        wrap.pack(fill="both", expand=True)
        self.mods_list = tk.Listbox(wrap, bg=PANEL_ALT, fg=TEXT, selectbackground="#3E370D", selectforeground=TEXT, activestyle="none", relief="flat", highlightthickness=0, height=11, font=("Segoe UI", 8), exportselection=False)
        self.mods_list.pack(side="left", fill="both", expand=True)
        sc = ttk.Scrollbar(wrap, orient="vertical", command=self.mods_list.yview)
        sc.pack(side="right", fill="y")
        self.mods_list.configure(yscrollcommand=sc.set)
        self.mods_list.bind("<<ListboxSelect>>", self._describe_selected_mod)
        self.mods_list.bind("<Double-Button-1>", lambda _e: self._apply_selected_mod())
        self.mod_description = tk.Label(pad, text="Select an add-on to inspect its bounded processing stages.", fg=MUTED, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8))
        self.mod_description.pack(anchor="w", pady=(8, 9))
        for label, callback, style in (
            ("APPLY SELECTED MOD", self._apply_selected_mod, "Accent.TButton"),
            ("BYPASS ACTIVE MOD", self._clear_active_mod, "Ghost.TButton"),
            ("IMPORT .NOI-MOD", self._import_mod_package, "Ghost.TButton"),
            ("REMOVE SELECTED USER MOD", self._remove_selected_mod, "Ghost.TButton"),
            ("REFRESH LIBRARY", self._refresh_mods, "Ghost.TButton"),
        ):
            ttk.Button(pad, text=label, style=style, command=callback).pack(fill="x", pady=3)
        self._refresh_mods()

    def _refresh_mods(self) -> None:
        if not hasattr(self, "mods_list"):
            return
        self.mods_cache = list_mods()
        self.mods_list.delete(0, "end")
        for mod in self.mods_cache:
            origin = "BUILT-IN" if mod.is_builtin else "USER"
            self.mods_list.insert("end", f"{mod.name}  ·  {origin}")
        active = str(self.settings.get("active_mod_id", ""))
        selected = next((index for index, mod in enumerate(self.mods_cache) if mod.mod_id == active), None)
        if selected is not None:
            self.mods_list.selection_set(selected)
            self.mods_list.see(selected)
            self._describe_selected_mod()

    def _selected_mod(self):
        selection = self.mods_list.curselection() if hasattr(self, "mods_list") else ()
        if not selection:
            return None
        index = selection[0]
        return self.mods_cache[index] if 0 <= index < len(self.mods_cache) else None

    def _describe_selected_mod(self, _event=None) -> None:
        mod = self._selected_mod()
        if mod is None:
            return
        stages = ", ".join(stage["type"] for stage in mod.pipeline) or "No filter stages"
        origin = "Bundled Noi content" if mod.is_builtin else "Imported user package"
        self.mod_description.configure(text=f"{mod.category} · v{mod.version}\n{mod.description}\n\nStages: {stages}\n{origin}")

    def _apply_selected_mod(self) -> None:
        mod = self._selected_mod()
        if mod is None:
            return
        self.settings.set("active_mod_id", mod.mod_id)
        self._apply_video_pipeline()
        self.detail_text.configure(text=f"MOD ACTIVE · {mod.mod_id.upper()[:18]}", fg=CYAN)

    def _clear_active_mod(self) -> None:
        self.settings.set("active_mod_id", "")
        self._apply_video_pipeline()
        self.detail_text.configure(text="MOD BYPASSED", fg=MUTED)

    def _import_mod_package(self) -> None:
        path = filedialog.askopenfilename(parent=self.root, title="Import a Noi add-on", filetypes=[("Noi add-on", "*.noi-mod")])
        if not path:
            return
        try:
            mod = import_mod(Path(path))
        except (OSError, ValueError, FileExistsError) as exc:
            messagebox.showerror("Noi Mod Manager", str(exc), parent=self.root)
            return
        self._refresh_mods()
        messagebox.showinfo("Noi Mod Manager", f"Installed {mod.name}.", parent=self.root)

    def _remove_selected_mod(self) -> None:
        mod = self._selected_mod()
        if mod is None or mod.is_builtin:
            messagebox.showinfo("Noi Mod Manager", "Only imported user add-ons can be removed.", parent=self.root)
            return
        if remove_user_mod(mod.mod_id):
            if self.settings.get("active_mod_id") == mod.mod_id:
                self.settings.set("active_mod_id", "")
                self._apply_video_pipeline()
            self._refresh_mods()

    def _build_study_tab(self) -> None:
        pad = self._scrollable_content(self.study_tab)
        pad.configure(padx=self._px(14), pady=self._px(14))
        tk.Label(pad, text="FRAME-ACCURATE REVIEW", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        tk.Label(pad, text="REVIEW WORKSPACE", fg=TEXT, bg=PANEL, font=("Segoe UI Semibold", 10, "bold")).pack(anchor="w", pady=(4, 8))
        self.study_profile_var = tk.StringVar(value=str(self.settings.get("study_profile", "General Frame Review")))
        profile = ttk.Combobox(pad, textvariable=self.study_profile_var, values=["General Frame Review", "Slow Motion Review", "Precision Frame Analysis"], state="readonly")
        profile.pack(fill="x", pady=(0, 7))
        ttk.Button(pad, text="APPLY REVIEW PROFILE", style="Accent.TButton", command=self._apply_study_profile).pack(fill="x", pady=(0, 10))
        tk.Label(pad, text="MARKER TYPE", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        self.study_label_var = tk.StringVar(value="Focus point")
        self.study_label_box = ttk.Combobox(pad, textvariable=self.study_label_var, values=["Focus point", "Motion change", "Camera change", "Scene beat", "Continuity note", "Review note"], state="readonly")
        self.study_label_box.pack(fill="x", pady=(5, 7))
        marker_actions = tk.Frame(pad, bg=PANEL)
        marker_actions.pack(fill="x", pady=(0, 8))
        ttk.Button(marker_actions, text="MARK CURRENT FRAME", style="Accent.TButton", command=self._add_study_marker).pack(side="left", fill="x", expand=True, padx=(0, 4))
        ttk.Button(marker_actions, text="EXPORT", style="Ghost.TButton", command=self._export_study_markers).pack(side="left", fill="x", expand=True, padx=(4, 0))
        tk.Label(pad, text="REVIEW MARKERS · DOUBLE-CLICK TO SEEK", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w", pady=(7, 5))
        self.study_list = tk.Listbox(pad, bg=PANEL_ALT, fg=TEXT, selectbackground="#3E370D", selectforeground=TEXT, activestyle="none", relief="flat", highlightthickness=0, height=11, font=("Consolas", 8), exportselection=False)
        self.study_list.pack(fill="both", expand=True)
        self.study_list.bind("<Double-Button-1>", self._seek_study_marker)
        ttk.Button(pad, text="REMOVE SELECTED MARKER", style="Ghost.TButton", command=self._remove_study_marker).pack(fill="x", pady=(7, 3))
        step_row = tk.Frame(pad, bg=PANEL)
        step_row.pack(fill="x", pady=(4, 0))
        ttk.Button(step_row, text="◀ FRAME", style="Ghost.TButton", command=lambda: self.command(["frame-back-step"])).pack(side="left", fill="x", expand=True, padx=(0, 3))
        ttk.Button(step_row, text="FRAME ▶", style="Ghost.TButton", command=lambda: self.command(["frame-step"])).pack(side="left", fill="x", expand=True, padx=(3, 0))
        self._refresh_study_markers()

    def _apply_study_profile(self) -> None:
        profile = self.study_profile_var.get()
        speed = {"General Frame Review": 1.0, "Slow Motion Review": 0.5, "Precision Frame Analysis": 0.25}.get(profile, 1.0)
        self.settings.set("study_profile", profile)
        self.speed_var.set(f"{speed:g}×")
        if self.player:
            self.player.set_property("speed", speed)
        self.settings.set("speed", speed)
        self.detail_text.configure(text=f"REVIEW MODE · {profile.upper()[:20]}", fg=CYAN)

    def _refresh_study_markers(self) -> None:
        if not hasattr(self, "study_list"):
            return
        self.study_markers = self.study_store.list_for_media(self.current_path) if self.current_path else []
        if hasattr(self, "timeline"):
            self.timeline.set_markers([marker.position_seconds for marker in self.study_markers])
        self.study_list.delete(0, "end")
        for marker in self.study_markers:
            frame = f"F{marker.frame_number:07d}" if marker.frame_number is not None else "FRAME —"
            self.study_list.insert("end", f"{self._format_time(marker.position_seconds)}  {frame}  ·  {marker.label}")

    def _add_study_marker(self) -> None:
        if not self.current_path:
            messagebox.showinfo("Noi Study", "Open a video before marking a frame.", parent=self.root)
            return
        position = float(self.player.get_property("time-pos", self.position) or 0.0) if self.player else self.position
        fps = None
        if self.current_media_info and self.current_media_info.fps not in {"—", ""}:
            try:
                fps = float(self.current_media_info.fps)
            except ValueError:
                fps = None
        label = self.study_label_var.get().strip() or "Review note"
        self.study_store.add(self.current_path, position, label, fps)
        self._refresh_study_markers()
        self.detail_text.configure(text=f"FRAME MARKED · {label.upper()[:18]}", fg=GREEN)

    def _selected_study_marker(self):
        selection = self.study_list.curselection() if hasattr(self, "study_list") else ()
        if not selection or not hasattr(self, "study_markers"):
            return None
        index = selection[0]
        return self.study_markers[index] if 0 <= index < len(self.study_markers) else None

    def _seek_study_marker(self, _event=None) -> None:
        marker = self._selected_study_marker()
        if marker:
            self.command(["seek", marker.position_seconds, "absolute"])

    def _remove_study_marker(self) -> None:
        marker = self._selected_study_marker()
        if marker and self.study_store.remove(marker.marker_id):
            self._refresh_study_markers()

    def _export_study_markers(self) -> None:
        if not self.current_path:
            messagebox.showinfo("Noi Study", "No active media to export.", parent=self.root)
            return
        destination = filedialog.asksaveasfilename(parent=self.root, title="Export frame review", defaultextension=".json", filetypes=[("Noi review report", "*.json")])
        if not destination:
            return
        count = self.study_store.export(self.current_path, Path(destination))
        self.detail_text.configure(text=f"REVIEW EXPORTED · {count} MARKERS", fg=GREEN)

    def _build_ecosystem_tab(self) -> None:
        pad = self._scrollable_content(self.ecosystem_tab)
        pad.configure(padx=self._px(14), pady=self._px(14))
        tk.Label(pad, text="IVAN-VHS PROJECT FABRIC", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        tk.Label(pad, text="9 repositories · one Noi runtime", fg=TEXT, bg=PANEL, font=("Segoe UI Semibold", 10, "bold")).pack(anchor="w", pady=(4, 9))
        self.ecosystem_text = tk.Text(pad, height=21, bg=PANEL_ALT, fg=TEXT, insertbackground=CYAN, relief="flat", highlightthickness=0, wrap="word", font=("Consolas", 8), padx=8, pady=8)
        self.ecosystem_text.pack(fill="both", expand=True)
        self.ecosystem_text.configure(state="disabled")
        ttk.Button(pad, text="REFRESH INTEGRATION STATUS", style="Accent.TButton", command=self._refresh_ecosystem).pack(fill="x", pady=(8, 3))
        ttk.Button(pad, text="EXPORT ECOSYSTEM REPORT", style="Ghost.TButton", command=self._export_ecosystem_report).pack(fill="x", pady=3)
        self._refresh_ecosystem()

    def _refresh_ecosystem(self) -> None:
        if not hasattr(self, "ecosystem_text"):
            return
        rows = integration_statuses()
        lines = []
        for item in rows:
            lines.append(f"[{item.state}]  {item.repository}\n{item.role}\n{item.detail}\nCapability: {item.capability}\n")
        payload = "\n".join(lines)
        self.ecosystem_text.configure(state="normal")
        self.ecosystem_text.delete("1.0", "end")
        self.ecosystem_text.insert("1.0", payload)
        self.ecosystem_text.configure(state="disabled")

    def _export_ecosystem_report(self) -> None:
        destination = filedialog.asksaveasfilename(parent=self.root, title="Export ecosystem report", defaultextension=".json", filetypes=[("JSON report", "*.json")])
        if not destination:
            return
        Path(destination).write_text(json.dumps(integration_report(), indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        self.detail_text.configure(text="ECOSYSTEM REPORT EXPORTED", fg=GREEN)

    def _build_info_tab(self) -> None:
        pad = self._scrollable_content(self.info_tab)
        pad.configure(padx=self._px(12), pady=self._px(12))
        tk.Label(pad, text="SIGNAL ANALYSIS  /  SCOPE PREVIEW", fg=TEXT, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        self._scope_preview = SignalScope(pad, background=PANEL, height=self._px(104))
        self._scope_preview.pack(fill="x", pady=(self._px(7), self._px(4)))
        tk.Label(pad, text="DESIGN PREVIEW  ·  NOT LIVE MEDIA TELEMETRY", fg=MUTED, bg=PANEL,
                 font=("Consolas", 6, "bold")).pack(anchor="w", pady=(0, self._px(7)))
        tk.Label(pad, text="PLAYBACK TELEMETRY", fg=MUTED, bg=PANEL, font=("Consolas", 8, "bold")).pack(anchor="w")
        self.info_vars: dict[str, tk.StringVar] = {}
        for key, label in (("codec", "Video"), ("container", "Container"), ("resolution", "Frame"), ("fps", "FPS"), ("pixel_format", "Pixel format"), ("bit_depth", "Depth"), ("color", "Color"), ("bitrate", "Bitrate"), ("hwdec", "Decoder"), ("drops", "Dropped"), ("duration", "Duration")):
            row = tk.Frame(pad, bg=PANEL)
            row.pack(fill="x", pady=6)
            tk.Label(row, text=label, bg=PANEL, fg=MUTED, font=("Segoe UI", 8)).pack(side="left")
            var = tk.StringVar(value="—")
            tk.Label(row, textvariable=var, bg=PANEL, fg=TEXT, font=("Consolas", 8), anchor="e").pack(side="right")
            self.info_vars[key] = var
        tk.Label(pad, text="Stream metadata is read locally with ffprobe when available. FFmpeg/FFplay owns decode, audio output, A/V sync and the embedded video surface. No data leaves this device.", fg=MUTED, bg=PANEL, wraplength=self._px(250), justify="left", font=("Segoe UI", 8)).pack(anchor="w", pady=(14, 0))

    def _build_transport(self) -> None:
        px = self._px
        tk.Frame(self.transport, bg="#E1C998", height=1).pack(fill="x", padx=px(10), pady=(px(3), 0))
        controls = tk.Frame(self.transport, bg=PANEL)
        controls.pack(fill="x", padx=px(13), pady=(px(3), px(5)))
        left = tk.Frame(controls, bg=PANEL)
        left.pack(side="left")
        self._transport_button(left, "▱", "Open media files", self.open_files)
        self._transport_button(left, "☷", "Playback queue", self.toggle_queue_drawer)
        self._transport_button(left, "A/B", "Set or clear A–B loop", self.toggle_ab_loop)
        self._transport_button(left, "⌖", "Mark current frame", self._add_study_marker)

        center = tk.Frame(controls, bg=PANEL)
        center.pack(side="left", expand=True)
        self._transport_button(center, "|◀", "Previous item", self.previous_item)
        self._transport_button(center, "◀◀", "Seek backward ten seconds",
                               lambda: self.command(["seek", -10, "relative"]))
        self.play_button = self._transport_button(center, "▶", "Play / Pause", self.toggle_pause, accent=True)
        self._transport_button(center, "▶▶", "Seek forward ten seconds",
                               lambda: self.command(["seek", 10, "relative"]))
        self._transport_button(center, "▶|", "Next item", self.next_item)

        right = tk.Frame(controls, bg=PANEL)
        right.pack(side="right")
        tk.Label(right, text="SPEED", bg=PANEL, fg=MUTED,
                 font=("Consolas", 7, "bold")).pack(side="left", padx=(0, px(4)))
        self.speed_var = tk.StringVar(value=f"{float(self.settings.get('speed', 1.0)):.2g}×")
        self.speed_box = ttk.Combobox(right, textvariable=self.speed_var,
                                      values=["0.25×", "0.5×", "0.75×", "1×", "1.25×", "1.5×", "2×", "3×", "4×"],
                                      width=4, state="readonly")
        self.speed_box.pack(side="left", padx=(0, px(6)))
        self.speed_box.bind("<<ComboboxSelected>>", self._speed_changed)
        self.mute_button = self._transport_button(right, "◖", "Mute", self.toggle_mute)
        stored_engine_volume = float(self.settings.get("volume", 70))
        self.volume_var = tk.DoubleVar(value=engine_volume_to_slider(stored_engine_volume))
        self.volume_scale = FaderCanvas(right, self.volume_var, on_change=self._volume_changed,
                                        width=px(84), height=px(44), background=PANEL, accent=CYAN)
        self.volume_scale.pack(side="left", padx=(px(2), px(3)))
        self.volume_db_label = tk.Label(right, text=volume_db_text(stored_engine_volume), bg=PANEL,
                                        fg=MUTED, font=("Consolas", 7, "bold"), width=6, anchor="e")
        self.volume_db_label.pack(side="left", padx=(0, px(5)))
        # Inspector and fullscreen keep stable positions in the header;
        # the transport stays focused on stream and volume while the stage narrows.

    def _show_playback_menu(self, widget=None) -> None:
        menu = tk.Menu(self.root, tearoff=False, bg=PANEL, fg=TEXT, activebackground=PANEL_SOFT, activeforeground=CYAN)
        actions = [
            ("Seek −10 seconds", lambda: self.command(["seek", -10, "relative"])),
            ("Seek +10 seconds", lambda: self.command(["seek", 10, "relative"])),
            ("Previous frame", lambda: self.command(["frame-back-step"])),
            ("Next frame", lambda: self.command(["frame-step"])),
            ("Set / clear A–B loop", self.toggle_ab_loop),
            ("Take clean screenshot", self.screenshot),
            ("Add subtitles…", self.add_subtitle),
            ("Open command deck…", self.open_command_palette),
        ]
        for label, callback in actions:
            menu.add_command(label=label, command=callback)
        try:
            x = widget.winfo_rootx() if isinstance(widget, tk.Widget) else self.root.winfo_rootx() + self._px(160)
            y = widget.winfo_rooty() - self._px(250) if isinstance(widget, tk.Widget) else self.root.winfo_rooty() + self._px(90)
            menu.tk_popup(x, y)
        finally:
            menu.grab_release()

    def _transport_button(self, parent: tk.Widget, text: str, tooltip: str, command, accent: bool = False) -> MaterialButton:
        width = self._px(54 if accent else 44)
        button = MaterialButton(parent, text, command, width=max(self._px(44), self._px(62) if accent else width),
                                height=self._px(58 if accent else 44), accent=accent,
                                active=accent, font=("Segoe UI Semibold", 15 if accent else 9),
                                radius=self._px(28 if accent else 12), background=PANEL,
                                variant="orb" if accent else "glass")
        button.pack(side="left", padx=self._px(2))
        self._attach_tooltip(button, tooltip)
        return button

    def _attach_tooltip(self, widget: tk.Widget, text: str) -> None:
        # Hover paint is immediate; the explanatory tooltip is intentionally delayed.
        state: dict[str, Any] = {"job": None, "window": None}

        def close(_event=None) -> None:
            job = state.get("job")
            if job:
                try:
                    widget.after_cancel(job)
                except tk.TclError:
                    pass
                state["job"] = None
            window = state.get("window")
            if window is not None:
                try:
                    window.destroy()
                except tk.TclError:
                    pass
                state["window"] = None

        def show(event=None) -> None:
            state["job"] = None
            if self._closing or not widget.winfo_exists():
                return
            try:
                window = tk.Toplevel(self.root)
                window.wm_overrideredirect(True)
                window.attributes("-topmost", True)
                x = (getattr(event, "x_root", widget.winfo_rootx()) + self._px(12))
                y = (getattr(event, "y_root", widget.winfo_rooty()) + self._px(18))
                window.geometry(f"+{x}+{y}")
                frame = tk.Frame(window, bg="#090F16", highlightthickness=1,
                                 highlightbackground="#7A684A", bd=0)
                frame.pack()
                tk.Label(frame, text=text, bg="#090F16", fg="#F0E7D6",
                         font=("Segoe UI", 9), padx=self._px(9), pady=self._px(6),
                         justify="left", wraplength=self._px(280)).pack()
                state["window"] = window
            except tk.TclError:
                state["window"] = None

        def enter(event=None) -> None:
            close()
            state["job"] = widget.after(400, lambda: show(event))

        widget.bind("<Enter>", enter, add="+")
        widget.bind("<Leave>", close, add="+")
        widget.bind("<ButtonPress-1>", close, add="+")

    # ---------- media engine ----------
    def initialize_player(self) -> None:
        if self.player:
            return
        binary = find_ffplay()
        if not binary:
            self.engine_error = "FFplay was not found. Install the FFmpeg distribution containing ffplay, or bundle its bin directory beside Noi."
            self.engine_hint.configure(text="FFMPEG RUNTIME NOT FOUND  ·  SEE LOCAL INSTALL GUIDE", fg=AMBER, cursor="arrow")
            self.status_text.configure(text="NOI IS READY  ·  VIDEO RUNTIME NEEDS FFMPEG / FFPLAY")
            self.detail_text.configure(text="RUNTIME REQUIRED", fg=AMBER)
            LOG.warning(self.engine_error)
            return
        try:
            self.root.update_idletasks()
            widget_id = int(self.video_frame.winfo_id())
            self.player = FFmpegPlayer(video_widget_id=widget_id)
            self.player.set_viewport_size(self.video_frame.winfo_width(), self.video_frame.winfo_height())
            self.player.start(binary)
            self.engine_error = ""
            self.engine_hint.configure(text=f"NOI MEDIA CORE  ·  {Path(binary).name}", fg=GREEN, cursor="arrow")
            self.status_text.configure(text="NOI MEDIA CORE ONLINE  ·  FFMPEG DECODE  ·  SDL VIDEO / AUDIO OUTPUT  ·  LOCAL FIRST")
            self.detail_text.configure(text="MEDIA CORE READY", fg=GREEN)
            self.player.set_property("volume", float(self.settings.get("volume", 70)))
            self.player.set_property("mute", bool(self.settings.get("muted", False)))
            self.player.set_property("speed", float(self.settings.get("speed", 1.0)))
            self.player.set_property("options/hwdec", str(self.settings.get("hwdec", "software")))
            self._apply_video_pipeline()
            LOG.info("Noi FFmpeg playback core initialized without MPV")
        except Exception as exc:
            self.player = None
            self.engine_error = str(exc)
            self.engine_hint.configure(text="NOI MEDIA CORE FAILED  ·  SEE LOCAL LOG", fg=RED)
            self.detail_text.configure(text="ENGINE ERROR", fg=RED)
            self._set_playback_state("error", force=True, detail="MEDIA CORE UNAVAILABLE")
            LOG.exception("Could not initialize Noi FFmpeg media core")

    def command(self, payload: list[Any]) -> None:
        if self.player and self.player.running:
            self.player.command(payload)

    def load_media(self, path: str) -> None:
        if not self.player or not self.player.running:
            self.initialize_player()
        if not self.player or not self.player.running:
            messagebox.showerror("Noi — media core unavailable", "Noi could not find FFplay. Install an FFmpeg distribution that includes ffplay, add its bin folder to PATH, or place ffplay beside Noi. Restart the app after installation.\n\nThe app log is stored in the Noi configuration folder.", parent=self.root)
            return
        self.current_path = path
        self.current_media_info = None
        self._set_playback_state("buffering", force=True, detail="OPENING MEDIA")
        self.inspector_status.configure(text="LOADING", fg=CYAN)
        media_label = Path(path).name if not path.startswith(("http://", "https://", "rtsp://", "rtmp://")) else path
        self.file_label.configure(text=self._ellipsize_middle(media_label, 68))
        if not path.startswith(("http://", "https://", "rtsp://", "rtmp://")):
            import threading
            threading.Thread(target=lambda p=path: self._media_info_queue.put(probe_media(p)), name="Noi-media-probe", daemon=True).start()
        self._resume_pending = 0.0
        if self.settings.get("resume_playback") and path == self.settings.get("last_file"):
            self._resume_pending = max(0.0, float(self.settings.get("last_position", 0.0)))
        self.player.load(path)
        self.player.set_property("pause", False)
        self._refresh_study_markers()
        self._update_queue_selection()
        self._update_info("codec", "Loading…")
        self.detail_text.configure(text="LOADING MEDIA", fg=CYAN)

    def _refresh_tracks(self) -> None:
        if not self.player:
            return
        tracks = self.player.get_property("track-list", []) or []
        if not isinstance(tracks, list):
            return
        self.last_track_list = tracks
        audio: list[str] = ["Auto"]
        subtitles: list[str] = ["Off"]
        self.audio_track_map = {"Auto": "auto"}
        self.subtitle_track_map = {"Off": "no"}
        for item in tracks:
            if not isinstance(item, dict):
                continue
            track_id = item.get("id")
            kind = item.get("type")
            lang = item.get("lang") or "und"
            title = item.get("title") or f"Track {track_id}"
            label = f"{track_id} · {lang} · {title}"
            if kind == "audio":
                audio.append(label)
                self.audio_track_map[label] = track_id
            elif kind == "sub":
                subtitles.append(label)
                self.subtitle_track_map[label] = track_id
        self.audio_track_box.configure(values=audio)
        self.subtitle_track_box.configure(values=subtitles)
        active_audio = self.player.get_property("aid", "auto")
        active_sub = self.player.get_property("sid", "no")
        self.audio_track_var.set(next((name for name, value in self.audio_track_map.items() if value == active_audio), "Auto"))
        self.subtitle_track_var.set(next((name for name, value in self.subtitle_track_map.items() if value == active_sub), "Off"))

    # ---------- file and queue ----------
    def open_files(self) -> None:
        paths = filedialog.askopenfilenames(parent=self.root, title="Open media", filetypes=VIDEO_TYPES)
        if paths:
            self.add_to_queue(list(paths), play=self.current_index < 0)

    def add_to_queue(self, paths: list[str], play: bool = False) -> None:
        paths = [str(Path(p).resolve()) if not p.startswith(("http://", "https://", "rtsp://", "rtmp://")) else p for p in paths]
        start = len(self.queue)
        self.queue.extend(paths)
        for path in paths:
            label = Path(path).name if not path.startswith(("http://", "https://", "rtsp://", "rtmp://")) else path
            self.queue_list.insert("end", label)
        if play and self.queue:
            self.play_index(start)

    def open_url(self) -> None:
        url = simpledialog.askstring("Open stream", "Enter a media URL (HTTP, HLS, DASH, RTSP…):", parent=self.root)
        if url and url.strip():
            self.add_to_queue([url.strip()], play=True)

    def clear_queue(self) -> None:
        self.queue.clear()
        self.current_index = -1
        self.queue_list.delete(0, "end")
        self.current_path = ""
        self.inspector_status.configure(text="READY", fg=GREEN)
        self.file_label.configure(text="▣   NO MEDIA LOADED   ·   OPEN A FILM TO BEGIN")

    def remove_selected(self, _event=None) -> str | None:
        selection = self.queue_list.curselection()
        if not selection:
            return None
        index = selection[0]
        self.queue_list.delete(index)
        del self.queue[index]
        if self.current_index == index:
            self.current_index = -1
        elif self.current_index > index:
            self.current_index -= 1
        return "break"

    def _play_selected(self, _event=None) -> None:
        selection = self.queue_list.curselection()
        if selection:
            self.play_index(selection[0])

    def play_index(self, index: int) -> None:
        if not (0 <= index < len(self.queue)):
            return
        self.current_index = index
        self.load_media(self.queue[index])

    def _update_queue_selection(self) -> None:
        if 0 <= self.current_index < len(self.queue):
            self.queue_list.selection_clear(0, "end")
            self.queue_list.selection_set(self.current_index)
            self.queue_list.see(self.current_index)

    def previous_item(self) -> None:
        if self.position > 5:
            self.command(["seek", 0, "absolute"])
        elif self.current_index > 0:
            self.play_index(self.current_index - 1)

    def next_item(self) -> None:
        if self.current_index + 1 < len(self.queue):
            self.play_index(self.current_index + 1)

    # ---------- transport and tracks ----------
    def _debounced(self, name: str, interval: float = 0.16) -> bool:
        now = time.monotonic()
        last = self._last_action_at.get(name, 0.0)
        if now - last < interval:
            return False
        self._last_action_at[name] = now
        return True

    def toggle_pause(self) -> None:
        if not self._debounced("play_pause", 0.05):
            return
        if not self.current_path:
            self.open_files()
            return
        if self._playback_error_locked:
            return
        process = getattr(self.player, "process", None) if self.player else None
        if process is not None and process.poll() is not None:
            self.position = 0.0
            self.timeline_var.set(0.0)
            self.play_button.configure(text="Ⅱ")
            self._set_playback_state("buffering", force=True, detail="RESTARTING FROM BEGINNING")
            self.command(["seek", 0, "absolute"])
            return
        paused_now = bool(self.player.get_property("pause", False)) if self.player else True
        target_paused = not paused_now
        # Optimistic UI state is committed in this input frame; media command follows.
        self.play_button.configure(text="▶" if target_paused else "Ⅱ")
        self._set_playback_state("paused" if target_paused else "playing", force=True)
        self.command(["set", "pause", target_paused])
        self._show_osd("PAUSED" if target_paused else "PLAYING", kind="info", lifetime_ms=1200)

    def toggle_mute(self) -> None:
        if not self.player or not self._debounced("mute"):
            return
        current = bool(self.player.get_property("mute", False))
        self.player.set_property("mute", not current)
        self.settings.set("muted", not current)
        self.mute_button.configure(text="◖×" if not current else "◖")
        self._show_osd("MUTE  ·  ON" if not current else "MUTE  ·  OFF", lifetime_ms=1300)

    def _volume_changed(self, value: str) -> None:
        slider_value = max(0.0, min(100.0, float(value)))
        engine_volume = slider_to_engine_volume(slider_value)
        if self.player:
            self.player.set_property("volume", engine_volume)
        self.settings.set("volume", engine_volume)
        if hasattr(self, "volume_db_label"):
            self.volume_db_label.configure(text=volume_db_text(engine_volume))
        self._show_osd(f"VOLUME  ·  {volume_db_text(engine_volume)}", kind="info", lifetime_ms=1100)

    def _speed_changed(self, _event=None) -> None:
        value = self.speed_var.get().replace("×", "")
        try:
            speed = float(value)
        except ValueError:
            return
        if self.player:
            self.player.set_property("speed", speed)
        self.settings.set("speed", speed)

    def toggle_fullscreen(self) -> None:
        if not self._debounced("fullscreen", 0.05):
            return
        self.is_fullscreen = not self.is_fullscreen
        self.root.attributes("-fullscreen", self.is_fullscreen)
        self._show_osd("FULLSCREEN  ·  ON" if self.is_fullscreen else "FULLSCREEN  ·  OFF", lifetime_ms=1200)
        self._on_user_activity()

    def toggle_ab_loop(self) -> None:
        if not self.player:
            return
        a = self.player.get_property("ab-loop-a", "no")
        b = self.player.get_property("ab-loop-b", "no")
        if a in (None, "no", "" ):
            self.player.set_property("ab-loop-a", "current")
            self.detail_text.configure(text="A–B LOOP START SET", fg=CYAN)
        elif b in (None, "no", ""):
            self.player.set_property("ab-loop-b", "current")
            self.detail_text.configure(text="A–B LOOP ACTIVE", fg=GREEN)
        else:
            self.player.set_property("ab-loop-a", "no")
            self.player.set_property("ab-loop-b", "no")
            self.detail_text.configure(text="A–B LOOP CLEARED", fg=MUTED)

    def screenshot(self) -> None:
        if self.player:
            self.command(["screenshot", "window"])
            self.detail_text.configure(text="SCREENSHOT SAVED", fg=GREEN)

    def add_subtitle(self) -> None:
        path = filedialog.askopenfilename(parent=self.root, title="Load subtitles", filetypes=SUBTITLE_TYPES)
        if path:
            self.command(["sub-add", path, "select"])
            self.root.after(250, self._refresh_tracks)

    def _select_audio_track(self, _event=None) -> None:
        value = self.audio_track_map.get(self.audio_track_var.get(), "auto")
        if self.player:
            self.player.set_property("aid", value)

    def _select_subtitle_track(self, _event=None) -> None:
        value = self.subtitle_track_map.get(self.subtitle_track_var.get(), "no")
        if self.player:
            self.player.set_property("sid", value)

    def _audio_delay_changed(self, value: str) -> None:
        self._set_audio_delay(float(value))

    def _set_audio_delay(self, value: float) -> None:
        self.audio_delay_var.set(value)
        self.audio_delay_label.configure(text=f"{value:+.2f} s")
        if self.player:
            self.player.set_property("audio-delay", value)

    # ---------- picture / motion pipeline ----------
    def _set_picture_controls_from_settings(self) -> None:
        # Scale variables are created after settings have been read; this method is safe before the widgets exist.
        for key, variable in getattr(self, "picture_vars", {}).items():
            variable.set(float(self.settings.get(key, 0.0)))
            self._format_picture_value(key, variable.get())
        if hasattr(self, "deband_var"):
            self.deband_var.set(bool(self.settings.get("deband", False)))

    def _format_picture_value(self, key: str, value: float) -> None:
        if key == "brightness":
            text = f"{value:+.2f}"
        else:
            text = f"{value:.2f}"
        if key in self.picture_value_labels:
            self.picture_value_labels[key].configure(text=text)

    def _on_picture_value(self, key: str, value: str) -> None:
        number = float(value)
        self.settings.set(key, number)
        self._format_picture_value(key, number)
        self.preset_var.set("Custom")
        self._schedule_filter_update()

    def _schedule_filter_update(self) -> None:
        if self.pending_filter_job:
            self.root.after_cancel(self.pending_filter_job)
        self.pending_filter_job = self.root.after(180, self._apply_filters)

    def _current_picture_settings(self) -> PictureSettings:
        return PictureSettings(
            contrast=float(self.picture_vars.get("contrast", tk.DoubleVar(value=1.0)).get()),
            brightness=float(self.picture_vars.get("brightness", tk.DoubleVar(value=0.0)).get()),
            saturation=float(self.picture_vars.get("saturation", tk.DoubleVar(value=1.0)).get()),
            sharpen=float(self.picture_vars.get("sharpen", tk.DoubleVar(value=0.0)).get()),
            denoise=float(self.picture_vars.get("denoise", tk.DoubleVar(value=0.0)).get()),
            deband=bool(self.deband_var.get()) if hasattr(self, "deband_var") else False,
        )

    def _apply_filters(self) -> None:
        self._apply_video_pipeline()

    def _apply_video_pipeline(self) -> None:
        """Apply the unified Reaper-authored Visual Lab graph through FFplay IPC."""
        if not self.player or not self.player.running:
            return
        # The active user mod is already constrained to the data-only .noi-mod
        # allow-list. Visual Lab owns the canonical order for all filter stages.
        mod_filters: list[str] = []
        active_mod_id = str(self.settings.get("active_mod_id", ""))
        if active_mod_id:
            available_mods = self.mods_cache if self.mods_cache else list_mods()
            active_mod = next((item for item in available_mods if item.mod_id == active_mod_id), None)
            if active_mod is not None:
                mod_filters = build_mod_filters(active_mod)
            else:
                self.settings.set("active_mod_id", "")

        preferences = {
            "deinterlace_profile": str(self.settings.get("deinterlace_profile", "Off / Auto")),
            "picture_settings": self._current_picture_settings(),
            "lens_profile": str(self.settings.get("lens_profile", "Off / Original")),
            "lut_enabled": bool(self.settings.get("lut_enabled", False)),
            "lut_category": str(self.settings.get("lut_category", "Majestic")),
            "lut_name": str(self.settings.get("lut_name", "Crown")),
            "focus_assist": str(self.settings.get("focus_assist", "Off")),
            "upscale_profile": str(self.settings.get("upscale_profile", "Kalipso-Ult Auto")),
            "color_mode": str(self.settings.get("color_mode", "Native / Automatic")),
        }
        visual_plan = build_visual_lab_function(self.current_media_info, preferences, mod_filters=mod_filters)
        self.last_visual_plan = visual_plan
        self.player.set_video_filters(visual_plan["filter_graph"])
        self.settings.set("deband", bool(self.deband_var.get()))

        # Shader files remain catalogued for a future renderer; FFplay does not
        # expose MPV's GLSL/FBO hooks, so selections are persisted, not faked.
        selected = [filename for filename, variable in self.shader_vars.items() if variable.get()]
        self.settings.set("shader_stack", selected)

        for key, value in visual_plan["scaler_properties"].items():
            self.player.set_property(key, value)
        for key, value in visual_plan["color_properties"].items():
            self.player.set_property(key, value)

    def _on_lut_category_changed(self, _event=None) -> None:
        category = self.lut_category_var.get()
        names = list_luts(category)
        self.lut_box.configure(values=names)
        current = str(self.settings.get("lut_name", ""))
        self.lut_var.set(current if current in names else (names[0] if names else ""))
        self._update_lut_description()

    def _update_lut_description(self) -> None:
        category, name = self.lut_category_var.get(), self.lut_var.get()
        if not name:
            text = "No look selected."
        else:
            path = lut_path(category, name)
            text = f"{category} / {name}  ·  {'READY' if path.is_file() else 'ASSET MISSING'}"
        self.lut_description.configure(text=text)

    def _apply_lut(self) -> None:
        category, name = self.lut_category_var.get(), self.lut_var.get()
        try:
            path = lut_path(category, name)
            if not path.is_file():
                raise FileNotFoundError(path)
        except (ValueError, FileNotFoundError) as exc:
            messagebox.showerror("Noi Look Library", str(exc), parent=self.root)
            return
        self.settings.set("lut_category", category)
        self.settings.set("lut_name", name)
        self.settings.set("lut_enabled", True)
        self._apply_video_pipeline()
        self.detail_text.configure(text=f"LOOK · {name.upper()[:18]}", fg=CYAN)

    def _clear_lut(self) -> None:
        self.settings.set("lut_enabled", False)
        self._apply_video_pipeline()
        self.detail_text.configure(text="LUT BYPASSED", fg=MUTED)

    def _apply_shader_stack(self) -> None:
        self._apply_video_pipeline()
        count = sum(variable.get() for variable in self.shader_vars.values())
        state = f"{count:02d} GLSL ASSETS SELECTED · NOT EXECUTED BY FFPLAY"
        self.shader_status.configure(text=state, fg=ACCENT if count else MUTED)
        self.detail_text.configure(text=f"GLSL LIBRARY · {count:02d} SELECTED", fg=ACCENT if count else MUTED)

    def _clear_shader_stack(self) -> None:
        for variable in self.shader_vars.values():
            variable.set(False)
        self._apply_shader_stack()

    def _apply_focus_assist(self) -> None:
        mode = str(self.focus_var.get())
        self.settings.set("focus_assist", mode)
        self._apply_video_pipeline()
        description = {
            "Off": "Focus overlay disabled.",
            "Smart": "Metadata-aware strength selection; no AI autofocus or detail reconstruction.",
            "Low": "Live FFmpeg edge-colour peaking with a high threshold; best for clean detail.",
            "Standard": "Live FFmpeg edge-colour peaking for manual focus inspection.",
            "Strong": "Live FFmpeg edge-colour peaking with a lower threshold for critical focus checks.",
        }.get(mode, "Focus assist")
        self.focus_description.configure(text=description)
        self.detail_text.configure(text=f"FOCUS PEAKING · {mode.upper()}", fg=ACCENT if mode != "Off" else MUTED)

    def _update_lens_description(self) -> None:
        profile = LENS_PROFILES.get(self.lens_var.get(), LENS_PROFILES["Off / Original"])
        self.lens_description.configure(text=profile.description)

    def _apply_lens(self) -> None:
        self.settings.set("lens_profile", self.lens_var.get())
        self._apply_video_pipeline()
        self.detail_text.configure(text=f"OPTICS · {self.lens_var.get().upper()[:16]}", fg=CYAN)

    def _clear_lens(self) -> None:
        self.lens_var.set("Off / Original")
        self._apply_lens()

    def _update_motion_descriptions(self) -> None:
        scale = UPSCALE_PROFILES.get(self.upscale_var.get(), UPSCALE_PROFILES["Kalipso-Ult Auto"])
        self.upscale_description.configure(text=scale["description"])
        deint = DEINTERLACE_PROFILES.get(self.deinterlace_var.get(), DEINTERLACE_PROFILES["Off / Auto"])
        self.deinterlace_description.configure(text=deint["description"])
        color = get_color_mode(self.color_mode_var.get())
        self.color_mode_description.configure(text=color.description)

    def _apply_upscale(self) -> None:
        self.settings.set("upscale_profile", self.upscale_var.get())
        self._update_motion_descriptions()
        self._apply_video_pipeline()

    def _apply_deinterlace(self) -> None:
        self.settings.set("deinterlace_profile", self.deinterlace_var.get())
        self._update_motion_descriptions()
        if self.deinterlace_var.get() == "QTGMC Reference (VapourSynth)":
            messagebox.showinfo("QTGMC Reference", "QTGMC is an optional offline VapourSynth mastering path. Noi 1.0's built-in live deinterlacer is motion-adaptive FFmpeg BWDIF. Install a compatible VapourSynth/QTGMC pipeline for reference renders.", parent=self.root)
        self._apply_video_pipeline()

    def _apply_color_mode(self) -> None:
        self.settings.set("color_mode", self.color_mode_var.get())
        self._update_motion_descriptions()
        self._apply_video_pipeline()
        self.detail_text.configure(text="COLOR PIPELINE UPDATED", fg=CYAN)

    def _refresh_ai_scale_status(self) -> None:
        backend = discover_backend()
        if backend.available:
            message = f"{backend.provider} {backend.version} advertises {backend.real_time and 'real-time' or 'non-real-time'} support. Noi 1.0 does not activate an unverified frame hook; the safe GPU scaler remains selected."
            color = AMBER
        else:
            message = backend.message + " Smart Edge Adaptive remains available as the non-neural fallback."
            color = AMBER
        self.ai_scale_status.configure(text=message, fg=color)

    def _apply_preset(self, _event=None) -> None:
        name = self.preset_var.get()
        selected = preset(name)
        values = {
            "contrast": selected.contrast,
            "brightness": selected.brightness,
            "saturation": selected.saturation,
            "sharpen": selected.sharpen,
            "denoise": selected.denoise,
        }
        for key, value in values.items():
            self.picture_vars[key].set(value)
            self.settings.set(key, value)
            self._format_picture_value(key, value)
        self.deband_var.set(selected.deband)
        self.settings.set("deband", selected.deband)
        self._schedule_filter_update()

    def reset_picture(self) -> None:
        self.preset_var.set("Source")
        self._apply_preset()

    def _toggle_interpolation(self) -> None:
        enabled = bool(self.interpolation_var.get())
        if self.player:
            self.player.set_property("options/interpolation", enabled)
            self.player.set_property("options/video-sync", "display-resample" if enabled else "audio")
        self.settings.set("interpolation", enabled)

    def _set_hwdec(self) -> None:
        value = self.hwdec_var.get()
        if self.player:
            self.player.set_property("options/hwdec", value)
        self.settings.set("hwdec", value)

    def _reset_motion(self) -> None:
        self.interpolation_var.set(False)
        self.hwdec_var.set("software")
        self.upscale_var.set("Kalipso-Ult Auto")
        self.deinterlace_var.set("Off / Auto")
        self.color_mode_var.set("Native / Automatic")
        self._toggle_interpolation()
        self._set_hwdec()
        self._apply_upscale()
        self._apply_deinterlace()
        self._apply_color_mode()

    # ---------- timeline and event updates ----------
    def _build_timeline(self) -> None:
        px = self._px
        self.timeline_row = tk.Frame(self.timeline_bar, bg=BG, height=px(44))
        self.timeline_row.pack(fill="both", expand=True, padx=px(12), pady=0)
        self.timeline_row.grid_columnconfigure(1, weight=1)
        self.time_label = tk.Label(self.timeline_row, text="00:00:00.000", bg=BG, fg=TEXT,
                                   font=("Consolas", 8, "bold"), width=13, anchor="w")
        self.time_label.grid(row=0, column=0, sticky="ew", padx=(0, px(10)))
        self.timeline_var = tk.DoubleVar(value=0.0)
        self.timeline = SeekCanvas(
            self.timeline_row, self.timeline_var, duration=100.0,
            on_begin=self._begin_seek,
            on_change=self._on_timeline_drag,
            on_finish=self._finish_seek,
            on_hover=self._on_seek_hover,
            snapper=self._snap_seek,
            background=BG, accent=CYAN, muted=MUTED,
            fps_provider=self._source_fps,
        )
        self.timeline.grid(row=0, column=1, sticky="ew")
        self.duration_label = tk.Label(self.timeline_row, text="00:00:00.000", bg=BG, fg=MUTED,
                                       font=("Consolas", 8), width=13, anchor="e")
        self.duration_label.grid(row=0, column=2, sticky="ew", padx=(px(10), 0))
        self.timeline.bind("<Enter>", self._on_user_activity, add="+")
        self.timeline.bind("<Motion>", self._on_user_activity, add="+")
        self.timeline.bind("<Tab>", lambda event: self._focus_step(event, 1), add="+")
        self.timeline.bind("<Shift-Tab>", lambda event: self._focus_step(event, -1), add="+")

    def _begin_seek(self) -> None:
        self.is_seeking = True
        self._show_osd("SEEKING", kind="info", lifetime_ms=850)

    def _snap_seek(self, seconds: float) -> float:
        fps = None
        if self.current_media_info and self.current_media_info.fps not in {None, "", "—"}:
            try:
                fps = float(self.current_media_info.fps)
            except (TypeError, ValueError):
                fps = None
        markers = [marker.position_seconds for marker in getattr(self, "study_markers", [])]
        return snap_seek_position(seconds, self.duration, fps, markers)

    def _on_timeline_drag(self, value: float) -> None:
        if self.duration > 0:
            self.time_label.configure(text=self._format_current_time(float(value)))

    def _on_seek_hover(self, seconds: float | None, _x: int | None) -> None:
        if seconds is not None and self.duration > 0:
            self.time_label.configure(text=self._format_current_time(seconds))
        elif not self.is_seeking and self.duration > 0:
            self.time_label.configure(text=self._format_current_time(self.position))

    def _finish_seek(self) -> None:
        value = float(self.timeline_var.get())
        self.is_seeking = False
        if self.player:
            self.player.command(["seek", value, "absolute"])
        self.position = value
        self._show_osd(self._format_current_time(value), kind="info", lifetime_ms=1800)
        self._on_user_activity()

    def _format_current_time(self, seconds: float) -> str:
        """Show frame-aware SMPTE timecode when the current source rate is known."""
        info = self.current_media_info
        if info and info.fps and info.fps != "—":
            rate = str(info.fps)
            try:
                numeric_rate = float(rate)
                drop_frame = abs(numeric_rate - (30000 / 1001)) < 0.01 or abs(numeric_rate - (60000 / 1001)) < 0.01
                return format_timecode(max(0.0, float(seconds)), rate, drop_frame=drop_frame)
            except (TypeError, ValueError, OverflowError):
                pass
        return self._format_time(seconds)

    @staticmethod
    def _ellipsize_middle(value: str, limit: int = 68) -> str:
        """Keep a compact media label while preserving the file extension."""
        text = str(value)
        if len(text) <= limit:
            return text
        if limit < 12:
            return text[:max(1, limit - 1)] + "…"
        head = (limit - 1) // 2
        tail = limit - head - 2
        return text[:head] + "…" + text[-tail:]

    @staticmethod
    def _format_time(seconds: float) -> str:
        if seconds < 0:
            seconds = 0
        whole = int(seconds)
        hours, remainder = divmod(whole, 3600)
        minutes, secs = divmod(remainder, 60)
        return f"{hours:02d}:{minutes:02d}:{secs:02d}"

    def _tick(self) -> None:
        if self._closing:
            return
        while True:
            try:
                info = self._media_info_queue.get_nowait()
            except queue.Empty:
                break
            if info.path == self.current_path:
                self.current_media_info = info
                self._resize_video_surface()
                self._apply_video_pipeline()
                self._refresh_frame_counter()
                for key, value in (("container", info.container), ("codec", info.video_codec), ("resolution", info.resolution),
                                   ("fps", info.fps), ("pixel_format", info.pixel_format), ("bit_depth", info.bit_depth),
                                   ("color", info.color), ("bitrate", info.bitrate)):
                    self._update_info(key, value)
                if info.hdr:
                    self.hdr_badge.configure(text="HDR", fg=CYAN)
        self._poll_pointer_activity()
        if self.player:
            if self.current_path:
                current_position = self.player.get_property("time-pos", self.position)
                if isinstance(current_position, (int, float)) and not self.is_seeking:
                    self.position = max(0.0, float(current_position))
                current_duration = self.player.get_property("duration", self.duration)
                if isinstance(current_duration, (int, float)) and current_duration > 0 and abs(float(current_duration) - self.duration) > 0.05:
                    self.duration = float(current_duration)
                    self.timeline.set_duration(max(1.0, self.duration))
                    self.duration_label.configure(text=self._format_current_time(self.duration))
                    self._update_info("duration", self._format_time(self.duration))
                paused = bool(self.player.get_property("pause", False))
                self.play_button.configure(text="▶" if paused else "Ⅱ")
            while True:
                try:
                    event = self.player.events.get_nowait()
                except queue.Empty:
                    break
                self._handle_player_event(event)
            if self.position >= 0 and self.duration > 0 and not self.is_seeking:
                self.timeline_var.set(min(self.position, self.duration))
                self.time_label.configure(text=self._format_current_time(self.position))
                self.duration_label.configure(text=self._format_current_time(self.duration))
            self._refresh_frame_counter()
        self.root.after(120, self._tick)

    def _handle_player_event(self, event: dict[str, Any]) -> None:
        name = event.get("event")
        prop = event.get("name")
        data = event.get("data")
        if name == "property-change":
            if prop == "time-pos" and isinstance(data, (int, float)):
                self.position = float(data)
            elif prop == "duration" and isinstance(data, (int, float)):
                self.duration = float(data)
                self.timeline.set_duration(max(1.0, self.duration))
                self.duration_label.configure(text=self._format_current_time(self.duration))
                self._update_info("duration", self._format_time(self.duration))
            elif prop == "pause":
                self.play_button.configure(text="▶" if data else "Ⅱ")
                self._set_playback_state("paused" if data else "playing")
            elif prop == "track-list":
                self.root.after(80, self._refresh_tracks)
            elif prop == "volume" and isinstance(data, (int, float)):
                if not self.volume_scale.instate(["pressed"]):
                    self.volume_var.set(engine_volume_to_slider(float(data)))
                    if hasattr(self, "volume_db_label"):
                        self.volume_db_label.configure(text=volume_db_text(float(data)))
            elif prop == "video-params" and isinstance(data, dict):
                w, h = data.get("w"), data.get("h")
                if w and h:
                    self._update_info("resolution", f"{w} × {h}")
                    self._update_info("codec", data.get("pixelformat", "Video"))
                    self.hdr_badge.configure(text="HDR" if str(data.get("primaries", "")).lower() in {"bt.2020", "bt.2020nc"} else "SDR", fg=CYAN)
            elif prop == "estimated-vf-fps" and isinstance(data, (int, float)):
                self._update_info("fps", f"{data:.2f}")
                self.fps_badge.configure(text=f"FPS {data:.0f}")
            elif prop == "hwdec-current":
                self._update_info("hwdec", str(data or "—"))
                self.hw_badge.configure(text=f"HWDEC {str(data or 'OFF').upper()[:10]}")
            elif prop == "decoder-frame-drop-count":
                self._update_info("drops", str(data if data is not None else 0))
            elif prop == "cache-buffering-state" and isinstance(data, (int, float)):
                if float(data) < 100.0:
                    self._set_playback_state("buffering", detail=f"BUFFERING  ·  {float(data):.0f}%")
                elif self._playback_state == "buffering":
                    self._set_playback_state("playing", force=True)
        elif name == "loading":
            self._set_playback_state("buffering", force=True, detail="BUFFERING")
        elif name == "file-loaded":
            self.inspector_status.configure(text="LIVE", fg=GREEN)
            paused = bool(self.player.get_property("pause", False)) if self.player else False
            self._set_playback_state("paused" if paused else "playing", force=True)
            self.root.after(120, self._refresh_tracks)
            self.root.after(180, self._restore_resume_position)
        elif name == "end-file":
            self.inspector_status.configure(text="READY", fg=GREEN)
            reason = event.get("reason")
            if reason == "eof":
                if self.current_index + 1 < len(self.queue):
                    self.next_item()
                else:
                    self.position = self.duration
                    self.play_button.configure(text="▶")
                    self._set_playback_state("paused", force=True, detail="PLAYBACK COMPLETE")
            elif reason == "error":
                self._set_playback_state("error", force=True, detail="DECODE ERROR · SEE LOCAL LOG")
        elif name == "playback-restart":
            self._set_playback_state("playing")

    def _restore_resume_position(self) -> None:
        if self._resume_pending > 2.0 and self.player:
            self.player.command(["seek", self._resume_pending, "absolute"])
            self._resume_pending = 0.0

    def _update_info(self, key: str, value: str) -> None:
        if key in self.info_vars:
            self.info_vars[key].set(value)

    # ---------- command palette ----------
    def _set_player_property(self, name: str, value: Any, label: str | None = None) -> None:
        if self.player and self.player.running:
            response = self.player.set_property(name, value, wait=True)
            if response and response.get("error") not in (None, "success"):
                self.detail_text.configure(text=f"COMMAND FAILED · {name}", fg=RED)
                return
        self.detail_text.configure(text=(label or f"{name} · {value}").upper()[:46], fg=CYAN)

    def _set_playback_speed(self, speed: float) -> None:
        self.speed_var.set(f"{speed:g}×")
        self.settings.set("speed", speed)
        self._set_player_property("speed", speed, f"Playback speed · {speed:g}×")

    def _set_aspect_ratio(self, ratio: float | None) -> None:
        self._set_player_property("video-aspect-override", "no" if ratio is None else ratio, "Aspect ratio · source" if ratio is None else f"Aspect ratio · {ratio:.3g}:1")

    def _set_zoom_factor(self, zoom: float) -> None:
        self._set_player_property("video-zoom", zoom, f"Video zoom · {zoom:.2g}×")

    def _set_rotation(self, degrees: int) -> None:
        self._set_player_property("video-rotate", degrees, f"Video rotation · {degrees}°")

    def _set_video_sync(self, mode: str) -> None:
        self._set_player_property("video-sync", mode, f"Video sync · {mode}")

    def _adjust_subtitle_delay(self, delta: float) -> None:
        current = float(self.player.get_property("sub-delay", 0.0) or 0.0) if self.player else 0.0
        self._set_player_property("sub-delay", round(current + delta, 3), f"Subtitle delay · {current + delta:+.2f}s")

    def _adjust_audio_delay_step(self, delta: float) -> None:
        current = float(self.player.get_property("audio-delay", 0.0) or 0.0) if self.player else 0.0
        self._set_audio_delay(current + delta)
        self.detail_text.configure(text=f"AUDIO DELAY · {current + delta:+.2f}s", fg=CYAN)

    def _toggle_subtitles(self) -> None:
        visible = bool(self.player.get_property("sub-visibility", True)) if self.player else False
        self._set_player_property("sub-visibility", not visible, "Subtitles shown" if not visible else "Subtitles hidden")

    def _cinema_mode(self) -> None:
        if self.inspector_visible:
            self.toggle_inspector()
        if self.queue_visible:
            self.toggle_queue_drawer()
        self.toggle_fullscreen()

    def _capture_workspace_preset(self) -> dict[str, Any]:
        return {
            "schema": "noi.workspace-preset.v1",
            "workspace": str(getattr(self, "_header_nav_active", "PLAYER")),
            "inspector_page": str(getattr(self, "_last_inspector_page_key", "IMAGE")),
            "inspector_visible": bool(self.inspector_visible),
            "auto_hide_ui": bool(self.settings.get("auto_hide_ui", True)),
            "reduced_motion": bool(self._reduced_motion),
            "high_contrast": bool(self._high_contrast),
        }

    def _save_workspace_preset(self) -> None:
        name = simpledialog.askstring(
            "Save workspace",
            "Name this workspace preset:",
            parent=self.root,
        )
        if not name:
            return
        clean = " ".join(str(name).split())[:48]
        if not clean:
            return
        presets = self.settings.get("workspace_presets", {})
        presets = dict(presets) if isinstance(presets, dict) else {}
        presets[clean] = self._capture_workspace_preset()
        self.settings.set("workspace_presets", presets)
        self.settings.save()
        self._show_osd(f"WORKSPACE SAVED  ·  {clean}", kind="success")

    def _load_workspace_preset(self, name: str) -> None:
        presets = self.settings.get("workspace_presets", {})
        preset_data = presets.get(name) if isinstance(presets, dict) else None
        if not isinstance(preset_data, dict) or preset_data.get("schema") != "noi.workspace-preset.v1":
            self._show_osd(f"WORKSPACE PRESET UNAVAILABLE  ·  {name}", kind="warning")
            return
        workspace = str(preset_data.get("workspace", "PLAYER")).upper()
        valid_workspaces = {"PLAYER", "IMAGE", "LOOK", "LENS", "MOTION", "TOOLS"}
        if workspace not in valid_workspaces:
            workspace = "PLAYER"
        page_key = str(preset_data.get("inspector_page", "IMAGE")).upper()
        page_map = {
            "IMAGE": self.picture_tab,
            "LOOK": self.look_tab,
            "LENS": self.optics_tab,
            "MOTION": self.motion_tab,
            "TOOLS": self.more_tab,
            "MODS": self.mods_tab,
            "REVIEW": self.study_tab,
            "TRACKS": self.audio_tab,
            "SYSTEM": self.ecosystem_tab,
            "INFO": self.info_tab,
        }
        page = page_map.get(page_key, self.picture_tab)
        self._header_nav_active = workspace
        self._mark_header_nav(workspace)
        self.queue_visible = False
        self.queue_action.set_active(False)
        self.inspector_visible = bool(preset_data.get("inspector_visible", workspace != "PLAYER"))
        if self.inspector_visible:
            if page in (self.mods_tab, self.study_tab, self.audio_tab, self.ecosystem_tab, self.info_tab):
                self._show_inspector_page(self.more_tab)
                self.more_tabs.select(page)
            else:
                self._show_inspector_page(page)
            self._last_inspector_page_key = page_key
        self.inspector_toggle.set_active(self.inspector_visible)
        self._layout_main_drawers()
        auto_hide = bool(preset_data.get("auto_hide_ui", True))
        self.settings.set("auto_hide_ui", auto_hide)
        self.settings.save()
        self._on_user_activity()
        self._show_osd(f"WORKSPACE  ·  {name}", kind="success")

    def _apply_builtin_workspace(self, name: str) -> None:
        presets = {
            "Cinema": {"workspace": "PLAYER", "inspector_page": "IMAGE", "inspector_visible": False, "auto_hide_ui": True},
            "Picture": {"workspace": "IMAGE", "inspector_page": "IMAGE", "inspector_visible": True, "auto_hide_ui": False},
            "Lookdev": {"workspace": "LOOK", "inspector_page": "LOOK", "inspector_visible": True, "auto_hide_ui": False},
            "Review": {"workspace": "TOOLS", "inspector_page": "REVIEW", "inspector_visible": True, "auto_hide_ui": False},
            "Monitoring": {"workspace": "TOOLS", "inspector_page": "SYSTEM", "inspector_visible": True, "auto_hide_ui": False},
        }
        selection = presets.get(name)
        if selection is None:
            return
        self.settings.set("workspace_presets", {
            **(self.settings.get("workspace_presets", {}) if isinstance(self.settings.get("workspace_presets", {}), dict) else {}),
            name: {"schema": "noi.workspace-preset.v1", **selection,
                   "reduced_motion": self._reduced_motion, "high_contrast": self._high_contrast},
        })
        self.settings.save()
        self._load_workspace_preset(name)

    def _record_recent_tool(self, label: str) -> None:
        recent = remember_recent(self.settings.get("recent_tools", []), label, limit=3)
        self.settings.set("recent_tools", recent)
        self.settings.save()

    def _build_command_deck(self) -> list[tuple[str, Any]]:
        commands: list[tuple[str, Any]] = [
            ("[MEDIA] Open files", self.open_files),
            ("[MEDIA] Open stream URL", self.open_url),
            ("[MEDIA] Add to queue", self.open_files),
            ("[MEDIA] Clear queue", self.clear_queue),
            ("[MEDIA] Show queue", self.toggle_queue_drawer),
            ("[MEDIA] Toggle fullscreen", self.toggle_fullscreen),
            ("[MEDIA] Cinema mode", self._cinema_mode),
            ("[MEDIA] Toggle inspector", self.toggle_inspector),
            ("[PLAYBACK] Play / Pause", self.toggle_pause),
            ("[PLAYBACK] Previous item", self.previous_item),
            ("[PLAYBACK] Next item", self.next_item),
            ("[PLAYBACK] A–B loop", self.toggle_ab_loop),
            ("[PLAYBACK] Screenshot", self.screenshot),
            ("[PLAYBACK] Stop playback", lambda: self.command(["stop"])),
            ("[PLAYBACK] Mute / Unmute", self.toggle_mute),
            ("[PLAYBACK] Toggle subtitles", self._toggle_subtitles),
            ("[PLAYBACK] Add subtitle file", self.add_subtitle),
            ("[PICTURE] Reset all picture settings", self.reset_picture),
            ("[PICTURE] Apply picture preset", self._apply_preset),
            ("[PICTURE] Reset LUT", self._clear_lut),
            ("[PICTURE] Apply selected LUT", self._apply_lut),
            ("[PICTURE] Enable shader stack", self._apply_shader_stack),
            ("[PICTURE] Clear shader stack", self._clear_shader_stack),
            ("[PICTURE] Apply focus assist", self._apply_focus_assist),
            ("[PICTURE] Clear optical profile", self._clear_lens),
            ("[PICTURE] Apply optical profile", self._apply_lens),
            ("[MOTION] Apply smart scaler", self._apply_upscale),
            ("[MOTION] Apply deinterlacing", self._apply_deinterlace),
            ("[MOTION] Apply color pipeline", self._apply_color_mode),
            ("[MOTION] Toggle frame interpolation", self._toggle_interpolation),
            ("[MOTION] Reset motion settings", self._reset_motion),
            ("[A/V] Tracks and sync", lambda: self._activate_inspector_tab(self.audio_tab)),
            ("[MODS] Open mod manager", lambda: self._activate_inspector_tab(self.mods_tab)),
            ("[MODS] Import user mod", self._import_mod_package),
            ("[MODS] Apply selected mod", self._apply_selected_mod),
            ("[MODS] Clear active mod", self._clear_active_mod),
            ("[REVIEW] Mark current frame", self._add_study_marker),
            ("[REVIEW] Export frame markers", self._export_study_markers),
            ("[SYSTEM] Refresh ecosystem status", self._refresh_ecosystem),
            ("[SYSTEM] Export ecosystem report", self._export_ecosystem_report),
            ("[SYSTEM] Media information", lambda: self._activate_inspector_tab(self.info_tab)),
            ("[WORKSPACE] Save current preset…", self._save_workspace_preset),
            ("[WORKSPACE] Built-in · Cinema", lambda: self._apply_builtin_workspace("Cinema")),
            ("[WORKSPACE] Built-in · Picture", lambda: self._apply_builtin_workspace("Picture")),
            ("[WORKSPACE] Built-in · Lookdev", lambda: self._apply_builtin_workspace("Lookdev")),
            ("[WORKSPACE] Built-in · Review", lambda: self._apply_builtin_workspace("Review")),
            ("[WORKSPACE] Built-in · Monitoring", lambda: self._apply_builtin_workspace("Monitoring")),
        ]

        for seconds in (1, 2, 5, 10, 15, 30, 60, 120):
            commands.append((f"[SEEK] Back {seconds} seconds", lambda value=seconds: self.command(["seek", -value, "relative"])))
            commands.append((f"[SEEK] Forward {seconds} seconds", lambda value=seconds: self.command(["seek", value, "relative"])))
        for speed in (0.25, 0.5, 0.75, 1.0, 1.25, 1.5, 1.75, 2.0, 2.5, 3.0, 4.0):
            commands.append((f"[SPEED] Set {speed:g}×", lambda value=speed: self._set_playback_speed(value)))
        for label, ratio in (("Source / Auto", None), ("16:9 Widescreen", 16 / 9), ("21:9 Ultra-wide", 21 / 9), ("2.39:1 CinemaScope", 2.39), ("4:3 Classic", 4 / 3), ("1:1 Square", 1.0), ("9:16 Vertical", 9 / 16)):
            commands.append((f"[FRAME] Aspect · {label}", lambda value=ratio: self._set_aspect_ratio(value)))
        for zoom in (0.0, 0.25, 0.5, 0.75, 1.0, 1.5, 2.0):
            label = "Fit" if zoom == 0 else f"{zoom:g}×"
            commands.append((f"[FRAME] Zoom · {label}", lambda value=zoom: self._set_zoom_factor(value)))
        for angle in (0, 90, 180, 270):
            commands.append((f"[FRAME] Rotate · {angle}°", lambda value=angle: self._set_rotation(value)))
        for mode in ("audio", "display-resample", "display-resample-vdrop", "display-vdrop"):
            commands.append((f"[SYNC] Video sync · {mode}", lambda value=mode: self._set_video_sync(value)))
        for delta in (-1.0, -0.5, -0.1, 0.1, 0.5, 1.0):
            label = f"{delta:+.1f}s"
            commands.append((f"[SUBTITLES] Delay {label}", lambda value=delta: self._adjust_subtitle_delay(value)))
            commands.append((f"[A/V] Audio clock offset {label}", lambda value=delta: self._adjust_audio_delay_step(value)))
        for value in (0, 25, 50, 70, 85, 100, 115, 130):
            commands.append((f"[PLAYBACK] Volume · {value}%", lambda volume=value: self._change_volume_to(volume)))
        for mode in ("auto-safe", "auto", "no", "d3d11va", "videotoolbox", "vaapi", "vulkan", "nvdec", "dxva2"):
            commands.append((f"[HARDWARE] Decoder · {mode}", lambda value=mode: self._select_hwdec(value)))
        for title, widget in (("Image controls", self.picture_tab), ("LUT and shader library", self.look_tab), ("Lens and focus tools", self.optics_tab), ("Motion and upscaling", self.motion_tab), ("User mods", self.mods_tab), ("Frame review", self.study_tab), ("Tracks and A/V sync", self.audio_tab), ("System diagnostics", self.ecosystem_tab), ("Stream information", self.info_tab)):
            commands.append((f"[WORKSPACE] {title}", lambda page=widget: self._activate_inspector_tab(page)))
        for profile in ("Source", "Cinema", "Anime", "Sport", "Night"):
            commands.append((f"[PRESET] Picture · {profile}", lambda value=profile: self._apply_named_picture_preset(value)))
        saved_workspaces = self.settings.get("workspace_presets", {})
        if isinstance(saved_workspaces, dict):
            for workspace_name in sorted(saved_workspaces, key=str.casefold):
                if workspace_name not in {"Cinema", "Picture", "Lookdev", "Review", "Monitoring"}:
                    commands.append((f"[WORKSPACE] Load · {workspace_name}", lambda value=workspace_name: self._load_workspace_preset(value)))
        for category in list_categories():
            commands.append((f"[LUT CATEGORY] {category}", lambda value=category: self._select_lut_category(value)))
            for lut_name in list_luts(category):
                commands.append((f"[LUT] {category} · {lut_name}", lambda cat=category, name=lut_name: self._select_and_apply_lut(cat, name)))
        for lens_name in LENS_PROFILES:
            commands.append((f"[OPTICS] {lens_name}", lambda value=lens_name: self._select_and_apply_lens(value)))
        for upscale_name in UPSCALE_PROFILES:
            commands.append((f"[UPSCALE] {upscale_name}", lambda value=upscale_name: self._select_and_apply_upscale(value)))
        for deinterlace_name in DEINTERLACE_PROFILES:
            commands.append((f"[DEINTERLACE] {deinterlace_name}", lambda value=deinterlace_name: self._select_and_apply_deinterlace(value)))
        for color_name in COLOR_MODES:
            commands.append((f"[COLOR] {color_name}", lambda value=color_name: self._select_and_apply_color(value)))
        for focus_name in ("Off", "Smart", "Low", "Standard", "Strong"):
            commands.append((f"[FOCUS] {focus_name}", lambda value=focus_name: self._select_and_apply_focus(value)))
        for index, mod in enumerate(self.mods_cache):
            commands.append((f"[MOD] {mod.name}", lambda idx=index: self._apply_mod_by_index(idx)))
        for filename in self.shader_vars:
            commands.append((f"[SHADER] Toggle {filename}", lambda name=filename: self._toggle_shader(name)))
        commands.append(("[ACCESSIBILITY] Toggle reduced motion", self.toggle_reduced_motion))
        commands.append(("[ACCESSIBILITY] Toggle high contrast (restart to apply)", self.toggle_high_contrast))
        commands.append(("[VIEW] Toggle automatic control hiding", self.toggle_auto_hide))
        return commands

    def toggle_frame_counter(self) -> None:
        """Show/hide a factual source frame index in the metadata overlay."""
        self.frame_counter_enabled = not self.frame_counter_enabled
        self.settings.set("frame_counter_enabled", self.frame_counter_enabled)
        self.settings.save()
        if self.frame_counter_enabled:
            self.frame_counter_label.grid()
            self._refresh_frame_counter()
            self._show_osd("SOURCE FRAME COUNTER ON", kind="success")
        else:
            self.frame_counter_label.grid_remove()
            self._show_osd("SOURCE FRAME COUNTER OFF", kind="info")
        self._record_recent_tool("[VIEW] Toggle source frame counter")

    def _refresh_frame_counter(self) -> None:
        if not self.frame_counter_enabled or not hasattr(self, "frame_counter_label"):
            return
        self.frame_counter_label.configure(
            text=format_frame_counter(self.position, self.duration, self._source_fps())
        )

    def _change_volume_to(self, value: float) -> None:
        self.volume_var.set(float(value))
        self._volume_changed(str(value))

    def _select_hwdec(self, value: str) -> None:
        self.hwdec_var.set(value)
        self._set_hwdec()

    def _apply_named_picture_preset(self, name: str) -> None:
        self.preset_var.set(name)
        self._apply_preset()
        self._activate_inspector_tab(self.picture_tab)

    def _select_lut_category(self, category: str) -> None:
        self.lut_category_var.set(category)
        self._on_lut_category_changed()
        self._activate_inspector_tab(self.look_tab)

    def _select_and_apply_lut(self, category: str, name: str) -> None:
        self.lut_category_var.set(category)
        self._on_lut_category_changed()
        self.lut_var.set(name)
        self._update_lut_description()
        self._apply_lut()
        self._activate_inspector_tab(self.look_tab)

    def _select_and_apply_lens(self, name: str) -> None:
        self.lens_var.set(name)
        self._apply_lens()
        self._activate_inspector_tab(self.optics_tab)

    def _select_and_apply_upscale(self, name: str) -> None:
        self.upscale_var.set(name)
        self._apply_upscale()
        self._activate_inspector_tab(self.motion_tab)

    def _select_and_apply_deinterlace(self, name: str) -> None:
        self.deinterlace_var.set(name)
        self._apply_deinterlace()
        self._activate_inspector_tab(self.motion_tab)

    def _select_and_apply_color(self, name: str) -> None:
        self.color_mode_var.set(name)
        self._apply_color_mode()
        self._activate_inspector_tab(self.motion_tab)

    def _select_and_apply_focus(self, name: str) -> None:
        self.focus_var.set(name)
        self._apply_focus_assist()
        self._activate_inspector_tab(self.optics_tab)

    def _apply_mod_by_index(self, index: int) -> None:
        if index < 0 or index >= len(self.mods_cache):
            return
        self.mods_list.selection_clear(0, "end")
        self.mods_list.selection_set(index)
        self._apply_selected_mod()
        self._activate_inspector_tab(self.mods_tab)

    def _toggle_shader(self, filename: str) -> None:
        variable = self.shader_vars.get(filename)
        if variable is None:
            return
        variable.set(not variable.get())
        self._apply_shader_stack()
        self._activate_inspector_tab(self.look_tab)

    def open_command_palette(self) -> None:
        commands = self._build_command_deck()
        command_by_label = {label: callback for label, callback in commands}
        recent_labels = [
            label for label in self.settings.get("recent_tools", [])
            if isinstance(label, str) and label in command_by_label
        ]
        dialog = tk.Toplevel(self.root)
        dialog.title(f"Noi Command Deck · {len(commands)} actions")
        dialog.configure(bg=PANEL)
        dialog.transient(self.root)
        width = min(self._px(820), max(self._px(560), int(self.root.winfo_width() * 0.62)))
        height = min(self._px(760), max(self._px(500), int(self.root.winfo_height() * 0.72)))
        x = self.root.winfo_rootx() + max(0, (self.root.winfo_width() - width) // 2)
        y = self.root.winfo_rooty() + max(0, (self.root.winfo_height() - height) // 2)
        dialog.geometry(f"{width}x{height}+{x}+{y}")
        dialog.grab_set()
        tk.Label(dialog, text=f"COMMAND DECK   /   {len(commands)} ACTIONS", bg=PANEL, fg=ACCENT, font=("Consolas", 9, "bold")).pack(anchor="w", padx=self._px(18), pady=(self._px(16), self._px(8)))
        entry = tk.Entry(dialog, bg=PANEL_ALT, fg=TEXT, insertbackground=CYAN, relief="flat", font=("Segoe UI", 13), highlightthickness=1, highlightbackground=LINE, highlightcolor=CYAN)
        entry.pack(fill="x", padx=self._px(16), pady=(0, self._px(9)), ipady=self._px(10))
        count_label = tk.Label(dialog, text="TYPE TO FILTER · ENTER TO RUN · ESC TO CLOSE", bg=PANEL, fg=MUTED, font=("Consolas", 8))
        count_label.pack(anchor="w", padx=self._px(18), pady=(0, self._px(6)))
        listing = tk.Listbox(dialog, bg=PANEL, fg=TEXT, selectbackground="#3E370D", selectforeground=TEXT, relief="flat", highlightthickness=0, font=("Segoe UI", 10), activestyle="none", exportselection=False)
        listing.pack(fill="both", expand=True, padx=self._px(16), pady=(0, self._px(16)))
        visible: list[tuple[str, Any]] = []

        def refresh(_event=None) -> None:
            query = entry.get().casefold().strip()
            visible.clear()
            listing.delete(0, "end")
            if not query:
                # The last three actions appear first, but remain in the full list too.
                for label in recent_labels:
                    visible.append((label, command_by_label[label]))
                    listing.insert("end", f"★  {label}")
                for item in commands:
                    if item[0] not in recent_labels:
                        visible.append(item)
                        listing.insert("end", item[0])
            else:
                ranked = rank_fuzzy(query, (item[0] for item in commands))
                for match in ranked:
                    item = (match.label, command_by_label[match.label])
                    visible.append(item)
                    listing.insert("end", match.label)
            if listing.size():
                listing.selection_set(0)
            if query:
                count_label.configure(text=f"{len(visible)} FUZZY MATCHES   ·   {len(commands)} AVAILABLE   ·   ENTER RUNS")
            else:
                count_label.configure(text=f"RECENT {len(recent_labels)}   ·   {len(commands)} ACTIONS   ·   TYPE TO SEARCH")

        def run(_event=None) -> str:
            selection = listing.curselection()
            if not selection:
                return "break"
            label, callback = visible[selection[0]]
            self._record_recent_tool(label)
            dialog.destroy()
            callback()
            return "break"

        def move_selection(delta: int) -> str:
            if not listing.size():
                return "break"
            current = listing.curselection()[0] if listing.curselection() else 0
            target = max(0, min(listing.size() - 1, current + delta))
            listing.selection_clear(0, "end")
            listing.selection_set(target)
            listing.see(target)
            return "break"

        entry.bind("<KeyRelease>", refresh)
        entry.bind("<Return>", run)
        entry.bind("<Down>", lambda _e: move_selection(1))
        entry.bind("<Up>", lambda _e: move_selection(-1))
        entry.bind("<Escape>", lambda _e: dialog.destroy())
        listing.bind("<Double-Button-1>", run)
        listing.bind("<Return>", run)
        refresh()
        entry.focus_set()

    def toggle_inspector(self) -> None:
        opening = not self.inspector_visible
        if opening and self.queue_visible:
            self.queue_visible = False
            self.queue_action.set_active(False)
        self.inspector_visible = opening
        self._layout_main_drawers()
        self.inspector_toggle.set_active(self.inspector_visible)
        self._on_user_activity()

    # ---------- shortcuts and shutdown ----------
    def _bind_keys(self) -> None:
        self.root.bind("<Control-o>", lambda _e: self._hotkey("CTRL+O", "OPEN MEDIA", self.open_files))
        self.root.bind("<Control-u>", lambda _e: self._hotkey("CTRL+U", "OPEN STREAM", self.open_url))
        self.root.bind("<Control-k>", lambda _e: self._hotkey("CTRL+K", "COMMAND DECK", self.open_command_palette))
        self.root.bind("<KeyPress-q>", lambda _e: self._hotkey("Q", "PLAYBACK QUEUE", self.toggle_queue_drawer))
        self.root.bind("<Control-Shift-s>", lambda _e: self._hotkey("CTRL+SHIFT+S", "ADD SUBTITLES", self.add_subtitle))
        self.root.bind("<Control-Shift-f>", lambda _e: self._hotkey("CTRL+SHIFT+F", "FRAME COUNTER", self.toggle_frame_counter))
        self.root.bind("<space>", lambda _e: self._hotkey("SPACE", "PLAY / PAUSE", self.toggle_pause))
        self.root.bind("<KeyPress-k>", lambda event: None if (event.state & 0x4) else self._hotkey("K", "PLAY / PAUSE", self.toggle_pause))
        self.root.bind("<KeyPress-f>", lambda _e: self._hotkey("F", "FULLSCREEN", self.toggle_fullscreen))
        self.root.bind("<KeyPress-m>", lambda _e: self._hotkey("M", "MUTE", self.toggle_mute))
        self.root.bind("<Escape>", self._escape_fullscreen)
        self.root.bind("<KeyPress-i>", lambda _e: self._hotkey("I", "TOGGLE INSPECTOR", self.toggle_inspector))
        self.root.bind("<KeyPress-s>", lambda _e: self._hotkey("S", "SCREENSHOT", self.screenshot))
        self.root.bind("<KeyPress-comma>", lambda _e: self._hotkey(",", "PREVIOUS FRAME", lambda: self.command(["frame-back-step"])))
        self.root.bind("<KeyPress-period>", lambda _e: self._hotkey(".", "NEXT FRAME", lambda: self.command(["frame-step"])))
        self.root.bind("<KeyPress-Left>", lambda _e: self._hotkey("←", "SEEK −5 S", lambda: self.command(["seek", -5, "relative"])))
        self.root.bind("<KeyPress-Right>", lambda _e: self._hotkey("→", "SEEK +5 S", lambda: self.command(["seek", 5, "relative"])))
        self.root.bind("<KeyPress-j>", lambda _e: self._hotkey("J", "SEEK −10 S", lambda: self.command(["seek", -10, "relative"])))
        self.root.bind("<KeyPress-l>", lambda _e: self._hotkey("L", "SEEK +10 S", lambda: self.command(["seek", 10, "relative"])))
        self.root.bind("<KeyPress-bracketleft>", lambda _e: self._hotkey("[", "VOLUME −", lambda: self._change_volume(-5)))
        self.root.bind("<KeyPress-bracketright>", lambda _e: self._hotkey("]", "VOLUME +", lambda: self._change_volume(5)))
        self.root.bind("<KeyPress-n>", lambda _e: self._hotkey("N", "NEXT ITEM", self.next_item))
        self.root.bind("<KeyPress-p>", lambda _e: self._hotkey("P", "PREVIOUS ITEM", self.previous_item))
        self.root.bind_all("<Tab>", lambda event: self._focus_step(event, 1), add="+")
        self.root.bind_all("<Shift-Tab>", lambda event: self._focus_step(event, -1), add="+")

    def _hotkey(self, key: str, label: str, callback) -> str:
        callback()
        # The OSD always names the shortcut that was pressed, including transport keys.
        self._show_osd(f"{key}  ·  {label}", kind="info", lifetime_ms=1500)
        self._on_user_activity()
        return "break"

    def _focus_step(self, event, direction: int) -> str:
        widget = event.widget
        if isinstance(widget, (tk.Entry, tk.Text, ttk.Entry, ttk.Combobox)):
            return "break" if widget.winfo_class() == "TCombobox" else None
        order = [
            getattr(self, "play_button", None), getattr(self, "timeline", None),
            getattr(self, "volume_scale", None), getattr(self, "mute_button", None),
            getattr(self, "inspector_toggle", None), getattr(self, "fullscreen_toggle", None),
        ]
        order = [item for item in order if item is not None and item.winfo_exists()]
        if not order:
            return "break"
        current = self.root.focus_get()
        try:
            index = order.index(current)
        except ValueError:
            index = -1 if direction > 0 else 0
        target = order[(index + direction) % len(order)]
        target.focus_set()
        self._show_osd(f"FOCUS  ·  {target.winfo_class().upper()}", lifetime_ms=700)
        return "break"

    def _source_fps(self) -> float | None:
        if not self.current_media_info or self.current_media_info.fps in {None, "", "—"}:
            return None
        try:
            return float(self.current_media_info.fps)
        except (TypeError, ValueError):
            return None

    def _detect_high_contrast(self) -> bool:
        configured = os.environ.get("NOI_HIGH_CONTRAST", "").strip().lower()
        if configured in {"1", "true", "yes", "on"}:
            return True
        if configured in {"0", "false", "no", "off"}:
            return False
        saved = self.settings.get("high_contrast", None)
        if saved is not None:
            return bool(saved)
        try:
            import ctypes
            if os.name == "nt":
                class HighContrast(ctypes.Structure):
                    _fields_ = [("cbSize", ctypes.c_uint), ("dwFlags", ctypes.c_uint),
                                ("lpszDefaultScheme", ctypes.c_wchar_p)]
                value = HighContrast()
                value.cbSize = ctypes.sizeof(HighContrast)
                if ctypes.windll.user32.SystemParametersInfoW(0x0042, value.cbSize, ctypes.byref(value), 0):
                    return bool(value.dwFlags & 0x00000001)
        except Exception:
            LOG.debug("Could not read OS high-contrast preference", exc_info=True)
        return False

    def _apply_high_contrast_palette(self) -> None:
        if not self._high_contrast:
            return
        global BG, PANEL, PANEL_ALT, PANEL_SOFT, LINE, GLASS_EDGE, GLASS_GLINT
        global TEXT, MUTED, CYAN, VIOLET, AMBER, ACCENT, METAL_GOLD, RED, GREEN, SHADOW, SHADOW_SOFT, VIDEO_BG
        BG = "#000000"
        PANEL = "#050505"
        PANEL_ALT = "#111111"
        PANEL_SOFT = "#222222"
        LINE = "#FFFFFF"
        GLASS_EDGE = "#FFFFFF"
        GLASS_GLINT = "#B7B7B7"
        TEXT = "#FFFFFF"
        MUTED = "#EAEAEA"
        CYAN = "#8CCFFF"
        VIOLET = "#8CCFFF"
        AMBER = "#FFC36B"
        ACCENT = "#FFE2A4"
        METAL_GOLD = "#C5A059"
        RED = "#FF7777"
        GREEN = "#7CFFB2"
        SHADOW = "#000000"
        SHADOW_SOFT = "#000000"
        VIDEO_BG = "#000000"

    def toggle_reduced_motion(self) -> None:
        self._reduced_motion = not self._reduced_motion
        self.settings.set("reduced_motion", self._reduced_motion)
        set_accessibility_preferences(reduced_motion=self._reduced_motion)
        for surface in self._material_surfaces:
            if self._reduced_motion:
                surface.stop()
            else:
                surface.start()
        if self._scope_preview is not None:
            if self._reduced_motion:
                self._scope_preview.stop()
            else:
                self._scope_preview.start()
        if not self._reduced_motion and self._playback_state != "error":
            self.root.after_idle(self._animate_materials)
        self._show_osd("REDUCED MOTION  ·  " + ("ON" if self._reduced_motion else "OFF"), lifetime_ms=1800)

    def toggle_high_contrast(self) -> None:
        self._high_contrast = not self._high_contrast
        self.settings.set("high_contrast", self._high_contrast)
        self._show_osd("HIGH CONTRAST  ·  " + ("ON" if self._high_contrast else "OFF") + "  ·  RESTART TO APPLY", kind="warning", lifetime_ms=2600)

    def toggle_auto_hide(self) -> None:
        enabled = not bool(self.settings.get("auto_hide_ui", True))
        self.settings.set("auto_hide_ui", enabled)
        if enabled:
            self._schedule_chrome_hide()
        else:
            self._cancel_chrome_hide()
            self._set_chrome_visible(True)
        self._show_osd("AUTO-HIDE  ·  " + ("ON" if enabled else "OFF"), lifetime_ms=1500)

    def _detect_reduced_motion(self) -> bool:
        configured = os.environ.get("NOI_REDUCED_MOTION", "").strip().lower()
        if configured in {"1", "true", "yes", "on"}:
            return True
        if configured in {"0", "false", "no", "off"}:
            return False
        saved = self.settings.get("reduced_motion", None)
        if saved is not None:
            return bool(saved)
        try:
            import ctypes
            if os.name == "nt":
                enabled = ctypes.c_int(1)
                # SPI_GETCLIENTAREAANIMATION; false means prefer reduced motion.
                if ctypes.windll.user32.SystemParametersInfoW(0x1042, 0, ctypes.byref(enabled), 0):
                    return not bool(enabled.value)
        except Exception:
            LOG.debug("Could not read OS reduced-motion preference", exc_info=True)
        return False

    def _set_chrome_visible(self, visible: bool) -> None:
        """Toggle Layer_Control; Layer_Base stays full-bleed and the time axis remains live."""
        if not hasattr(self, "header"):
            return
        visible = bool(visible)
        if self._chrome_visible == visible:
            return
        self._chrome_visible = visible

        # Root-level top chrome floats above the video stage instead of taking
        # layout height away from the source image.
        root_overlays = [self.header_shadow, self.header, self.meta_strip]
        # The status line is intentionally suppressed from the normal cinema view;
        # its truthful details surface through OSD and the expandable inspector.
        self.statusbar.place_forget()
        if visible:
            self.header_shadow.place(relx=0, rely=0, relwidth=1, height=self._px(60), y=self._px(4))
            self.header.place(relx=0, rely=0, relwidth=1, height=self._px(60))
            self.meta_strip.place(relx=0, rely=0, y=self._px(61), relwidth=1, height=self._px(36))
            # Main controls float above the frame; advanced functions stay in
            # labelled, optional workspaces and the searchable Command Deck.
            self._sync_contextual_dock()
            self.timeline_bar.place(relx=0, rely=1, anchor="sw", relwidth=1,
                                    height=self._px(44), y=-self._px(76))
            self.transport_shadow.place(relx=0, rely=1, anchor="sw", relwidth=1,
                                        height=self._px(76), y=self._px(4))
            self.transport.place(relx=0, rely=1, anchor="sw", relwidth=1,
                                 height=self._px(76), y=0)
            for widget in root_overlays:
                widget.lift()
            self.transport_shadow.lower(self.transport)
            self.timeline_bar.lift()
            self.transport.lift()
            if hasattr(self, "time_label"):
                self.time_label.grid()
                self.duration_label.grid()
        else:
            for widget in root_overlays:
                widget.place_forget()
            self._sync_contextual_dock()
            self.transport_shadow.place_forget()
            self.transport.place_forget()
            # Keep a 44 × full-width seek target with only a fine line visible.
            self.timeline_bar.place(relx=0, rely=1, anchor="sw", relwidth=1,
                                    height=self._px(44), y=0)
            if hasattr(self, "time_label"):
                self.time_label.grid_remove()
                self.duration_label.grid_remove()
            self.timeline_bar.lift()

        try:
            self.root.configure(cursor="arrow" if visible else "none")
            self.video_stage.configure(cursor="arrow" if visible else "none")
            self.video_frame.configure(cursor="arrow" if visible else "none")
            self.hero_canvas.configure(cursor="arrow" if visible else "none")
        except tk.TclError:
            pass

    def _sync_contextual_dock(self) -> None:
        """Keep the advanced tool shelf collapsed; all tools live in labelled workspaces.

        The former always-on shelf contained sixteen tiny controls and competed
        with the video. Its features remain available in the six concise
        workspaces (IMAGE/LOOK/LENS/MOTION/TOOLS) and through Ctrl+K. The movie
        stays full-bleed while the optional studio drawer floats above it.
        """
        for widget_name in ("studio_dock_shadow", "studio_dock"):
            widget = getattr(self, widget_name, None)
            if widget is not None:
                try:
                    widget.place_forget()
                    widget.grid_remove()
                except tk.TclError:
                    pass

    def _cancel_chrome_hide(self) -> None:
        if self._chrome_hide_job is not None:
            try:
                self.root.after_cancel(self._chrome_hide_job)
            except tk.TclError:
                pass
            self._chrome_hide_job = None

    def _schedule_chrome_hide(self) -> None:
        self._cancel_chrome_hide()
        if not bool(self.settings.get("auto_hide_ui", True)):
            return
        if self._playback_state != "playing":
            return
        if self.inspector_visible or self.queue_visible or self._playback_error_locked:
            return
        delay = int(DESIGN_TOKENS.get("metrics", {}).get("chrome_hide_delay_ms", 2400))
        self._chrome_hide_job = self.root.after(delay, self._hide_chrome_if_idle)

    def _hide_chrome_if_idle(self) -> None:
        self._chrome_hide_job = None
        if self._playback_state == "playing" and not self.inspector_visible and not self.queue_visible and not self._playback_error_locked:
            self._set_chrome_visible(False)

    def _on_user_activity(self, _event=None) -> None:
        if self._closing:
            return
        self._last_activity_at = time.monotonic()
        if not self._chrome_visible:
            self._set_chrome_visible(True)
        self._schedule_chrome_hide()

    def _poll_pointer_activity(self) -> None:
        """Track motion over the native FFplay child window, which bypasses Tk bindings."""
        try:
            x, y = self.root.winfo_pointerxy()
            pointer = (int(x), int(y))
            inside = (self.root.winfo_rootx() <= pointer[0] <= self.root.winfo_rootx() + self.root.winfo_width()
                      and self.root.winfo_rooty() <= pointer[1] <= self.root.winfo_rooty() + self.root.winfo_height())
            if inside and self._last_pointer_xy is not None and pointer != self._last_pointer_xy:
                self._on_user_activity()
            self._last_pointer_xy = pointer
        except tk.TclError:
            return

    def _show_osd(self, message: str, *, kind: str = "info", lifetime_ms: int = 1800) -> None:
        if not hasattr(self, "osd_layer") or self._closing:
            return
        if self._playback_error_locked and kind != "error":
            return
        self._osd_generation += 1
        generation = self._osd_generation
        colors = {"info": CYAN, "success": GREEN, "warning": AMBER, "pending": VIOLET, "error": RED}
        accent = colors.get(kind, CYAN)
        self.osd_layer.configure(highlightbackground=accent)
        self.osd_label.configure(text=str(message)[:72], fg=TEXT)
        self.osd_layer.place(relx=0.5, rely=0.065, anchor="n")
        self.osd_layer.lift()
        if self._osd_hide_job is not None:
            try:
                self.root.after_cancel(self._osd_hide_job)
            except tk.TclError:
                pass
        if kind == "error":
            self._osd_hide_job = None
        else:
            self._osd_hide_job = self.root.after(max(300, int(lifetime_ms)), lambda: self._hide_osd(generation))

    def _hide_osd(self, generation: int) -> None:
        if generation != self._osd_generation:
            return
        self.osd_layer.place_forget()
        self._osd_hide_job = None

    def _clear_osd(self) -> None:
        if self._osd_hide_job is not None:
            try:
                self.root.after_cancel(self._osd_hide_job)
            except tk.TclError:
                pass
        self._osd_hide_job = None
        self._osd_generation += 1
        if hasattr(self, "osd_layer"):
            self.osd_layer.place_forget()

    def _set_playback_state(self, state: str, *, force: bool = False, detail: str | None = None) -> None:
        if not accepts_playback_state(
            self._playback_state, state, error_locked=self._playback_error_locked, force=force
        ):
            return
        previous = self._playback_state
        if previous == state and not force and detail is None:
            return
        if previous == "error" or (previous == "buffering" and state == "playing"):
            self._clear_osd()
        self._playback_state = state
        if state != "error":
            self._playback_error_locked = False
            if previous == "error" or (previous == "buffering" and state == "playing"):
                self._clear_osd()
        if state != "error" and self._playback_error_locked:
            self._playback_error_locked = False
        if state == "error":
            set_accessibility_preferences(motion_suspended=True)
            for surface in self._material_surfaces:
                surface.stop()
            if self._scope_preview is not None:
                self._scope_preview.stop()
        elif previous == "error":
            set_accessibility_preferences(motion_suspended=False)
            if not self._reduced_motion:
                for surface in self._material_surfaces:
                    surface.start()
                if self._scope_preview is not None:
                    self._scope_preview.start()
                self.root.after_idle(self._animate_materials)
        if state == "error":
            self._playback_error_locked = True
            color, fallback = RED, "ERROR"
            self._cancel_chrome_hide()
            self._set_chrome_visible(True)
            self._show_osd(detail or "PLAYBACK ERROR", kind="error", lifetime_ms=6000)
        elif state == "buffering":
            color, fallback = VIOLET, "BUFFERING"
            self._cancel_chrome_hide()
            self._set_chrome_visible(True)
            self._show_osd(detail or "BUFFERING", kind="pending", lifetime_ms=2600)
        elif state == "paused":
            self._playback_error_locked = False
            color, fallback = MUTED, "PAUSED"
            self._cancel_chrome_hide()
            self._set_chrome_visible(True)
            self._show_osd(detail or "PAUSED", kind="info", lifetime_ms=1300)
        else:
            self._playback_error_locked = False
            color, fallback = GREEN, "PLAYING"
            self._schedule_chrome_hide()
        if hasattr(self, "detail_text"):
            self.detail_text.configure(text=(detail or fallback).upper()[:46], fg=color)

    def _change_volume(self, delta: float) -> None:
        value = max(0.0, min(100.0, self.volume_var.get() + delta))
        self.volume_var.set(value)
        self._volume_changed(str(value))

    def _escape_fullscreen(self, _event=None) -> None:
        if self.is_fullscreen:
            self.is_fullscreen = False
            self.root.attributes("-fullscreen", False)

    def _resize_video_surface(self, _event=None) -> None:
        """Fit the source display aspect inside the full-bleed base without cropping."""
        if not hasattr(self, "video_stage") or not hasattr(self, "video_frame"):
            return
        stage_width = max(1, self.video_stage.winfo_width())
        stage_height = max(1, self.video_stage.winfo_height())
        aspect = 16.0 / 9.0
        if self.current_media_info and self.current_media_info.display_aspect:
            candidate = float(self.current_media_info.display_aspect)
            if 0.25 <= candidate <= 5.0:
                aspect = candidate
        if stage_width / stage_height > aspect:
            height = stage_height
            width = max(1, int(round(height * aspect)))
        else:
            width = stage_width
            height = max(1, int(round(width / aspect)))
        x = (stage_width - width) // 2
        y = (stage_height - height) // 2
        if hasattr(self, "video_shadow"):
            self.video_shadow.place(x=x + self._px(4), y=y + self._px(5),
                                    width=width, height=height)
        self.video_frame.place(x=x, y=y, width=width, height=height)
        if self.player and self.player.running:
            self.player.set_viewport_size(width, height)

    def close(self) -> None:
        if self._closing:
            return
        self._closing = True
        if self._scope_preview is not None:
            self._scope_preview.stop()
        for surface in self._material_surfaces:
            surface.stop()
        try:
            if self.player and self.player.running:
                self.settings.set("last_file", self.current_path)
                self.settings.set("last_position", float(self.player.get_property("time-pos", 0.0) or 0.0))
                self.settings.set("volume", slider_to_engine_volume(float(self.volume_var.get())))
                self.settings.set("interpolation", bool(self.interpolation_var.get()))
                self.settings.set("hwdec", self.hwdec_var.get())
                self.settings.set("lut_category", self.lut_category_var.get())
                self.settings.set("lut_name", self.lut_var.get())
                self.settings.set("lens_profile", self.lens_var.get())
                self.settings.set("upscale_profile", self.upscale_var.get())
                self.settings.set("deinterlace_profile", self.deinterlace_var.get())
                self.settings.set("color_mode", self.color_mode_var.get())
                self.settings.set("focus_assist", self.focus_var.get())
                self.settings.set("study_profile", self.study_profile_var.get())
                self.settings.set("window_geometry", self.root.geometry().split("+")[0])
                self.settings.save()
                self.player.stop()
            else:
                self.settings.save()
        except Exception:
            LOG.exception("Error while shutting down Noi")
        self.root.destroy()


def main(argv: list[str] | None = None) -> int:
    argv = list(sys.argv[1:] if argv is None else argv)
    if "--version" in argv:
        print(f"Noi {__version__}")
        return 0
    if "--verify-ui-contract" in argv:
        from .ui_contract import build_ui_contract_receipt
        receipt = build_ui_contract_receipt()
        print(json.dumps(receipt, indent=2, ensure_ascii=False))
        return 0 if receipt["status"] != "FAIL" else 1
    if "--release-check" in argv:
        from .release_gate import build_release_receipt
        receipt = build_release_receipt()
        print(json.dumps(receipt, indent=2, ensure_ascii=False))
        return 0 if receipt["status"] != "FAIL" else 1
    if "--ecosystem-report" in argv:
        print(json.dumps(integration_report(), indent=2, ensure_ascii=False))
        return 0
    if "--studio-plan" in argv:
        from .studio_fabric import build_noi_studio_plan
        print(json.dumps(build_noi_studio_plan(), indent=2, ensure_ascii=False))
        return 0
    if "--feature-catalog" in argv:
        catalog = Path(__file__).resolve().parent / "assets" / "feature_catalog.v1.json"
        print(catalog.read_text(encoding="utf-8"))
        return 0
    if "--self-check" in argv:
        from .lookdev import LUT_CATEGORIES, iter_lut_files, validate_lut_file, available_shaders
        expected = sum(len(items) for items in LUT_CATEGORIES.values())
        lut_files = list(iter_lut_files())
        failures = [str(path) for path in lut_files if not validate_lut_file(path)[0]]
        shaders = available_shaders()
        if len(LUT_CATEGORIES) != 15 or expected != 150 or len(lut_files) != expected or failures or len(shaders) != 12:
            print(json.dumps({"ok": False, "categories": len(LUT_CATEGORIES), "luts": len(lut_files), "invalid_luts": failures[:10], "shaders": len(shaders)}, indent=2))
            return 1
        print(json.dumps({"ok": True, "version": __version__, "categories": len(LUT_CATEGORIES), "luts": len(lut_files), "shaders": len(shaders), "ffplay": find_ffplay() or "not-installed"}, indent=2))
        return 0
    enable_windows_dpi_awareness()
    root = tk.Tk()
    initial_files = [arg for arg in argv if not arg.startswith("-")]
    app = NoiApp(root, initial_files=initial_files)
    root.mainloop()
    return 0
