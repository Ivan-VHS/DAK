from __future__ import annotations

import json
import os
import tempfile
import threading
import unittest
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.error import HTTPError
from urllib.request import Request, urlopen

from dak.ecosystem.client import EvidenceClientError, submit_envelope, validate_endpoint
from dak.ecosystem.evidence_gateway import SCHEMA


class EvidenceClientTests(unittest.TestCase):
    def setUp(self):
        self.token = "x" * 48
        self.envelope = {
            "schema": SCHEMA,
            "event_id": "client-event-001",
            "producer_id": "ventusample",
            "repository": "Ivan-VHS/VentuSample",
            "contract_id": "ventusample.media-preservation.v1",
            "commit_sha": "a" * 40,
            "artifact": {"path": "archive/manifest.json", "sha256": "b" * 64},
            "evidence_kind": "preservation-manifest",
            "created_at_utc": "2026-12-05T12:00:00Z",
            "payload": {"record_count": 3, "verified": True},
        }

    def test_endpoint_is_restricted_to_loopback_ipv4(self):
        self.assertEqual(validate_endpoint("http://127.0.0.1:8765"), "http://127.0.0.1:8765")
        for endpoint in (
            "https://127.0.0.1:8765",
            "http://0.0.0.0:8765",
            "http://192.168.1.2:8765",
            "http://127.0.0.1",
            "http://127.0.0.1:8765/api",
            "http://user@127.0.0.1:8765",
        ):
            with self.subTest(endpoint=endpoint), self.assertRaises(EvidenceClientError):
                validate_endpoint(endpoint)

    def test_rejects_short_tokens_and_wrong_contracts(self):
        with self.assertRaises(EvidenceClientError):
            submit_envelope(self.envelope, endpoint="http://127.0.0.1:8765", token="short")
        with self.assertRaises(EvidenceClientError):
            submit_envelope({"schema": "other"}, endpoint="http://127.0.0.1:8765", token=self.token)

    def test_submits_to_a_local_loopback_gateway(self):
        state = {}
        class Handler(BaseHTTPRequestHandler):
            def do_POST(self):
                state["authorization"] = self.headers.get("Authorization")
                state["body"] = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
                data = json.dumps({
                    "event": state["body"],
                    "event_sha256": "c" * 64,
                    "trust_level": "producer_asserted_unverified",
                    "signature_status": "not_verified",
                    "authorizes_actions": False,
                }).encode()
                self.send_response(201)
                self.send_header("Content-Type", "application/json")
                self.send_header("Content-Length", str(len(data)))
                self.end_headers()
                self.wfile.write(data)
            def log_message(self, *_args):
                return
        server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            result = submit_envelope(
                self.envelope,
                endpoint=f"http://127.0.0.1:{server.server_address[1]}",
                token=self.token,
            )
            self.assertEqual(result["trust_level"], "producer_asserted_unverified")
            self.assertFalse(result["authorizes_actions"])
            self.assertEqual(state["authorization"], "Bearer " + self.token)
            self.assertEqual(state["body"]["event_id"], "client-event-001")
        finally:
            server.shutdown()
            server.server_close()
            thread.join(timeout=2)

if __name__ == "__main__":
    unittest.main()
