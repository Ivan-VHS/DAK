"""Native Pytyliki Workbench view for the repository Control Center.

The window uses Tk/ttk controls and the checked C11 path policy exposed by the
bundled workbench CLI. The browser page remains an optional public preview.
"""
from __future__ import annotations

import json
import os
from pathlib import Path
import subprocess
import sys
import tkinter as tk
from tkinter import messagebox, ttk
from tkinter.scrolledtext import ScrolledText
from urllib.parse import quote
import webbrowser


_STATUS_LABELS = {
    "primary": "ОСНОВНАЯ",
    "host": "HOST-ПРИЛОЖЕНИЕ",
    "partial": "ЧАСТИЧНО",
    "docs": "ДОКУМЕНТАЦИЯ",
    "tool": "ИНСТРУМЕНТ",
}


def _candidate_roots() -> list[Path]:
    candidates: list[Path] = []
    bundle_root = getattr(sys, "_MEIPASS", None)
    if bundle_root:
        candidates.append(Path(bundle_root))
    candidates.extend(
        (
            Path(__file__).resolve().parents[1],
            Path(sys.executable).resolve().parent,
            Path(sys.executable).resolve().parent.parent,
            Path.cwd(),
        )
    )

    unique: list[Path] = []
    seen: set[str] = set()
    for candidate in candidates:
        resolved = candidate.resolve()
        identity = os.path.normcase(str(resolved))
        if identity not in seen:
            seen.add(identity)
            unique.append(resolved)
    return unique


def _catalog_root(candidates: list[Path] | None = None) -> Path:
    for candidate in candidates if candidates is not None else _candidate_roots():
        if (candidate / "control-center" / "catalog.json").is_file():
            return candidate.resolve()
    raise FileNotFoundError("The Control Center catalogue was not included in this build.")


def _repository_root(candidates: list[Path] | None = None) -> Path | None:
    """Return a real checkout root, never the temporary PyInstaller extraction dir."""
    for candidate in candidates if candidates is not None else _candidate_roots():
        if (candidate / "CMakeLists.txt").is_file() and (candidate / "src").is_dir():
            return candidate.resolve()
    return None


def _load_catalog(root: Path) -> dict:
    catalog_path = root / "control-center" / "catalog.json"
    try:
        data = json.loads(catalog_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise RuntimeError(f"Cannot load the Control Center catalogue: {exc}") from exc

    if not isinstance(data, dict) or data.get("schema") != "ivhs.control-center.v1":
        raise RuntimeError("Unsupported Control Center catalogue schema.")
    if not isinstance(data.get("groups"), list) or not isinstance(data.get("links"), dict):
        raise RuntimeError("The Control Center catalogue is missing groups or links.")
    return data


def _fallback_path_check(relative_path: str) -> None:
    """Keep the same fail-closed lexical policy when the native CLI is absent."""
    if not relative_path or len(relative_path.encode("utf-8")) > 4096:
        raise ValueError("The repository path is empty or too long.")
    if relative_path.startswith(("/", "\\")) or (
        len(relative_path) >= 2 and relative_path[1] == ":"
    ):
        raise ValueError("Absolute paths are not accepted.")

    forbidden = set('\\:"<>|?*')
    parts = relative_path.split("/")
    if any(not part or part in {".", ".."} for part in parts):
        raise ValueError("Empty, dot and parent path segments are not accepted.")
    if any(ord(char) < 32 or ord(char) == 127 or char in forbidden for char in relative_path):
        raise ValueError("The repository path contains a forbidden character.")


class ControlCenterWindow(tk.Toplevel):
    """Search and open repository components without starting a local web server."""

    def __init__(self, parent: tk.Misc, cli_path: str | None = None) -> None:
        super().__init__(parent)
        self.parent = parent
        self.cli_path = cli_path
        self.catalog_root = _catalog_root()
        self.root_path = _repository_root()
        self.catalog = _load_catalog(self.catalog_root)
        self._items: dict[str, dict] = {}
        self._groups_by_title = {
            "Все слои": "all",
            **{group["title"]: group["id"] for group in self.catalog["groups"]},
        }
        self._build_window()
        self._populate_tree()
        self.protocol("WM_DELETE_WINDOW", self.destroy)

    def _build_window(self) -> None:
        product = self.catalog.get("product", "Pytyliki")
        center = self.catalog.get("center", "System Control Center")
        self.title(f"{center} · {product}")
        self.geometry("1180x760")
        self.minsize(820, 560)
        self.transient(self.parent)

        shell = ttk.Frame(self, padding=18)
        shell.pack(fill="both", expand=True)

        header = ttk.Frame(shell)
        header.pack(fill="x", pady=(0, 16))
        title_stack = ttk.Frame(header)
        title_stack.pack(side="left", fill="x", expand=True)
        ttk.Label(title_stack, text=product.upper(), font=("Segoe UI Semibold", 18)).pack(anchor="w")
        ttk.Label(title_stack, text=center, font=("Segoe UI", 11)).pack(anchor="w", pady=(2, 0))
        ttk.Label(
            header,
            text=f"{self.catalog.get('repo', '')}  /  NATIVE WORKSPACE",
            font=("Cascadia Mono", 9),
        ).pack(side="right", anchor="e")

        hero = ttk.LabelFrame(shell, text="О ПРОЕКТЕ", padding=12)
        hero.pack(fill="x", pady=(0, 12))
        ttk.Label(
            hero,
            text=self.catalog.get("tagline", ""),
            font=("Segoe UI Semibold", 11),
        ).pack(anchor="w")
        ttk.Label(
            hero,
            text=self.catalog.get("description", ""),
            wraplength=1080,
            justify="left",
        ).pack(anchor="w", pady=(6, 0))

        controls = ttk.Frame(shell)
        controls.pack(fill="x", pady=(0, 10))
        ttk.Label(controls, text="ПОИСК").pack(side="left", padx=(0, 8))
        self.query = tk.StringVar()
        self.search_entry = ttk.Entry(controls, textvariable=self.query, width=42)
        self.search_entry.pack(side="left", fill="x", expand=True)
        self.search_entry.bind("<KeyRelease>", lambda _event: self._populate_tree())
        self.search_entry.bind("<Return>", self._open_selected_local)
        self.search_entry.bind("<Escape>", self._clear_search)

        ttk.Label(controls, text="СЛОЙ").pack(side="left", padx=(16, 8))
        self.group_filter = tk.StringVar(value="Все слои")
        group_box = ttk.Combobox(
            controls,
            textvariable=self.group_filter,
            values=list(self._groups_by_title),
            state="readonly",
            width=27,
        )
        group_box.pack(side="left")
        group_box.bind("<<ComboboxSelected>>", lambda _event: self._populate_tree())

        workspace = ttk.Panedwindow(shell, orient="horizontal")
        workspace.pack(fill="both", expand=True)

        catalogue_panel = ttk.Frame(workspace, padding=(0, 0, 8, 0))
        details_panel = ttk.Frame(workspace, padding=(8, 0, 0, 0))
        workspace.add(catalogue_panel, weight=3)
        workspace.add(details_panel, weight=2)

        ttk.Label(catalogue_panel, text="КОМПОНЕНТЫ ПРОЕКТА").pack(anchor="w", pady=(0, 7))
        columns = ("category", "status")
        self.tree = ttk.Treeview(
            catalogue_panel,
            columns=columns,
            show="tree headings",
            selectmode="browse",
        )
        self.tree.heading("#0", text="Компонент")
        self.tree.heading("category", text="Категория")
        self.tree.heading("status", text="Состояние")
        self.tree.column("#0", width=260, minwidth=160)
        self.tree.column("category", width=145, minwidth=95)
        self.tree.column("status", width=125, minwidth=95)
        tree_scroll = ttk.Scrollbar(catalogue_panel, orient="vertical", command=self.tree.yview)
        self.tree.configure(yscrollcommand=tree_scroll.set)
        self.tree.pack(side="left", fill="both", expand=True)
        tree_scroll.pack(side="right", fill="y")
        self.tree.bind("<<TreeviewSelect>>", self._show_selected)
        self.tree.bind("<Double-1>", self._open_selected_local)

        ttk.Label(details_panel, text="КАРТОЧКА КОМПОНЕНТА").pack(anchor="w", pady=(0, 7))
        self.detail_title = ttk.Label(
            details_panel,
            text="Выбери компонент слева",
            font=("Segoe UI Semibold", 13),
            wraplength=390,
        )
        self.detail_title.pack(anchor="w")
        self.detail_status = ttk.Label(details_panel, text="", font=("Cascadia Mono", 9))
        self.detail_status.pack(anchor="w", pady=(6, 12))
        self.detail_text = ScrolledText(
            details_panel,
            wrap="word",
            height=12,
            font=("Segoe UI", 10),
            relief="flat",
            borderwidth=0,
        )
        self.detail_text.pack(fill="both", expand=True)
        self.detail_text.configure(state="disabled")
        self.path_label = ttk.Label(details_panel, text="", wraplength=390, justify="left")
        self.path_label.pack(anchor="w", fill="x", pady=(10, 8))

        actions = ttk.Frame(details_panel)
        actions.pack(fill="x", pady=(4, 0))
        self.open_local_button = ttk.Button(
            actions,
            text="Открыть локально",
            command=self._open_selected_local,
            state="normal" if self.root_path is not None else "disabled",
        )
        self.open_local_button.pack(side="left")
        self.open_remote_button = ttk.Button(
            actions, text="GitHub ↗", command=self._open_selected_remote
        )
        self.open_remote_button.pack(side="left", padx=(8, 0))

        footer = ttk.Frame(shell)
        footer.pack(fill="x", pady=(12, 0))
        self.count_label = ttk.Label(footer, text="")
        self.count_label.pack(side="left")
        ttk.Button(
            footer,
            text="Репозиторий ↗",
            command=lambda: self._open_link("repo"),
        ).pack(side="right")
        ttk.Button(
            footer,
            text="CI / Actions ↗",
            command=lambda: self._open_link("actions"),
        ).pack(side="right", padx=(0, 8))
        ttk.Button(
            footer,
            text="К основному Workbench",
            command=self._focus_parent,
        ).pack(side="right", padx=(0, 8))

    def _matches(self, group: dict, item: dict, query: str) -> bool:
        searchable = " ".join(
            str(value)
            for value in (
                group.get("title", ""),
                item.get("name", ""),
                item.get("detail", ""),
                item.get("path", ""),
                item.get("status", ""),
            )
        )
        return query in searchable.casefold()

    def _populate_tree(self) -> None:
        self.tree.delete(*self.tree.get_children())
        self._items.clear()
        query = self.query.get().strip().casefold()
        selected_group = self._groups_by_title.get(self.group_filter.get(), "all")
        visible = 0
        total = sum(len(group.get("items", [])) for group in self.catalog["groups"])

        for group_index, group in enumerate(self.catalog["groups"]):
            if selected_group != "all" and selected_group != group.get("id"):
                continue
            for item_index, item in enumerate(group.get("items", [])):
                if not self._matches(group, item, query):
                    continue
                iid = f"{group_index}:{item_index}"
                status = str(item.get("status", "partial"))
                self._items[iid] = {"group": group, "item": item}
                self.tree.insert(
                    "",
                    "end",
                    iid=iid,
                    text=str(item.get("name", "Без названия")),
                    values=(group.get("title", ""), _STATUS_LABELS.get(status, status.upper())),
                )
                visible += 1

        checkout_label = "локальная копия доступна" if self.root_path is not None else "только GitHub · локальной копии нет"
        self.count_label.configure(text=f"{visible} / {total} компонентов · {checkout_label}")
        children = self.tree.get_children()
        if children:
            self.tree.selection_set(children[0])
            self.tree.focus(children[0])
            self._show_selected()
        else:
            self.detail_title.configure(text="Ничего не найдено")
            self.detail_status.configure(text="")
            self.path_label.configure(text="")
            self._set_detail_text("Измени запрос или выбери другой слой.")
            self.open_local_button.configure(state="disabled")
            self.open_remote_button.configure(state="disabled")

    def _selected(self) -> dict | None:
        selected = self.tree.selection()
        return self._items.get(selected[0]) if selected else None

    def _show_selected(self, _event: tk.Event | None = None) -> None:
        record = self._selected()
        if not record:
            return
        group = record["group"]
        item = record["item"]
        status = str(item.get("status", "partial"))
        self.detail_title.configure(text=item.get("name", "Без названия"))
        self.detail_status.configure(
            text=f"{group.get('title', '')}  ·  {_STATUS_LABELS.get(status, status.upper())}"
        )
        self.path_label.configure(text=f"ПУТЬ  {item.get('path', '')}")
        self._set_detail_text(item.get("detail", "Описание отсутствует."))
        self.open_local_button.configure(state="normal" if self.root_path is not None else "disabled")
        self.open_remote_button.configure(state="normal")

    def _set_detail_text(self, value: str) -> None:
        self.detail_text.configure(state="normal")
        self.detail_text.delete("1.0", "end")
        self.detail_text.insert("1.0", value)
        self.detail_text.configure(state="disabled")

    def _native_validate(self, relative_path: str) -> None:
        if self.cli_path and Path(self.cli_path).is_file():
            try:
                completed = subprocess.run(
                    [self.cli_path, "--validate-path", relative_path],
                    capture_output=True,
                    text=True,
                    encoding="utf-8",
                    errors="replace",
                    timeout=5,
                    check=False,
                    shell=False,
                )
            except (OSError, subprocess.TimeoutExpired) as exc:
                raise ValueError(f"Native path validation failed: {exc}") from exc
            if completed.returncode != 0 or completed.stdout.strip() != "safe":
                reason = completed.stderr.strip() or "The native path policy rejected this path."
                raise ValueError(reason)
            return
        _fallback_path_check(relative_path)

    def _resolve_local_path(self, relative_path: str) -> Path:
        if self.root_path is None:
            raise ValueError("В portable-сборке нет исходной копии репозитория. Используй GitHub.")
        self._native_validate(relative_path)
        root = self.root_path.resolve()
        candidate = (root / relative_path).resolve(strict=True)
        try:
            candidate.relative_to(root)
        except ValueError as exc:
            raise ValueError("The resolved path leaves the repository directory.") from exc
        return candidate

    def _open_selected_local(self, _event: tk.Event | None = None) -> None:
        record = self._selected()
        if not record:
            return
        relative_path = str(record["item"].get("path", ""))
        try:
            target = self._resolve_local_path(relative_path)
            if os.name == "nt":
                os.startfile(str(target))  # type: ignore[attr-defined]
            elif sys.platform == "darwin":
                subprocess.Popen(["open", str(target)], shell=False)
            else:
                subprocess.Popen(["xdg-open", str(target)], shell=False)
        except (OSError, ValueError, FileNotFoundError) as exc:
            messagebox.showerror("Не удалось открыть компонент", str(exc), parent=self)
            return

    def _open_selected_remote(self) -> None:
        record = self._selected()
        if not record:
            return
        relative_path = str(record["item"].get("path", ""))
        try:
            self._native_validate(relative_path)
        except ValueError as exc:
            messagebox.showerror("Недопустимый путь", str(exc), parent=self)
            return
        repo = str(self.catalog.get("links", {}).get("repo", "")).rstrip("/")
        if not repo.startswith("https://github.com/"):
            messagebox.showerror("Недопустимая ссылка", "Repository URL is not a GitHub HTTPS URL.", parent=self)
            return
        path_parts = "/".join(quote(part, safe="") for part in relative_path.split("/"))
        target_kind = "blob" if Path(relative_path).suffix or relative_path in {"CMakeLists.txt", "Makefile"} else "tree"
        webbrowser.open(f"{repo}/{target_kind}/main/{path_parts}", new=2)

    def _open_link(self, key: str) -> None:
        url = str(self.catalog.get("links", {}).get(key, ""))
        if url.startswith("https://github.com/"):
            webbrowser.open(url, new=2)

    def _clear_search(self, _event: tk.Event | None = None) -> str:
        self.query.set("")
        self._populate_tree()
        return "break"

    def _focus_parent(self) -> None:
        self.parent.deiconify()
        self.parent.lift()
        self.parent.focus_force()
        self.lift()
