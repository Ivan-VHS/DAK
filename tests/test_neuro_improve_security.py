"""Security regression tests for the DAK model-provider boundary."""
from __future__ import annotations

import sys
import threading
import unittest
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "agent"))
from neuro_improve import call_model, validate_endpoint  # noqa: E402


class ProviderEndpointTests(unittest.TestCase):
    def test_rejects_query_strings_and_fragments(self) -> None:
        for endpoint in (
            "https://provider.example/v1/chat/completions?api_key=secret",
            "https://provider.example/v1/chat/completions#fragment",
        ):
            with self.subTest(endpoint=endpoint):
                with self.assertRaises(RuntimeError):
                    validate_endpoint(endpoint)

    def test_rejects_non_loopback_plain_http(self) -> None:
        with self.assertRaises(RuntimeError):
            validate_endpoint("http://provider.example/v1/chat/completions")

    def test_accepts_loopback_http_for_local_models(self) -> None:
        self.assertEqual(
            validate_endpoint("http://127.0.0.1:8080/v1/chat/completions"),
            "http://127.0.0.1:8080/v1/chat/completions",
        )


class RedirectIsolationTests(unittest.TestCase):
    def test_authenticated_request_is_not_followed_to_redirect_target(self) -> None:
        captured_authorization: list[str | None] = []

        class Handler(BaseHTTPRequestHandler):
            def do_POST(self) -> None:  # noqa: N802
                if self.path == "/redirect":
                    self.send_response(307)
                    self.send_header("Location", f"http://127.0.0.1:{self.server.server_port}/capture")
                    self.end_headers()
                    return
                if self.path == "/capture":
                    captured_authorization.append(self.headers.get("Authorization"))
                    self.send_response(200)
                    self.send_header("Content-Type", "application/json")
                    self.end_headers()
                    self.wfile.write(b'{"choices":[{"message":{"content":"{}"}}]}')
                    return
                self.send_error(404)

            def log_message(self, _format: str, *args: object) -> None:
                return

        server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        worker = threading.Thread(target=server.serve_forever, daemon=True)
        worker.start()
        try:
            endpoint = f"http://127.0.0.1:{server.server_port}/redirect"
            with self.assertRaises(RuntimeError):
                call_model(
                    [],
                    endpoint=endpoint,
                    model="local-test-model",
                    api_key="test-secret",
                    repository="Ivan-VHS/DAK",
                    base_sha="0" * 40,
                )
            self.assertEqual(captured_authorization, [])
        finally:
            server.shutdown()
            worker.join(timeout=2)
            server.server_close()


if __name__ == "__main__":
    unittest.main()
