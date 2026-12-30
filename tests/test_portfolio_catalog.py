from __future__ import annotations

import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read_json(relative: str) -> dict:
    return json.loads((ROOT / relative).read_text(encoding="utf-8"))


class PortfolioCatalogTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.sources = read_json("federation/repositories.v5.json")
        cls.catalog = read_json("federation/portfolio-app-catalog.v1.json")
        cls.mora_apps = read_json("mora/apps.json")
        cls.mora_workbenches = read_json("federation/mora-workbenches.v1.json")
        cls.external_workbenches = read_json("federation/mora-external-workbenches.v1.json")
        cls.integration_map = read_json("federation/portfolio-integration-map.v1.json")
        cls.noi_bridge = read_json("federation/bridges/dind-noi-review-bridge.v1.json")

    def test_mora_catalog_matches_all_eleven_pinned_sources(self) -> None:
        source_by_id = {item["id"]: item for item in self.sources["repositories"]}
        catalog_by_id = {item["id"]: item for item in self.catalog["workbenches"]}
        self.assertEqual(set(catalog_by_id), set(source_by_id))
        self.assertEqual(len(catalog_by_id), 11)
        for project_id, source in source_by_id.items():
            item = catalog_by_id[project_id]
            self.assertEqual(item["source_path"], source["path"])
            self.assertEqual(item["source_revision"], source["pinned_commit"])
            self.assertEqual(item["license"], source["license"])
            self.assertFalse(item["native_process_launch"])
            self.assertFalse(item["auto_execute"])

    def test_families_cover_only_known_projects(self) -> None:
        known = {item["id"] for item in self.catalog["workbenches"]}
        covered = set()
        for family in self.catalog["families"]:
            self.assertTrue(set(family["members"]).issubset(known), family["id"])
            covered.update(family["members"])
        self.assertEqual(covered, known)

    def test_mora_references_the_single_portfolio_catalog(self) -> None:
        self.assertEqual(
            self.mora_apps["portfolio_catalog"]["source"],
            "federation/portfolio-app-catalog.v1.json",
        )
        self.assertEqual(
            self.mora_apps["portfolio_catalog"]["source_registry"],
            "federation/repositories.v5.json",
        )

    def test_mora_workbench_registry_exposes_all_eleven_projects(self) -> None:
        source_ids = {item["id"] for item in self.sources["repositories"]}
        projects = {item["project"] for item in self.mora_workbenches["workbenches"]}
        self.assertEqual(projects, source_ids)

    def test_external_registry_does_not_retain_stale_repositories(self) -> None:
        ids = {item["id"] for item in self.external_workbenches["workbenches"]}
        self.assertIn("noi", ids)
        self.assertIn("builder-upt", ids)
        self.assertNotIn("ynifed", ids)
        self.assertNotIn("memento", ids)
        self.assertTrue(all(item["auto_execute"] is False for item in self.external_workbenches["workbenches"]))

    def test_dind_noi_bridge_is_explicitly_non_executing(self) -> None:
        self.assertEqual(self.noi_bridge["schema"], "dind.noi-review-bridge.v1")
        self.assertEqual(self.noi_bridge["provider"], "Ivan-VHS/Noi")
        self.assertFalse(self.noi_bridge["runtime_connected"])
        self.assertEqual(
            self.noi_bridge["temporal_quality_contract"]["provider_execution"],
            "external-host-only",
        )

    def test_portfolio_integration_map_includes_dak_and_all_external_repositories(self) -> None:
        repositories = {item["repository"] for item in self.integration_map["repositories"]}
        self.assertEqual(len(repositories), 12)
        self.assertIn("Ivan-VHS/DAK", repositories)
        self.assertEqual(len(self.integration_map["consolidation_families"]), 5)


if __name__ == "__main__":
    unittest.main()
