"""One-command, loopback-only GitHub App setup via the GitHub App Manifest flow."""

from __future__ import annotations

import html
import json
import secrets
import threading
import urllib.error
import urllib.request
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from typing import Any
from urllib.parse import parse_qs, quote, urlsplit

from duckid.errors import ProviderError
from duckid.vault import CredentialVault

GITHUB_MANIFEST_URL = "https://github.com/settings/apps/new"
GITHUB_API_ROOT = "https://api.github.com"
GITHUB_APP_HOME = "https://github.com/Ivan-VHS/DAK"


def build_manifest(callback_base: str, state: str) -> dict[str, Any]:
    """Return a private, webhook-free App manifest for the Duck automation surface."""
    return {
        "name": "DuckID - Ivan-VHS",
        "url": GITHUB_APP_HOME,
        "description": "Local identity broker for trusted Duck applications and Git operations.",
        "public": False,
        "redirect_url": f"{callback_base}/manifest",
        "setup_url": f"{callback_base}/setup?state={state}",
        "setup_on_update": False,
        "request_oauth_on_install": False,
        "default_events": [],
        "default_permissions": {
            "metadata": "read",
            "contents": "write",
            "pull_requests": "write",
            "issues": "write",
            "actions": "read",
            "checks": "read",
            "statuses": "read",
            "workflows": "write",
        },
    }


def exchange_manifest_code(code: str) -> dict[str, Any]:
    """Exchange the one-time manifest code for the App ID and private key."""
    if not code or len(code) > 256 or any(ch not in "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789" for ch in code):
        raise ProviderError("GitHub returned an invalid App registration code.")

    request = urllib.request.Request(
        f"{GITHUB_API_ROOT}/app-manifests/{quote(code, safe='')}/conversions",
        data=b"",
        headers={
            "Accept": "application/vnd.github+json",
            "X-GitHub-Api-Version": "2026-03-10",
            "User-Agent": "DuckID/0.2",
        },
        method="POST",
    )
    try:
        with urllib.request.urlopen(request, timeout=20) as response:
            payload = json.loads(response.read().decode("utf-8"))
    except urllib.error.HTTPError as exc:
        raise ProviderError(
            f"GitHub App registration exchange failed (HTTP {exc.code})."
        ) from exc
    except (urllib.error.URLError, TimeoutError, OSError) as exc:
        raise ProviderError("Could not complete GitHub App registration.") from exc
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise ProviderError("GitHub returned an unreadable App registration response.") from exc

    if not isinstance(payload, dict):
        raise ProviderError("GitHub returned an invalid App registration response.")

    app_id = payload.get("id")
    private_key = payload.get("pem")
    slug = payload.get("slug")
    if not isinstance(app_id, int) or not isinstance(private_key, str) or "PRIVATE KEY" not in private_key:
        raise ProviderError("GitHub did not return the App ID and private key.")
    if not isinstance(slug, str) or not slug:
        raise ProviderError("GitHub did not return the App slug.")
    return {"app_id": str(app_id), "private_key": private_key, "slug": slug}


def run_github_app_bootstrap(
    *,
    vault: CredentialVault | None = None,
    open_browser=webbrowser.open,
) -> int:
    """Create, install, and save a private GitHub App without exposing its PEM."""
    vault = vault or CredentialVault()
    # Do not create a remote App unless its private key can be saved securely.
    vault.check_available()
    state = secrets.token_urlsafe(32)
    completed = threading.Event()
    state_data: dict[str, Any] = {"app": None, "error": None}

    class Handler(BaseHTTPRequestHandler):
        def log_message(self, _format: str, *_args: Any) -> None:
            # Query strings carry one-time authorization codes; never log them.
            return

        def _respond(self, status: int, title: str, message: str, link: str | None = None) -> None:
            link_html = ""
            if link:
                safe_link = html.escape(link, quote=True)
                link_html = f'<p><a href="{safe_link}">Continue to GitHub installation</a></p>'
            page = (
                "<!doctype html><html lang='en'><meta charset='utf-8'>"
                "<meta name='viewport' content='width=device-width,initial-scale=1'>"
                "<title>DuckID setup</title><body style='font:16px system-ui;max-width:720px;"
                "margin:10vh auto;padding:24px;background:#101010;color:#eee'>"
                f"<h1>{html.escape(title)}</h1><p>{html.escape(message)}</p>{link_html}"
                "</body></html>"
            ).encode("utf-8")
            self.send_response(status)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(page)))
            self.send_header("Cache-Control", "no-store")
            self.send_header("X-Content-Type-Options", "nosniff")
            self.end_headers()
            self.wfile.write(page)

        def do_GET(self) -> None:
            parsed = urlsplit(self.path)
            query = parse_qs(parsed.query)
            received_state = query.get("state", [""])[0]

            if parsed.path == "/":
                if received_state != state:
                    self._respond(400, "Invalid setup state", "Reload DuckID setup from the CLI.")
                    return
                manifest_json = json.dumps(
                    build_manifest(callback_base, state),
                    separators=(",", ":"),
                )
                action = f"{GITHUB_MANIFEST_URL}?state={state}"
                safe_manifest = html.escape(manifest_json, quote=True)
                safe_action = html.escape(action, quote=True)
                page = (
                    "<!doctype html><html lang='en'><meta charset='utf-8'>"
                    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
                    "<title>Connect DuckID to GitHub</title><body style='font:16px system-ui;"
                    "max-width:720px;margin:10vh auto;padding:24px;background:#101010;color:#eee'>"
                    "<h1>Connect DuckID to GitHub</h1>"
                    "<p>GitHub will show the requested repository permissions before creation. "
                    "You will choose which repositories to install it on.</p>"
                    f"<form method='post' action='{safe_action}'>"
                    f"<input type='hidden' name='manifest' value='{safe_manifest}'>"
                    "<button style='padding:12px 18px'>Continue to GitHub</button></form>"
                    "</body></html>"
                ).encode("utf-8")
                self.send_response(200)
                self.send_header("Content-Type", "text/html; charset=utf-8")
                self.send_header("Content-Length", str(len(page)))
                self.send_header("Cache-Control", "no-store")
                self.send_header("X-Content-Type-Options", "nosniff")
                self.end_headers()
                self.wfile.write(page)
                return

            if parsed.path == "/manifest":
                if received_state != state:
                    self._respond(400, "Invalid registration state", "The GitHub callback did not match this setup session.")
                    return
                code = query.get("code", [""])[0]
                try:
                    app = exchange_manifest_code(code)
                    state_data["app"] = app
                    vault.put(
                        "github-app",
                        {
                            "app_id": app["app_id"],
                            "private_key": app["private_key"],
                            "app_slug": app["slug"],
                        },
                    )
                    install_url = f"https://github.com/apps/{quote(app['slug'], safe='')}/installations/new"
                    self._respond(
                        200,
                        "GitHub App created",
                        "DuckID has stored the App key in the OS credential manager. "
                        "Choose the repositories where this App may operate.",
                        install_url,
                    )
                except Exception as exc:
                    state_data["error"] = str(exc)
                    self._respond(400, "GitHub App setup failed", str(exc))
                    threading.Thread(target=server.shutdown, daemon=True).start()
                return

            if parsed.path == "/setup":
                if received_state != state:
                    self._respond(400, "Invalid installation state", "The installation callback did not match this setup session.")
                    return
                installation_id = query.get("installation_id", [""])[0]
                if not installation_id.isdigit():
                    self._respond(400, "Installation not found", "GitHub did not return a valid installation ID.")
                    return
                app = state_data.get("app")
                if app is None:
                    self._respond(400, "App setup incomplete", "Create the GitHub App first, then install it.")
                    return
                vault.put(
                    "github-app",
                    {
                        "app_id": app["app_id"],
                        "installation_id": installation_id,
                        "private_key": app["private_key"],
                        "app_slug": app["slug"],
                    },
                )
                vault.delete("github-installation")
                state_data["installed"] = True
                completed.set()
                self._respond(
                    200,
                    "DuckID is connected",
                    f"GitHub App installation {installation_id} was saved in the OS credential manager. "
                    "You can close this page and return to the terminal.",
                )
                threading.Thread(target=server.shutdown, daemon=True).start()
                return

            self._respond(404, "Not found", "This DuckID setup route does not exist.")

    server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    host, port = server.server_address
    callback_base = f"http://{host}:{port}"
    setup_url = f"{callback_base}/?state={state}"

    print("Opening GitHub to create your private DuckID App.")
    print("GitHub will ask you to confirm permissions and select repositories.")
    print(f"If the browser does not open, visit: {setup_url}")
    try:
        opened = open_browser(setup_url)
    except Exception:
        opened = False
    if not opened:
        print(f"Open this address in your browser: {setup_url}")

    try:
        server.serve_forever(poll_interval=0.25)
    except KeyboardInterrupt:
        print("\nDuckID setup cancelled.")
        return 130
    finally:
        server.server_close()

    if state_data.get("error"):
        print(f"DuckID setup failed: {state_data['error']}")
        return 2
    if not completed.is_set():
        print("DuckID setup ended before the App was installed.")
        return 2

    print("GitHub App created and installed. Credentials are stored in the OS credential manager.")
    print("Git can now use: git config --global --replace-all credential.helper duckid")
    return 0
