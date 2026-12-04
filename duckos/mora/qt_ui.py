"""Mora native user-space launcher built with PySide6.

This is a launcher catalogue, not a compositor, window manager or OS shell.
Built-in entries are metadata-only until their dedicated native adapters exist.
"""
from __future__ import annotations

import argparse
import json
import os
import sys
from pathlib import Path
from typing import Any

from PySide6.QtCore import QSaveFile, QStandardPaths, QIODevice, Qt
from PySide6.QtGui import QAction, QFont
from PySide6.QtWidgets import (
    QApplication,
    QComboBox,
    QDialog,
    QDialogButtonBox,
    QHBoxLayout,
    QLabel,
    QLineEdit,
    QListWidget,
    QListWidgetItem,
    QMainWindow,
    QMessageBox,
    QPushButton,
    QVBoxLayout,
    QWidget,
)

ROOT = Path(__file__).resolve().parents[2]
CATALOG_PATH = ROOT / "mora" / "apps.json"

PALETTES = {
    "light": {
        "background": "#f5f3fa",
        "surface": "#ffffff",
        "text": "#211f31",
        "muted": "#66627a",
        "accent": "#5b43b5",
        "border": "#d6d0e7",
    },
    "dark": {
        "background": "#10142a",
        "surface": "#191e39",
        "text": "#f5f4ff",
        "muted": "#a8adc8",
        "accent": "#a78bfa",
        "border": "#3b4262",
    },
}


def load_catalog(path: Path = CATALOG_PATH) -> list[dict[str, Any]]:
    """Load and validate the packaged application catalogue without side effects."""
    if path.is_symlink() or not path.is_file():
        raise ValueError(f"application catalogue is not a regular file: {path}")
    if path.stat().st_size > 2 * 1024 * 1024:
        raise ValueError("application catalogue exceeds 2 MiB")
    try:
        payload = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise ValueError(f"cannot read application catalogue: {error}") from error
    if not isinstance(payload, dict) or not isinstance(payload.get("built_in_apps"), list):
        raise ValueError("application catalogue must contain a built_in_apps array")

    apps: list[dict[str, Any]] = []
    seen: set[str] = set()
    for index, item in enumerate(payload["built_in_apps"]):
        if not isinstance(item, dict):
            raise ValueError(f"catalogue item {index} must be an object")
        app_id = item.get("id")
        name = item.get("name")
        if not isinstance(app_id, str) or not app_id.strip():
            raise ValueError(f"catalogue item {index} has no stable id")
        if not isinstance(name, str) or not name.strip():
            raise ValueError(f"catalogue item {index} has no display name")
        normalized = app_id.casefold()
        if normalized in seen:
            raise ValueError(f"duplicate application id: {app_id}")
        seen.add(normalized)
        apps.append(dict(item))
    if not apps:
        raise ValueError("application catalogue is empty")
    return apps


def preferences_path() -> Path:
    base = QStandardPaths.writableLocation(QStandardPaths.StandardLocation.AppConfigLocation)
    if not base:
        base = str(Path.home() / ".config" / "ivan-vhs" / "mora")
    return Path(base) / "preferences.json"


def load_preferences() -> dict[str, Any]:
    path = preferences_path()
    if path.is_symlink() or not path.is_file():
        return {"version": 1, "theme": "light"}
    try:
        if path.stat().st_size > 64 * 1024:
            return {"version": 1, "theme": "light"}
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError):
        return {"version": 1, "theme": "light"}
    theme = value.get("theme") if isinstance(value, dict) else None
    return {"version": 1, "theme": theme if theme in PALETTES else "light"}


def save_preferences(value: dict[str, Any]) -> None:
    """Persist preferences atomically using QSaveFile."""
    theme = value.get("theme")
    if theme not in PALETTES:
        raise ValueError("theme must be light or dark")
    path = preferences_path()
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.is_symlink():
        raise ValueError("preferences path must not be a symbolic link")
    file = QSaveFile(str(path))
    if not file.open(QIODevice.OpenModeFlag.WriteOnly):
        raise OSError(file.errorString())
    data = (json.dumps({"version": 1, "theme": theme}, sort_keys=True) + "\n").encode("utf-8")
    if file.write(data) != len(data):
        file.cancelWriting()
        raise OSError(file.errorString())
    if not file.commit():
        raise OSError(file.errorString())


class AppDetailsDialog(QDialog):
    def __init__(self, app: dict[str, Any], parent: QWidget | None = None) -> None:
        super().__init__(parent)
        self.setWindowTitle(str(app["name"]))
        self.setMinimumWidth(420)
        layout = QVBoxLayout(self)
        title = QLabel(str(app["name"]))
        title.setObjectName("appTitle")
        title.setFont(QFont(title.font().family(), 16, QFont.Weight.DemiBold))
        layout.addWidget(title)
        rows = (
            ("Application ID", app.get("id", "")),
            ("Category", app.get("category", "Uncategorised")),
            ("Panel route", app.get("panel", "Not connected")),
            ("Maturity", app.get("maturity", "catalogue-only")),
        )
        for label, value in rows:
            text = QLabel(f"<b>{label}</b><br>{value}")
            text.setTextFormat(Qt.TextFormat.RichText)
            text.setWordWrap(True)
            layout.addWidget(text)
        note = QLabel(
            "This entry is a launcher catalogue record. Dedicated application "
            "behavior is available only where an explicit native adapter exists."
        )
        note.setWordWrap(True)
        layout.addWidget(note)
        buttons = QDialogButtonBox(QDialogButtonBox.StandardButton.Close)
        buttons.rejected.connect(self.reject)
        buttons.accepted.connect(self.accept)
        layout.addWidget(buttons)


class MoraWindow(QMainWindow):
    def __init__(self, apps: list[dict[str, Any]] | None = None) -> None:
        super().__init__()
        self.apps = load_catalog() if apps is None else apps
        self.apps_by_id = {str(app["id"]): app for app in apps}
        self.theme = load_preferences()["theme"]
        self.setWindowTitle("Mora — DuckOS")
        self.resize(1040, 720)

        central = QWidget(self)
        root = QVBoxLayout(central)
        header = QHBoxLayout()
        brand = QLabel("MORA")
        brand.setObjectName("brand")
        brand.setFont(QFont(brand.font().family(), 24, QFont.Weight.Bold))
        header.addWidget(brand)
        header.addStretch(1)
        self.theme_selector = QComboBox()
        self.theme_selector.addItem("MORA Light", "light")
        self.theme_selector.addItem("MORA Dark", "dark")
        self.theme_selector.setCurrentIndex(0 if self.theme == "light" else 1)
        self.theme_selector.currentIndexChanged.connect(self._theme_changed)
        header.addWidget(self.theme_selector)
        root.addLayout(header)

        self.search = QLineEdit()
        self.search_entry = self.search
        self.search.setPlaceholderText("Search applications by name or category…")
        self.search.textChanged.connect(self._filter)
        root.addWidget(self.search)
        self.count_label = QLabel(f"{len(self.apps)} из {len(self.apps)}")
        root.addWidget(self.count_label)

        body = QHBoxLayout()
        self.app_list = QListWidget()
        self.app_list.itemDoubleClicked.connect(self._show_selected)
        for app in self.apps:
            item = QListWidgetItem(f'{app["name"]}  ·  {app.get("category", "app")}')
            item.setData(Qt.ItemDataRole.UserRole, app["id"])
            self.app_list.addItem(item)
        body.addWidget(self.app_list, 2)

        self.details = QLabel("Select an application to inspect its catalogue entry.")
        self.details.setAlignment(Qt.AlignmentFlag.AlignTop)
        self.details.setWordWrap(True)
        self.details.setObjectName("details")
        body.addWidget(self.details, 3)
        root.addLayout(body, 1)

        footer = QHBoxLayout()
        footer.addWidget(QLabel(f"{len(self.apps)} catalogue entries · Local metadata only"))
        footer.addStretch(1)
        open_button = QPushButton("View details")
        open_button.clicked.connect(self._show_selected)
        footer.addWidget(open_button)
        root.addLayout(footer)
        self.setCentralWidget(central)

        menu = self.menuBar().addMenu("&Mora")
        about = QAction("&About Mora", self)
        about.triggered.connect(self._about)
        menu.addAction(about)
        self.app_list.setCurrentRow(0)
        self._show_selected()
        self._apply_theme()

    def _filter(self, text: str) -> None:
        query = text.casefold().strip()
        visible_count = 0
        for index in range(self.app_list.count()):
            item = self.app_list.item(index)
            app_id = str(item.data(Qt.ItemDataRole.UserRole))
            app = self.apps_by_id.get(app_id, {})
            searchable = " ".join(str(app.get(key, "")) for key in ("id", "name", "category", "panel"))
            hidden = query not in searchable.casefold()
            item.setHidden(hidden)
            if not hidden:
                visible_count += 1
        self.count_label.setText(f"{visible_count} из {len(self.apps)}")

    def _show_selected(self, *_: Any) -> None:
        item = self.app_list.currentItem()
        if item is None:
            self.details.setText("No application selected.")
            return
        app_id = item.data(Qt.ItemDataRole.UserRole)
        app = next((entry for entry in self.apps if entry["id"] == app_id), None)
        if app is None:
            self.details.setText("The selected catalogue entry is no longer available.")
            return
        self.details.setText(
            f'<h2>{app["name"]}</h2>'
            f'<p><b>ID:</b> {app["id"]}</p>'
            f'<p><b>Category:</b> {app.get("category", "Uncategorised")}</p>'
            f'<p><b>Panel:</b> {app.get("panel", "Not connected")}</p>'
            "<p>This is a launcher catalogue entry. The dedicated application "
            "adapter and persistence layer may not yet be implemented.</p>"
        )
        self.details.setTextFormat(Qt.TextFormat.RichText)

    def _theme_changed(self, *_: Any) -> None:
        self.theme = str(self.theme_selector.currentData())
        save_preferences({"theme": self.theme})
        self._apply_theme()

    def _apply_theme(self) -> None:
        palette = PALETTES[self.theme]
        self.setStyleSheet(
            f"QMainWindow, QWidget {{ background: {palette['background']}; color: {palette['text']}; }}"
            f"QLineEdit, QListWidget, QComboBox, QLabel#details {{ background: {palette['surface']}; "
            f"border: 1px solid {palette['border']}; padding: 8px; }}"
            f"QPushButton {{ background: {palette['accent']}; color: white; padding: 8px 14px; border-radius: 6px; }}"
            "QPushButton:hover { opacity: 0.9; }"
        )

    def _about(self) -> None:
        QMessageBox.information(
            self,
            "About Mora",
            "Mora is a local user-space launcher for DAK. It does not replace the "
            "DuckOS compositor, window manager, boot shell or kernel.",
        )


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Mora native PySide6 launcher")
    parser.add_argument("--self-test", action="store_true", help="validate the packaged app catalog and exit")
    parser.add_argument("--catalog", type=Path, default=CATALOG_PATH, help="catalogue JSON path")
    args = parser.parse_args(argv)
    try:
        apps = load_catalog(args.catalog)
    except (OSError, ValueError) as error:
        print(f"mora: {error}", file=sys.stderr)
        return 2
    if args.self_test:
        print(f"Mora catalogue OK: {len(apps)} applications")
        return 0
    application = QApplication(sys.argv[:1])
    window = MoraWindow(apps)
    window.show()
    return application.exec()


if __name__ == "__main__":
    raise SystemExit(main())
