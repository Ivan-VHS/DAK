from __future__ import annotations

import json
import shutil
import tempfile
import unittest
from pathlib import Path

from oplague.lang import compile_source
from oplague.lang.diagnostics import OplDiagnostic
from oplague.lang.runtime import run_file


ROOT = Path(__file__).resolve().parents[1]
AUDIT = ROOT / "game-engine-audit.opl"
MANIFEST = ROOT / "contracts" / "game-engine" / "subsystems.v1.json"


class GameEngineManifestAuditTests(unittest.TestCase):
    def test_audit_compiles_and_passes_against_versioned_manifest(self) -> None:
        source = AUDIT.read_text(encoding="utf-8")
        program = compile_source(source)
        self.assertEqual(program.version, 1)

        report = run_file(AUDIT)
        self.assertEqual(report["schema"], "oplague.opl-report.v1")
        self.assertEqual(report["result"], "passed")
        self.assertEqual(report["summary"]["checks_passed"], 21)
        self.assertEqual(report["artifacts"][0]["path"], "contracts/game-engine/subsystems.v1.json")

    def test_safety_regression_fails_closed(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            shutil.copy2(AUDIT, root / AUDIT.name)
            (root / "contracts" / "game-engine").mkdir(parents=True)
            manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
            manifest["safety"]["no_device_mutation"] = False
            (root / "contracts" / "game-engine" / MANIFEST.name).write_text(
                json.dumps(manifest), encoding="utf-8"
            )
            with self.assertRaises(OplDiagnostic):
                run_file(root / AUDIT.name)


if __name__ == "__main__":
    unittest.main()
