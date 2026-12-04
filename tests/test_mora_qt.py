from __future__ import annotations

import os
import unittest
from pathlib import Path

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

try:
    import PySide6
except ImportError:
    PySide6 = None

if PySide6 is not None:
    from PySide6.QtCore import QUrl, Qt
    from PySide6.QtQml import QQmlApplicationEngine
    from PySide6.QtWidgets import QApplication, QMainWindow
    from duckos.mora.controls import MoraSlider
    from duckos.mora.qt_ui import MoraWindow, load_catalog
    from duckos.mora.qml_scene import QML_SOURCE
else:
    Qt = None
    QUrl = None
    QQmlApplicationEngine = None
    QApplication = None
    QMainWindow = None
    MoraSlider = None
    MoraWindow = None
    load_catalog = None
    QML_SOURCE = ""

@unittest.skipUnless(PySide6 is not None, "Install the native-ui extra to run Qt tests")
class MoraQtDesktopTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.application = QApplication.instance() or QApplication(["mora-qt-tests"])

    def test_main_shell_is_a_native_qt_window(self):
        window = MoraWindow()
        self.assertIsInstance(window, QMainWindow)
        self.assertGreaterEqual(len(window.apps), 20)
        self.assertEqual(set(window.apps_by_id), {item["id"] for item in load_catalog()})
        self.assertEqual(window.windowTitle(), "Mora — DuckOS")
        window.close()

    def test_search_updates_the_native_launcher(self):
        window = MoraWindow()
        total = len(window.apps)
        self.assertIn(f"{total} из {total}", window.count_label.text())
        window.search_entry.setText("EXEdotEXE")
        self.assertIn(f"1 из {total}", window.count_label.text())
        window.close()

    def test_qt_quick_scene_compiles_to_a_native_qml_window(self):
        engine = QQmlApplicationEngine()
        engine.loadData(QML_SOURCE.encode("utf-8"), QUrl("mora-scene.qml"))
        self.assertTrue(engine.rootObjects())
        self.assertIn("ApplicationWindow", QML_SOURCE)
        self.assertNotIn("<html", QML_SOURCE.casefold())

    def test_native_slider_enforces_range_and_is_keyboard_accessible(self):
        slider = MoraSlider(Qt.Orientation.Horizontal, minimum=0, maximum=10, value=99)
        self.assertEqual(slider.value(), 10)
        self.assertTrue(slider.accessibleName())
        slider.setValue(3)
        self.assertEqual(slider.value(), 3)

    def test_main_source_has_no_browser_engine_or_tk_runtime(self):
        import duckos.mora.qt_ui as module

        source = Path(module.__file__).read_text(encoding="utf-8")
        self.assertNotIn("QWebEngine", source)
        self.assertNotIn("QWebView", source)
        self.assertNotIn("tkinter", source.casefold())
        self.assertIn("QApplication", source)


if __name__ == "__main__":
    unittest.main()
