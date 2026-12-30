from __future__ import annotations

import json
import re
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
AUDIT_PATH = ROOT / "projects" / "potreby" / "assets" / "library-import-audit.v1.json"


class PotrebyLibraryAuditTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.audit = json.loads(AUDIT_PATH.read_text(encoding="utf-8"))

    def test_archive_and_embedded_index_are_integrity_pinned(self) -> None:
        archive = self.audit["source_archive"]
        self.assertEqual(archive["indexed_file_count"], 53)
        self.assertEqual(archive["checksum_validation"], {
            "verified_files": 53,
            "failed_files": 0,
        })
        self.assertRegex(archive["sha256"], re.compile(r"^[0-9a-f]{64}$"))
        self.assertRegex(archive["index_sha256"], re.compile(r"^[0-9a-f]{64}$"))
        self.assertRegex(archive["canon_sha256"], re.compile(r"^[0-9a-f]{64}$"))

    def test_inventory_groups_account_for_every_indexed_file(self) -> None:
        groups = self.audit["inventory_groups"]
        self.assertEqual(sum(item["file_count"] for item in groups), 53)
        self.assertEqual(
            {item["id"] for item in groups},
            {
                "canonical_design",
                "legacy_source_snapshots",
                "legacy_art_packs",
                "original_fighter_sheets",
                "processed_sprite_atlases",
                "visual_references",
                "audio_assets",
                "source_manifests",
            },
        )

    def test_legacy_audio_and_unreviewed_art_are_not_runtime_assets(self) -> None:
        groups = {item["id"]: item for item in self.audit["inventory_groups"]}
        self.assertEqual(groups["audio_assets"]["runtime_admission"], "excluded")
        self.assertEqual(groups["legacy_art_packs"]["runtime_admission"], "blocked")
        self.assertEqual(groups["visual_references"]["runtime_admission"], "blocked")
        self.assertEqual(groups["processed_sprite_atlases"]["runtime_admission"], "candidate-only")

    def test_offline_roster_and_simulation_limits_are_locked(self) -> None:
        constraints = self.audit["product_constraints"]
        self.assertEqual(constraints["selectable_fighter_count"], 15)
        self.assertEqual(constraints["max_active_combat_slots"], 2)
        self.assertEqual(constraints["simulation_rate_hz"], 60)
        self.assertFalse(constraints["network_required"])
        self.assertFalse(constraints["online_modes_in_scope"])
        self.assertFalse(constraints["audio_runtime_included"])


if __name__ == "__main__":
    unittest.main()
