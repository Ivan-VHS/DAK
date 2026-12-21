from __future__ import annotations

import tempfile
import unittest
import zipfile
from pathlib import Path

from dak.packages import app_install as broker


class StubPolicy:
    def validate(self, request, *, installed_sequence, maximum_payload_size,
                 expected_target, minimum_security_epoch=0):
        if request["target"] != expected_target:
            raise broker.AppInstallError("wrong target")
        if request["release_sequence"] <= installed_sequence:
            raise broker.AppInstallError("sequence rollback")
        if request["security_epoch"] < minimum_security_epoch:
            raise broker.AppInstallError("security epoch downgrade")
        if request["_archive_size"] > maximum_payload_size:
            raise broker.AppInstallError("package too large")


class AppBrokerTests(unittest.TestCase):
    def make_archive(self, path: Path) -> None:
        info = zipfile.ZipInfo("bin/sample")
        info.create_system = 3
        info.external_attr = (0o100755 << 16)
        with zipfile.ZipFile(path, "w", compression=zipfile.ZIP_DEFLATED) as package:
            package.writestr(info, b"#!/bin/sh\nexit 0\n")
            package.writestr("README.txt", b"DAK test package")

    def request(self, archive: Path, *, version: str, sequence: int) -> dict:
        return {
            "schema": broker.REQUEST_SCHEMA,
            "package_id": "sample-app",
            "name": "Sample App",
            "version": version,
            "repository": "Ivan-VHS/Reaper",
            "target": broker.host_target(),
            "sha256": broker.sha256_file(archive),
            "release_sequence": sequence,
            "security_epoch": 1,
            "archive_format": "zip",
            "entrypoint": "bin/sample",
            "arguments": ["--help"],
        }

    def install(self, archive: Path, root: Path, version: str, sequence: int):
        return broker.install_archive(
            self.request(archive, version=version, sequence=sequence),
            archive, root=root, native_policy=StubPolicy(),
            attestation_verifier=lambda path, repo: None,
            approval_callback=lambda request: True,
        )

    def test_request_is_strict(self) -> None:
        value = self.request_value()
        value["post_install_command"] = "must-not-exist"
        with self.assertRaises(broker.AppInstallError):
            broker.validate_request(value)

    def request_value(self) -> dict:
        return {
            "schema": broker.REQUEST_SCHEMA, "package_id": "sample-app",
            "name": "Sample", "version": "1.0.0", "repository": "Ivan-VHS/Reaper",
            "target": broker.host_target(), "sha256": "a" * 64,
            "release_sequence": 1, "security_epoch": 1, "archive_format": "zip",
            "entrypoint": "bin/sample", "arguments": [],
        }

    def test_attestation_precedes_consent_and_install(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            base = Path(temporary)
            archive = base / "sample.zip"
            self.make_archive(archive)
            calls = []
            result = broker.install_archive(
                self.request(archive, version="1.0.0", sequence=1), archive,
                root=base / "apps", native_policy=StubPolicy(),
                attestation_verifier=lambda path, repo: calls.append(("attestation", repo)),
                approval_callback=lambda request: calls.append(("approval", request["package_id"])) or True,
            )
            self.assertEqual(result["status"], "installed")
            self.assertEqual([row[0] for row in calls], ["attestation", "approval"])

    def test_missing_attestation_blocks_before_approval(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            base = Path(temporary)
            archive = base / "sample.zip"
            self.make_archive(archive)
            approved = []
            def reject(_path, _repo):
                raise broker.AppInstallError("attestation missing")
            with self.assertRaises(broker.AppInstallError):
                broker.install_archive(
                    self.request(archive, version="1.0.0", sequence=1), archive,
                    root=base / "apps", native_policy=StubPolicy(),
                    attestation_verifier=reject,
                    approval_callback=lambda value: approved.append(value) or True,
                )
            self.assertEqual(approved, [])

    def test_digest_mismatch_blocks_before_attestation(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            base = Path(temporary)
            archive = base / "sample.zip"
            self.make_archive(archive)
            request = self.request(archive, version="1.0.0", sequence=1)
            request["sha256"] = "0" * 64
            called = []
            with self.assertRaises(broker.AppInstallError):
                broker.install_archive(
                    request, archive, root=base / "apps", native_policy=StubPolicy(),
                    attestation_verifier=lambda *args: called.append(args),
                    approval_callback=lambda value: True,
                )
            self.assertEqual(called, [])

    def test_archive_traversal_and_only_internal_symlinks_are_allowed(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            base = Path(temporary)
            traversal = base / "unsafe.zip"
            with zipfile.ZipFile(traversal, "w") as archive:
                archive.writestr("../outside.txt", b"unsafe")
            with self.assertRaises(broker.AppInstallError):
                broker.extract_archive(traversal, base / "unpacked", "zip")
            self.assertFalse((base / "outside.txt").exists())

            bundle = base / "framework.zip"
            link = zipfile.ZipInfo("Contents/Frameworks/QtCore.framework/Versions/Current")
            link.create_system = 3
            link.external_attr = (0o120777 << 16)
            with zipfile.ZipFile(bundle, "w") as archive:
                archive.writestr("Contents/Frameworks/QtCore.framework/Versions/A/QtCore", b"framework-binary")
                archive.writestr(link, "A")
            unpacked = base / "framework"
            extracted = broker.extract_archive(bundle, unpacked, "zip")
            self.assertIn("Contents/Frameworks/QtCore.framework/Versions/Current", extracted["symlinks"])
            self.assertEqual(
                (unpacked / "Contents/Frameworks/QtCore.framework/Versions/Current/QtCore").read_bytes(),
                b"framework-binary",
            )

            escape_archive = base / "escape.zip"
            escape = zipfile.ZipInfo("Contents/Frameworks/escape")
            escape.create_system = 3
            escape.external_attr = (0o120777 << 16)
            with zipfile.ZipFile(escape_archive, "w") as archive:
                archive.writestr("Contents/Frameworks/QtCore", b"framework-binary")
                archive.writestr(escape, "../../../../../../outside")
            with self.assertRaises(broker.AppInstallError):
                broker.extract_archive(escape_archive, base / "escape-unpacked", "zip")
            self.assertFalse((base / "outside").exists())

    def test_install_upgrade_verify_list_and_rollback(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            base = Path(temporary)
            root = base / "apps"
            v1 = base / "v1.zip"
            v2 = base / "v2.zip"
            self.make_archive(v1)
            self.make_archive(v2)
            self.install(v1, root, "1.0.0", 1)
            self.install(v2, root, "2.0.0", 2)
            self.assertEqual(broker.list_installed(root)[0]["current_version"], "2.0.0")
            self.assertEqual(broker.verify_package("sample-app", root)["status"], "verified")
            result = broker.rollback_package(
                "sample-app", root=root,
                approval_callback=lambda phrase: phrase == "rollback sample-app to 1.0.0",
            )
            self.assertEqual(result["current"], "1.0.0")
            self.assertEqual(broker.list_installed(root)[0]["current_version"], "1.0.0")

    def test_release_sequence_must_increase(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            base = Path(temporary)
            v1 = base / "v1.zip"
            v2 = base / "v2.zip"
            self.make_archive(v1)
            self.make_archive(v2)
            self.install(v1, base / "apps", "1.0.0", 1)
            request = self.request(v2, version="1.0.1", sequence=1)
            with self.assertRaises(broker.AppInstallError):
                broker.install_archive(
                    request, v2, root=base / "apps", native_policy=StubPolicy(),
                    attestation_verifier=lambda *_: None, approval_callback=lambda _: True,
                )


if __name__ == "__main__":
    unittest.main()
