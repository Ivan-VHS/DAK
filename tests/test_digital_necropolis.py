from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from dak.digital_necropolis import (
    ArchiveError,
    AuthorizationError,
    DigitalDirective,
    DigitalNecropolisService,
    IntegrityError,
)


def directive(**changes):
    value = {
        "directive_id": "directive-v1",
        "permitted_purposes": ["preservation", "memorial", "persona_approximation"],
        "allowed_modalities": ["file_archive", "text", "derivative_agent"],
        "allow_persona_approximation": True,
        "third_party_data_authorized": False,
    }
    value.update(changes)
    return DigitalDirective.from_mapping(value)


class DigitalNecropolisTests(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.root = Path(self.directory.name)
        self.service = DigitalNecropolisService(self.root / "archive")
        self.service.create_estate("estate-001", directive())

    def tearDown(self):
        self.directory.cleanup()

    def source(self, name="source.bin", payload=b"heritage bytes"):
        path = self.root / name
        path.write_bytes(payload)
        return path

    def test_ingest_fixity_and_restore_are_verified(self):
        record = self.service.ingest_file(
            "estate-001", self.source(), label="source-master",
            media_type="application/octet-stream", provenance={"source_ref": "src:opaque"},
        )
        report = self.service.verify_asset(record["asset_id"])
        self.assertTrue(report.matches)
        target = self.root / "restore" / "restored.bin"
        self.service.restore_asset(record["asset_id"], target)
        self.assertEqual(target.read_bytes(), b"heritage bytes")
        with self.assertRaises(ArchiveError):
            self.service.restore_asset(record["asset_id"], target)

    def test_corrupt_object_fails_fixity_and_restore(self):
        record = self.service.ingest_file(
            "estate-001", self.source(), label="master",
            media_type="application/octet-stream",
        )
        asset = self.service.get_asset(record["asset_id"])
        object_path = self.service.root / "objects" / asset["sha256"][:2] / asset["sha256"]
        object_path.write_bytes(b"tampered")
        self.assertFalse(self.service.verify_asset(record["asset_id"]).matches)
        with self.assertRaises(IntegrityError):
            self.service.restore_asset(record["asset_id"], self.root / "bad-restore.bin")

    def test_directive_denies_undeclared_purpose_and_third_party_data(self):
        with self.assertRaises(AuthorizationError):
            self.service.ingest_file(
                "estate-001", self.source(), label="unauthorized",
                media_type="application/octet-stream", purpose="research",
            )
        with self.assertRaises(AuthorizationError):
            self.service.ingest_file(
                "estate-001", self.source(), label="third-party",
                media_type="application/octet-stream", includes_third_party_data=True,
            )

    def test_unknown_directive_fields_are_rejected(self):
        value = {
            "directive_id": "directive-v1", "permitted_purposes": ["preservation"],
            "implicit_consent": True,
        }
        with self.assertRaises(ArchiveError):
            DigitalDirective.from_mapping(value)

    def test_persona_is_disclosed_scoped_and_non_executable(self):
        manifest = self.service.create_persona_manifest(
            "estate-001", "persona-001", model_source_ref="model-v1",
            capabilities=("archive.read_metadata", "response.draft"),
        )
        self.assertEqual(manifest["continuity_claim"], "not_claimed")
        self.assertFalse(manifest["root_access"])
        self.assertFalse(manifest["host_filesystem_access"])
        self.assertEqual(manifest["network_egress"], "deny")
        self.assertFalse(manifest["runtime_executed"])
        self.assertTrue(self.service.authorize_persona_action("persona-001", "response.draft"))
        with self.assertRaises(AuthorizationError):
            self.service.authorize_persona_action("persona-001", "network.egress")

    def test_revocation_disables_mutating_operations(self):
        self.service.revoke_estate("estate-001")
        with self.assertRaises(AuthorizationError):
            self.service.ingest_file(
                "estate-001", self.source(), label="late-ingest",
                media_type="application/octet-stream",
            )

    def test_erasure_removes_unshared_object_and_records_tombstone(self):
        record = self.service.ingest_file(
            "estate-001", self.source(), label="delete-me",
            media_type="application/octet-stream",
        )
        asset = self.service.get_asset(record["asset_id"])
        object_path = self.service.root / "objects" / asset["sha256"][:2] / asset["sha256"]
        self.assertTrue(object_path.exists())
        self.service.erase_asset(record["asset_id"])
        self.assertFalse(object_path.exists())
        self.assertEqual(self.service.get_asset(record["asset_id"])["status"], "erased")

    def test_audit_chain_detects_tampering(self):
        self.service.ingest_file(
            "estate-001", self.source(), label="audit-master",
            media_type="application/octet-stream",
        )
        before = self.service.verify_audit_chain()
        self.assertTrue(before["valid"])
        with self.service._connect() as db:
            db.execute("UPDATE audit_events SET payload_json=? WHERE sequence=1", (json.dumps({"forged": True}),))
        self.assertFalse(self.service.verify_audit_chain()["valid"])


if __name__ == "__main__":
    unittest.main()
