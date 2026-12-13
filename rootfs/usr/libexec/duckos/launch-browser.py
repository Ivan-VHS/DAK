#!/usr/bin/python3
"""Wait for the local Mora document, then replace this process with Firefox."""

from __future__ import annotations

import os
import sys
import time
import urllib.error
import urllib.request

URL = os.environ.get("DUCKOS_MORA_URL", "http://127.0.0.1:8760/")
BROWSER = os.environ.get("DUCKOS_BROWSER", "/usr/bin/firefox-esr")
DEADLINE_SECONDS = 30.0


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
    if not os.path.isfile(BROWSER) or not os.access(BROWSER, os.X_OK):
        raise SystemExit(f"Firefox ESR is not executable: {BROWSER}")
    wait_for_mora()
    os.execv(BROWSER, [BROWSER, "--kiosk", URL])
    return 0


if __name__ == "__main__":
    sys.exit(main())
