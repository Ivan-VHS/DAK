from __future__ import annotations

import hashlib
import http.client
import json
import tempfile
import threading
import unittest
from pathlib import Path

from offline_ai_host import (
    OfflineAIError,
    OfflineAIHTTPServer,
    load_model_spec,
    validate_request,
)


class FakeModel:
    def create_chat_completion(self, **request):
        prompt = " ".join(item["content"] for item in request["messages"])
        return {
            "id": "local-test",
            "created": 1,
            "choices": [{"message": {"role": "assistant", "content": "LOCAL:" + prompt}, "finish_reason": "stop"}],
            "usage": {"prompt_tokens": 1, "completion_tokens": 1, "total_tokens": 2},
        }

    def close(self):
        return None


class OfflineAIHostTests(unittest.TestCase):
    def make_catalog(self, root: Path):
        model_root = root / "models"
        model_root.mkdir()
        weights = model_root / "tiny.gguf"
        weights.write_bytes(b"local-test-weights")
        digest = hashlib.sha256(weights.read_bytes()).hexdigest()
        catalog = root / "catalog.json"
        catalog.write_text(json.dumps({
            "schema": "dak.offline-ai-catalog.v1",
            "models": [{
                "id": "tiny-local",
                "path": "tiny.gguf",
                "sha256": digest,
                "context_size": 512,
                "max_output_tokens": 128,
                "license": "test-only",
                "license_accepted": True,
            }],
        }), encoding="utf-8")
        return catalog, model_root, weights, digest

    def test_catalog_verifies_digest_and_license(self):
        with tempfile.TemporaryDirectory() as temporary:
            catalog, model_root, _, digest = self.make_catalog(Path(temporary))
            spec = load_model_spec(catalog, model_root, "tiny-local")
            self.assertEqual(spec["sha256"], digest)

    def test_catalog_rejects_modified_weights(self):
        with tempfile.TemporaryDirectory() as temporary:
            catalog, model_root, weights, _ = self.make_catalog(Path(temporary))
            weights.write_bytes(b"tampered")
            with self.assertRaisesRegex(OfflineAIError, "SHA-256 mismatch"):
                load_model_spec(catalog, model_root, "tiny-local")

    def test_catalog_rejects_path_traversal(self):
        with tempfile.TemporaryDirectory() as temporary:
            catalog, model_root, _, _ = self.make_catalog(Path(temporary))
            value = json.loads(catalog.read_text(encoding="utf-8"))
            value["models"][0]["path"] = "../outside.gguf"
            catalog.write_text(json.dumps(value), encoding="utf-8")
            with self.assertRaisesRegex(OfflineAIError, "beneath the model root"):
                load_model_spec(catalog, model_root, "tiny-local")

    def test_catalog_rejects_unaccepted_license(self):
        with tempfile.TemporaryDirectory() as temporary:
            catalog, model_root, _, _ = self.make_catalog(Path(temporary))
            value = json.loads(catalog.read_text(encoding="utf-8"))
            value["models"][0]["license_accepted"] = False
            catalog.write_text(json.dumps(value), encoding="utf-8")
            with self.assertRaisesRegex(OfflineAIError, "explicitly accepted"):
                load_model_spec(catalog, model_root, "tiny-local")

    def test_request_rejects_tools_remote_fields_and_bad_roles(self):
        spec = {"id": "tiny-local", "max_output_tokens": 128}
        message = [{"role": "user", "content": "hello"}]
        with self.assertRaisesRegex(OfflineAIError, "unknown or unsupported"):
            validate_request({"messages": message, "tools": []}, spec)
        with self.assertRaisesRegex(OfflineAIError, "unsupported message role"):
            validate_request({"messages": [{"role": "tool", "content": "x"}]}, spec)

    def test_request_accepts_only_json_object_mode(self):
        spec = {"id": "tiny-local", "max_output_tokens": 128}
        result = validate_request({
            "messages": [{"role": "user", "content": "json"}],
            "response_format": {"type": "json_object"},
        }, spec)
        self.assertEqual(result["response_format"], {"type": "json_object"})
        with self.assertRaisesRegex(OfflineAIError, "JSON-object"):
            validate_request({
                "messages": [{"role": "user", "content": "json"}],
                "response_format": {"type": "json_schema"},
            }, spec)

    def test_loopback_api_returns_local_completion_and_rejects_keys(self):
        spec = {
            "id": "tiny-local",
            "path": Path("tiny.gguf"),
            "sha256": "0" * 64,
            "context_size": 512,
            "max_output_tokens": 128,
            "license": "test-only",
        }
        server = OfflineAIHTTPServer(spec, FakeModel(), 0)
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            connection = http.client.HTTPConnection("127.0.0.1", server.server_port, timeout=3)
            connection.request("POST", "/v1/chat/completions", body=json.dumps({
                "model": "tiny-local",
                "messages": [{"role": "user", "content": "offline"}],
            }), headers={"Content-Type": "application/json"})
            response = connection.getresponse()
            value = json.loads(response.read().decode("utf-8"))
            self.assertEqual(response.status, 200)
            self.assertEqual(value["choices"][0]["message"]["content"], "LOCAL:offline")
            connection.close()

            connection = http.client.HTTPConnection("127.0.0.1", server.server_port, timeout=3)
            connection.request("POST", "/v1/chat/completions", body=json.dumps({
                "model": "tiny-local",
                "messages": [{"role": "user", "content": "offline"}],
            }), headers={"Content-Type": "application/json", "Authorization": "Bearer forbidden"})
            response = connection.getresponse()
            self.assertEqual(response.status, 400)
            connection.close()
        finally:
            server.shutdown()
            server.server_close()
            thread.join(timeout=3)


if __name__ == "__main__":
    unittest.main()
