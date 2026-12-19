from __future__ import annotations

import hashlib
import importlib.util
import io
import json
import tarfile
import tempfile
import unittest
from pathlib import Path


MODULE_PATH = Path(__file__).parents[1] / "pkg" / "duckpkg.py"
SPEC = importlib.util.spec_from_file_location("duckos_duckpkg", MODULE_PATH)
assert SPEC is not None and SPEC.loader is not None
duckpkg = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(duckpkg)


def make_package(path: Path, payload: bytes = b"hello\n") -> None:
    manifest = {
        "name": "hello",
        "version": "1.0.0",
        "files": {"usr/bin/hello": hashlib.sha256(payload).hexdigest()},
    }

    with tarfile.open(path, "w:gz") as archive:
        manifest_bytes = json.dumps(manifest).encode("utf-8")
        manifest_info = tarfile.TarInfo("manifest.json")
        manifest_info.size = len(manifest_bytes)
        archive.addfile(manifest_info, io.BytesIO(manifest_bytes))

        payload_info = tarfile.TarInfo("payload/usr/bin/hello")
        payload_info.mode = 0o755
        payload_info.size = len(payload)
        archive.addfile(payload_info, io.BytesIO(payload))


class PackageManagerTests(unittest.TestCase):
    def test_install_verify_and_remove(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "root"
            archive = Path(temporary) / "hello.tar.gz"
            make_package(archive)

            installed = duckpkg.install_package(archive, root)
            self.assertEqual(installed.relative_to(root).as_posix(),
                             "opt/dak/packages/hello/1.0.0")
            self.assertEqual((installed / "usr/bin/hello").read_bytes(), b"hello\n")
            self.assertEqual(duckpkg.verify_package(root, "hello"), [])
            self.assertEqual(len(duckpkg.list_packages(root)), 1)

            duckpkg.remove_package(root, "hello", "1.0.0")
            self.assertEqual(duckpkg.list_packages(root), [])

    def test_rejects_payload_digest_mismatch(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "root"
            archive = Path(temporary) / "bad.tar.gz"
            manifest = {
                "name": "hello",
                "version": "1.0.0",
                "files": {"usr/bin/hello": hashlib.sha256(b"expected").hexdigest()},
            }

            with tarfile.open(archive, "w:gz") as output:
                manifest_bytes = json.dumps(manifest).encode("utf-8")
                item = tarfile.TarInfo("manifest.json")
                item.size = len(manifest_bytes)
                output.addfile(item, io.BytesIO(manifest_bytes))
                payload = b"tampered"
                item = tarfile.TarInfo("payload/usr/bin/hello")
                item.size = len(payload)
                output.addfile(item, io.BytesIO(payload))

            with self.assertRaises(duckpkg.PackageError):
                duckpkg.install_package(archive, root)

    def test_imports_legacy_registry_without_moving_legacy_payload(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "root"
            old_package = root / "opt" / "duckos" / "packages" / "hello" / "1.0.0"
            old_payload = old_package / "usr" / "bin" / "hello"
            old_payload.parent.mkdir(parents=True)
            old_payload.write_bytes(b"hello\n")
            digest = hashlib.sha256(b"hello\n").hexdigest()
            old_registry = root / "var" / "lib" / "duckpkg" / "installed.json"
            old_registry.parent.mkdir(parents=True)
            old_registry.write_text(json.dumps({"packages": [{
                "name": "hello",
                "version": "1.0.0",
                "path": "opt/duckos/packages/hello/1.0.0",
                "files": {"usr/bin/hello": digest},
            }]}), encoding="utf-8")

            self.assertEqual(len(duckpkg.list_packages(root)), 1)
            canonical = root / "var" / "lib" / "dakpkg" / "installed.json"
            self.assertTrue(canonical.is_file())
            self.assertTrue(old_registry.is_file())
            self.assertEqual(duckpkg.verify_package(root, "hello"), [])
            self.assertTrue(old_payload.is_file())

            duckpkg.remove_package(root, "hello", "1.0.0")
            self.assertFalse(old_package.exists())
            self.assertTrue(old_registry.is_file())
            self.assertEqual(duckpkg.list_packages(root), [])
            self.assertEqual(duckpkg.list_packages(root), [])
            marker = root / "var" / "lib" / "dakpkg" / "legacy-import.v1.json"
            self.assertTrue(marker.is_file())

    def test_rejects_package_record_outside_either_store(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "root"
            registry = root / "var" / "lib" / "dakpkg" / "installed.json"
            registry.parent.mkdir(parents=True)
            registry.write_text(json.dumps({"packages": [{
                "name": "hello", "version": "1.0.0",
                "path": "../../outside", "files": {},
            }]}), encoding="utf-8")
            with self.assertRaises(duckpkg.PackageError):
                duckpkg.remove_package(root, "hello", "1.0.0")

    def test_rejects_path_traversal(self) -> None:
        with self.assertRaises(duckpkg.PackageError):
            duckpkg.safe_relative_path("../escape")


if __name__ == "__main__":
    unittest.main()
