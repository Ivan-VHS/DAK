from __future__ import annotations

import http.server
import json
import tempfile
import threading
import unittest
from pathlib import Path

from offline_rag import OfflineRAGError, ask_local, index_corpus, search_corpus, validate_local_endpoint


class FakeLocalHost(http.server.ThreadingHTTPServer):
    daemon_threads = True

    def __init__(self):
        self.received = None
        owner = self

        class Handler(http.server.BaseHTTPRequestHandler):
            def do_POST(self):
                owner.received = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
                body = json.dumps({"choices": [{"message": {"content": "The local answer is grounded [S1]."}}]}).encode()
                self.send_response(200)
                self.send_header("Content-Type", "application/json")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)

            def log_message(self, *_args):
                return

        super().__init__(("127.0.0.1", 0), Handler)


class OfflineRAGTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        self.corpus = self.root / "corpus"
        self.corpus.mkdir()
        self.database = self.root / "index.sqlite3"
        (self.corpus / "architecture.md").write_text(
            "# Offline model runtime\n\nDAK loads verified GGUF weights from local storage.\n"
            "The inference host binds only to 127.0.0.1.\n",
            encoding="utf-8",
        )

    def tearDown(self):
        self.temporary.cleanup()

    def test_index_and_search_returns_source_spans(self):
        result = index_corpus(self.corpus, self.database, chunk_lines=8, overlap_lines=1)
        self.assertEqual(result["files_indexed"], 1)
        matches = search_corpus(self.database, "verified GGUF weights", limit=3)
        self.assertTrue(matches)
        self.assertEqual(matches[0].path, "architecture.md")
        self.assertGreaterEqual(matches[0].start_line, 1)
        self.assertIn("verified GGUF", matches[0].body)

    def test_reindex_replaces_removed_documents(self):
        index_corpus(self.corpus, self.database, chunk_lines=8, overlap_lines=1)
        (self.corpus / "architecture.md").unlink()
        index_corpus(self.corpus, self.database, chunk_lines=8, overlap_lines=1)
        self.assertEqual(search_corpus(self.database, "GGUF", limit=3), [])

    def test_remote_and_hostname_endpoints_are_rejected(self):
        valid = "http://127.0.0.1:8765/v1/chat/completions"
        self.assertEqual(validate_local_endpoint(valid), valid)
        with self.assertRaisesRegex(OfflineRAGError, "numeric 127.0.0.1"):
            validate_local_endpoint("https://api.example.com/v1/chat/completions")
        with self.assertRaisesRegex(OfflineRAGError, "numeric 127.0.0.1"):
            validate_local_endpoint("http://localhost:8765/v1/chat/completions")

    def test_ask_uses_loopback_only_without_credentials_and_returns_sources(self):
        index_corpus(self.corpus, self.database, chunk_lines=8, overlap_lines=1)
        server = FakeLocalHost()
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            endpoint = f"http://127.0.0.1:{server.server_port}/v1/chat/completions"
            answer, sources = ask_local(
                self.database,
                "Where does DAK load verified GGUF weights?",
                endpoint=endpoint,
                model="local-instruct-q4",
            )
            self.assertIn("[S1]", answer)
            self.assertTrue(sources)
            self.assertNotIn("Authorization", server.received)
            self.assertIn("local storage", server.received["messages"][1]["content"])
        finally:
            server.shutdown()
            server.server_close()
            thread.join(timeout=3)


if __name__ == "__main__":
    unittest.main()
