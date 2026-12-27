from __future__ import annotations

import hashlib
import tempfile
import unittest
from pathlib import Path

from tools.federation import build_device_snapshot
from tools.rollback_evidence import build_rollback_evidence


class RollbackEvidenceTests(unittest.TestCase):
    def _snapshot(self, package_hash: str | None):
        package = {"package_id": "network-adapter", "file_name": "net.inf"}
        if package_hash is not None:
            package["package_sha256"] = package_hash
        return build_device_snapshot(
            [{
                "instance_id": "PCI\\DEVICE",
                "friendly_name": "Network device",
                "status": "OK",
            }],
            packages=[package],
            captured_utc="2026-12-01T00:00:00Z",
            identity_key=b"k" * 32,
        )

    def test_exact_package_content_makes_rollback_evidence_ready(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "driver.pkg"
            package_bytes = b"offline driver package bytes"
            path.write_bytes(package_bytes)
            digest = hashlib.sha256(package_bytes).hexdigest()
            snapshot = self._snapshot(digest)

            before = path.read_bytes()
            report = build_rollback_evidence(snapshot, [path])

            self.assertEqual(path.read_bytes(), before)
            self.assertTrue(report["rollback_ready"])
            self.assertFalse(report["rollback_executed"])
            self.assertFalse(report["install_attempted"])
            self.assertFalse(report["system_modified"])
            self.assertEqual(report["packages"][0]["status"], "verified")
            self.assertEqual(report["packages"][0]["archive_file"]["sha256"], digest)
            self.assertEqual(len(report["evidence_sha256"]), 64)

    def test_missing_or_changed_package_is_not_rollback_ready(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "driver.pkg"
            path.write_bytes(b"different package bytes")
            expected = hashlib.sha256(b"baseline package").hexdigest()
            report = build_rollback_evidence(self._snapshot(expected), [path])
            self.assertFalse(report["rollback_ready"])
            self.assertEqual(report["packages"][0]["status"], "not_archived")
            self.assertEqual(report["verified_package_count"], 0)

    def test_missing_baseline_hash_stays_unknown(self):
        report = build_rollback_evidence(self._snapshot(None), [])
        self.assertFalse(report["rollback_ready"])
        self.assertEqual(report["packages"][0]["status"], "baseline_hash_missing")

    def test_snapshot_fingerprint_and_derived_summary_are_required(self):
        snapshot = self._snapshot(hashlib.sha256(b"driver").hexdigest())
        snapshot["summary"]["total_devices"] = 99
        with self.assertRaisesRegex(ValueError, "summary|fingerprint"):
            build_rollback_evidence(snapshot, [])

    def test_symbolic_links_are_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "source.pkg"
            source.write_bytes(b"driver")
            link = root / "link.pkg"
            try:
                link.symlink_to(source)
            except (OSError, NotImplementedError):
                self.skipTest("symlinks are unavailable")
            with self.assertRaisesRegex(ValueError, "symbolic link"):
                build_rollback_evidence(
                    self._snapshot(hashlib.sha256(b"driver").hexdigest()), [link]
                )

    def test_duplicate_archive_filename_is_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            first = root / "package.pkg"
            second = root / "package.pkg"
            first.write_bytes(b"same")
            with self.assertRaisesRegex(ValueError, "duplicate package archive filename"):
                build_rollback_evidence(
                    self._snapshot(hashlib.sha256(b"same").hexdigest()), [first, second]
                )

    def test_empty_and_oversized_archives_are_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            empty = root / "empty.pkg"
            empty.touch()
            snapshot = self._snapshot(hashlib.sha256(b"driver").hexdigest())
            with self.assertRaisesRegex(ValueError, "size"):
                build_rollback_evidence(snapshot, [empty])
        with self.assertRaisesRegex(ValueError, "at most 256"):
            build_rollback_evidence(self._snapshot(None), ["unused"] * 257)

    def test_duplicate_content_can_cover_two_package_records(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "driver.pkg"
            path.write_bytes(b"shared package content")
            digest = hashlib.sha256(path.read_bytes()).hexdigest()
            snapshot = self._snapshot(digest)
            snapshot["packages"].append({
                "package_id": "second-record",
                "file_name": "second.inf",
                "package_sha256": digest,
            })
            # Rebuild the snapshot through the canonical helper so its digest
            # and summary represent the second package record.
            snapshot = build_device_snapshot(
                [{"instance_id": "PCI\\DEVICE", "friendly_name": "Network device", "status": "OK"}],
                packages=snapshot["packages"],
                captured_utc="2026-12-01T00:00:00Z",
                identity_key=b"k" * 32,
            )
            report = build_rollback_evidence(snapshot, [path])
            self.assertTrue(report["rollback_ready"])
            self.assertEqual(report["verified_package_count"], 2)


if __name__ == "__main__":
    unittest.main()
