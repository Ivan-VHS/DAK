"""Start the loopback identity authority on demand for native Duck apps."""
from __future__ import annotations

import json
import os
import subprocess
import sys
import time
import urllib.error
import urllib.request
from urllib.parse import urlsplit

from duckid.errors import DuckIDError


def ensure_local_issuer(issuer: str) -> None:
    parsed = urlsplit(issuer)
    if parsed.scheme != "http" or parsed.hostname != "127.0.0.1":
        raise DuckIDError("Automatic issuer startup is restricted to 127.0.0.1.")
    health_url = issuer.rstrip("/") + "/healthz"
    try:
        with urllib.request.urlopen(health_url, timeout=1) as response:
            payload = json.loads(response.read().decode("utf-8"))
            if response.status == 200 and payload.get("service") == "DuckID" and payload.get("issuer") == issuer:
                return
    except (urllib.error.URLError, TimeoutError, OSError, json.JSONDecodeError):
        pass

    command = [sys.executable, "-m", "duckid.cli", "serve", "--host", "127.0.0.1", "--port", str(parsed.port or 8768)]
    options = {"stdin": subprocess.DEVNULL, "stdout": subprocess.DEVNULL, "stderr": subprocess.DEVNULL, "close_fds": True}
    if os.name == "nt":
        options["creationflags"] = getattr(subprocess, "DETACHED_PROCESS", 0x00000008) | getattr(subprocess, "CREATE_NEW_PROCESS_GROUP", 0x00000200)
    else:
        options["start_new_session"] = True
    try:
        subprocess.Popen(command, **options)
    except OSError as exc:
        raise DuckIDError("Could not start the local DuckID issuer process.") from exc

    deadline = time.monotonic() + 5
    while time.monotonic() < deadline:
        try:
            with urllib.request.urlopen(health_url, timeout=0.5) as response:
                payload = json.loads(response.read().decode("utf-8"))
                if response.status == 200 and payload.get("service") == "DuckID" and payload.get("issuer") == issuer:
                    return
        except (urllib.error.URLError, TimeoutError, OSError, json.JSONDecodeError):
            time.sleep(0.1)
    raise DuckIDError("Local DuckID issuer did not become ready. Run 'duckid serve' to inspect startup errors.")
