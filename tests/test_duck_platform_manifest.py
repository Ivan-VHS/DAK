from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from validate_duck_platform import validate_manifest  # noqa: E402


class DuckPlatformManifestTests(unittest.TestCase):
    def test_manifest_is_complete_and_paths_resolve(self) -> None:
        self.assertEqual(validate_manifest(ROOT), [])


if __name__ == "__main__":
    unittest.main()
