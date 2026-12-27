from __future__ import annotations

import subprocess
import sys
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


class HardwareCapacityAuditTests(unittest.TestCase):
    def test_hardware_and_workspace_capacities_match_implementation(self) -> None:
        result = subprocess.run(
            [sys.executable, str(ROOT / "tools/validate_hardware_capacity.py")],
            cwd=ROOT,
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("PYTYLIKI_HARDWARE_CAPACITY_AUDIT:PASS", result.stdout)


if __name__ == "__main__":
    unittest.main()
