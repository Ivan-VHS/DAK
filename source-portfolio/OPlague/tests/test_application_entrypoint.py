from __future__ import annotations

import contextlib
import io
import json
import tempfile
import unittest
from pathlib import Path

from oplague.__main__ import main


class OPlagueApplicationEntrypointTests(unittest.TestCase):
    def test_help_exposes_one_root_command_surface(self):
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            status = main(["--help"])
        self.assertEqual(status, 0)
        self.assertIn("inspect", output.getvalue())
        self.assertIn("opl", output.getvalue())
        self.assertIn("clife", output.getvalue())
        self.assertIn("impact", output.getvalue())

    def test_inspection_cli_is_reached_through_root_router(self):
        with tempfile.TemporaryDirectory() as directory:
            target = Path(directory) / "registry.json"
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                status = main(["inspect", "registry", "init", str(target)])
            self.assertEqual(status, 0)
            result = json.loads(output.getvalue())
            self.assertEqual(result["status"], "valid")
            self.assertEqual(result["schema"], "oplague.device-registry.v1")
            self.assertTrue(target.is_file())

    def test_opl_frontend_is_reached_through_root_router(self):
        program = Path(__file__).resolve().parents[1] / "examples" / "config-audit.opl"
        self.assertEqual(main(["opl", "check", str(program)]), 0)

    def test_unknown_root_command_fails_closed(self):
        errors = io.StringIO()
        with contextlib.redirect_stderr(errors):
            status = main(["mutate-driver", "PCI\\\\A"])
        self.assertEqual(status, 2)
        self.assertIn("unknown command", errors.getvalue())


if __name__ == "__main__":
    unittest.main()
