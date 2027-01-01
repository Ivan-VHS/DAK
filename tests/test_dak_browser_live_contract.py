#!/usr/bin/env python3
"""Static integration checks for the first-party DAK Browser in Live images."""

from __future__ import annotations

import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def read_text(relative_path: str) -> str:
    return (ROOT / relative_path).read_text(encoding="utf-8")


class DakBrowserLiveContractTests(unittest.TestCase):
    def test_live_image_installs_qt_webengine_runtime(self) -> None:
        packages = {
            line.strip()
            for line in read_text("packaging/live-build/dak.list.chroot").splitlines()
            if line.strip() and not line.lstrip().startswith("#")
        }
        self.assertTrue(
            {
                "qt6-base-dev",
                "qt6-webengine-dev",
                "libqt6webenginecore6-bin",
                "libqt6webengine6-data",
                "qt6-qpa-plugins",
            }.issubset(packages)
        )

    def test_live_image_builds_and_installs_native_browser(self) -> None:
        hook = read_text("packaging/live-build/0500-install-dak.hook.chroot")
        self.assertIn('cmake -S "$SOURCE/desktop-native"', hook)
        self.assertIn("-DDAK_BUILD_BROWSER=ON", hook)
        self.assertIn("-DCMAKE_INSTALL_PREFIX=/usr", hook)
        self.assertIn("--target dak-browser", hook)
        self.assertIn('cmake --install "$BROWSER_BUILD" --component Browser', hook)
        cmake = read_text("desktop-native/CMakeLists.txt")
        self.assertIn("install(TARGETS dak-browser RUNTIME DESTINATION bin COMPONENT Browser)", cmake)
        self.assertIn("[ ! -x /usr/bin/dak-browser ]", hook)
        self.assertIn("/usr/share/applications/dak-browser.desktop", hook)

    def test_live_session_uses_the_installed_native_compositor(self) -> None:
        session = read_text("packaging/live-build/dak-session")
        hook = read_text("packaging/live-build/0500-install-dak.hook.chroot")
        self.assertIn("COMPOSITOR=/usr/bin/duckos-mora-x11", session)
        self.assertIn("duckos-mora-x11", hook)

    def test_live_session_prefers_dak_browser(self) -> None:
        session = read_text("packaging/live-build/dak-session")
        self.assertIn("if [ -x /usr/bin/dak-browser ]; then", session)
        self.assertIn('/usr/bin/dak-browser --kiosk "$MORA_URL"', session)
        self.assertIn("firefox-esr --kiosk", session)
        self.assertLess(
            session.index("/usr/bin/dak-browser --kiosk"),
            session.index("firefox-esr --kiosk"),
        )

    def test_mora_catalog_registers_first_party_browser(self) -> None:
        manifest = json.loads(read_text("mora/apps.json"))
        apps = manifest["built_in_apps"]
        browser = next(app for app in apps if app["id"] == "mora-browser")
        self.assertEqual(browser["name"], "DAK Browser")
        self.assertEqual(browser["execution_surface"], "native-process")
        self.assertEqual(browser["native_process_launch"], "native_allowlisted_user_confirmed")

    def test_native_browser_has_standard_install_destination(self) -> None:
        cmake = read_text("desktop-native/CMakeLists.txt")
        browser_source = read_text("desktop-native/src/dak_browser.cpp")
        self.assertIn("add_executable(dak-browser src/dak_browser.cpp)", cmake)
        self.assertIn("install(TARGETS dak-browser RUNTIME DESTINATION bin)", cmake)
        self.assertIn("QStackedWidget *content_", browser_source)
        self.assertNotIn("startPageHtml()", browser_source)
        self.assertNotIn("view_->setHtml(", browser_source)


if __name__ == "__main__":
    unittest.main(verbosity=2)
