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
    from PySide6.QtCore import QPoint, QPointF, Qt
    from PySide6.QtGui import QWheelEvent
    from PySide6.QtTest import QTest
    from PySide6.QtWidgets import QApplication, QDialog, QLineEdit, QMainWindow, QPlainTextEdit
    from duckos.mora.controls import MoraSlider
    from duckos.mora.qt_ui import MoraWindow
else:
    QPoint = None
    QPointF = None
    Qt = None
    QWheelEvent = None
    QTest = None
    QApplication = None
    QDialog = None
    QLineEdit = None
    QMainWindow = None
    QPlainTextEdit = None
    MoraSlider = None
    MoraWindow = None


@unittest.skipUnless(PySide6 is not None, "Install the native-ui extra to run Qt tests")
class MoraQtDesktopTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.application = QApplication.instance() or QApplication(["mora-qt-tests"])

    def test_main_shell_is_a_native_qt_window(self):
        window = MoraWindow()
        self.assertIsInstance(window, QMainWindow)
        self.assertGreaterEqual(len(window.apps), 29)
        self.assertEqual(window.apps_by_id["mora-commons"]["runtime"], "pyside6")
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
        from PySide6.QtCore import QUrl
        from PySide6.QtQml import QQmlApplicationEngine
        from duckos.mora.qml_scene import QML_SOURCE

        engine = QQmlApplicationEngine()
        engine.loadData(QML_SOURCE.encode("utf-8"), QUrl("mora-scene.qml"))
        self.assertTrue(engine.rootObjects())
        self.assertIn("ApplicationWindow", QML_SOURCE)
        self.assertNotIn("<html", QML_SOURCE.casefold())

    def test_main_source_has_no_browser_engine_or_tk_runtime(self):
        import duckos.mora.qt_ui as module

        source = Path(module.__file__).read_text(encoding="utf-8")
        self.assertNotIn("QWebEngine", source)
        self.assertNotIn("QWebView", source)
        self.assertNotIn("tkinter", source.casefold())
        self.assertIn("QApplication", source)


if __name__ == "__main__":
    unittest.main()
