from __future__ import annotations

import importlib.util
import os
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent


def load_module(name: str, path: Path):
    spec = importlib.util.spec_from_file_location(name, path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"cannot load {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


sandbox = load_module("dak_sandbox", HERE / "duck-sandbox.py")
inotify = load_module("dak_inotify_exec", HERE / "inotify-exec.py")


class SandboxPolicyTests(unittest.TestCase):
    def test_bwrap_command_is_private_and_read_only_by_default(self) -> None:
        with tempfile.TemporaryDirectory() as directory, tempfile.TemporaryDirectory() as home:
            workspace = Path(directory)
            os.chmod(workspace, 0o700)
            command = sandbox.build_command(
                "/usr/bin/bwrap", workspace, Path(home), ["/usr/bin/true"], True
            )
            self.assertIn("--unshare-all", command)
            self.assertIn("--clearenv", command)
            self.assertIn("--ro-bind", command)
            workspace_index = command.index(str(workspace))
            self.assertEqual(command[workspace_index - 1], "--ro-bind")

    def test_symlink_workspace_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory) / "real"
            root.mkdir()
            alias = Path(directory) / "alias"
            alias.symlink_to(root, target_is_directory=True)
            with self.assertRaises(ValueError):
                sandbox.resolve_workspace(alias)


class InotifyPolicyTests(unittest.TestCase):
    def test_fixed_argv_and_limits_are_validated(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            watch_dir = Path(directory)
            os.chmod(watch_dir, 0o700)
            config = {
                "version": 1,
                "watch_directory": str(watch_dir),
                "match_suffixes": [".task"],
                "command": ["/usr/bin/true", "{file}"],
            }
            resolved, suffixes, command, limits = inotify._validate_config(config)
            self.assertEqual(resolved, watch_dir.resolve())
            self.assertEqual(suffixes, (".task",))
            self.assertEqual(command[0], "/usr/bin/true")
            self.assertEqual(limits["max_runs_per_minute"], 10)

    def test_shell_and_missing_placeholder_are_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            watch_dir = Path(directory)
            os.chmod(watch_dir, 0o700)
            base = {
                "version": 1,
                "watch_directory": str(watch_dir),
                "match_suffixes": [".task"],
                "command": ["/usr/bin/true", "{file}"],
            }
            shell_config = dict(base, command=["/bin/sh", "-c", "echo unsafe"])
            with self.assertRaises(ValueError):
                inotify._validate_config(shell_config)
            missing_file_config = dict(base, command=["/usr/bin/true"])
            with self.assertRaises(ValueError):
                inotify._validate_config(missing_file_config)

    def test_input_is_copied_no_follow_into_private_stage(self) -> None:
        with tempfile.TemporaryDirectory() as directory, tempfile.TemporaryDirectory() as stage:
            watch_dir = Path(directory)
            staging = Path(stage)
            os.chmod(watch_dir, 0o700)
            source = watch_dir / "payload.task"
            source.write_bytes(b"trusted input")
            info = source.stat()
            name = inotify._copy_stable_input(
                watch_dir, source.name, (".task",), 1024, staging,
                (info.st_dev, info.st_ino),
            )
            self.assertEqual(name, "input.task")
            self.assertEqual((staging / name).read_bytes(), b"trusted input")
            self.assertEqual((staging / name).stat().st_mode & 0o777, 0o400)

    def test_symlink_input_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as directory, tempfile.TemporaryDirectory() as stage:
            watch_dir = Path(directory)
            staging = Path(stage)
            os.chmod(watch_dir, 0o700)
            source = watch_dir / "real.task"
            source.write_bytes(b"not a link")
            link = watch_dir / "link.task"
            link.symlink_to(source)
            self.assertIsNone(
                inotify._copy_stable_input(watch_dir, link.name, (".task",), 1024, staging)
            )


if __name__ == "__main__":
    unittest.main()
