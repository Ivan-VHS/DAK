"""Pytyliki Processor Engineering Workbench desktop application."""
from __future__ import annotations

import ctypes
import json
import os
from pathlib import Path
import queue
import shutil
import subprocess
import sys
import tempfile
import threading


def _enable_windows_per_monitor_v2() -> None:
    """Set PMv2 before Tk creates an HWND; reject silent system-DPI fallback."""
    if os.name != "nt":
        return
    try:
        user32 = ctypes.WinDLL("user32", use_last_error=True)
        setter = user32.SetProcessDpiAwarenessContext
        setter.argtypes = [ctypes.c_void_p]
        setter.restype = ctypes.c_bool
        if not setter(ctypes.c_void_p(-4)):  # DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
            error = ctypes.get_last_error()
            if error != 5:  # ERROR_ACCESS_DENIED: a manifest or earlier bootstrap set it.
                raise OSError(error, "SetProcessDpiAwarenessContext failed")
    except AttributeError as exc:
        raise RuntimeError("This Windows build requires the Per-Monitor-V2 DPI API.") from exc


_enable_windows_per_monitor_v2()

import tkinter as tk
from tkinter import filedialog, messagebox, simpledialog, ttk
from tkinter.scrolledtext import ScrolledText

from control_center import ControlCenterWindow
from native_theme import palette_for


def _candidate_cli_paths() -> list[Path]:
    candidates: list[Path] = []
    executable_names = (
        "pytyliki-workbench-cli.exe", "pytyliki-workbench-cli",
        "pytyliki.exe", "pytyliki",
    )
    bundle_root = getattr(sys, "_MEIPASS", None)
    if bundle_root:
        candidates.extend(Path(bundle_root) / "bin" / name for name in executable_names)
    executable_dir = Path(sys.executable if getattr(sys, "frozen", False) else __file__).resolve().parent
    candidates.extend(executable_dir / "bin" / name for name in executable_names)
    source_root = Path(__file__).resolve().parents[1]
    candidates.extend(source_root / "build" / "Release" / name for name in executable_names)
    candidates.extend(source_root / "build" / name for name in executable_names)
    return candidates


def find_cli() -> str | None:
    configured = os.environ.get("PYTYLIKI_CLI", "").strip()
    if configured and Path(configured).is_file():
        return configured
    for candidate in _candidate_cli_paths():
        if candidate.is_file():
            return str(candidate)
    return shutil.which("pytyliki-workbench-cli")


def _capability_catalog_path() -> Path | None:
    candidates: list[Path] = []
    bundle_root = getattr(sys, "_MEIPASS", None)
    if bundle_root:
        candidates.append(Path(bundle_root) / "catalogs" / "workbench-capabilities.v1.json")
    source_root = Path(__file__).resolve().parents[1]
    candidates.append(source_root / "catalogs" / "workbench-capabilities.v1.json")
    return next((path for path in candidates if path.is_file()), None)


def format_report_summary(payload: object | None) -> str:
    """Render a compact, evidence-conscious summary from a report envelope."""
    if not isinstance(payload, dict):
        return (
            "This file is not a structured pytyliki.report.v1 JSON record.\n"
            "The original content remains available in the Raw report tab."
        )

    def value_text(value: object) -> str:
        if isinstance(value, bool):
            return "yes" if value else "no"
        if value is None:
            return "not reported"
        if isinstance(value, dict):
            return f"{len(value)} fields"
        if isinstance(value, list):
            return f"{len(value)} items"
        return str(value)

    lines = [
        "PYTYLIKI  /  EVIDENCE SUMMARY",
        "",
        f"Schema: {value_text(payload.get('schema'))}",
        f"Report status: {value_text(payload.get('ok', 'not supplied'))}",
    ]
    for section_name, title in (("profile", "HOST PROFILE"), ("suite", "MEASUREMENT SUITE")):
        section = payload.get(section_name)
        if not isinstance(section, dict):
            continue
        lines.extend(("", title))
        preferred = (
            ("architecture", "Architecture"),
            ("measured_runs", "Measured runs"),
            ("integrity_ok", "Integrity checks"),
        )
        used: set[str] = set()
        for key, label in preferred:
            if key in section:
                lines.append(f"{label}: {value_text(section[key])}")
                used.add(key)
        for key in sorted(section):
            if key in used:
                continue
            item = section[key]
            if isinstance(item, (str, int, float, bool)) or item is None:
                lines.append(f"{key.replace('_', ' ').title()}: {value_text(item)}")
            elif isinstance(item, (dict, list)):
                lines.append(f"{key.replace('_', ' ').title()}: {value_text(item)}")
    if len(lines) == 4:
        lines.extend(("", "No profile or suite section was present in this JSON record."))
    lines.extend(
        (
            "",
            "INTERPRETATION",
            "Facts and measurements belong to this host, build and run.",
            "Compare only compatible workloads and preserve the original receipt.",
            "The report is diagnostic evidence, not a universal hardware ranking.",
        )
    )
    return "\n".join(lines)


_UI_PREFERENCES_VERSION = 1
MIN_REPEAT = 1
DEFAULT_REPEAT = 3
MAX_REPEAT = 10


def _ui_preferences_path() -> Path:
    if os.name == "nt":
        root = Path(os.environ.get("APPDATA", Path.home() / "AppData" / "Roaming"))
    else:
        root = Path(os.environ.get("XDG_CONFIG_HOME", Path.home() / ".config"))
    return root / "Ivan-VHS" / "Pytyliki" / "ui-preferences.json"


def _load_ui_preferences() -> dict[str, object]:
    defaults: dict[str, object] = {"version": _UI_PREFERENCES_VERSION, "theme": "dark", "font_size": 10, "repeat_count": DEFAULT_REPEAT}
    try:
        data = json.loads(_ui_preferences_path().read_text(encoding="utf-8"))
        if not isinstance(data, dict) or data.get("version") != _UI_PREFERENCES_VERSION:
            return defaults
        theme = data.get("theme")
        font_size = data.get("font_size")
        repeat_count = data.get("repeat_count")
        if theme in {"dark", "paper"}:
            defaults["theme"] = theme
        if isinstance(font_size, int) and not isinstance(font_size, bool) and 9 <= font_size <= 16:
            defaults["font_size"] = font_size
        if isinstance(repeat_count, int) and not isinstance(repeat_count, bool) and MIN_REPEAT <= repeat_count <= MAX_REPEAT:
            defaults["repeat_count"] = repeat_count
    except (OSError, json.JSONDecodeError, TypeError, ValueError):
        pass
    return defaults


def _save_ui_preferences(preferences: dict[str, object]) -> bool:
    path = _ui_preferences_path()
    temporary: Path | None = None
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.NamedTemporaryFile(
            mode="w", encoding="utf-8", prefix=".pytyliki-ui-", suffix=".tmp",
            dir=path.parent, delete=False,
        ) as stream:
            temporary = Path(stream.name)
            json.dump(preferences, stream, ensure_ascii=False, indent=2, sort_keys=True)
            stream.write("\n")
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, path)
        temporary = None
        return True
    except OSError:
        return False
    finally:
        if temporary is not None:
            try:
                temporary.unlink(missing_ok=True)
            except OSError:
                pass


class PytylikiWorkbench(tk.Tk):
    """Single-window workbench with seven in-window work areas."""

    def __init__(self) -> None:
        _set_windows_dpi_awareness()
        super().__init__()
        self.title("Pytyliki Processor Engineering Workbench")
        screen_width = self.winfo_screenwidth()
        screen_height = self.winfo_screenheight()
        target_width = min(
            1600,
            int(screen_width * 0.94),
            int(screen_height * 0.90 * 16 / 9),
        )
        target_width = max(800, target_width)
        target_height = round(target_width * 9 / 16)
        minimum_width = min(960, target_width)
        minimum_height = round(minimum_width * 9 / 16)
        left = max(0, (screen_width - target_width) // 2)
        top = max(0, (screen_height - target_height) // 2)
        self.geometry(f"{target_width}x{target_height}+{left}+{top}")
        self.minsize(minimum_width, minimum_height)
        try:
            self.aspect(16, 9, 16, 9)
        except tk.TclError:
            # Keep the 16:9 launch geometry when the window manager lacks aspect hints.
            pass
        self._ui_preferences = _load_ui_preferences()
        self.repeat_count = int(self._ui_preferences.get("repeat_count", DEFAULT_REPEAT))
        self._font_size = int(self._ui_preferences.get("font_size", 10))
        self._apply_ivhs_theme()
        self._cli = find_cli()
        self._shell_layout = load_workspace_layout(self._cli, 1280)
        self._last_operation = "No measurements yet"
        self._last_report = "No report loaded"
        self._results: queue.Queue[tuple[str, int, str, str]] = queue.Queue()
        self._embedded_results: queue.Queue[tuple[str, object]] = queue.Queue()
        self._busy = False
        self._build_busy = False
        self._build_cancel: threading.Event | None = None
        self._last_json: object | None = None
        self._project_root: Path | None = None
        self._project_manifest: dict | None = None
        self._source_path: Path | None = None
        self._build_report: dict | None = None
        self._build_ui()
        self._build_menu()
        self.bind_all("<Control-k>", self._command_palette_shortcut, add="+")
        self.after(100, self._poll_results)

        if not self._cli:
            self._append_host(
                "Native diagnostics CLI not found. Embedded C project management and external "
                "toolchain builds remain available. Build the native CMake workbench target "
                "to enable host processor inspection and benchmarks.\n"
            )
            self.status.set("CLI НЕ НАЙДЕН · просмотр доступен, запуск отключён")

    def _apply_ivhs_theme(self) -> None:
        """Apply the native IVHS shell tokens without recolouring diagnostic data."""
        palette = palette_for(str(self._ui_preferences.get("theme", "dark")))
        self._palette = palette
        self.configure(background=palette["page"])
        self.option_add("*Font", ("Segoe UI", self._font_size))

        # Tk text surfaces (including ScrolledText) are configured before the
        # widgets are created, so the same opaque surface and selection rules
        # also reach child windows such as the Control Center.
        option_values = {
            "*Text.background": palette["surface"],
            "*Text.foreground": palette["text"],
            "*Text.insertBackground": palette["focus"],
            "*Text.selectBackground": palette["selection"],
            "*Text.selectForeground": palette["selection_text"],
            "*Text.highlightBackground": palette["border"],
            "*Text.highlightColor": palette["focus"],
            "*Listbox.background": palette["surface"],
            "*Listbox.foreground": palette["text"],
            "*Listbox.selectBackground": palette["selection"],
            "*Listbox.selectForeground": palette["selection_text"],
            "*Menu.background": palette["surface"],
            "*Menu.foreground": palette["text"],
            "*Menu.activeBackground": palette["selection"],
            "*Menu.activeForeground": palette["selection_text"],
            "*tearOff": False,
        }
        for option, value in option_values.items():
            self.option_add(option, value)

        style = ttk.Style(self)
        try:
            style.theme_use("clam")
        except tk.TclError:
            pass

        style.configure(
            ".",
            background=palette["surface"],
            foreground=palette["text"],
            font=("Segoe UI", self._font_size),
        )
        style.configure("TFrame", background=palette["surface"])
        style.configure("Page.TFrame", background=palette["page"])
        style.configure("Pane.TFrame", background=palette["surface"])
        style.configure("TLabel", background=palette["surface"], foreground=palette["text"])
        style.configure(
            "Muted.TLabel",
            background=palette["surface"],
            foreground=palette["muted"],
        )
        style.configure(
            "TLabelFrame",
            background=palette["surface"],
            foreground=palette["label_accent"],
            bordercolor=palette["border"],
            padding=(12, 8),
        )
        style.configure(
            "TLabelFrame.Label",
            background=palette["surface"],
            foreground=palette["label_accent"],
        )
        style.configure(
            "TButton",
            background=palette["raised"],
            foreground=palette["text"],
            bordercolor=palette["border"],
            focuscolor=palette["focus"],
            focusthickness=2,
            padding=(14, 10),
        )
        style.map(
            "TButton",
            background=[
                ("disabled", palette["raised"]),
                ("pressed", palette["hover"]),
                ("active", palette["active"]),
            ],
            foreground=[
                ("disabled", palette["disabled"]),
                ("pressed", palette["accent_ink"]),
                ("active", palette["accent"]),
            ],
        )
        style.configure(
            "Accent.TButton",
            background=palette["accent"],
            foreground=palette["accent_ink"],
            bordercolor=palette["accent"],
            focuscolor=palette["focus"],
            focusthickness=2,
            font=("Segoe UI Semibold", self._font_size),
            padding=(15, 10),
        )
        style.map(
            "Accent.TButton",
            background=[
                ("disabled", palette["raised"]),
                ("pressed", palette["hover"]),
                ("active", palette["hover"]),
            ],
            foreground=[
                ("disabled", palette["disabled"]),
                ("!disabled", palette["accent_ink"]),
            ],
        )
        style.configure(
            "TEntry",
            fieldbackground=palette["surface"],
            foreground=palette["text"],
            insertcolor=palette["focus"],
            bordercolor=palette["border"],
            focuscolor=palette["focus"],
            padding=(9, 8),
        )
        style.map(
            "TEntry",
            bordercolor=[("focus", palette["focus"])],
            fieldbackground=[("disabled", palette["raised"])],
        )
        style.configure(
            "TCombobox",
            fieldbackground=palette["surface"],
            background=palette["raised"],
            foreground=palette["text"],
            arrowcolor=palette["text"],
            bordercolor=palette["border"],
            focuscolor=palette["focus"],
            padding=(9, 7),
        )
        style.map(
            "TCombobox",
            fieldbackground=[("readonly", palette["surface"]), ("disabled", palette["raised"])],
            foreground=[("readonly", palette["text"]), ("disabled", palette["disabled"])],
            bordercolor=[("focus", palette["focus"])],
        )
        for control_style in ("TCheckbutton", "TRadiobutton"):
            style.configure(
                control_style,
                background=palette["surface"],
                foreground=palette["text"],
                focuscolor=palette["focus"],
                padding=(4, 4),
            )
            style.map(
                control_style,
                foreground=[
                    ("disabled", palette["disabled"]),
                    ("active", palette["accent"]),
                ],
            )
        style.configure(
            "Treeview",
            background=palette["surface"],
            fieldbackground=palette["surface"],
            foreground=palette["text"],
            bordercolor=palette["border"],
            rowheight=44,
        )
        style.configure(
            "Treeview.Heading",
            background=palette["raised"],
            foreground=palette["secondary"],
            relief="flat",
            padding=(10, 9),
        )
        style.map(
            "Treeview",
            background=[("selected", palette["selection"])],
            foreground=[("selected", palette["selection_text"])],
        )
        style.configure("TNotebook", background=palette["page"], bordercolor=palette["border"])
        style.configure(
            "TNotebook.Tab",
            background=palette["raised"],
            foreground=palette["secondary"],
            padding=(14, 10),
        )
        style.map(
            "TNotebook.Tab",
            background=[("selected", palette["active"]), ("active", palette["raised"])],
            foreground=[("selected", palette["label_accent"]), ("active", palette["text"])],
        )
        style.configure(
            "TScrollbar",
            background=palette["raised"],
            troughcolor=palette["page"],
            bordercolor=palette["border"],
            arrowcolor=palette["text"],
        )
        style.configure(
            "Horizontal.TProgressbar",
            background=palette["accent"],
            troughcolor=palette["raised"],
            thickness=8,
        )
        style.configure(
            "Vertical.TProgressbar",
            background=palette["accent"],
            troughcolor=palette["raised"],
            thickness=8,
        )
        style.configure("TSeparator", background=palette["border"])
        apply_concept_tk(self, style, "chronos")

    def _build_ui(self) -> None:
        root = ttk.Frame(self, padding=14)
        root.pack(fill="both", expand=True)

        heading = ttk.Frame(root)
        heading.pack(fill="x")
        ttk.Label(heading, text="PYTYLIKI", font=("Segoe UI Semibold", 20)).pack(side="left")
        ttk.Label(
            heading,
            text="PROCESSOR ENGINEERING / EMBEDDED C WORKBENCH",
            font=("Segoe UI", 9),
        ).pack(side="left", padx=(14, 0), pady=(8, 0))
        self.status = tk.StringVar(value="Ready · local engineering workspace")
        ttk.Label(heading, textvariable=self.status).pack(side="right")

        toolbar = ttk.Frame(root)
        toolbar.pack(fill="x", pady=(14, 10))
        self._toolbar_button(toolbar, "New project", self.create_project, "Accent.TButton")
        self._toolbar_button(toolbar, "Open project", self.open_project)
        self._toolbar_button(toolbar, "Import target profile", self.import_target)
        self._toolbar_button(toolbar, "Configure toolchain", self.configure_toolchain)
        self._toolbar_button(toolbar, "Import provider", self.import_provider)
        self._toolbar_button(toolbar, "Set linker script", self.select_linker_script)
        ttk.Label(toolbar, text="C mode").pack(side="left", padx=(4, 4))
        self.standard_var = tk.StringVar(value="c11")
        self.standard_box = ttk.Combobox(
            toolbar, textvariable=self.standard_var,
            values=("c11", "c17", "gnu11", "gnu17", "none"),
            state="readonly", width=7,
        )
        self.standard_box.pack(side="left", padx=(0, 8))
        self.standard_box.bind("<<ComboboxSelected>>", self.change_language_standard)
        self.build_button = self._toolbar_button(toolbar, "Build project", self.start_build, "Accent.TButton")
        self.cancel_button = self._toolbar_button(toolbar, "Cancel build", self.cancel_build)
        self.cancel_button.configure(state="disabled")
        self._toolbar_button(toolbar, "Inspect host CPU", self.inspect_profile)
        self._toolbar_button(toolbar, "Run CPU suite", self.run_suite)
        self._toolbar_button(toolbar, "Save host report", self.save_report)

        self.project_context = tk.StringVar(value="No Embedded C project open")
        ttk.Label(root, textvariable=self.project_context, foreground=self._palette["accent"]).pack(
            anchor="w", pady=(0, 8)
        )

        view_menu = tk.Menu(menu, tearoff=False)
        view_menu.add_command(label="Открыть нативный Control Center", command=self.open_control_center)
        view_menu.add_command(label="Перейти к последним результатам", command=self._show_latest_output)
        view_menu.add_command(label="Фокус на журнале", command=self.output.focus_set)
        menu.add_cascade(label="Вид и навигация", menu=view_menu)

        left = ttk.Frame(deck, padding=8)
        center = ttk.Frame(deck, padding=8)
        right = ttk.Frame(deck, padding=8)
        deck.add(left, weight=1)
        deck.add(center, weight=4)
        deck.add(right, weight=1)

        ttk.Label(left, text="EXPLORER & CAPABILITY INDEX", font=("Segoe UI Semibold", 9)).pack(anchor="w", pady=(0, 8))
        self.project_tree = ttk.Treeview(left, show="tree", selectmode="browse")
        self.project_tree.pack(fill="both", expand=True)
        self.project_tree.bind("<Double-1>", self._on_tree_open)
        left_actions = ttk.Frame(left)
        left_actions.pack(fill="x", pady=(8, 0))
        ttk.Button(left_actions, text="Add source", command=self.add_source).pack(side="left", fill="x", expand=True)
        ttk.Button(left_actions, text="Save source", command=self.save_source).pack(side="left", fill="x", expand=True, padx=(6, 0))

        ttk.Label(center, text="CONTEXT WORKBENCH", font=("Segoe UI Semibold", 9)).pack(anchor="w", pady=(0, 8))
        self.tabs = ttk.Notebook(center)
        self.tabs.pack(fill="both", expand=True)
        source_tab = ttk.Frame(self.tabs)
        build_tab = ttk.Frame(self.tabs)
        memory_tab = ttk.Frame(self.tabs)
        host_tab = ttk.Frame(self.tabs)
        self.tabs.add(source_tab, text="Embedded C source")
        self.tabs.add(build_tab, text="Build & diagnostics")
        self.tabs.add(memory_tab, text="Memory analysis")
        self.tabs.add(host_tab, text="Host processor")

        source_header = ttk.Frame(source_tab)
        source_header.pack(fill="x", pady=(4, 8))
        self.source_label = tk.StringVar(value="No source file selected")
        ttk.Label(source_header, textvariable=self.source_label).pack(side="left")
        ttk.Button(source_header, text="Save changes", command=self.save_source).pack(side="right")
        self.source_editor = tk.Text(
            source_tab, wrap="none", undo=True, font=("Cascadia Mono", 10),
            background="#0A0A0A", foreground="#FFFFFF", insertbackground="#FFE600",
            selectbackground="#CCA000", selectforeground="#0A0A0A",
            relief="flat", highlightthickness=1, highlightbackground="#4A4A4A",
        )
        self.source_editor.pack(fill="both", expand=True)

        self.build_output = ScrolledText(build_tab, wrap="word", font=("Cascadia Mono", 9), undo=False)
        self.build_output.pack(fill="both", expand=True)
        self.build_output.configure(background="#0A0A0A", foreground="#FFFFFF", insertbackground="#FFE600", relief="flat")

        self.memory_tree = ttk.Treeview(
            memory_tab,
            columns=("kind", "used", "capacity", "percent", "status"),
            show="headings",
        )
        for column, title, width in (
            ("kind", "Region", 150), ("used", "Used bytes", 120),
            ("capacity", "Capacity", 120), ("percent", "Usage", 90),
            ("status", "Result", 100),
        ):
            self.memory_tree.heading(column, text=title)
            self.memory_tree.column(column, width=width, anchor="w")
        self.memory_tree.pack(fill="both", expand=True)
        self.memory_summary = tk.StringVar(value="Build an Embedded C project to inspect linker sections and memory budgets.")
        ttk.Label(memory_tab, textvariable=self.memory_summary, wraplength=850).pack(anchor="w", pady=(10, 0))

        self.host_output = ScrolledText(host_tab, wrap="word", font=("Cascadia Mono", 9), undo=False)
        self.host_output.pack(fill="both", expand=True)
        self.host_output.configure(background="#0A0A0A", foreground="#FFFFFF", insertbackground="#FFE600", relief="flat")

        ttk.Label(right, text="LIVE STATE / SCHEMA / LOG", font=("Segoe UI Semibold", 9)).pack(anchor="w", pady=(0, 8))
        self.live_state = ScrolledText(right, wrap="word", font=("Cascadia Mono", 9), width=30, height=24, undo=False)
        self.live_state.pack(fill="both", expand=True)
        self.live_state.configure(background="#0A0A0A", foreground="#FFFFFF", insertbackground="#FFE600", relief="flat")
        ttk.Label(
            right,
            text="External tools run as argument vectors. No shell command composition. Physical device actions are not part of this build stage.",
            wraplength=260,
        ).pack(anchor="w", pady=(8, 0))

        footer = ttk.Frame(root)
        footer.pack(fill="x", pady=(8, 0))
        ttk.Label(footer, text="C11 core · C11/C17 project modes via selected toolchain · target profiles are data, not code").pack(side="left")
        ttk.Button(footer, text="Clear host output", command=self.clear_host_output).pack(side="right")
        self._refresh_project_state()

    @staticmethod
    def _toolbar_button(parent: ttk.Frame, label: str, command, style: str | None = None) -> ttk.Button:
        button = ttk.Button(parent, text=label, command=command, style=style or "TButton")
        button.pack(side="left", padx=(0, 6))
        return button

    def _append_host(self, value: str) -> None:
        self.host_output.configure(state="normal")
        self.host_output.insert("end", value)
        self.host_output.see("end")

    def _append_build(self, value: str) -> None:
        self.build_output.configure(state="normal")
        self.build_output.insert("end", value)
        self.build_output.see("end")

    def clear_host_output(self) -> None:
        self.host_output.delete("1.0", "end")
        self._last_json = None

    def _refresh_project_state(self) -> None:
        if not self._project_root or not self._project_manifest:
            self.project_context.set("No Embedded C project open")
            self.live_state.delete("1.0", "end")
            self.live_state.insert("end", "PROJECT\nNot open\n\nTARGET\nNot selected\n\nTOOLCHAIN\nNot configured\n")
            self.build_button.configure(state="disabled")
            return
        manifest = self._project_manifest
        target = None
        target_error = ""
        provider = None
        try:
            target = embedded.load_project_target(self._project_root, manifest)
        except embedded.WorkbenchError as exc:
            target_error = str(exc)
        provider_path = embedded.toolchain_profile_path(self._project_root)
        if provider_path.is_file():
            try:
                provider = embedded.validate_toolchain_profile(embedded._read_json(provider_path))
            except embedded.WorkbenchError as exc:
                target_error = str(exc)
        context = f"{manifest['name']}  ·  {self._project_root}  ·  {len(manifest['sources'])} source file(s)"
        if target:
            context += f"  ·  {target['architecture']} / {target['id']}"
        self.project_context.set(context)
        self.standard_var.set(manifest.get("language_standard", "c11"))
        self.live_state.delete("1.0", "end")
        self.live_state.insert(
            "end",
            "PROJECT\n"
            f"{manifest['name']}\n{self._project_root}\n\n"
            "TARGET\n"
            + (
                f"{target['name']}\nArchitecture: {target['architecture']}\n"
                f"Word/address: {target['word_bits']}/{target['address_bits']} bit\n"
                f"Endian: {target['byte_order']}\nABI: {target['abi'] or 'not declared'}\n"
                f"Memory regions: {len(target['memory_regions'])}\n"
                if target else (target_error or "Not selected") + "\n"
            )
            + "\nTOOLCHAIN\n"
            + (
                f"{provider['name']}\nDriver: {provider['driver']}\nCompiler: {provider['compiler']}\n"
                f"Version: {provider.get('version', 'not probed')}\n"
                if provider else "Not configured\n"
            )
            + "\nBUILD\n"
            + ("Last result: " + ("success" if self._build_report.get("success") else "failed") + "\n"
               if self._build_report else "No build performed in this session\n"),
        )
        ready = bool(target and provider and not self._build_busy)
        self.build_button.configure(state="normal" if ready else "disabled")

    def _refresh_tree(self) -> None:
        self.project_tree.delete(*self.project_tree.get_children())
        if not self._project_root or not self._project_manifest:
            return
        root_id = self.project_tree.insert("", "end", text=self._project_manifest["name"], open=True, values=("root",))
        sources_id = self.project_tree.insert(root_id, "end", text="Source files", open=True, values=("folder",))
        for relative in self._project_manifest["sources"]:
            self.project_tree.insert(sources_id, "end", text=relative, values=("source", relative))
        target_id = self.project_tree.insert(root_id, "end", text="Processor target", open=True, values=("folder",))
        if self._project_manifest.get("target_profile"):
            self.project_tree.insert(target_id, "end", text=self._project_manifest["target_profile"], values=("target",))
        else:
            self.project_tree.insert(target_id, "end", text="No target selected", values=("empty",))
        linker_script = self._project_manifest.get("linker_script")
        if not linker_script and self._project_manifest.get("target_profile"):
            try:
                target = embedded.load_project_target(self._project_root, self._project_manifest)
                linker_script = target.get("linker_script") or None
            except embedded.WorkbenchError:
                linker_script = None
        if linker_script:
            self.project_tree.insert(root_id, "end", text=f"Linker script · {linker_script}", values=("linker", linker_script))
        self.project_tree.item(root_id, open=True)

    def create_project(self) -> None:
        parent = filedialog.askdirectory(title="Choose a parent folder for the new Embedded C project")
        if not parent:
            return
        name = simpledialog.askstring("New Embedded C project", "Project name:", parent=self)
        if not name:
            return
        slug = re_slug(name)
        try:
            self._project_root, self._project_manifest = embedded.create_project(Path(parent) / slug, name)
            self._source_path = None
            self._build_report = None
            self._refresh_tree()
            self._open_source(self._project_root / "src" / "main.c")
            self._refresh_project_state()
            self.status.set("Project created · import a target profile and configure a toolchain")
        except (embedded.WorkbenchError, OSError) as exc:
            messagebox.showerror("Cannot create project", str(exc))

    def open_project(self) -> None:
        selected = filedialog.askopenfilename(
            title="Open Pytyliki Embedded C project",
            filetypes=(("Pytyliki project", "pytyliki-project.json"), ("JSON", "*.json")),
        )
        if not selected:
            return
        try:
            self._project_root, self._project_manifest = embedded.load_project(selected)
            self._source_path = None
            self._build_report = None
            self._refresh_tree()
            if self._project_manifest["sources"]:
                self._open_source(embedded._resolve_project_path(self._project_root, self._project_manifest["sources"][0]))
            self._refresh_project_state()
            self.status.set("Project opened")
        except (embedded.WorkbenchError, OSError) as exc:
            messagebox.showerror("Cannot open project", str(exc))

    def import_target(self) -> None:
        if not self._project_root:
            messagebox.showinfo("Open a project first", "Create or open an Embedded C project before importing its target profile.")
            return
        selected = filedialog.askopenfilename(
            title="Import processor target profile",
            filetypes=(("Processor target JSON", "*.json"), ("All files", "*.*")),
        )
        if not selected:
            return
        try:
            target = embedded.import_target_profile(self._project_root, selected)
            _, self._project_manifest = embedded.load_project(self._project_root)
            self._refresh_tree()
            self._refresh_project_state()
            self.status.set(f"Target imported · {target['architecture']} / {target['id']}")
        except embedded.WorkbenchError as exc:
            messagebox.showerror("Target profile rejected", str(exc))

    def configure_toolchain(self) -> None:
        if not self._project_root:
            messagebox.showinfo("Open a project first", "Create or open an Embedded C project before configuring its compiler.")
            return
        compiler = simpledialog.askstring(
            "Configure Embedded C toolchain",
            "Compiler executable or absolute path (for example arm-none-eabi-gcc):",
            parent=self,
        )
        if not compiler:
            return
        try:
            profile = embedded.configure_toolchain(self._project_root, compiler.strip())
            _, self._project_manifest = embedded.load_project(self._project_root)
            self._refresh_project_state()
            self.status.set(f"Toolchain ready · {profile.get('version', profile['compiler'])}")
            messagebox.showinfo("Toolchain configured", f"{profile['name']}\n{profile.get('version', profile['compiler'])}")
        except embedded.WorkbenchError as exc:
            messagebox.showerror("Toolchain configuration failed", str(exc))

    def import_provider(self) -> None:
        if not self._project_root:
            messagebox.showinfo("Open a project first", "Create or open an Embedded C project before importing a toolchain provider.")
            return
        selected = filedialog.askopenfilename(
            title="Import toolchain provider profile",
            filetypes=(("Pytyliki toolchain JSON", "*.json"), ("All files", "*.*")),
        )
        if not selected:
            return
        try:
            provider = embedded.import_toolchain_profile(self._project_root, selected)
            _, self._project_manifest = embedded.load_project(self._project_root)
            self._refresh_project_state()
            self.status.set(f"Provider imported · {provider['name']}")
        except embedded.WorkbenchError as exc:
            messagebox.showerror("Toolchain provider rejected", str(exc))

    def change_language_standard(self, _event=None) -> None:
        if not self._project_root or not self._project_manifest:
            return
        standard = self.standard_var.get()
        if standard not in ("c11", "c17", "gnu11", "gnu17", "none"):
            return
        self._project_manifest["language_standard"] = standard
        try:
            embedded.save_project(self._project_root, self._project_manifest)
            _, self._project_manifest = embedded.load_project(self._project_root)
            self.status.set(f"Project language mode · {standard}")
            self._refresh_project_state()
        except embedded.WorkbenchError as exc:
            messagebox.showerror("Cannot update C language mode", str(exc))

    def select_linker_script(self) -> None:
        if not self._project_root or not self._project_manifest:
            messagebox.showinfo("Open a project first", "Create or open an Embedded C project before selecting its linker script.")
            return
        selected = filedialog.askopenfilename(
            title="Select target linker script",
            filetypes=(
                ("Linker scripts", "*.ld *.lds *.icf *.sct"),
                ("All files", "*.*"),
            ),
        )
        menu.add_cascade(label="Справка и система", menu=help_menu)

        self.configure(menu=menu)

    def open_control_center(self) -> None:
        """Open the repository catalogue as a native Workbench window."""
        existing = getattr(self, "_control_center_window", None)
        if existing is not None:
            try:
                if existing.winfo_exists():
                    existing.deiconify()
                    existing.lift()
                    existing.focus_force()
                    return
            except tk.TclError:
                self._control_center_window = None

        try:
            self._control_center_window = ControlCenterWindow(self, cli_path=self._cli)
        except (OSError, RuntimeError, ValueError) as exc:
            messagebox.showerror("Control Center", str(exc), parent=self)

    def _show_latest_output(self) -> None:
        self.output.see("end")
        self.output.focus_set()

    def configure_measurements(self) -> None:
        value = simpledialog.askinteger(
            "Параметры измерений",
            "Количество повторов для каждого замера (1–20):",
            parent=self,
            initialvalue=self.repeat_count,
            minvalue=MIN_REPEAT,
            maxvalue=MAX_REPEAT,
        )
        if value is None:
            return
        source_path = Path(selected)
        relative = Path("linker") / source_path.name
        destination = (self._project_root / relative).resolve()
        try:
            destination.relative_to(self._project_root.resolve())
            destination.parent.mkdir(parents=True, exist_ok=True)
            if destination.exists() and not messagebox.askyesno(
                "Replace linker script?",
                f"{relative.as_posix()} already exists. Replace it?",
            ):
                return
            shutil.copy2(source_path, destination)
            self._project_manifest["linker_script"] = relative.as_posix()
            embedded.save_project(self._project_root, self._project_manifest)
            _, self._project_manifest = embedded.load_project(self._project_root)
            self._refresh_tree()
            self._refresh_project_state()
            self._open_source(destination)
            self.status.set(f"Linker script selected · {relative.as_posix()}")
        except (OSError, ValueError, embedded.WorkbenchError) as exc:
            messagebox.showerror("Cannot set linker script", str(exc))

    def add_source(self) -> None:
        if not self._project_root or not self._project_manifest:
            messagebox.showinfo("Open a project first", "Create or open a project before adding source files.")
            return
        relative = simpledialog.askstring(
            "Add source file", "Project-relative source path (for example src/driver.c):", parent=self
        )
        if not relative:
            return
        try:
            self._project_manifest = embedded.add_source_file(self._project_root, self._project_manifest, relative)
            self._refresh_tree()
            self._open_source(embedded._resolve_project_path(self._project_root, relative))
            self._refresh_project_state()
        except (embedded.WorkbenchError, OSError) as exc:
            messagebox.showerror("Cannot add source", str(exc))

    def _on_tree_open(self, _event=None) -> None:
        selected = self.project_tree.selection()
        if not selected:
            return
        values = self.project_tree.item(selected[0], "values")
        if len(values) >= 2 and values[0] in ("source", "linker") and self._project_root:
            try:
                self._open_source(embedded._resolve_project_path(self._project_root, values[1]))
            except (embedded.WorkbenchError, OSError) as exc:
                messagebox.showerror("Cannot open source", str(exc))

    def _open_source(self, path: Path) -> None:
        if path.stat().st_size > 8 * 1024 * 1024:
            raise embedded.WorkbenchError("Source file exceeds the 8 MiB editor limit")
        try:
            source = path.read_text(encoding="utf-8")
        except (OSError, UnicodeError) as exc:
            raise embedded.WorkbenchError(f"Cannot open source file: {exc}") from exc
        self.source_editor.delete("1.0", "end")
        self.source_editor.insert("1.0", source)
        self._source_path = path.resolve()
        self.source_label.set(str(path.relative_to(self._project_root)) if self._project_root else str(path))
        self.tabs.select(0)

    def save_source(self) -> bool:
        if not self._project_root or not self._source_path:
            return False
        try:
            self._source_path.relative_to(self._project_root.resolve())
            source = self.source_editor.get("1.0", "end-1c")
            if len(source.encode("utf-8")) > 8 * 1024 * 1024:
                raise embedded.WorkbenchError("Source file exceeds the 8 MiB editor limit")
            self._source_path.write_text(source, encoding="utf-8", newline="\n")
            self.status.set(f"Saved source · {self._source_path.name}")
            return True
        except (ValueError, OSError, embedded.WorkbenchError) as exc:
            messagebox.showerror("Cannot save source", str(exc))
            return False

    def start_build(self) -> None:
        if not self._project_root:
            return
        if self._build_busy:
            return
        if self._source_path and not self.save_source():
            return
        try:
            embedded.load_project(self._project_root)
        except embedded.WorkbenchError as exc:
            messagebox.showerror("Project validation failed", str(exc))
            return
        project_root = self._project_root
        cancel_event = threading.Event()
        self._build_busy = True
        self._build_cancel = cancel_event
        self.build_button.configure(state="disabled")
        self.cancel_button.configure(state="normal")
        self.status.set("Building Embedded C project…")
        self._append_build("\n=== Pytyliki Embedded C build started ===\n")

        def worker() -> None:
            try:
                report = embedded.build_project(project_root, cancel_event=cancel_event)
                self._embedded_results.put(("build", report))
            except (embedded.WorkbenchError, OSError) as exc:
                self._embedded_results.put(("build_error", str(exc)))

        threading.Thread(target=worker, name="pytyliki-embedded-build", daemon=True).start()

    def cancel_build(self) -> None:
        if self._build_cancel:
            self._build_cancel.set()
            self.status.set("Build cancellation requested…")

    def _handle_build_report(self, report: dict) -> None:
        self._build_busy = False
        self.cancel_button.configure(state="disabled")
        self._build_report = report
        self._append_build(json.dumps(report, ensure_ascii=False, indent=2) + "\n")
        self._render_memory(report.get("memory", {}))
        self._refresh_project_state()
        self.tabs.select(1)
        self.status.set("Build completed" if report.get("success") else "Build failed · see diagnostics")
        if report.get("success"):
            self._append_build("\nBUILD SUCCESS · artifact and command evidence recorded\n")
        else:
            self._append_build("\nBUILD FAILED · no successful artifact is claimed\n")

    def _render_memory(self, memory: dict) -> None:
        self.memory_tree.delete(*self.memory_tree.get_children())
        regions = memory.get("regions", [])
        for region in regions:
            self.memory_tree.insert(
                "", "end",
                values=(
                    region["name"],
                    f"{region['used_bytes']:,}",
                    f"{region['capacity_bytes']:,}",
                    f"{region['usage_percent']:.2f}%",
                    ("N/A" if not region.get("accounted") else ("FITS" if region["fits"] else "OVERFLOW")),
                ),
            )
        if memory.get("status") in ("analyzed", "partial"):
            if memory.get("status") == "partial":
                summary = "Memory accounting is incomplete; one or more output sections are not assigned to a region."
            else:
                summary = (
                    "All configured regions fit."
                    if memory.get("all_regions_fit")
                    else "A region overflowed or one or more mapped sections fall outside their declared address range."
                )
            unmapped = memory.get("unmapped_sections", [])
            misplaced = sum(len(region.get("misplaced_sections", [])) for region in regions)
            if unmapped:
                summary += f" Unmapped output sections: {len(unmapped)}."
            if misplaced:
                summary += f" Sections outside declared region ranges: {misplaced}."
            self.memory_summary.set(summary + " Inspect the build report for section addresses.")
        elif memory.get("status") == "map_unavailable":
            self.memory_summary.set("Link succeeded, but the selected toolchain did not produce a linker map. Memory usage is unknown.")
        elif memory.get("status") == "map_unrecognized":
            self.memory_summary.set("Link succeeded, but the linker map contained no recognized GNU output-section rows. Memory usage is unknown.")
        elif memory.get("status") == "analysis_error":
            self.memory_summary.set("Link succeeded, but linker map analysis failed: " + str(memory.get("error", "unknown parser error")))
        else:
            self.memory_summary.set("No memory budget is configured for this target profile.")

    def inspect_profile(self) -> None:
        self._run_host("Processor profile", ["--profile", "--json"], 30)

    def run_suite(self) -> None:
        self._run_host("Bounded measurement suite", ["--suite", "--repeat", str(self.repeat_count), "--json"], 180)

    def _run_host(self, label: str, args: list[str], timeout: int) -> None:
        if self._busy:
            return
        if not self._cli:
            messagebox.showerror("Pytyliki CLI unavailable", "Build the native CMake workbench target to enable host inspection.")
            return

        self._busy = True
        self.status.set(f"Running {label.lower()}…")
        self._append_host(f"\n$ pytyliki {' '.join(args)}\n")

        def worker() -> None:
            try:
                completed = subprocess.run(
                    [self._cli, *args],
                    capture_output=True, text=True, encoding="utf-8",
                    errors="replace", timeout=timeout, check=False, shell=False,
                )
                self._results.put((label, completed.returncode, completed.stdout, completed.stderr))
            except subprocess.TimeoutExpired:
                self._results.put((label, 124, "", f"Command exceeded the {timeout}s time limit."))
            except OSError as exc:
                self._results.put((label, 127, "", f"Could not start native CLI: {exc}"))

        threading.Thread(target=worker, name="pytyliki-host-cli", daemon=True).start()

    def _poll_results(self) -> None:
        try:
            while True:
                label, code, stdout, stderr = self._results.get_nowait()
                self._busy = False
                self.status.set(f"{label}: {'complete' if code == 0 else f'exit {code}'}")
                if stdout:
                    try:
                        self._last_json = json.loads(stdout)
                        rendered = json.dumps(self._last_json, ensure_ascii=False, indent=2, sort_keys=True)
                    except json.JSONDecodeError:
                        self._last_json = None
                        rendered = stdout
                    self._append_host(rendered + ("" if rendered.endswith("\n") else "\n"))
                if stderr:
                    self._append_host("\n[stderr]\n" + stderr + ("" if stderr.endswith("\n") else "\n"))
                if code != 0:
                    messagebox.showwarning("Host operation did not complete", f"{label} exited with code {code}. See Host processor tab.")
        except queue.Empty:
            pass
        try:
            while True:
                kind, payload = self._embedded_results.get_nowait()
                if kind == "build":
                    self._handle_build_report(payload)  # type: ignore[arg-type]
                elif kind == "build_error":
                    self._build_busy = False
                    self.cancel_button.configure(state="disabled")
                    self._append_build(f"\nBUILD ERROR\n{payload}\n")
                    self._refresh_project_state()
                    self.status.set("Build could not start")
                    messagebox.showerror("Embedded C build failed", str(payload))
        except queue.Empty:
            pass
        self.after(100, self._poll_results)

    def _append(self, value: str) -> None:
        self._log_text += value
        if self.output is not None:
            try:
                self.output.configure(state="normal")
                self.output.insert("end", value)
                self.output.see("end")
            except tk.TclError:
                self.output = None

    def clear_output(self) -> None:
        self._log_text = ""
        if self.output is not None:
            try:
                self.output.delete("1.0", "end")
            except tk.TclError:
                self.output = None
        self._set_status("ЖУРНАЛ ОЧИЩЕН · ДАННЫЕ ОТЧЁТА СОХРАНЕНЫ")

    def open_report(self) -> None:
        source = filedialog.askopenfilename(
            title="Открыть отчёт Pytyliki",
            filetypes=(("JSON и текстовые отчёты", "*.json *.txt *.log"), ("Все файлы", "*.*")),
            parent=self,
        )
        if not source:
            return
        try:
            raw = Path(source).read_text(encoding="utf-8")
        except OSError as exc:
            messagebox.showerror("Не удалось открыть отчёт", str(exc), parent=self)
            return
        try:
            report = json.loads(raw)
            self._record_report(report)
        except json.JSONDecodeError:
            self._last_json = None
            self._report_preview_text = raw
        self._set_status(f"ОТЧЁТ ОТКРЫТ · {Path(source).name}")
        self._navigate("reports")

    def save_report(self) -> None:
        if self._last_json is None:
            messagebox.showinfo("Нет JSON отчёта", "Сначала получите или откройте корректный JSON-отчёт.", parent=self)
            return
        target = filedialog.asksaveasfilename(
            title="Сохранить JSON отчёт Pytyliki",
            defaultextension=".json",
            filetypes=(("JSON report", "*.json"), ("All files", "*.*")),
            parent=self,
        )
        if not target:
            return
        try:
            Path(target).write_text(json.dumps(self._last_json, ensure_ascii=False, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        except OSError as exc:
            messagebox.showerror("Не удалось сохранить отчёт", str(exc), parent=self)
            return
        self._set_status(f"ОТЧЁТ СОХРАНЁН · {Path(target).name}")

    def copy_report(self) -> None:
        if self._last_json is None:
            messagebox.showinfo("Нет JSON отчёта", "Корректный JSON-отчёт ещё не загружен.", parent=self)
            return
        value = json.dumps(self._last_json, ensure_ascii=False, indent=2, sort_keys=True)
        self.clipboard_clear()
        self.clipboard_append(value)
        self._set_status("JSON ОТЧЁТ СКОПИРОВАН")

    def copy_selection(self) -> None:
        widget = self.focus_get()
        if widget is not None:
            try:
                widget.event_generate("<<Copy>>")
            except tk.TclError:
                pass

    def select_all(self) -> None:
        widget = self.focus_get()
        if isinstance(widget, (tk.Text, ScrolledText)):
            widget.tag_add("sel", "1.0", "end-1c")
            widget.mark_set("insert", "1.0")
            widget.see("insert")
        elif isinstance(widget, (tk.Entry, ttk.Entry, ttk.Spinbox)):
            widget.select_range(0, "end")
            widget.icursor("end")

    def _show_latest_output(self) -> None:
        self._navigate("console")
        if self.output is not None:
            self.output.see("end")
            self.output.focus_set()

    def _rediscover_cli(self) -> None:
        self._cli = find_cli()
        if self._cli:
            self._set_status(f"NATIVE CLI CONNECTED · {Path(self._cli).name}")
        else:
            self._set_status("NATIVE CLI NOT FOUND")
        self._render_page()
        self._sync_run_buttons()

    def _show_about(self) -> None:
        messagebox.showinfo(
            "О Pytyliki Workbench",
            "Pytyliki Workbench — локальная диагностика процессора и ограниченные измерения.\n\n"
            "Поддерживаемые действия: read-only processor profile и bounded measurement suite.\n\n"
            "Приложение не изменяет прошивку, напряжение, частоты, affinity, драйверы или устройства.\n"
            "Измерения описывают только конкретную машину и конкретный запуск.",
            parent=self,
        )

    def _smoke_commands(self) -> int:
        commands = (
            ("processor profile", ["--profile", "--json"]),
            ("bounded measurement suite", ["--suite", "--repeat", "3", "--json"]),
        )
        for label, arguments in commands:
            try:
                completed = subprocess.run(
                    [self._cli, *arguments], capture_output=True,
                    text=True, encoding="utf-8", errors="replace",
                    timeout=120, check=False, shell=False,
                )
            except (OSError, subprocess.TimeoutExpired) as exc:
                print(f"PYTYLIKI_DESKTOP_PACKAGE_SMOKE: {label}: {exc}", file=sys.stderr)
                return 1
            if completed.returncode != 0:
                print(
                    f"PYTYLIKI_DESKTOP_PACKAGE_SMOKE: {label} exited {completed.returncode}: "
                    f"{completed.stderr[-2000:]}",
                    file=sys.stderr,
                )
                return 1
            try:
                report = json.loads(completed.stdout)
            except json.JSONDecodeError as exc:
                print(f"PYTYLIKI_DESKTOP_PACKAGE_SMOKE: {label} returned invalid JSON: {exc}", file=sys.stderr)
                return 1
            if report.get("schema") != "pytyliki.report.v1":
                print(f"PYTYLIKI_DESKTOP_PACKAGE_SMOKE: {label} returned an unknown report schema", file=sys.stderr)
                return 1
            if label == "processor profile" and not report.get("profile", {}).get("architecture"):
                print("PYTYLIKI_DESKTOP_PACKAGE_SMOKE: processor architecture is missing", file=sys.stderr)
                return 1
            if label == "bounded measurement suite":
                suite = report.get("suite", {})
                if suite.get("measured_runs") != 3 or suite.get("integrity_ok") is not True:
                    print("PYTYLIKI_DESKTOP_PACKAGE_SMOKE: suite integrity contract failed", file=sys.stderr)
                    return 1
        print("PYTYLIKI_DESKTOP_PACKAGE_SMOKE:PASS")
        return 0


def re_slug(value: str) -> str:
    slug = "".join(ch.lower() if ch.isalnum() else "-" for ch in value).strip("-")
    while "--" in slug:
        slug = slug.replace("--", "-")
    return slug[:64] or "embedded-project"


def run_package_smoke_test() -> int:
    """Verify the frozen package can import the Embedded C module and run its native CLI."""
    if embedded.PROJECT_SCHEMA != "pytyliki.embedded-project.v1":
        print("PYTYLIKI_DESKTOP_PACKAGE_SMOKE: Embedded C module is missing", file=sys.stderr)
        return 1
    app = PytylikiWorkbench.__new__(PytylikiWorkbench)
    app._cli = find_cli()
    if not app._cli:
        print("PYTYLIKI_DESKTOP_PACKAGE_SMOKE: native CLI is missing", file=sys.stderr)
        return 1

    commands = (
        ("processor profile", ["--profile", "--json"]),
        ("bounded measurement suite", ["--suite", "--repeat", "3", "--json"]),
    )
    for label, arguments in commands:
        try:
            completed = subprocess.run(
                [cli, *arguments],
                capture_output=True,
                text=True,
                encoding="utf-8",
                errors="replace",
                timeout=120,
                check=False,
                shell=False,
            )
        except (OSError, subprocess.TimeoutExpired) as exc:
            print(f"PYTYLIKI_DESKTOP_PACKAGE_SMOKE: {label}: {exc}", file=sys.stderr)
            return 1
        if completed.returncode != 0:
            print(
                f"PYTYLIKI_DESKTOP_PACKAGE_SMOKE: {label} exited {completed.returncode}: "
                f"{completed.stderr[-2000:]}",
                file=sys.stderr,
            )
            return 1
        try:
            report = json.loads(completed.stdout)
        except json.JSONDecodeError as exc:
            print(f"PYTYLIKI_DESKTOP_PACKAGE_SMOKE: {label} returned invalid JSON: {exc}", file=sys.stderr)
            return 1
        if report.get("schema") != "pytyliki.report.v1":
            print(f"PYTYLIKI_DESKTOP_PACKAGE_SMOKE: {label} returned an unknown report schema", file=sys.stderr)
            return 1
        if label == "processor profile" and not report.get("profile", {}).get("architecture"):
            print("PYTYLIKI_DESKTOP_PACKAGE_SMOKE: processor architecture is missing", file=sys.stderr)
            return 1
        if label == "bounded measurement suite":
            suite = report.get("suite", {})
            if suite.get("measured_runs") != 3 or suite.get("integrity_ok") is not True:
                print("PYTYLIKI_DESKTOP_PACKAGE_SMOKE: suite integrity contract failed", file=sys.stderr)
                return 1

    path_checks = (
        ("control-center/catalog.json", True),
        ("../outside-repository.txt", False),
    )
    for relative_path, should_be_safe in path_checks:
        try:
            path_result = subprocess.run(
                [cli, "--validate-path", relative_path],
                capture_output=True,
                text=True,
                encoding="utf-8",
                errors="replace",
                timeout=5,
                check=False,
                shell=False,
            )
        except (OSError, subprocess.TimeoutExpired) as exc:
            print(f"PYTYLIKI_DESKTOP_PACKAGE_SMOKE: native path validation: {exc}", file=sys.stderr)
            return 1

        accepted = path_result.returncode == 0 and path_result.stdout.strip() == "safe"
        if accepted != should_be_safe:
            print(
                "PYTYLIKI_DESKTOP_PACKAGE_SMOKE: native path policy mismatch for "
                f"{relative_path!r}: exit={path_result.returncode}, "
                f"stdout={path_result.stdout!r}, stderr={path_result.stderr!r}",
                file=sys.stderr,
            )
            return 1

    print("PYTYLIKI_DESKTOP_PACKAGE_SMOKE:PASS")
    return 0


if __name__ == "__main__":
    if "--smoke-test" in sys.argv:
        raise SystemExit(run_package_smoke_test())
    PytylikiWorkbench().mainloop()
