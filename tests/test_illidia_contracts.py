from __future__ import annotations

import json
import unittest
from pathlib import Path

from dak import illidia_engine as engine

try:
    import jsonschema
except ImportError:  # Keep the source test suite usable without optional test extras.
    jsonschema = None


class IllidiaContractTests(unittest.TestCase):
    def setUp(self) -> None:
        self.schema_root = Path(__file__).resolve().parents[1] / "schemas"

    def load_schema(self, name: str) -> dict:
        return json.loads((self.schema_root / name).read_text(encoding="utf-8"))

    @unittest.skipIf(jsonschema is None, "jsonschema is part of the optional test extra")
    def test_new_illidia_schemas_are_valid_draft_2020_12(self) -> None:
        names = (
            "illidia-gameweave-plan.v1.schema.json",
            "illidia-compat-dna.v1.schema.json",
            "illidia-compatibility-ledger.v1.schema.json",
            "illidia-runtime-lock.v1.schema.json",
            "illidia-game-entry.v2.schema.json",
            "illidia-library.v1.schema.json",
            "illidia-launch.v1.schema.json",
        )
        for name in names:
            with self.subTest(schema=name):
                jsonschema.Draft202012Validator.check_schema(self.load_schema(name))

    @unittest.skipIf(jsonschema is None, "jsonschema is part of the optional test extra")
    def test_generated_plan_dna_and_ledger_match_versioned_contracts(self) -> None:
        binary = {
            "path": "/games/sample.exe",
            "format": "PE32+",
            "architecture": "x86_64",
            "machine": "0x8664",
            "sha256": "a" * 64,
        }
        host = {
            "host_os": "linux",
            "host_architecture": "x86_64",
            "logical_cpu_count": 8,
            "memory_total_bytes": 8 * 1024 * 1024 * 1024,
            "cpu_features": ["sse2"],
            "gpu_devices": [],
            "drm_render_nodes": [],
            "vulkan_loader_found": True,
        }
        runtimes = {
            "runtimes": [{
                "id": "wine",
                "available": True,
                "command": ["/missing/wine"],
                "formats": ["pe"],
            }]
        }
        bridge = {
            "status": "ready",
            "backend": "wine",
            "argv": ["/missing/wine", "/games/sample.exe"],
            "environment": {"WINEPREFIX": "/data/compatdata/sample-game"},
            "required_configuration": [],
            "warnings": [],
        }
        dna = engine.build_compat_dna(binary, runtimes, host, bridge)
        plan = engine.build_gameweave_plan("sample-game", binary, runtimes, host, bridge)
        ledger = engine.build_compatibility_ledger("sample-game", dna, plan)
        plan["compat_dna"] = dna
        plan["compatibility_ledger"] = ledger

        jsonschema.validate(plan, self.load_schema("illidia-gameweave-plan.v1.schema.json"))
        jsonschema.validate(dna, self.load_schema("illidia-compat-dna.v1.schema.json"))
        jsonschema.validate(
            ledger, self.load_schema("illidia-compatibility-ledger.v1.schema.json")
        )

    @unittest.skipIf(jsonschema is None, "jsonschema is part of the optional test extra")
    def test_v2_game_entry_defaults_are_described_without_changing_potreby_v1(self) -> None:
        schema = self.load_schema("illidia-game-entry.v2.schema.json")
        entry = {
            "schema": "dak.illidia-game-entry.v2",
            "id": "native-sample",
            "name": "Native Sample",
            "execution_preferences": {
                "cpu_translation": "native",
                "windows_abi": "auto",
                "graphics": "auto",
                "isolation": "auto",
            },
            "runtime": {
                "preferred": "auto",
                "runtime_id": None,
                "sysroot_id": None,
                "version_locked": False,
            },
            "graphics_profile": {
                "direct3d9_11": "auto",
                "direct3d12": "auto",
                "vulkan": "auto",
                "shader_cache": True,
            },
            "capsule": {"enabled": True, "snapshot_before_changes": True},
            "performance": {"profile": "balanced", "framepulse": True},
        }
        jsonschema.validate(entry, schema)
        legacy = json.loads(
            (self.schema_root / "illidia-entry.v1.schema.json").read_text(encoding="utf-8")
        )
        self.assertEqual(legacy["properties"]["schema"]["const"], "dak.illidia-game-entry.v1")


if __name__ == "__main__":
    unittest.main()
