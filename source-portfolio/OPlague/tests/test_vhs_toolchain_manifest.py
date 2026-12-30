from __future__ import annotations

import json
import unittest
from pathlib import Path


class VhsToolchainManifestTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        path = Path(__file__).resolve().parents[1] / ".vhs" / "toolchain.json"
        cls.manifest = json.loads(path.read_text(encoding="utf-8"))

    def test_manifest_is_versioned_and_project_specific(self) -> None:
        self.assertEqual(self.manifest["schema"], "vhs.component-toolchain.v1")
        self.assertEqual(self.manifest["id"], "oplague")
        self.assertEqual(self.manifest["name"], "OPlague")

    def test_stage_ids_and_argv_are_valid(self) -> None:
        stages = self.manifest["stages"]
        ids = [stage["id"] for stage in stages]
        self.assertEqual(len(ids), len(set(ids)))
        for stage in stages:
            self.assertIsInstance(stage["argv"], list)
            self.assertTrue(stage["argv"])
            self.assertTrue(all(isinstance(part, str) and part for part in stage["argv"]))
            self.assertNotIn("shell", stage)

    def test_rust_and_opl_gates_are_present(self) -> None:
        stages = {stage["id"]: stage for stage in self.manifest["stages"]}
        self.assertIn("rust-format", stages)
        self.assertIn("rust-tests", stages)
        self.assertIn("rust-clippy", stages)
        self.assertIn("opl-plan-check", stages)
        self.assertIn("opl-plan-run", stages)
        self.assertIn("rust-tests", stages["rust-clippy"]["depends_on"])
        self.assertIn("opl-plan-check", stages["opl-plan-run"]["depends_on"])

    def test_manifest_contains_no_driver_mutation_commands(self) -> None:
        tokens = " ".join(
            part.lower()
            for stage in self.manifest["stages"]
            for part in stage["argv"]
        )
        for forbidden in ("pnputil", "devcon", "sc.exe", "driver-install", "modprobe"):
            self.assertNotIn(forbidden, tokens)


if __name__ == "__main__":
    unittest.main()
