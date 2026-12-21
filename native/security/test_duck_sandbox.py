from __future__ import annotations

import argparse
import importlib.util
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).with_name("duck-sandbox.py")
SPEC = importlib.util.spec_from_file_location("dak_duck_sandbox", SCRIPT)
assert SPEC is not None and SPEC.loader is not None
SANDBOX = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(SANDBOX)


class SandboxContractTests(unittest.TestCase):
    def make_args(self, **overrides):
        values = {
            "wall_seconds": 300,
            "cpu_seconds": 60,
            "memory_mib": 2048,
            "file_size_mib": 256,
            "process_count": 32,
        }
        values.update(overrides)
        return argparse.Namespace(**values)

    def test_default_limits_are_valid(self):
        self.assertIsNone(SANDBOX.validate_limits(self.make_args()))

    def test_each_resource_limit_has_a_hard_ceiling(self):
        maxima = {
            "wall_seconds": 3600,
            "cpu_seconds": 600,
            "memory_mib": 16384,
            "file_size_mib": 4096,
            "process_count": 256,
        }
        for field, maximum in maxima.items():
            with self.subTest(field=field):
                self.assertIsNone(SANDBOX.validate_limits(self.make_args(**{field: maximum})))
                self.assertIn(field.replace("_", "-"),
                              SANDBOX.validate_limits(self.make_args(**{field: maximum + 1})))
                self.assertIsNotNone(SANDBOX.validate_limits(self.make_args(**{field: 0})))

    def test_command_is_network_isolated_and_does_not_use_a_shell(self):
        with tempfile.TemporaryDirectory() as temporary:
            workspace = Path(temporary)
            home = workspace / "private-home"
            home.mkdir()
            args = argparse.Namespace(
                bwrap="/usr/bin/bwrap",
                read_only=True,
                command=["/usr/bin/python3", "-c", "print('safe')"],
            )
            command = SANDBOX.build_command(args, workspace, home)
            self.assertIn("--unshare-all", command)
            self.assertIn("--die-with-parent", command)
            self.assertIn("--ro-bind", command)
            self.assertIn("--clearenv", command)
            self.assertIn("--", command)
            self.assertEqual(command[-3:], ["/usr/bin/python3", "-c", "print('safe')"])
            self.assertNotIn("shell", command)
            self.assertNotIn("-c", command[:-3])

    def test_writable_workspace_is_explicit(self):
        with tempfile.TemporaryDirectory() as temporary:
            workspace = Path(temporary)
            home = workspace / "private-home"
            home.mkdir()
            args = argparse.Namespace(
                bwrap="/usr/bin/bwrap",
                read_only=False,
                command=["/usr/bin/true"],
            )
            command = SANDBOX.build_command(args, workspace, home)
            bind_index = command.index("--bind")
            self.assertEqual(command[bind_index + 1], str(workspace))
            self.assertEqual(command[bind_index + 2], "/workspace")


if __name__ == "__main__":
    unittest.main()
