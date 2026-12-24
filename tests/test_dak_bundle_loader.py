import hashlib
import json
import tempfile
import unittest
from argparse import Namespace
from pathlib import Path
from unittest.mock import patch
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import dak_bundle_loader as loader

def manifest(product="DAK"):
    kind, platform, arch = ("iso", "pc", "x86_64") if product == "DAK" else ("apk", "android", "android-multiabi")
    workflow = ".github/workflows/release-iso.yml" if product == "DAK" else ".github/workflows/dak-anthem-release.yml"
    return {"schema": loader.SCHEMA, "schema_version": "1.0.0", "release_state": "published",
        "repository": loader.REPO, "product": product, "version": "1.0.0", "release_tag": "v1.0.0",
        "source_commit": "a"*40, "created_utc": "2026-12-23T00:00:00Z",
        "provenance": {"type": "github-actions-attestation", "source_repository": loader.REPO,
            "source_commit": "a"*40, "workflow": workflow, "attestation": "required"},
        "artifacts": [{"id": f"{kind}-{platform}-{arch}", "product": product, "kind": kind,
            "platform": platform, "architecture": arch, "filename": "bundle.bin",
            "url": "https://github.com/Ivan-VHS/DAK/releases/download/v1.0.0/bundle.bin",
            "size_bytes": 4, "sha256": hashlib.sha256(b"test").hexdigest()}]}

class BundleLoaderTests(unittest.TestCase):
    def test_valid_dak_manifest(self):
        self.assertEqual(loader.validate_manifest(manifest())["product"], "DAK")
    def test_duplicate_keys_rejected(self):
        with self.assertRaisesRegex(loader.LoaderError, "JSON_DUPLICATE_KEY"):
            json.loads('{"x":1,"x":2}', object_pairs_hook=loader.unique_object)
    def test_rejects_http_and_unapproved_host(self):
        for url, code in [("http://github.com/x", "URL_HTTPS_REQUIRED"), ("https://example.com/x", "ASSET_HOST_NOT_ALLOWED")]:
            doc=manifest(); doc["artifacts"][0]["url"]=url
            with self.assertRaisesRegex(loader.LoaderError, code): loader.validate_manifest(doc)
    def test_rejects_path_traversal(self):
        doc=manifest(); doc["artifacts"][0]["filename"]="../bundle.bin"
        with self.assertRaisesRegex(loader.LoaderError, "ARTIFACT_FILENAME_INVALID"): loader.validate_manifest(doc)
    def test_rejects_wrong_dak_architecture(self):
        doc=manifest(); doc["artifacts"][0]["architecture"]="arm64"
        with self.assertRaisesRegex(loader.LoaderError, "DAK_TARGET_NOT_SUPPORTED"): loader.validate_manifest(doc)
    def test_rejects_template_release(self):
        doc=manifest(); doc["release_state"]="template"
        with self.assertRaisesRegex(loader.LoaderError, "RELEASE_NOT_PUBLISHED"): loader.validate_manifest(doc)
    def test_valid_anthem_android_manifest(self):
        self.assertEqual(loader.validate_manifest(manifest("DAK_ANTHEM"))["product"], "DAK_ANTHEM")
    def test_manifest_creation_hashes_real_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            path=Path(tmp)/"dak.iso"; path.write_bytes(b"image")
            args=Namespace(commit="b"*40, base_url="https://github.com/Ivan-VHS/DAK/releases/download/v1.0.0/",
                product="DAK", workflow=".github/workflows/release-iso.yml", artifact=[f"iso:pc:x86_64:{path}"],
                version="1.0.0", tag="v1.0.0")
            doc=json.loads(loader.create_manifest(args))
            self.assertEqual(doc["artifacts"][0]["sha256"], hashlib.sha256(b"image").hexdigest())
    def test_failed_download_leaves_no_partial_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            item={"filename":"bundle.bin","size_bytes":4,"sha256":"0"*64,
                "url":"https://github.com/Ivan-VHS/DAK/releases/download/v1.0.0/bundle.bin"}
            class Response:
                headers={"Content-Length":"4"}
                def __enter__(self): return self
                def __exit__(self,*args): return False
                def geturl(self): return item["url"]
                def read(self, n=-1):
                    if not hasattr(self,"done"): self.done=True; return b"test"
                    return b""
            with patch.object(loader.opener(), "open", return_value=Response()):
                with patch.object(loader, "opener", return_value=type("Open", (), {"open": lambda *a, **k: Response()})()):
                    with self.assertRaisesRegex(loader.LoaderError, "ARTIFACT_SHA256_MISMATCH"):
                        loader.download_artifact(item, Path(tmp))
            self.assertFalse((Path(tmp)/"bundle.bin").exists())
            self.assertEqual(list(Path(tmp).glob("*.part")), [])
    def test_successful_download_publishes_verified_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            item={"filename":"bundle.bin","size_bytes":4,"sha256":hashlib.sha256(b"test").hexdigest(),
                "url":"https://github.com/Ivan-VHS/DAK/releases/download/v1.0.0/bundle.bin"}
            class Response:
                headers={"Content-Length":"4"}
                def __enter__(self): return self
                def __exit__(self,*args): return False
                def geturl(self): return item["url"]
                def read(self,n=-1):
                    if not hasattr(self,"done"): self.done=True; return b"test"
                    return b""
            with patch.object(loader, "opener", return_value=type("Open", (), {"open": lambda *a, **k: Response()})()):
                path=loader.download_artifact(item, Path(tmp))
            self.assertEqual(path.read_bytes(), b"test")

if __name__ == "__main__":
    unittest.main(verbosity=2)
