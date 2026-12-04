from __future__ import annotations

import os
import subprocess
import shutil
import sys
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
FIXTURE = ROOT / "policy" / "tests" / "cross_platform_shell_v1.rpr"
MODULES = (
    ROOT / "policy" / "specs" / "ui" / "cross_platform_contract_v1.rpr",
    ROOT / "policy" / "specs" / "ui" / "desktop_platform_v1.rpr",
    ROOT / "policy" / "specs" / "ui" / "mobile_platform_v1.rpr",
    ROOT / "policy" / "specs" / "ui" / "mora_adaptive_layout_v1.rpr",
    ROOT / "policy" / "specs" / "ui" / "shell_ux_v1.rpr",
)
EXPECTED = "dak-cross-platform-shell=OK\n"


def find_reaper_root() -> Path | None:
    configured = os.environ.get("REAPER_SOURCE_DIR")
    candidates = []
    if configured:
        candidates.append(Path(configured).expanduser().resolve())
    candidates.extend(
        ROOT / relative
        for relative in (
            "ecosystem/Reaper",
            "federation/Reaper",
            "projects/reaper",
        )
    )
    for candidate in candidates:
        if (candidate / "reaper" / "__main__.py").is_file():
            return candidate.resolve()
    return None


class CrossPlatformShellPolicyTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.reaper_root = find_reaper_root()
        if cls.reaper_root is None:
            raise unittest.SkipTest(
                "Pinned Reaper source is unavailable; initialize the DAK Reaper submodule "
                "or set REAPER_SOURCE_DIR."
            )

    def run_reaper(self, *arguments: str) -> subprocess.CompletedProcess[str]:
        environment = os.environ.copy()
        environment["PYTHONPATH"] = str(self.reaper_root)
        return subprocess.run(
            [sys.executable, "-m", "reaper", *arguments],
            cwd=self.reaper_root,
            env=environment,
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=60,
            check=False,
        )

    def test_each_policy_module_and_integration_fixture_parse(self) -> None:
        for source in (*MODULES, FIXTURE):
            with self.subTest(source=source.relative_to(ROOT)):
                result = self.run_reaper("--check", "--syntax-only", str(source))
                self.assertEqual(result.returncode, 0, result.stderr)


    def test_reference_runtime_and_vm_agree(self) -> None:
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                result = self.run_reaper("--engine", engine, str(FIXTURE))
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertEqual(result.stdout, EXPECTED)


class ShellPreviewJavaScriptTests(unittest.TestCase):
    def test_shell_preview_javascript_syntax(self) -> None:
        node = shutil.which("node")
        if node is None:
            self.skipTest("Node.js is not installed; browser asset syntax check skipped.")
        for source in (
            ROOT / "desktop" / "shell-ux.js",
            ROOT / "mobile-dak" / "shell-ux.js",
        ):
            with self.subTest(source=source.relative_to(ROOT)):
                result = subprocess.run(
                    [node, "--check", str(source)],
                    cwd=ROOT,
                    capture_output=True,
                    text=True,
                    encoding="utf-8",
                    timeout=30,
                    check=False,
                )
                self.assertEqual(result.returncode, 0, result.stderr)


if __name__ == "__main__":
    unittest.main()
