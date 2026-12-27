"""OPlague Windows device and driver management workbench."""
from __future__ import annotations

import ctypes
import json
import os
import platform
import subprocess
import tkinter as tk
from tkinter import font as tkfont
from pathlib import Path
from tkinter import filedialog, messagebox, ttk
from tkinter.scrolledtext import ScrolledText
from tools.authenticode_inspector import inspect_signatures
import importlib.util as _importlib_util
_theme_path = Path(__file__).with_name("ui_theme.py")
_theme_spec = _importlib_util.spec_from_file_location("_oplague_root_ui_theme", _theme_path)
if _theme_spec is None or _theme_spec.loader is None:
    raise ImportError(f"cannot load OPlague root UI theme from {_theme_path}")
_root_ui_theme = _importlib_util.module_from_spec(_theme_spec)
_theme_spec.loader.exec_module(_root_ui_theme)
apply_ui_theme = _root_ui_theme.apply_ui_theme
set_dpi_awareness = _root_ui_theme.set_dpi_awareness
from tools.i18n import LocaleContext
from ui_motion import MotionController, MotionPreferences, fade_in_window
from budget_planner import open_budget_planner
from typing import Any
from tools.ui_theme import apply_theme as apply_anatidae_theme, toggle_theme

import oplague as package_inspection

MAX_PACKAGE_BYTES = package_inspection.MAX_PACKAGE_BYTES
MAX_ARCHIVE_ENTRIES = package_inspection.MAX_ARCHIVE_ENTRIES
MAX_EXPANDED_BYTES = package_inspection.MAX_EXPANDED_BYTES
MAX_INF_BYTES = package_inspection.MAX_INF_BYTES
MAX_COMPRESSION_RATIO = package_inspection.MAX_COMPRESSION_RATIO
inspect_package = package_inspection.inspect_package
parse_inf_text = package_inspection.parse_inf_text

from tools.report_composer import compose_inspection_reports
from tools.inspection_batch import inspect_batch
from tools.metric_analysis import analyze_device_profiles
from tools.device_graph import build_dry_run_plan
from tools.report_export import render_report
from tools.authenticode import inspect_authenticode_files
from oplague.device_management_ui import DeviceManagementPanel

TEXT_SIZE_MIN = 9
TEXT_SIZE_MAX = 18

NATURAL_THEME_OPTIONS = {
    "01 · Вулканический янтарь": "triad-1-volcanic-amber",
    "02 · Фьорд и медь": "triad-2-fjord-copper",
    "03 · Хвоя и шафран": "triad-3-pine-saffron",
    "04 · Альпийский кобальт": "triad-4-alpine-cobalt",
    "05 · Дюна и терракота": "triad-5-dune-terracotta",
    "06 · Эвкалипт и коралл": "triad-6-eucalyptus-coral",
    "07 · Океанская биолюминесценция": "triad-7-ocean-bioluminescence",
    "08 · Инжир и нектар": "triad-8-fig-nectar",
    "09 · Базальт и мох": "triad-9-basalt-moss",
}


def bounded_text_size(current: int, delta: int) -> int:
    return max(TEXT_SIZE_MIN, min(TEXT_SIZE_MAX, int(current) + int(delta)))

def list_pnp_devices(timeout_seconds: int = 30) -> list[dict[str, str]]:
    """Read local Plug and Play data through a fixed Windows CIM query."""
    if os.name != "nt":
        raise RuntimeError("Hardware inventory is currently available only on Windows")
    command = ("$ErrorActionPreference = 'Stop'; "
      "$devices = @(Get-CimInstance -ClassName Win32_PnPEntity | "
      "Select-Object Name, Status, Manufacturer, PNPDeviceID); "
      "ConvertTo-Json -InputObject $devices -Depth 3 -Compress")
    result = subprocess.run(
      ["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", command],
      capture_output=True, text=True, encoding="utf-8", errors="replace",
      timeout=timeout_seconds, check=False)
    if result.returncode:
        raise RuntimeError(result.stderr.strip() or "Windows device query failed")
    output = result.stdout.strip().lstrip("\ufeff")
    if not output:
        return []
    payload = json.loads(output)
    if isinstance(payload, dict):
        payload = [payload]
    if not isinstance(payload, list):
        raise RuntimeError("Unexpected device inventory response")
    return [{
      "name": str(row.get("Name") or "Unknown device"),
      "status": str(row.get("Status") or "Unknown"),
      "manufacturer": str(row.get("Manufacturer") or ""),
      "pnp_id": str(row.get("PNPDeviceID") or ""),
    } for row in payload if isinstance(row, dict)]

def _driver_records_from_report(report: dict[str, Any]) -> list[dict[str, Any]]:
    """Turn inspected INF model declarations into candidate-only driver records."""
    items = []
    if report.get("format") == "INF":
        items.append((report.get("file_name", "driver.inf"), report.get("compatibility", {})))
    else:
        for inf in report.get("inf_files", []):
            if isinstance(inf, dict):
                items.append((inf.get("file", "driver.inf"), inf.get("compatibility", {})))
    records = []
    for filename, compatibility in items:
        if not isinstance(compatibility, dict):
            continue
        ids = compatibility.get("hardware_ids", [])
        if not ids:
            continue
        digest = str(report.get("sha256", "unknown"))
        records.append({
            "driver_id": f"{digest[:16]}:{filename}",
            "package_name": str(report.get("file_name", filename)),
            "package_sha256": digest,
            "hardware_ids": ids,
            "architectures": compatibility.get("architectures", ["unspecified"]),
        })
    return records


def _fit_window_16_9(window: tk.Tk) -> None:
    """Center a 16:9 workspace inside the monitor work area, not behind the taskbar."""
    window.update_idletasks()
    left = top = 0
    screen_width = max(640, int(window.winfo_screenwidth()))
    screen_height = max(480, int(window.winfo_screenheight()))
    work_width, work_height = screen_width, screen_height

    if os.name == "nt":
        class _Rect(ctypes.Structure):
            _fields_ = [
                ("left", ctypes.c_long), ("top", ctypes.c_long),
                ("right", ctypes.c_long), ("bottom", ctypes.c_long),
            ]

        rect = _Rect()
        try:
            get_work_area = ctypes.windll.user32.SystemParametersInfoW
            if get_work_area(0x0030, 0, ctypes.byref(rect), 0):
                left, top = int(rect.left), int(rect.top)
                work_width = max(640, int(rect.right - rect.left))
                work_height = max(480, int(rect.bottom - rect.top))
        except (AttributeError, OSError, TypeError):
            pass

    max_width = min(int(work_width * 0.94), 2560)
    max_height = min(int(work_height * 0.92), 1440)
    # Choose whole 16:9 units so the initial geometry has no rounding drift.
    units = max(40, min(max_width // 16, max_height // 9))
    width, height = 16 * units, 9 * units
    x = left + max(0, (work_width - width) // 2)
    y = top + max(0, (work_height - height) // 2)
    window.geometry(f"{width}x{height}+{x}+{y}")


class OPlagueApp(tk.Tk):
    def __init__(self) -> None:
        set_dpi_awareness()
        super().__init__()
        self.locale = LocaleContext.load()
        self.title(self.locale.message("oplague.window.title") + " · Ivan-VHS")
        self.minsize(760, 520)
        self._theme_mode = os.environ.get("MORA_THEME_MODE", "dark").strip().casefold()
        if self._theme_mode not in {"light", "dark"}:
            self._theme_mode = "dark"
        self._text_size = 10
        self._mono_font = tkfont.Font(self, family="Consolas", size=self._text_size)
        self._device_sort_state: dict[str, bool] = {}
        header = ttk.Frame(self, style="Hero.TFrame", padding=(20, 14)); header.pack(fill="x", padx=14, pady=(12, 8))
        ttk.Label(header, text="OPLAGUE", style="HeroTitle.TLabel").pack(side="left")
        ttk.Label(header, text=self.locale.message("oplague.header.subtitle"), style="Eyebrow.TLabel").pack(side="left", padx=16)
        ttk.Label(header, text="DUCK", style="Brand.TLabel").pack(side="right")
        self.theme_button = ttk.Button(
            header, text=f"MORA {self._theme_mode.title()}", command=self.toggle_visual_theme,
        )
        self.theme_button.pack(side="right", padx=(0, 8))
        self.motion_button = ttk.Button(header, text="Движение · Ctrl+,", command=self.show_motion_settings)
        ttk.Button(header, text="Профиль качества", command=self.show_project_quality).pack(side="right", padx=(0, 8))
        self.motion_button.pack(side="right", padx=(0, 8))
        self.budget_button = ttk.Button(header, text="Бюджет 500 грн", command=lambda: open_budget_planner(self))
        self.budget_button.pack(side="right", padx=(0, 8))
        self.drapery_accent = DraperyAccent(self, app_key="oplague", height=36)
        self.drapery_accent.pack(fill="x", padx=14, pady=(0, 8))
        self.tabs = ttk.Notebook(self); self.tabs.pack(fill="both", expand=True, padx=14, pady=(0, 10))
        inventory = ttk.Frame(self.tabs, padding=12); packages = ttk.Frame(self.tabs, padding=12)
        self.tabs.add(inventory, text="Устройства"); self.tabs.add(packages, text="Проверка пакетов")
        management = DeviceManagementPanel(self.tabs)
        self.tabs.add(management, text="Управление устройствами и драйверами")
        self.device_rows: list[dict[str, str]] = []
        self.inspected_drivers: list[dict[str, Any]] = []
        metrics = ttk.Frame(self.tabs, padding=12)
        self.tabs.add(metrics, text="Лаборатория метрик")
        compatibility = ttk.Frame(self.tabs, padding=12)
        self.tabs.add(compatibility, text="Проверка совместимости")
        hardware_stack = ttk.Frame(self.tabs, padding=12)
        self.tabs.add(hardware_stack, text="Железо / Игры")
        ttk.Label(
            compatibility,
            text="Сопоставление выполняется только по точным аппаратным идентификаторам INF. Кандидат не является заключением о совместимости или безопасности; операции с драйверами не выполняются.",
            style="Muted.TLabel", wraplength=1000,
        ).pack(anchor="w", pady=(0, 8))
        ttk.Button(
            compatibility, text="Сформировать пробный план по текущему списку устройств",
            command=self.build_compatibility_plan, style="Primary.TButton",
        ).pack(anchor="w", pady=(0, 8))
        ttk.Button(
            compatibility, text="Build security-gated plan from JSON…",
            command=self.build_policy_plan_from_file,
        ).pack(anchor="w", pady=(0, 8))
        self.compatibility_result = ScrolledText(
            compatibility, wrap="word", font=("Consolas", 10), height=20, state="disabled"
        )
        self.compatibility_result.pack(fill="both", expand=True)
        ttk.Label(
            hardware_stack,
            text="15 подсистем: UEFI/SMBIOS, CPU, RAM, GPU, PnP/PCI/USB/ACPI, драйверы, поиск обновлений, температуры и игровой benchmark. Только чтение — без перепрошивки, установки драйверов и разгона.",
            style="Muted.TLabel", wraplength=1000,
        ).pack(anchor="w", pady=(0, 10))
        hardware_options = ttk.Frame(hardware_stack)
        hardware_options.pack(fill="x", pady=(0, 8))
        self.hardware_update_search = tk.BooleanVar(value=False)
        ttk.Checkbutton(
            hardware_options,
            text="Искать обновления драйверов через Windows Update (сетевой поиск, без загрузки)",
            variable=self.hardware_update_search,
        ).pack(anchor="w")
        game_row = ttk.Frame(hardware_stack)
        game_row.pack(fill="x", pady=(4, 8))
        ttk.Label(game_row, text="Имена игровых процессов:").pack(side="left")
        self.hardware_game_names = ttk.Entry(game_row)
        self.hardware_game_names.pack(side="left", fill="x", expand=True, padx=(8, 0))
        self.hardware_game_names.insert(0, "Cyberpunk2077, cs2, r5apex")
        hardware_actions = ttk.Frame(hardware_stack, style="Toolbar.TFrame")
        hardware_actions.pack(fill="x", pady=(0, 8))
        self.hardware_collect_button = ttk.Button(
            hardware_actions, text="Снять аппаратный профиль",
            command=self.collect_hardware_stack, style="Primary.TButton",
        )
        self.hardware_collect_button.pack(side="left")
        ttk.Button(
            hardware_actions, text="Загрузить benchmark JSON…",
            command=self.choose_hardware_benchmark,
        ).pack(side="left", padx=(8, 0))
        ttk.Button(
            hardware_actions, text="Экспорт отчёта…",
            command=self.export_hardware_stack_report,
        ).pack(side="left", padx=(8, 0))
        self.hardware_benchmark_data: dict[str, Any] | None = None
        self.hardware_benchmark_label = tk.StringVar(value="Benchmark: не загружен")
        ttk.Label(hardware_stack, textvariable=self.hardware_benchmark_label, style="Muted.TLabel").pack(anchor="w", pady=(0, 6))
        self.hardware_stack_report: dict[str, Any] | None = None
        self._hardware_stack_running = False
        self.hardware_stack_result = ScrolledText(
            hardware_stack, wrap="word", font=("Consolas", 9), height=20, state="disabled"
        )
        self.hardware_stack_result.pack(fill="both", expand=True)
        ttk.Label(
            metrics,
            text="Сравнение нормализованных аппаратных и тестовых профилей по многомерным метрикам и взвешенному квадратичному расстоянию.",
            style="Muted.TLabel",
        ).pack(anchor="w", pady=(0, 8))
        metric_inputs = ttk.Frame(metrics)
        metric_inputs.pack(fill="x", expand=False)
        profile_defaults = (
            ("reference", "Эталонный профиль", '{"cpu_score": 0.82, "memory_score": 0.71, "thermal_headroom": 0.68}'),
            ("candidate", "Проверяемый профиль", '{"cpu_score": 0.88, "memory_score": 0.66, "thermal_headroom": 0.74}'),
            ("weights", "Веса метрик (необязательно)", '{"cpu_score": 1.0, "memory_score": 1.5, "thermal_headroom": 1.0}'),
        )
        self.metric_input_panels: list[ttk.LabelFrame] = []
        for column, (key, label, default_value) in enumerate(profile_defaults):
            panel = ttk.LabelFrame(metric_inputs, text=label, padding=6)
            panel.grid(row=0, column=column, sticky="nsew", padx=(0 if column == 0 else 6, 0))
            self.metric_input_panels.append(panel)
            editor = ScrolledText(panel, height=6, width=34, wrap="word", font=("Consolas", 9))
            editor.insert("1.0", default_value)
            editor.pack(fill="both", expand=True)
            setattr(self, f"metric_{key}", editor)
            metric_inputs.columnconfigure(column, weight=1)
        metric_inputs.bind("<Configure>", self._layout_metric_inputs, add="+")
        metric_actions = ttk.Frame(metrics)
        metric_actions.pack(fill="x", pady=8)
        ttk.Button(metric_actions, text="Сравнить профили", command=self.compare_profiles, style="Primary.TButton").pack(side="left")
        ttk.Label(
            metric_actions,
            text="Только JSON · значения должны быть нормированы к диапазону [0, 1] · большее значение означает лучший результат",
            style="Muted.TLabel",
        ).pack(side="left", padx=12)
        self.metric_result = ScrolledText(metrics, wrap="word", font=("Consolas", 10), height=14, state="disabled")
        self.metric_result.pack(fill="both", expand=True)
        bar = ttk.Frame(inventory, style="Toolbar.TFrame"); bar.pack(fill="x", pady=(0, 10))
        ttk.Button(bar, text="Обновить список устройств", command=self.refresh_devices, style="Primary.TButton").pack(side="left")
        ttk.Label(bar, text="Сведения Windows Plug and Play · действия доступны во вкладке «Управление устройствами и драйверами»", style="Muted.TLabel").pack(side="left", padx=12)
        filter_row = ttk.Frame(inventory)
        filter_row.pack(fill="x", pady=(0, 8))
        ttk.Label(filter_row, text="Быстрый поиск по устройствам", style="Muted.TLabel").pack(side="left", padx=(0, 10))
        self.device_filter_var = tk.StringVar()
        self.device_filter_entry = ttk.Entry(filter_row, textvariable=self.device_filter_var)
        self.device_filter_entry.pack(side="left", fill="x", expand=True)
        self.device_filter_entry.configure(width=28)
        self.device_filter_entry.configure(takefocus=True)
        self.device_filter_entry.bind("<Escape>", lambda _event: self.device_filter_var.set(""))

        columns = ("name", "status", "manufacturer", "pnp_id")
        self.devices = ttk.Treeview(
            inventory, columns=columns, show="headings", selectmode="browse",
        )
        self.devices.configure(takefocus=True)
        self.devices.configure(height=16)
        for col, label, width in (
            ("name", "Устройство", 280),
            ("status", "Состояние", 90),
            ("manufacturer", "Производитель", 170),
            ("pnp_id", "Аппаратный ID", 410),
        ):
            self.devices.heading(
                col,
                text=label,
                command=lambda key=col: self._sort_devices_by(key),
            )
            self.devices.column(col, width=width, minwidth=90, stretch=True)
        self.devices.bind("<<TreeviewSelect>>", self._on_device_selected, add="+")
        ybar = ttk.Scrollbar(inventory, orient="vertical", command=self.devices.yview)
        self.devices.configure(yscrollcommand=ybar.set); self.devices.pack(fill="both", expand=True); ybar.pack(side="right", fill="y")
        self.device_empty_state = ttk.Label(inventory, text="", style="Muted.TLabel")
        self.device_empty_state.pack(fill="x", pady=(6, 0))
        self.device_filter_var.trace_add("write", lambda *_: self._render_devices())
        tools = ttk.Frame(packages, style="Toolbar.TFrame"); tools.pack(fill="x", pady=(0, 10))
        ttk.Button(tools, text="Проверить INF / ZIP…", command=self.choose_package, style="Primary.TButton").pack(side="left")
        ttk.Button(tools, text="Пакетная проверка…", command=self.choose_packages).pack(side="left", padx=(8, 0))
        ttk.Label(tools, text="Только метаданные и хеши — без распаковки и запуска содержимого", style="Muted.TLabel").pack(side="left", padx=12)
        self.report = ScrolledText(packages, wrap="word", font=("Consolas", 10), state="disabled")
        self.report.pack(fill="both", expand=True)
        footer = ttk.Frame(self, padding=(14, 4, 14, 10)); footer.pack(fill="x")
        self.status = tk.StringVar(value="OPlague готов к управлению устройствами и драйверами.")
        ttk.Label(footer, textvariable=self.status, style="Muted.TLabel").pack(side="left")
        ttk.Label(footer, text="Разработчик: Ivan-VHS", style="Muted.TLabel").pack(side="right")
        self.apply_visual_theme()
        self._motion = MotionController(self, app_key="oplague")
        self.drapery_accent.set_preferences(self._motion.preferences)
        self._bind_shortcuts()
        self._motion.fade_in()

    def _bind_shortcuts(self) -> None:
        """Expose the existing core workflows without stealing text-editor keys."""
        self.bind("<Control-f>", self._shortcut_focus_device_filter, add="+")
        self.bind("<Control-r>", self._shortcut_refresh_devices, add="+")
        self.bind("<Control-o>", self._shortcut_choose_package, add="+")
        self.bind("<Control-Shift-O>", self._shortcut_choose_packages, add="+")
        self.bind("<Control-Key-comma>", self._shortcut_motion_settings, add="+")

    def _shortcut_focus_device_filter(self, _event: tk.Event | None = None) -> str:
        self.tabs.select(0)
        self.device_filter_entry.focus_set()
        self.device_filter_entry.select_range(0, "end")
        return "break"

    def _shortcut_refresh_devices(self, _event: tk.Event | None = None) -> str:
        self.tabs.select(0)
        self.refresh_devices()
        return "break"

    def _shortcut_choose_package(self, _event: tk.Event | None = None) -> str:
        self.choose_package()
        return "break"

    def _shortcut_choose_packages(self, _event: tk.Event | None = None) -> str:
        self.choose_packages()
        return "break"

    def _shortcut_motion_settings(self, _event: tk.Event | None = None) -> str:
        self.show_motion_settings()
        return "break"

    def _sort_devices_by(self, column: str) -> None:
        """Sort the cached, read-only inventory without rerunning host discovery."""
        if column not in {"name", "status", "manufacturer", "pnp_id"}:
            return
        reverse = self._device_sort_state.get(column, False)
        self._device_sort_state[column] = not reverse
        self.device_rows.sort(
            key=lambda row: str(row.get(column, "")).casefold(),
            reverse=reverse,
        )
        self._render_devices()
        direction = "descending" if reverse else "ascending"
        self.status.set(f"Локальный список отсортирован: {column} · {direction}")

    def _on_device_selected(self, _event: tk.Event | None = None) -> None:
        selection = self.devices.selection()
        if not selection:
            return
        values = self.devices.item(selection[0], "values")
        if len(values) >= 4:
            self.status.set(
                f"Выбрано устройство: {values[0]} · {values[1]} · {values[2]} · источник: локальный PnP"
            )

    def show_project_quality(self) -> None:
        snapshot = profile_as_dict(DEFAULT_PROFILE)
        messagebox.showinfo(
            "Профиль качества OPlague",
            json.dumps(snapshot, ensure_ascii=False, indent=2),
            parent=self,
        )

    def show_motion_settings(self) -> None:
        """Configure persisted motion and visual-performance preferences."""
        window = tk.Toplevel(self)
        window.title("Настройки движения интерфейса")
        window.resizable(False, False)
        window.transient(self)
        current = self._motion.preferences
        fade_in_window(window, current, app_key="oplague")
        reduce_var = tk.BooleanVar(value=current.reduce_motion)
        eco_var = tk.BooleanVar(value=current.eco_visuals)
        expressive_var = tk.BooleanVar(value=current.expressive_motion)
        frame = ttk.Frame(window, padding=16)
        frame.pack(fill="both", expand=True)
        ttk.Label(frame, text="Кинетика интерфейса", style="Title.TLabel").pack(anchor="w", pady=(0, 8))
        ttk.Checkbutton(frame, text="Reduce Motion — убрать пространственное движение", variable=reduce_var).pack(anchor="w", pady=4)
        ttk.Checkbutton(frame, text="Eco / Low-CPU Visuals — отключить необязательные эффекты", variable=eco_var).pack(anchor="w", pady=4)
        ttk.Checkbutton(frame, text="Expressive Motion — усиленная пружинная кинетика", variable=expressive_var).pack(anchor="w", pady=4)
        ttk.Checkbutton(frame, text="Sync to Transport / BPM", state="disabled").pack(anchor="w", pady=4)
        ttk.Label(frame, text="OPlague не содержит аудиотранспорта или мастер-BPM. Синхронизация недоступна для этой программы.", wraplength=440).pack(anchor="w", pady=(4, 12))
        buttons = ttk.Frame(frame)
        buttons.pack(fill="x")
        def apply() -> None:
            preferences = MotionPreferences(
                reduce_motion=reduce_var.get(),
                eco_visuals=eco_var.get(),
                expressive_motion=expressive_var.get(),
            )
            self._motion.update_preferences(preferences)
            self.drapery_accent.set_preferences(preferences)
            window.destroy()
        ttk.Button(buttons, text="Сохранить", style="Primary.TButton", command=apply).pack(side="right")
        ttk.Button(buttons, text="Отмена", command=window.destroy).pack(side="right", padx=(0, 8))
        window.grab_set()
        window.update_idletasks()
        window.geometry(f"+{self.winfo_rootx() + 120}+{self.winfo_rooty() + 100}")

    def apply_visual_theme(self) -> None:
        """Apply the selected MORA Light/Dark mode to all OPlague surfaces."""
        colors = apply_ui_theme(self, self._theme_mode)
        self._theme_mode = colors["mode"]
        if hasattr(self, "theme_button"):
            self.theme_button.configure(text=f"MORA {self._theme_mode.title()}")

    def toggle_visual_theme(self) -> None:
        """Toggle only between MORA Light and MORA Dark, preserving the choice."""
        self._theme_mode = "light" if self._theme_mode == "dark" else "dark"
        colors = apply_ui_theme(self, self._theme_mode)
        self._theme_mode = colors["mode"]
        if hasattr(self, "theme_button"):
            self.theme_button.configure(text=f"MORA {self._theme_mode.title()}")

    def _layout_metric_inputs(self, event: tk.Event | None = None) -> None:
        width = int(getattr(event, "width", 0) or self.winfo_width())
        columns = 3 if width >= 1080 else 2 if width >= 700 else 1
        for index, panel in enumerate(self.metric_input_panels):
            panel.grid_configure(
                row=index // columns, column=index % columns,
                padx=(0 if index % columns == 0 else 6, 0), pady=4, sticky="nsew",
            )
        for column in range(3):
            self.metric_input_panels[0].master.columnconfigure(column, weight=1 if column < columns else 0)

    def _render_devices(self) -> None:
        """Filter the locally cached inventory without repeating the hardware query."""
        if not hasattr(self, "devices"):
            return
        query = self.device_filter_var.get().strip().casefold() if hasattr(self, "device_filter_var") else ""
        self.devices.delete(*self.devices.get_children())
        shown = 0
        for row in getattr(self, "device_rows", []):
            searchable = " ".join(str(row.get(key, "")) for key in ("name", "status", "manufacturer", "pnp_id")).casefold()
            if query and query not in searchable:
                continue
            self.devices.insert("", "end", values=(row["name"], row["status"], row["manufacturer"], row["pnp_id"]))
            shown += 1
        if hasattr(self, "device_empty_state"):
            if not self.device_rows:
                message = "Здесь появится локальный список после обновления устройств."
            elif shown == 0:
                message = "По этому запросу ничего не найдено. Очистите строку поиска, чтобы показать все устройства."
            else:
                message = ""
            self.device_empty_state.configure(text=message)

    def choose_hardware_benchmark(self) -> None:
        filename = filedialog.askopenfilename(
            parent=self, title="Выберите игровой benchmark JSON",
            filetypes=[("JSON benchmark", "*.json"), ("All files", "*.*")],
        )
        if not filename:
            return
        try:
            data = json.loads(Path(filename).read_text(encoding="utf-8"))
            if not isinstance(data, dict):
                raise ValueError("Benchmark должен содержать JSON-объект.")
            self.hardware_benchmark_data = data
        except (OSError, UnicodeError, json.JSONDecodeError, ValueError) as error:
            messagebox.showerror("Benchmark", str(error), parent=self)
            return
        self.hardware_benchmark_label.set(f"Benchmark: {Path(filename).name}")

    def collect_hardware_stack(self) -> None:
        if self._hardware_stack_running:
            return
        if os.name != "nt":
            messagebox.showinfo(
                "Аппаратный профиль",
                "Сбор live-данных доступен в Windows. На других системах используйте сохранённый JSON-снимок через CLI.",
                parent=self,
            )
            return
        self._hardware_stack_running = True
        self.hardware_collect_button.configure(state="disabled")
        self.status.set("Сбор 15 подсистем OPlague…")
        include_updates = self.hardware_update_search.get()
        game_names = [
            item.strip() for item in self.hardware_game_names.get().split(",") if item.strip()
        ]
        benchmark = dict(self.hardware_benchmark_data) if self.hardware_benchmark_data else None
        driver_catalog = [dict(item) for item in self.inspected_drivers]

        def worker() -> None:
            try:
                snapshot = collect_hardware_snapshot(
                    discover_driver_updates=include_updates, timeout_seconds=120
                )
                report = build_hardware_report(
                    snapshot, benchmark=benchmark,
                    driver_catalog=driver_catalog, games=game_names,
                )
                report = redact_hardware_report(report)
            except Exception as error:
                message = str(error)
                try:
                    self.after(0, lambda message=message: self._finish_hardware_stack_error(message))
                except RuntimeError:
                    pass
                return
            try:
                self.after(0, lambda report=report: self._finish_hardware_stack_report(report))
            except RuntimeError:
                pass

        threading.Thread(target=worker, name="oplague-hardware-probe", daemon=True).start()

    def _finish_hardware_stack_error(self, message: str) -> None:
        self._hardware_stack_running = False
        self.hardware_collect_button.configure(state="normal")
        self.status.set("Сбор аппаратного профиля завершился ошибкой")
        messagebox.showerror("Аппаратный профиль", message, parent=self)

    def _finish_hardware_stack_report(self, report: dict[str, Any]) -> None:
        self._hardware_stack_running = False
        self.hardware_collect_button.configure(state="normal")
        self.hardware_stack_report = report
        self.hardware_stack_result.configure(state="normal")
        self.hardware_stack_result.delete("1.0", "end")
        self.hardware_stack_result.insert("1.0", json.dumps(report, indent=2, ensure_ascii=False))
        self.hardware_stack_result.configure(state="disabled")
        self.tabs.select(4)
        warnings = sum(
            1 for item in report["subsystems"].values()
            if item.get("status") == "warning"
        )
        self.status.set(f"Hardware/Game Stack: {report['subsystem_count']} подсистем; предупреждений: {warnings}; система не изменена")

    def export_hardware_stack_report(self) -> None:
        if self.hardware_stack_report is None:
            messagebox.showinfo("Экспорт отчёта", "Сначала снимите аппаратный профиль.", parent=self)
            return
        destination = filedialog.asksaveasfilename(
            parent=self, title="Экспортировать Hardware/Game Stack",
            defaultextension=".json", filetypes=[("JSON report", "*.json")],
        )
        if not destination:
            return
        try:
            Path(destination).write_text(
                json.dumps(self.hardware_stack_report, indent=2, ensure_ascii=False) + "\n",
                encoding="utf-8",
            )
        except OSError as error:
            messagebox.showerror("Экспорт отчёта", str(error), parent=self)
            return
        self.status.set(f"Hardware/Game Stack экспортирован: {Path(destination).name}")

    def refresh_devices(self) -> None:
        self.status.set("Получение локального списка устройств Windows…"); self.update_idletasks()
        try:
            self._device_queue.put((list_pnp_devices(), None))
        except Exception as error:
            self.status.set("Не удалось получить список устройств")
            messagebox.showerror("Список устройств", str(error), parent=self); return
        self.device_rows = devices
        for index, row in enumerate(devices):
            tags = ("alternate",) if index % 2 else ()
            self.devices.insert(
                "", "end",
                values=(row["name"], row["status"], row["manufacturer"], row["pnp_id"]),
                tags=tags,
            )
        self.status.set(f"Найдено устройств Plug and Play: {len(devices)}")

    def compare_profiles(self) -> None:
        try:
            reference = json.loads(self.metric_reference.get("1.0", "end").strip())
            candidate = json.loads(self.metric_candidate.get("1.0", "end").strip())
            raw_weights = self.metric_weights.get("1.0", "end").strip()
            weights = json.loads(raw_weights) if raw_weights else None
            result = analyze_device_profiles(reference, candidate, weights)
        except (ValueError, TypeError, OverflowError, json.JSONDecodeError) as error:
            self.status.set("Не удалось сравнить профили метрик")
            messagebox.showerror("Анализ метрик", str(error), parent=self)
            return
        self.metric_result.configure(state="normal")
        self.metric_result.delete("1.0", "end")
        self.metric_result.insert("1.0", json.dumps(result, indent=2, ensure_ascii=False))
        self.metric_result.configure(state="disabled")
        self.tabs.select(2)
        self.status.set(
            f"Compared {result['dimension_count']} normalized metrics — "
            f"distance {result['euclidean_distance']:.6f}"
        )

    def choose_package(self) -> None:
        filename = filedialog.askopenfilename(parent=self, title="Выберите пакет драйвера",
          filetypes=[("Поддерживаемые пакеты", "*.inf *.zip"), ("Файлы INF", "*.inf"), ("Архивы ZIP", "*.zip"), ("Все файлы", "*.*")])
        if not filename:
            return
        try:
            data = inspect_package(filename)
        except Exception as error:
            self.status.set("Не удалось проверить пакет")
            messagebox.showerror("Не удалось проверить пакет", str(error), parent=self); return
        self._remember_driver_records(data)
        self.report.configure(state="normal"); self.report.delete("1.0", "end")
        self.report.insert("1.0", json.dumps(data, indent=2, ensure_ascii=False))
        self.report.configure(state="disabled"); self.tabs.select(1)
        self.status.set(f"Проверен файл {data['file_name']} — SHA-256 рассчитан локально")



    def _remember_driver_records(self, report: dict[str, Any]) -> None:
        existing = {item["driver_id"] for item in self.inspected_drivers}
        for item in _driver_records_from_report(report):
            if item["driver_id"] not in existing:
                self.inspected_drivers.append(item)
                existing.add(item["driver_id"])

    def build_compatibility_plan(self) -> None:
        if not self.device_rows:
            messagebox.showinfo("План совместимости", "Сначала обновите список устройств в режиме чтения.", parent=self)
            return
        if not self.inspected_drivers:
            messagebox.showinfo("План совместимости", "Сначала проверьте хотя бы один пакет INF или ZIP с разделом Models.", parent=self)
            return
        try:
            plan = build_candidate_dry_run_plan(
                self.device_rows, self.inspected_drivers,
                host_architecture=platform.machine(),
            )
        except (TypeError, ValueError, OverflowError) as error:
            self.status.set("Не удалось сформировать план совместимости")
            messagebox.showerror("План совместимости", str(error), parent=self)
            return
        self.compatibility_result.configure(state="normal")
        self.compatibility_result.delete("1.0", "end")
        self.compatibility_result.insert("1.0", json.dumps(plan, indent=2, ensure_ascii=False))
        self.compatibility_result.configure(state="disabled")
        summary = plan["summary"]
        self.tabs.select(3)
        self.status.set(
            f"Пробный расчёт: кандидатов с точным ID — {summary['candidate_edges']}; система не изменена"
        )

    def choose_signature_files(self) -> None:
        filenames = filedialog.askopenfilenames(
            parent=self,
            title="Выберите файлы для проверки Authenticode",
            filetypes=[
                ("Подписываемые файлы драйверов", "*.cat *.sys *.dll *.exe *.efi"),
                ("Каталоги подписей", "*.cat"),
                ("Драйверы", "*.sys"),
                ("Все файлы", "*.*"),
            ],
        )
        if not filenames:
            return
        self.status.set("Проверка Authenticode в Windows…")
        self.update_idletasks()
        try:
            report = inspect_authenticode_files(filenames)
        except Exception as error:
            self.status.set("Не удалось проверить цифровые подписи")
            messagebox.showerror("Проверка Authenticode", str(error), parent=self)
            return
        self.signature_result.configure(state="normal")
        self.signature_result.delete("1.0", "end")
        self.signature_result.insert("1.0", json.dumps(report, indent=2, ensure_ascii=False))
        self.signature_result.configure(state="disabled")
        self.tabs.select(4)
        statuses = report["summary"]["statuses"]
        self.status.set(
            f"Проверено подписей: {report['summary']['files']} — "
            + ", ".join(f"{name}: {count}" for name, count in statuses.items())
        )

    def export_report(self) -> None:
        if self.current_report is None:
            messagebox.showinfo("Экспорт отчёта", "Сначала проверьте INF или ZIP-пакет.", parent=self)
            return
        filename = filedialog.asksaveasfilename(
            parent=self, title="Save OPlague registry snapshot",
            defaultextension=".json", filetypes=[("JSON registry", "*.json")],
        )
        if not filename:
            return
        try:
            path = Path(filename)
            registry = load_registry(path) if path.exists() else new_registry()
            packages_by_digest: dict[str, dict[str, Any]] = {}
            for item in self.inspected_drivers:
                digest = item.get("package_sha256")
                if not isinstance(digest, str) or len(digest) != 64:
                    continue
                packages_by_digest.setdefault(digest, {
                    "sha256": digest,
                    "package_id": item.get("package_name", item.get("driver_id", digest[:16])),
                    "drivers": [],
                })["drivers"].append({
                    "driver_id": item.get("driver_id"),
                    "hardware_ids": item.get("hardware_ids", []),
                    "architectures": item.get("architectures", []),
                })
            snapshot = create_snapshot(
                list(self.device_rows), list(packages_by_digest.values()),
                metrics={}, label="OPlague desktop snapshot",
            )
            updated = append_snapshot(registry, snapshot)
            save_registry(path, updated)
        except Exception as error:
            self.status.set("Snapshot save failed")
            messagebox.showerror("Registry snapshot", str(error), parent=self)
            return
        self._show_registry_output({
            "status": "saved", "registry": str(path),
            "revision": updated["revision"], "snapshot": snapshot,
        })
        self.status.set(f"Saved snapshot {snapshot['snapshot_id'][:16]}…")

    def validate_registry_file(self) -> None:
        filename = filedialog.askopenfilename(
            parent=self, title="Select OPlague JSON registry",
            filetypes=[("JSON registry", "*.json"), ("All files", "*.*")],
        )
        if not filename:
            return
        try:
            registry = load_registry(filename)
        except Exception as error:
            messagebox.showerror("Registry validation", str(error), parent=self)
            return
        self._show_registry_output({
            "status": "valid", "registry": str(filename),
            "schema": registry["schema"], "schema_version": registry["schema_version"],
            "revision": registry["revision"], "devices": len(registry["devices"]),
            "packages": len(registry["packages"]), "snapshots": len(registry["snapshots"]),
        })
        self.status.set("JSON registry validated")

    def compare_registry_files(self) -> None:
        filenames = filedialog.askopenfilenames(
            parent=self, title="Select before/after registry JSON files",
            filetypes=[("JSON registry", "*.json"), ("All files", "*.*")],
        )
        if len(filenames) != 2:
            if filenames:
                messagebox.showinfo("Snapshot diff", "Select exactly two registry files.", parent=self)
            return
        try:
            before_registry, after_registry = (load_registry(name) for name in filenames)
            if not before_registry["snapshots"] or not after_registry["snapshots"]:
                raise ValueError("Both registries must contain at least one snapshot")
            diff = snapshot_diff(before_registry["snapshots"][-1], after_registry["snapshots"][-1])
        except Exception as error:
            messagebox.showerror("Snapshot diff", str(error), parent=self)
            return
        self._show_registry_output(diff)
        self.status.set("Compared the latest snapshots from both registries")

    def build_policy_plan_from_file(self) -> None:
        filename = filedialog.askopenfilename(
            parent=self, title="Open policy-gated dry-run JSON",
            filetypes=[("JSON plan input", "*.json"), ("All files", "*.*")],
        )
        if not filename:
            return
        try:
            payload = json.loads(Path(filename).read_text(encoding="utf-8"))
            if not isinstance(payload, dict):
                raise ValueError("Policy plan input must be a JSON object")
            plan = build_policy_dry_run_plan(**payload)
        except (OSError, UnicodeError, ValueError, TypeError, json.JSONDecodeError) as error:
            messagebox.showerror("Policy-gated dry-run", str(error), parent=self)
            self.status.set("Policy-gated dry-run failed")
            return
        self.compatibility_result.configure(state="normal")
        self.compatibility_result.delete("1.0", "end")
        self.compatibility_result.insert("1.0", json.dumps(plan, indent=2, ensure_ascii=False))
        self.compatibility_result.configure(state="disabled")
        self.tabs.select(3)
        self.status.set(f"Policy-gated dry-run: {plan['status']} — no system changes were made")

    def choose_packages(self) -> None:
        filenames = filedialog.askopenfilenames(
            parent=self, title="Выберите пакеты драйверов",
            filetypes=[("Supported packages", "*.inf *.zip"), ("INF files", "*.inf"),
                       ("ZIP files", "*.zip"), ("All files", "*.*")])
        if not filenames:
            return
        try:
            reports = inspect_batch(filenames, inspect_package)
            data = compose_inspection_reports(reports)
        except Exception as error:
            self.status.set("Не удалось выполнить пакетную проверку")
            messagebox.showerror("Не удалось выполнить пакетную проверку", str(error), parent=self)
            return
        for report in reports:
            self._remember_driver_records(report)
        self.report.configure(state="normal")
        self.report.delete("1.0", "end")
        self.report.insert("1.0", json.dumps(data, indent=2, ensure_ascii=False))
        self.report.configure(state="disabled")
        self.tabs.select(1)
        totals = data["totals"]
        self.status.set(
            f"Сформировано отчётов о пакетах: {totals['packages']} — SHA-256 набора {data['bundle_sha256'][:16]}…"
        )

def main() -> int:
    OPlagueApp().mainloop()
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
