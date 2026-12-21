from __future__ import annotations

import copy
import unittest
from pathlib import Path

from dak.component_fabric import ComponentFabric, ComponentFabricError, load_registry, validate_registry

ROOT = Path(__file__).resolve().parents[1]


class ComponentFabricTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.registry = load_registry(ROOT / "catalogs" / "dak-component-fabric.v1.json")

    def test_checked_in_registry_is_valid(self) -> None:
        self.assertEqual(validate_registry(self.registry, root=ROOT), [])

    def test_local_source_paths_exist(self) -> None:
        self.assertEqual(validate_registry(self.registry, root=ROOT, check_paths=True), [])

    def test_target_plan_includes_dependencies_before_consumer(self) -> None:
        fabric = ComponentFabric(self.registry, root=ROOT)
        plan = fabric.plan(["desktop-framework"])
        ids = [component["id"] for component in plan]

        self.assertEqual(ids[-1], "desktop-framework")
        self.assertIn("system-policy", ids)
        self.assertIn("contract-hub", ids)
        self.assertLess(ids.index("contract-hub"), ids.index("system-policy"))
        self.assertLess(ids.index("system-policy"), ids.index("desktop-framework"))

    def test_full_plan_is_stable_and_has_no_duplicates(self) -> None:
        fabric = ComponentFabric(self.registry, root=ROOT)
        first = [item["id"] for item in fabric.plan()]
        second = [item["id"] for item in fabric.plan()]

        self.assertEqual(first, second)
        self.assertEqual(len(first), len(set(first)))
        self.assertEqual(len(first), len(self.registry["components"]))

    def test_kind_and_layer_filters_are_composable(self) -> None:
        fabric = ComponentFabric(self.registry, root=ROOT)
        items = fabric.list_components(kind="external-project", layer="integration")

        self.assertEqual(
            {item["id"] for item in items},
            {"reaper-toolchain", "pytyliki-mechanisms", "oplague-inspection", "ventusample-audio"},
        )

    def test_unknown_target_is_rejected(self) -> None:
        fabric = ComponentFabric(self.registry, root=ROOT)
        with self.assertRaises(ComponentFabricError):
            fabric.plan(["missing-component"])

    def test_dependency_cycle_is_rejected(self) -> None:
        changed = copy.deepcopy(self.registry)
        component = next(item for item in changed["components"] if item["id"] == "contract-hub")
        component["depends_on"] = ["component-fabric"]

        self.assertTrue(any("dependency cycle" in error for error in validate_registry(changed, root=ROOT)))

    def test_path_traversal_is_rejected(self) -> None:
        changed = copy.deepcopy(self.registry)
        changed["components"][0]["paths"] = ["../outside"]

        self.assertTrue(any("unsafe repository path" in error for error in validate_registry(changed, root=ROOT)))

    def test_automatic_execution_is_rejected(self) -> None:
        changed = copy.deepcopy(self.registry)
        changed["components"][0]["auto_execute"] = True

        self.assertTrue(any("auto_execute must be false" in error for error in validate_registry(changed, root=ROOT)))


if __name__ == "__main__":
    unittest.main()
