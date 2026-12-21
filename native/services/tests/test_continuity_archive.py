from __future__ import annotations

import hashlib
import unittest

from duckos_services.common import ServiceError
from duckos_services.continuity_archive import (
    ARCHIVE_SCHEMA,
    ArchiveCopy,
    seal_digital_object,
    validate_archive_manifest,
)


def accepted_manifest() -> dict:
    digest = hashlib.sha256(b"archive fixture").hexdigest()
    return {
        "schema": ARCHIVE_SCHEMA,
        "archive_id": "archive-1",
        "object": {
            "object_id": "object-1",
            "content_kind": "scientific_record",
            "size_bytes": len(b"archive fixture"),
            "sha256": digest,
            "format_id": "application/json",
            "dependencies": [],
        },
        "ingest": {
            "ingested_at_utc": "2026-12-05T00:00:00Z",
            "source_ref": "fixture://source/1",
            "validation_state": "accepted",
            "original_preserved": True,
        },
        "copies": [
            {
                "copy_id": "copy-a",
                "failure_domain": "site-a",
                "media_type": "tape",
                "location_ref": "vault://a/object-1",
                "integrity_state": "verified",
                "last_verified_utc": "2026-12-05T00:00:00Z",
            },
            {
                "copy_id": "copy-b",
                "failure_domain": "site-b",
                "media_type": "offline_cold",
                "location_ref": "vault://b/object-1",
                "integrity_state": "verified",
                "last_verified_utc": "2026-12-05T00:00:00Z",
            },
        ],
        "policy": {
            "access_class": "restricted",
            "retention_policy_id": "research-v1",
            "consent_or_rights_ref": "rights:approved-001",
            "rpo_seconds": 300,
            "rto_seconds": 3600,
        },
        "audit_head": {
            "event_id": "event-1",
            "event_sha256": "a" * 64,
            "chain_sha256": "b" * 64,
        },
    }


class ContinuityArchiveTests(unittest.TestCase):
    def test_valid_archive_manifest_normalizes(self) -> None:
        normalized = validate_archive_manifest(accepted_manifest())
        self.assertEqual(normalized["schema"], ARCHIVE_SCHEMA)
        self.assertEqual(len(normalized["copies"]), 2)

    def test_accepted_object_requires_independent_failure_domains(self) -> None:
        manifest = accepted_manifest()
        manifest["copies"][1]["failure_domain"] = manifest["copies"][0]["failure_domain"]
        with self.assertRaises(ServiceError):
            validate_archive_manifest(manifest)

    def test_accepted_object_requires_verified_replicas(self) -> None:
        manifest = accepted_manifest()
        manifest["copies"][1]["integrity_state"] = "not_checked"
        with self.assertRaises(ServiceError):
            validate_archive_manifest(manifest)

    def test_rejects_malformed_digest(self) -> None:
        manifest = accepted_manifest()
        manifest["object"]["sha256"] = "not-a-hash"
        with self.assertRaises(ServiceError):
            validate_archive_manifest(manifest)

    def test_rejects_non_utc_offset_for_utc_archive_timestamp(self) -> None:
        manifest = accepted_manifest()
        manifest["ingest"]["ingested_at_utc"] = "2026-12-05T02:00:00+02:00"
        with self.assertRaises(ServiceError):
            validate_archive_manifest(manifest)

    def test_rejects_non_monotonic_recovery_objectives(self) -> None:
        manifest = accepted_manifest()
        manifest["policy"]["rto_seconds"] = 0
        with self.assertRaises(ServiceError):
            validate_archive_manifest(manifest)

    def test_seal_builds_pending_manifest_and_real_digest(self) -> None:
        content = b"archival test object"
        manifest = seal_digital_object(
            content,
            archive_id="archive-2",
            object_id="object-2",
            content_kind="document",
            format_id="text/plain",
            source_ref="fixture://source/2",
            copies=[
                ArchiveCopy("copy-1", "zone-1", "disk", "local://copy-1"),
            ],
        )
        self.assertEqual(manifest["ingest"]["validation_state"], "quarantined")
        self.assertFalse(manifest["ingest"]["original_preserved"])
        self.assertEqual(manifest["object"]["sha256"], hashlib.sha256(content).hexdigest())

    def test_seal_does_not_mark_replica_as_verified(self) -> None:
        with self.assertRaises(ServiceError):
            manifest = seal_digital_object(
                b"pending",
                archive_id="archive-3",
                object_id="object-3",
                content_kind="document",
                format_id="text/plain",
                source_ref="fixture://source/3",
                copies=[ArchiveCopy("copy-1", "zone-1", "disk", "local://copy-1")],
            )
            manifest["ingest"]["validation_state"] = "accepted"
            validate_archive_manifest(manifest)


if __name__ == "__main__":
    unittest.main()
