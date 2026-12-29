"""Native Kaskad K3 research workbench.

The visual laboratory plots canonical radix-1000 coefficients returned by the
reference implementation. It does not synthesize unrelated scientific data.
"""
from __future__ import annotations

import ctypes
import json
import math
import os
import sys
import tempfile
from dataclasses import dataclass
from pathlib import Path
from tkinter import messagebox, ttk
import tkinter as tk

_SOURCE_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(_SOURCE_ROOT / "src"))
sys.path.insert(0, str(_SOURCE_ROOT / "design-system"))

from concept_tk import apply_concept_tk  # noqa: E402

from kaskad_k3 import (  # noqa: E402
    RADIX,
    add,
    compare,
    format_k3,
    k3_depth,
    multiply,
    parse_k3,
    subtract,
    to_groups,
    valuation_1000,
)

_MAX_OPERAND_LENGTH = 120
_PREFERENCES_VERSION = 2
_TOKEN_FILE = _SOURCE_ROOT / "design-system" / "ivhs-color-system-v1.json"


@dataclass(frozen=True)
class K3WorkbenchResult:
    operation: str
    left_text: str
    right_text: str
    left_value: int
    right_value: int
    result_text: str
    result_value: int
    groups: tuple[int, ...]
    depth: int
    valuation: int | float
    comparison: int | None = None


def evaluate_k3_operation(left: str, right: str, operation: str) -> K3WorkbenchResult:
    """Evaluate one supported exact operation through the canonical K3 API."""
    if not isinstance(left, str) or not isinstance(right, str):
        raise TypeError("K3 operands must be text.")
    if len(left) > _MAX_OPERAND_LENGTH or len(right) > _MAX_OPERAND_LENGTH:
        raise ValueError(f"Each K3 operand is limited to {_MAX_OPERAND_LENGTH} characters.")

    left_value = parse_k3(left)
    right_value = parse_k3(right)
    if operation == "add":
        result_text = add(left, right)
    elif operation == "subtract":
        result_text = subtract(left, right)
    elif operation == "multiply":
        result_text = multiply(left, right)
    elif operation == "compare":
        relation = compare(left, right)
        difference = left_value - right_value
        result_text = {
            -1: f"{left} < {right}",
            0: f"{left} = {right}",
            1: f"{left} > {right}",
        }[relation]
        groups_value = difference
    else:
        raise ValueError(f"Unsupported K3 operation: {operation!r}")

    if operation != "compare":
        result_value = parse_k3(result_text)
        relation = None
    else:
        result_value = groups_value
    groups = tuple(to_groups(result_value))
    return K3WorkbenchResult(
        operation=operation,
        left_text=left,
        right_text=right,
        left_value=left_value,
        right_value=right_value,
        result_text=result_text,
        result_value=result_value,
        groups=groups,
        depth=k3_depth(result_value),
        valuation=valuation_1000(result_value),
        comparison=relation,
    )


def _set_windows_dpi_awareness() -> None:
    """Request per-monitor DPI awareness before Tk creates native windows."""
    if os.name != "nt":
        return
    try:
        ctypes.windll.shcore.SetProcessDpiAwareness(2)  # type: ignore[attr-defined]
    except (AttributeError, OSError):
        try:
            ctypes.windll.user32.SetProcessDPIAware()  # type: ignore[attr-defined]
        except (AttributeError, OSError):
            pass


def _ui_preferences_path() -> Path:
    if os.name == "nt":
        base = Path(os.environ.get("APPDATA", Path.home() / "AppData" / "Roaming"))
    elif sys.platform == "darwin":
        base = Path.home() / "Library" / "Application Support"
    else:
        base = Path(os.environ.get("XDG_CONFIG_HOME", Path.home() / ".config"))
    return base / "Ivan-VHS" / "Kaskad" / "ui-preferences.json"


def _load_preferences() -> dict[str, object]:
    defaults: dict[str, object] = {
        "version": _PREFERENCES_VERSION,
        "theme": "dark",
        "font_size": 10,
    }
    try:
        data = json.loads(_ui_preferences_path().read_text(encoding="utf-8"))
        if not isinstance(data, dict):
            return defaults
        if data.get("theme") in {"dark", "light"}:
            defaults["theme"] = data["theme"]
        font_size = data.get("font_size")
        if isinstance(font_size, int) and not isinstance(font_size, bool) and 9 <= font_size <= 16:
            defaults["font_size"] = font_size
    except (OSError, json.JSONDecodeError, TypeError, ValueError):
        pass
    return defaults


def _save_preferences(preferences: dict[str, object]) -> bool:
    path = _ui_preferences_path()
    temporary: Path | None = None
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.NamedTemporaryFile(
            mode="w",
            encoding="utf-8",
            prefix=".kaskad-ui-",
            suffix=".tmp",
            dir=path.parent,
            delete=False,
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


def _palette_for(theme: str) -> dict[str, str]:
    fallback = {
        "dark": {
            "page": "#050505", "surface": "#141414", "surfaceRaised": "#1F1F1F",
            "surfaceActive": "#2E2E2E", "text": "#FFFFFF", "textSecondary": "#E4E4E4",
            "textMuted": "#B8B8B8", "border": "#3A3A3A", "accent": "#FFD600",
            "accentHover": "#FFE66E", "selection": "#514400", "input": "#141414",
        },
        "light": {
            "page": "#F6F5F2", "surface": "#FFFFFF", "surfaceRaised": "#EEEDE9",
            "surfaceActive": "#F4E28A", "text": "#080808", "textSecondary": "#303030",
            "textMuted": "#555555", "border": "#D0CFCA", "accent": "#D6A900",
            "accentHover": "#F0C900", "selection": "#F4E28A", "input": "#FFFFFF",
        },
    }
    try:
        tokens = json.loads(_TOKEN_FILE.read_text(encoding="utf-8"))
        semantic = tokens["semantic"][theme]
        required = set(fallback[theme])
        if required.issubset(semantic):
            return {key: str(semantic[key]) for key in required}
    except (OSError, json.JSONDecodeError, KeyError, TypeError):
        pass
    return fallback[theme]


class KaskadWorkbench(tk.Tk):
    """Three-pane desktop workbench for exact finite K3 operations."""

    def __init__(self) -> None:
        _set_windows_dpi_awareness()
        super().__init__()
        self.title("Kaskad · K3 Research Workbench")
        self.minsize(1120, 630)

        screen_width = self.winfo_screenwidth()
        screen_height = self.winfo_screenheight()
        target_width = min(int(screen_width * 0.94), int(screen_height * 0.90 * 16 / 9))
        target_width = max(1120, target_width)
        target_height = round(target_width * 9 / 16)
        left = max(0, (screen_width - target_width) // 2)
        top = max(0, (screen_height - target_height) // 2)
        self.geometry(f"{target_width}x{target_height}+{left}+{top}")
        try:
            self.aspect(16, 9, 16, 9)
        except tk.TclError:
            pass
        try:
            dpi = float(self.winfo_fpixels("1i"))
            self.tk.call("tk", "scaling", max(1.0, dpi / 72.0))
        except (tk.TclError, ValueError):
            pass

        self._preferences = _load_preferences()
        self._theme_mode = str(self._preferences["theme"])
        self._font_size = int(self._preferences["font_size"])
        self._palette = _palette_for(self._theme_mode)
        self.left_value = tk.StringVar(value="1k1")
        self.right_value = tk.StringVar(value="999")
        self.operation = tk.StringVar(value="add")
        self.result_text = tk.StringVar(value="Введите два канонических числа K3 и выполните операцию.")
        self.status_text = tk.StringVar(value="Готово · точная конечная арифметика · локальная сессия")
        self.last_result: K3WorkbenchResult | None = None
        self.history: list[K3WorkbenchResult] = []

        self._build()
        self.bind("<Control-Return>", self._calculate_shortcut)
        self.bind("<Control-l>", self._clear_shortcut)
        self.bind("<Control-Shift-c>", self._copy_shortcut)
        self.bind("<Escape>", self._escape_shortcut)
        self.protocol("WM_DELETE_WINDOW", self._close)

    def _apply_theme(self) -> None:
        p = self._palette
        self.configure(background=p["page"])
        self.option_add("*Font", ("Segoe UI", self._font_size))
        style = ttk.Style(self)
        try:
            style.theme_use("clam")
        except tk.TclError:
            pass

        style.configure(".", background=p["surface"], foreground=p["text"], font=("Segoe UI", self._font_size))
        style.configure("TFrame", background=p["page"])
        style.configure("Panel.TFrame", background=p["surface"], relief="flat", borderwidth=1)
        style.configure("Raised.TFrame", background=p["surfaceRaised"])
        style.configure("Page.TFrame", background=p["page"])
        style.configure("TLabel", background=p["surface"], foreground=p["text"])
        style.configure("Page.TLabel", background=p["page"], foreground=p["text"])
        style.configure("Muted.TLabel", background=p["surface"], foreground=p["textMuted"])
        style.configure("Eyebrow.TLabel", background=p["surface"], foreground=p["accent"],
                        font=("Segoe UI", max(8, self._font_size - 1), "bold"))
        style.configure("Hero.TLabel", background=p["page"], foreground=p["text"],
                        font=("Segoe UI Semibold", self._font_size + 12))
        style.configure("PanelTitle.TLabel", background=p["surface"], foreground=p["text"],
                        font=("Segoe UI Semibold", self._font_size + 1))
        style.configure("Result.TLabel", background=p["surfaceRaised"], foreground=p["accent"],
                        font=("Cascadia Mono", self._font_size + 8, "bold"))
        style.configure("TButton", background=p["surfaceRaised"], foreground=p["text"],
                        bordercolor=p["border"], padding=(13, 9), focusthickness=2, focuscolor=p["accent"])
        style.map("TButton",
                  background=[("disabled", p["surface"]), ("pressed", p["accentHover"]), ("active", p["surfaceActive"])],
                  foreground=[("disabled", p["textMuted"]), ("active", p["text"])])
        style.configure("Accent.TButton", background=p["accent"], foreground="#080808",
                        bordercolor=p["accent"], font=("Segoe UI Semibold", self._font_size), padding=(15, 10))
        style.map("Accent.TButton", background=[("pressed", p["accentHover"]), ("active", p["accentHover"])],
                  foreground=[("disabled", p["textMuted"])])
        style.configure("TEntry", fieldbackground=p["input"], foreground=p["text"],
                        insertcolor=p["accent"], bordercolor=p["border"], padding=(11, 9))
        style.configure("TCombobox", fieldbackground=p["input"], background=p["surfaceRaised"],
                        foreground=p["text"], arrowcolor=p["accent"], padding=(10, 8))
        style.map("TCombobox", fieldbackground=[("readonly", p["input"])],
                  foreground=[("readonly", p["text"])])
        style.configure("Treeview", background=p["surface"], fieldbackground=p["surface"],
                        foreground=p["text"], bordercolor=p["border"], rowheight=30,
                        font=("Cascadia Mono", max(9, self._font_size - 1)))
        style.configure("Treeview.Heading", background=p["surfaceRaised"], foreground=p["textSecondary"],
                        relief="flat", padding=(9, 8), font=("Segoe UI Semibold", max(8, self._font_size - 1)))
        style.map("Treeview", background=[("selected", p["selection"])],
                  foreground=[("selected", p["accent"])])
        style.configure("TScrollbar", background=p["surfaceRaised"], troughcolor=p["surface"])
        style.configure("TSeparator", background=p["border"])
        apply_concept_tk(self, style, "chronos")

    def _build(self) -> None:
        self._palette = _palette_for(self._theme_mode)
        self._apply_theme()
        p = self._palette

        page = ttk.Frame(self, style="Page.TFrame", padding=(22, 18, 22, 14))
        page.pack(fill="both", expand=True)
        page.columnconfigure(0, weight=1)
        page.rowconfigure(1, weight=1)

        header = ttk.Frame(page, style="Page.TFrame")
        header.grid(row=0, column=0, sticky="ew", pady=(0, 16))
        header.columnconfigure(0, weight=1)
        title_stack = ttk.Frame(header, style="Page.TFrame")
        title_stack.grid(row=0, column=0, sticky="w")
        ttk.Label(title_stack, text="KASKAD", style="Hero.TLabel").pack(anchor="w")
        ttk.Label(title_stack, text="K3 RESEARCH  /  EXACT FINITE ARITHMETIC",
                  style="Eyebrow.TLabel").pack(anchor="w", pady=(2, 0))
        header_actions = ttk.Frame(header, style="Page.TFrame")
        header_actions.grid(row=0, column=1, sticky="e")
        ttk.Label(header_actions, text="RADIX 1000  ·  EXACT INTEGER MODEL",
                  style="Eyebrow.TLabel").pack(side="left", padx=(0, 14))
        theme_label = "Светлая тема" if self._theme_mode == "dark" else "Тёмная тема"
        ttk.Button(header_actions, text=theme_label, command=self._toggle_theme).pack(side="left")

        workspace = ttk.Frame(page, style="Page.TFrame")
        workspace.grid(row=1, column=0, sticky="nsew")
        workspace.columnconfigure(0, weight=3, minsize=270)
        workspace.columnconfigure(1, weight=6, minsize=420)
        workspace.columnconfigure(2, weight=3, minsize=245)
        workspace.rowconfigure(0, weight=1)

        inputs = ttk.Frame(workspace, style="Panel.TFrame", padding=17)
        inputs.grid(row=0, column=0, sticky="nsew", padx=(0, 10))
        ttk.Label(inputs, text="CALCULATION INPUT", style="Eyebrow.TLabel").pack(anchor="w")
        ttk.Label(inputs, text="Точная операция K3", style="PanelTitle.TLabel").pack(anchor="w", pady=(4, 6))
        ttk.Label(inputs, text="Используйте каноническую запись. Разделитель k отделяет группы основания 1000.",
                  style="Muted.TLabel", wraplength=290).pack(anchor="w", pady=(0, 16))

        ttk.Label(inputs, text="ЛЕВЫЙ ОПЕРАНД", style="Eyebrow.TLabel").pack(anchor="w")
        self.left_entry = ttk.Entry(inputs, textvariable=self.left_value)
        self.left_entry.pack(fill="x", pady=(5, 13))
        ttk.Label(inputs, text="ПРАВЫЙ ОПЕРАНД", style="Eyebrow.TLabel").pack(anchor="w")
        self.right_entry = ttk.Entry(inputs, textvariable=self.right_value)
        self.right_entry.pack(fill="x", pady=(5, 13))
        ttk.Label(inputs, text="ОПЕРАЦИЯ", style="Eyebrow.TLabel").pack(anchor="w")
        self.operation_box = ttk.Combobox(
            inputs, textvariable=self.operation, state="readonly",
            values=("add", "subtract", "multiply", "compare"),
        )
        self.operation_box.pack(fill="x", pady=(5, 15))
        ttk.Button(inputs, text="Вычислить точно", style="Accent.TButton",
                   command=self.calculate).pack(fill="x")
        action_row = ttk.Frame(inputs, style="Panel.TFrame")
        action_row.pack(fill="x", pady=(8, 0))
        ttk.Button(action_row, text="Очистить", command=self.clear_inputs).pack(side="left", fill="x", expand=True)
        ttk.Button(action_row, text="Пример", command=self.load_example).pack(side="left", fill="x", expand=True, padx=(7, 0))
        ttk.Separator(inputs).pack(fill="x", pady=18)
        ttk.Label(inputs, text="УПРАВЛЕНИЕ", style="Eyebrow.TLabel").pack(anchor="w")
        ttk.Label(inputs, text="Ctrl + Enter  ·  вычислить\nCtrl + L  ·  очистить ввод\nCtrl + Shift + C  ·  копировать результат",
                  style="Muted.TLabel", justify="left").pack(anchor="w", pady=(6, 0))
        ttk.Label(inputs, text="Вычислительная проверка не является математическим доказательством.",
                  style="Muted.TLabel", wraplength=290).pack(anchor="w", side="bottom", pady=(12, 0))

        center = ttk.Frame(workspace, style="Panel.TFrame", padding=16)
        center.grid(row=0, column=1, sticky="nsew", padx=(0, 10))
        center.columnconfigure(0, weight=1)
        center.rowconfigure(3, weight=1)
        result_header = ttk.Frame(center, style="Panel.TFrame")
        result_header.grid(row=0, column=0, sticky="ew", pady=(0, 9))
        ttk.Label(result_header, text="RESULT INSPECTOR", style="Eyebrow.TLabel").pack(side="left")
        ttk.Label(result_header, text="EXACT RESULT  /  GROUP PROFILE",
                  style="Muted.TLabel").pack(side="right")
        result_card = ttk.Frame(center, style="Raised.TFrame", padding=(14, 12))
        result_card.grid(row=1, column=0, sticky="ew", pady=(0, 12))
        ttk.Label(result_card, textvariable=self.result_text, style="Result.TLabel",
                  wraplength=820).pack(anchor="w", fill="x")
        self.result_note = ttk.Label(result_card, text="Группы будут показаны после вычисления.",
                                     style="Muted.TLabel")
        self.result_note.pack(anchor="w", pady=(5, 0))

        chart_header = ttk.Frame(center, style="Panel.TFrame")
        chart_header.grid(row=2, column=0, sticky="ew", pady=(0, 6))
        ttk.Label(chart_header, text="K3 COEFFICIENT MAP", style="Eyebrow.TLabel").pack(side="left")
        ttk.Label(chart_header, text="LSG ←  ·  коэффициенты 0–999",
                  style="Muted.TLabel").pack(side="right")
        chart_frame = ttk.Frame(center, style="Panel.TFrame")
        chart_frame.grid(row=3, column=0, sticky="nsew")
        chart_frame.columnconfigure(0, weight=1)
        chart_frame.rowconfigure(0, weight=1)
        self.group_canvas = tk.Canvas(chart_frame, height=205, highlightthickness=0,
                                      background=p["surface"])
        self.group_canvas.grid(row=0, column=0, sticky="nsew")
        chart_xscroll = ttk.Scrollbar(chart_frame, orient="horizontal", command=self.group_canvas.xview)
        chart_xscroll.grid(row=1, column=0, sticky="ew")
        self.group_canvas.configure(xscrollcommand=chart_xscroll.set)
        self.group_canvas.bind("<Configure>", lambda _event: self._draw_group_chart())

        table_header = ttk.Frame(center, style="Panel.TFrame")
        table_header.grid(row=4, column=0, sticky="ew", pady=(12, 5))
        ttk.Label(table_header, text="POSITIONAL DECOMPOSITION", style="Eyebrow.TLabel").pack(side="left")
        self.group_count_label = ttk.Label(table_header, text="0 групп", style="Muted.TLabel")
        self.group_count_label.pack(side="right")
        table_frame = ttk.Frame(center, style="Panel.TFrame")
        table_frame.grid(row=5, column=0, sticky="ew")
        table_frame.columnconfigure(0, weight=1)
        self.group_table = ttk.Treeview(
            table_frame, columns=("position", "coefficient", "contribution"),
            show="headings", height=5,
        )
        self.group_table.heading("position", text="ПОЗИЦИЯ")
        self.group_table.heading("coefficient", text="КОЭФФИЦИЕНТ")
        self.group_table.heading("contribution", text="ВКЛАД В ЧИСЛО")
        self.group_table.column("position", width=82, anchor="center", stretch=False)
        self.group_table.column("coefficient", width=90, anchor="e", stretch=False)
        self.group_table.column("contribution", width=180, anchor="e", stretch=True)
        self.group_table.grid(row=0, column=0, sticky="ew")
        table_scroll = ttk.Scrollbar(table_frame, orient="vertical", command=self.group_table.yview)
        table_scroll.grid(row=0, column=1, sticky="ns")
        self.group_table.configure(yscrollcommand=table_scroll.set)

        inspector = ttk.Frame(workspace, style="Panel.TFrame", padding=15)
        inspector.grid(row=0, column=2, sticky="nsew")
        ttk.Label(inspector, text="VARIABLE & PARAMETER INSPECTOR",
                  style="Eyebrow.TLabel", wraplength=220).pack(anchor="w")
        ttk.Label(inspector, text="Свойства числа", style="PanelTitle.TLabel").pack(anchor="w", pady=(4, 13))
        self.metric_vars: dict[str, tk.StringVar] = {}
        for key, caption in (
            ("radix", "Основание системы"),
            ("depth", "Глубина записи"),
            ("valuation", "Нулевые группы справа"),
            ("sign", "Знак результата"),
        ):
            block = ttk.Frame(inspector, style="Raised.TFrame", padding=(10, 8))
            block.pack(fill="x", pady=(0, 7))
            ttk.Label(block, text=caption.upper(), style="Eyebrow.TLabel").pack(anchor="w")
            variable = tk.StringVar(value="—")
            self.metric_vars[key] = variable
            ttk.Label(block, textvariable=variable, style="PanelTitle.TLabel").pack(anchor="w", pady=(3, 0))

        ttk.Separator(inspector).pack(fill="x", pady=12)
        ttk.Label(inspector, text="SESSION HISTORY", style="Eyebrow.TLabel").pack(anchor="w")
        history_frame = ttk.Frame(inspector, style="Panel.TFrame")
        history_frame.pack(fill="both", expand=True, pady=(7, 0))
        self.history_list = tk.Listbox(
            history_frame, height=7, activestyle="none",
            background=p["surfaceRaised"], foreground=p["text"],
            selectbackground=p["selection"], selectforeground=p["text"],
            highlightthickness=1, highlightbackground=p["border"],
            relief="flat", borderwidth=0, font=("Cascadia Mono", max(8, self._font_size - 2)),
        )
        self.history_list.pack(fill="both", expand=True)
        self.history_list.bind("<<ListboxSelect>>", self._restore_history)
        ttk.Button(inspector, text="Копировать результат", command=self.copy_result).pack(fill="x", pady=(9, 0))

        footer = ttk.Frame(page, style="Page.TFrame")
        footer.grid(row=2, column=0, sticky="ew", pady=(10, 0))
        ttk.Label(footer, text="KASKAD  ·  K3 FINITE MODEL  ·  CANONICAL API",
                  style="Eyebrow.TLabel").pack(side="left")
        ttk.Label(footer, textvariable=self.status_text, style="Muted.TLabel").pack(side="right")

        self._refresh_history()
        self._draw_group_chart()
        if self.last_result is not None:
            self._render_result(self.last_result)

    def _toggle_theme(self) -> None:
        self._theme_mode = "light" if self._theme_mode == "dark" else "dark"
        self._preferences.update({"theme": self._theme_mode, "font_size": self._font_size})
        _save_preferences(self._preferences)
        for child in self.winfo_children():
            child.destroy()
        self._build()

    def _close(self) -> None:
        self._preferences.update({"theme": self._theme_mode, "font_size": self._font_size})
        _save_preferences(self._preferences)
        self.destroy()

    def calculate(self) -> None:
        try:
            record = evaluate_k3_operation(
                self.left_value.get().strip(),
                self.right_value.get().strip(),
                self.operation.get(),
            )
        except (TypeError, ValueError, ArithmeticError) as exc:
            messagebox.showerror("Некорректная операция K3", str(exc), parent=self)
            self.status_text.set(f"Ввод отклонён · {exc}")
            return

        self.last_result = record
        self.history.insert(0, record)
        del self.history[20:]
        self.result_text.set(record.result_text)
        self._render_result(record)
        self._refresh_history()
        self.status_text.set("Вычисление завершено · точный результат")
    
    def _render_result(self, record: K3WorkbenchResult) -> None:
        p = self._palette
        if record.operation == "compare":
            note = f"Сравнение канонических целых · Δ = {format_k3(record.result_value)}"
        else:
            note = f"{record.operation.upper()} · {len(record.groups)} позиционных групп"
        self.result_note.configure(text=note)
        valuation = "∞ (ноль)" if math.isinf(record.valuation) else str(record.valuation)
        self.metric_vars["radix"].set(f"B = {RADIX}")
        self.metric_vars["depth"].set(f"{record.depth} поз.")
        self.metric_vars["valuation"].set(valuation)
        self.metric_vars["sign"].set("Отрицательный" if record.result_value < 0 else
                                     "Ноль" if record.result_value == 0 else "Положительный")
        self.group_count_label.configure(text=f"{len(record.groups)} групп · LSG слева")
        for row in self.group_table.get_children():
            self.group_table.delete(row)
        for position, coefficient in enumerate(record.groups[:256]):
            contribution = coefficient * (RADIX ** position)
            self.group_table.insert(
                "", "end",
                values=(f"k^{position}", coefficient, f"{contribution:,}".replace(",", " ")),
            )
        if len(record.groups) > 256:
            self.group_table.insert("", "end", values=("…", "…", "Показаны первые 256 групп"))
        self._draw_group_chart()

    def _draw_group_chart(self) -> None:
        canvas = getattr(self, "group_canvas", None)
        if canvas is None:
            return
        p = self._palette
        canvas.delete("all")
        canvas.configure(background=p["surface"])
        record = self.last_result
        if record is None:
            width = max(480, canvas.winfo_width())
            canvas.create_text(width / 2, 95, text="K3 COEFFICIENT PROFILE",
                               fill=p["textMuted"], font=("Segoe UI", 10, "bold"))
            canvas.create_text(width / 2, 120, text="Выполните операцию, чтобы увидеть реальные позиционные коэффициенты.",
                               fill=p["textMuted"], font=("Segoe UI", 9))
            canvas.configure(scrollregion=(0, 0, width, 205))
            return

        groups = record.groups
        step = 54
        left = 52
        chart_width = max(canvas.winfo_width(), left + len(groups) * step + 28)
        top, bottom = 24, 158
        canvas.create_text(13, top, text="999", fill=p["textMuted"], anchor="w",
                           font=("Cascadia Mono", 8))
        canvas.create_text(20, bottom, text="0", fill=p["textMuted"], anchor="w",
                           font=("Cascadia Mono", 8))
        for value in (0, 250, 500, 750, 999):
            y = bottom - (value / 999.0) * (bottom - top)
            canvas.create_line(left, y, chart_width - 12, y, fill=p["border"], dash=(2, 4))
        for index, coefficient in enumerate(groups):
            x = left + index * step + 11
            bar_height = (coefficient / 999.0) * (bottom - top)
            color = p["accent"] if coefficient else p["surfaceActive"]
            canvas.create_rectangle(x, bottom - bar_height, x + 27, bottom,
                                   fill=color, outline="")
            canvas.create_text(x + 13, bottom + 12, text=f"k^{index}",
                               fill=p["textMuted"], font=("Cascadia Mono", 8))
            canvas.create_text(x + 13, max(top - 1, bottom - bar_height - 12),
                               text=str(coefficient), fill=p["textSecondary"],
                               font=("Cascadia Mono", 8))
        canvas.create_text(left, 9, text="КОЭФФИЦИЕНТЫ K3  ·  0–999",
                           fill=p["textMuted"], anchor="w", font=("Segoe UI", 8, "bold"))
        canvas.configure(scrollregion=(0, 0, chart_width, 205))

    def _refresh_history(self) -> None:
        self.history_list.delete(0, "end")
        for item in self.history:
            label = f"{item.operation:<9} {item.result_text}"
            self.history_list.insert("end", label)

    def _restore_history(self, _event: object) -> None:
        selection = self.history_list.curselection()
        if not selection:
            return
        index = selection[0]
        if index >= len(self.history):
            return
        record = self.history[index]
        self.left_value.set(record.left_text)
        self.right_value.set(record.right_text)
        self.operation.set(record.operation)
        self.last_result = record
        self.result_text.set(record.result_text)
        self._render_result(record)
        self.status_text.set("Запись восстановлена из локальной истории")

    def load_example(self) -> None:
        self.left_value.set("1k1")
        self.right_value.set("999")
        self.operation.set("add")
        self.calculate()

    def clear_inputs(self) -> None:
        self.left_value.set("")
        self.right_value.set("")
        self.left_entry.focus_set()
        self.status_text.set("Поля ввода очищены")

    def copy_result(self) -> None:
        if self.last_result is None:
            self.status_text.set("Нет результата для копирования")
            return
        self.clipboard_clear()
        self.clipboard_append(self.last_result.result_text)
        self.status_text.set("Результат скопирован")

    def _calculate_shortcut(self, _event: object) -> str:
        self.calculate()
        return "break"

    def _clear_shortcut(self, _event: object) -> str:
        self.clear_inputs()
        return "break"

    def _copy_shortcut(self, _event: object) -> str:
        self.copy_result()
        return "break"

    def _escape_shortcut(self, _event: object) -> str:
        try:
            self.focus_set()
        except tk.TclError:
            pass
        return "break"


__all__ = ["K3WorkbenchResult", "KaskadWorkbench", "evaluate_k3_operation"]
