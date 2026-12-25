from __future__ import annotations

import copy
import json
import sys
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from validate_duck_syskit_catalog import validate  # noqa: E402


class DuckSyskitCatalogTests(unittest.TestCase):
    def test_current_catalogue_is_valid(self) -> None:
        result = validate(ROOT)
        self.assertEqual(len(result["tools"]), 45)

    def test_catalogue_has_three_fifteen_function_modules(self) -> None:
        result = json.loads((ROOT / "catalogs/duck-native-system-tools.v1.json").read_text(encoding="utf-8"))
        self.assertEqual([item["function_count"] for item in result["source"]["modules"]], [15, 15, 15])

    def test_tool_ids_are_unique(self) -> None:
        result = json.loads((ROOT / "catalogs/duck-native-system-tools.v1.json").read_text(encoding="utf-8"))
        ids = [item["id"] for item in result["tools"]]
        self.assertEqual(len(ids), len(set(ids)))

    def test_dangerous_operations_remain_plan_only(self) -> None:
        result = json.loads((ROOT / "catalogs/duck-native-system-tools.v1.json").read_text(encoding="utf-8"))
        by_id = {item["id"]: item for item in result["tools"]}
        for tool_id in ("tmp-reaper", "cpu-affinity-pin", "pagecache-dropper", "bin-patcher", "xattr-sync", "zombie-reaper-init"):
            self.assertEqual(by_id[tool_id]["mode"], "dry_run_plan_only")
            self.assertFalse(by_id[tool_id]["destructive_effects"])


if __name__ == "__main__":
    unittest.main()
