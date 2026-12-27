from __future__ import annotations

import json
import unittest
from pathlib import Path


class VhsToolchainManifestTests(unittest.TestCase):
    def test_manifest_is_versioned_and_project_specific(self) -> None:
        path = Path(__file__).resolve().parents[1] / ".vhs" / "toolchain.json"
        manifest = json.loads(path.read_text(encoding="utf-8"))
        self.assertEqual(manifest["schema"], "vhs.component-toolchain.v1")
        self.assertEqual(manifest["id"], "pytyliki")
        self.assertEqual(manifest["name"], "Pytyliki")

    def test_stages_use_argv_arrays_and_unique_ids(self) -> None:
        manifest_path = Path(__file__).resolve().parents[1] / ".vhs" / "toolchain.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        stages = manifest["stages"]
        ids = [stage["id"] for stage in stages]
        self.assertEqual(len(ids), len(set(ids)))
        for stage in stages:
            self.assertIsInstance(stage["argv"], list)
            self.assertTrue(stage["argv"])
            self.assertTrue(all(isinstance(part, str) and part for part in stage["argv"]))

    def test_native_build_is_gated_by_configure_and_tests_by_build(self) -> None:
        path = Path(__file__).resolve().parents[1] / ".vhs" / "toolchain.json"
        stages = {stage["id"]: stage for stage in json.loads(path.read_text(encoding="utf-8"))["stages"]}
        self.assertIn("native-configure", stages)
        self.assertIn("native-configure", stages["native-build"]["depends_on"])
        self.assertIn("native-build", stages["native-tests"]["depends_on"])


if __name__ == "__main__":
    unittest.main()
