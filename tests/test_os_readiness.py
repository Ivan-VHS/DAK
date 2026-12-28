"""Regression tests for the DAK OS readiness audit."""
from __future__ import annotations

import csv
import json
import tempfile
import unittest
from pathlib import Path

from tools.os_readiness import RELEASE_GATES, ReadinessError, build_report, load_inputs


class ReadinessAuditTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        (self.root / ".architecture").mkdir()
        (self.root / "contracts/os").mkdir(parents=True)
        (self.root / "src").mkdir()
        (self.root / "tests").mkdir()
        (self.root / "src/memory.c").write_text("/* evidence */\n", encoding="utf-8")
        (self.root / "tests/test_memory.py").write_text("# verification evidence\n", encoding="utf-8")

        roadmap = {
            "schema": "test-roadmap.v1",
            "version": 1,
            "project": "DAK",
            "baseline": {"architecture": {"primary": "x86_64"}},
            "domains": [
                {
                    "id": "memory-management",
                    "title": "Memory management",
                    "maturity": "native_partially_verified",
                    "current_boundary": "Early allocator only.",
                    "current_evidence": ["src/memory.c"],
                    "verification": ["tests/test_memory.py"],
                    "depends_on": [],
                    "next_gate": "Implement reusable memory management.",
                    "acceptance": ["Allocation and free tests", "Map and protect tests"],
                },
                {
                    "id": "processes-ring3-dabi64",
                    "title": "Processes and DABI64",
                    "maturity": "policy_only",
                    "current_boundary": "Policy only.",
                    "current_evidence": ["src/memory.c"],
                    "verification": ["tests/test_memory.py"],
                    "depends_on": ["memory-management"],
                    "next_gate": "Launch an isolated user process.",
                    "acceptance": ["Ring 3 launch test"],
                },
            ],
        }
        progress = {
            "schema": "ivan-vhs.dak-os-readiness-progress.v1",
            "version": 1,
            "domains": {
                "memory-management": {
                    "qualification": "native_partial",
                    "qualification_evidence": [],
                    "qualification_verification": None,
                    "criteria": {},
                    "blockers": [],
                    "notes": "",
                },
                "processes-ring3-dabi64": {
                    "qualification": "specified",
                    "qualification_evidence": [],
                    "qualification_verification": None,
                    "criteria": {},
                    "blockers": [],
                    "notes": "",
                },
            },
            "release_gates": {
                gate["id"]: {"status": "not_started", "evidence": [], "verification": None}
                for gate in RELEASE_GATES
            },
        }
        inventory_rows = [
            {"id": "OS-0001", "source_index": "1", "domain": "kernel_mechanism", "owner_layer": "kernel", "kernel_boundary": "kernel", "name": "Physical memory allocator"},
            {"id": "OS-0002", "source_index": "2", "domain": "desktop_shell", "owner_layer": "desktop-session", "kernel_boundary": "user-session", "name": "Desktop shell"},
        ]
        with (self.root / "contracts/os/os_component_inventory.v1.csv").open("w", encoding="utf-8", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=list(inventory_rows[0]))
            writer.writeheader()
            writer.writerows(inventory_rows)

        metadata = {
            "item_count": 2,
            "unique_names": 2,
            "owner_layer_counts": {"desktop-session": 1, "kernel": 1},
            "domain_counts": {"kernel_mechanism": 1, "desktop_shell": 1},
            "maturity": "catalogue-only",
        }
        (self.root / ".architecture/full-system-roadmap.v1.json").write_text(json.dumps(roadmap), encoding="utf-8")
        (self.root / ".architecture/os-readiness-progress.v1.json").write_text(json.dumps(progress), encoding="utf-8")
        (self.root / "contracts/os/os_component_inventory.v1.meta.json").write_text(json.dumps(metadata), encoding="utf-8")

    def tearDown(self) -> None:
        self.temp.cleanup()

    def read_progress(self) -> dict:
        path = self.root / ".architecture/os-readiness-progress.v1.json"
        return json.loads(path.read_text(encoding="utf-8"))

    def write_progress(self, progress: dict) -> None:
        path = self.root / ".architecture/os-readiness-progress.v1.json"
        path.write_text(json.dumps(progress), encoding="utf-8")

    def test_incomplete_baseline_is_never_reported_as_release_ready(self) -> None:
        report = build_report(self.root)
        self.assertFalse(report["release_ready"])
        self.assertEqual(report["release_state"], "NOT_RELEASE_READY")
        self.assertEqual(report["summary"]["catalogue_only_components"], 2)
        self.assertEqual(report["summary"]["acceptance_total"], 3)
        self.assertEqual(report["summary"]["acceptance_open"], 3)
        self.assertEqual(report["summary"]["release_gates_open"], len(RELEASE_GATES))

    def test_verified_criterion_requires_existing_evidence_and_passing_run(self) -> None:
        progress = self.read_progress()
        progress["domains"]["memory-management"]["criteria"]["Allocation and free tests"] = {
            "status": "verified",
            "evidence": [],
            "verification": None,
        }
        self.write_progress(progress)
        with self.assertRaisesRegex(ReadinessError, "requires at least one evidence file"):
            load_inputs(self.root)

    def test_verified_criterion_accepts_a_real_evidence_record(self) -> None:
        progress = self.read_progress()
        progress["domains"]["memory-management"]["criteria"]["Allocation and free tests"] = {
            "status": "verified",
            "evidence": ["tests/test_memory.py"],
            "verification": {"method": "host", "result": "pass", "commit": "abcdef1234567"},
        }
        self.write_progress(progress)
        report = build_report(self.root)
        self.assertEqual(report["summary"]["acceptance_verified"], 1)
        self.assertEqual(report["summary"]["acceptance_open"], 2)
        self.assertFalse(report["release_ready"])

    def test_dependency_cycles_are_rejected(self) -> None:
        path = self.root / ".architecture/full-system-roadmap.v1.json"
        roadmap = json.loads(path.read_text(encoding="utf-8"))
        roadmap["domains"][0]["depends_on"] = ["processes-ring3-dabi64"]
        path.write_text(json.dumps(roadmap), encoding="utf-8")
        with self.assertRaisesRegex(ReadinessError, "dependency cycle"):
            load_inputs(self.root)

    def test_inventory_metadata_must_match_csv(self) -> None:
        path = self.root / "contracts/os/os_component_inventory.v1.meta.json"
        metadata = json.loads(path.read_text(encoding="utf-8"))
        metadata["item_count"] = 3
        path.write_text(json.dumps(metadata), encoding="utf-8")
        with self.assertRaisesRegex(ReadinessError, "count mismatch"):
            load_inputs(self.root)

    def test_evidence_paths_cannot_escape_repository(self) -> None:
        progress = self.read_progress()
        progress["domains"]["memory-management"]["criteria"]["Allocation and free tests"] = {
            "status": "in_progress",
            "evidence": ["../outside.txt"],
        }
        self.write_progress(progress)
        with self.assertRaisesRegex(ReadinessError, "unsafe path segment"):
            load_inputs(self.root)


if __name__ == "__main__":
    unittest.main()
