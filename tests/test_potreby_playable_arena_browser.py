from __future__ import annotations

import socket
import subprocess
import sys
import time
import urllib.request
import unittest
from pathlib import Path

from playwright.sync_api import sync_playwright


ROOT = Path(__file__).resolve().parents[1]
PAGE_PATH = "/apps/potreby/preview/playable-arena.html"


class PlayableArenaBrowserSmokeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        with socket.socket() as sock:
            sock.bind(("127.0.0.1", 0))
            cls.port = sock.getsockname()[1]
        cls.server = subprocess.Popen(
            [sys.executable, "-m", "http.server", str(cls.port), "--bind", "127.0.0.1"],
            cwd=ROOT,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )
        cls.base_url = f"http://127.0.0.1:{cls.port}"
        ready = False
        for _ in range(60):
            if cls.server.poll() is not None:
                raise RuntimeError("The local Potreby preview server exited early.")
            try:
                with urllib.request.urlopen(cls.base_url + PAGE_PATH, timeout=1):
                    ready = True
                    break
            except OSError:
                time.sleep(0.1)
        if not ready:
            cls.server.terminate()
            raise RuntimeError("The local Potreby preview server did not become ready.")

        cls.playwright = sync_playwright().start()
        cls.browser = cls.playwright.chromium.launch(headless=True)

    @classmethod
    def tearDownClass(cls) -> None:
        cls.browser.close()
        cls.playwright.stop()
        cls.server.terminate()
        cls.server.wait(timeout=5)

    def test_roster_archive_and_two_player_match_start(self) -> None:
        page = self.browser.new_page(viewport={"width": 1440, "height": 960})
        page_errors: list[str] = []
        page.on("pageerror", lambda error: page_errors.append(str(error)))

        page.goto(self.base_url + PAGE_PATH, wait_until="networkidle")
        page.wait_for_function(
            "() => document.querySelector('#status')?.textContent.includes('15 FIGHTERS')",
            timeout=10000,
        )

        self.assertEqual(page.locator(".roster-card").count(), 15)
        self.assertEqual(page.locator("#p1-select option").count(), 15)
        self.assertEqual(page.locator("#p2-select option").count(), 15)

        page.locator("#archive-button").click()
        self.assertTrue(page.locator("#technique-archive").is_visible())
        self.assertEqual(page.locator("#technique-list .tech-row").count(), 40)
        page.locator("#archive-fighter").select_option("shcherbaty")
        self.assertIn("SHCHERBATY", page.locator("#archive-count").inner_text())
        page.locator("#close-archive").click()

        page.locator("#pick-p2").click()
        page.locator('.roster-card[data-fighter="mora"]').click()
        page.locator("#pick-p1").click()
        page.locator('.roster-card[data-fighter="kurt"]').click()
        self.assertEqual(page.locator("#p1-select").input_value(), "kurt")
        self.assertEqual(page.locator("#p2-select").input_value(), "mora")

        self.assertEqual(page.locator("#arena-select option").count(), 13)
        page.locator("#arena-select").select_option("last-ray")
        page.locator("#mode-select").select_option("versus")
        page.locator("#start").click()

        page.wait_for_function("() => document.querySelector('#setup')?.classList.contains('hidden')")
        page.evaluate("() => { game.players[0].meter = 60; }")
        page.keyboard.press("f")
        page.keyboard.press("f")
        page.keyboard.press("g")
        page.keyboard.press("g")
        page.wait_for_function(
            "() => game.players[0].lastTechnique === 'GLASS BREAK'",
            timeout=5000,
        )
        self.assertEqual(page.locator("#p1-name").inner_text(), "Kurt".upper())
        self.assertEqual(page.locator("#p2-name").inner_text(), "Mora".upper())
        self.assertTrue(page.locator("#p1-portrait").evaluate("el => el.style.backgroundImage.includes('ivan') === false"))
        self.assertGreater(len(page.locator("#stage").evaluate("el => el.toDataURL('image/png')")), 1000)
        artifact_dir = ROOT / "build-artifacts"
        artifact_dir.mkdir(exist_ok=True)
        page.screenshot(path=artifact_dir / "potreby-browser-match.png", full_page=True)

        page.locator("#pause-button").click()
        self.assertTrue(page.locator("#pause").is_visible())
        page.locator("#resume").click()
        self.assertFalse(page.locator("#pause").is_visible())
        self.assertEqual(page.locator("#sound-button").count(), 0)
        self.assertNotIn("AudioContext", page.content())

        page.wait_for_function(
            "() => 'serviceWorker' in navigator && navigator.serviceWorker.controller !== null",
            timeout=10000,
        )
        page.evaluate("() => navigator.serviceWorker.ready.then(() => true)")
        page.context.set_offline(True)
        page.reload(wait_until="networkidle")
        page.wait_for_function(
            "() => document.querySelector('#status')?.textContent.includes('15 FIGHTERS')",
            timeout=10000,
        )
        page.locator("#start").click()
        page.wait_for_function("() => document.querySelector('#setup')?.classList.contains('hidden')")
        self.assertEqual(page.locator("#p1-name").inner_text(), "IVAN")
        page.context.set_offline(False)

        self.assertEqual(page_errors, [])
        page.close()


if __name__ == "__main__":
    unittest.main()
