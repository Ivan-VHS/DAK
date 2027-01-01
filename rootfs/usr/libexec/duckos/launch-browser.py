#!/usr/bin/python3
"""Launch the native DAK Browser for the Mora session, with a legacy fallback."""

from __future__ import annotations

import os
import sys
import time
import urllib.error
import urllib.request

URL = os.environ.get("DUCKOS_MORA_URL", "http://127.0.0.1:8760/")
DEADLINE_SECONDS = 30.0


def resolve_browser() -> str:
    configured = os.environ.get("DAK_BROWSER") or os.environ.get("DUCKOS_BROWSER")
    candidates = [configured] if configured else [
        "/usr/bin/dak-browser",
        "/usr/bin/firefox-esr",
    ]
    for candidate in candidates:
        if candidate and os.path.isfile(candidate) and os.access(candidate, os.X_OK):
            return candidate
    checked = ", ".join(path for path in candidates if path)
    raise SystemExit(f"No executable browser found. Checked: {checked}")


def wait_for_mora() -> None:
    deadline = time.monotonic() + DEADLINE_SECONDS
    last_error = "no response"
    while time.monotonic() < deadline:
        try:
            with urllib.request.urlopen(URL, timeout=1.0) as response:
                if response.status == 200:
                    return
                last_error = f"HTTP {response.status}"
        except (OSError, urllib.error.URLError, TimeoutError) as error:
            last_error = str(error)
        time.sleep(0.25)
    raise SystemExit(f"Mora did not become ready within {DEADLINE_SECONDS:.0f}s: {last_error}")


def main() -> int:
    browser = resolve_browser()
    wait_for_mora()
    os.execv(browser, [browser, "--kiosk", URL])
    return 0


if __name__ == "__main__":
    sys.exit(main())
