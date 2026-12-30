"""Static contract checks for the shipped Pytyliki desktop Workbench."""
from __future__ import annotations

import ast
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
DESKTOP = ROOT / "desktop" / "pytyliki_desktop.py"
NATIVE_CLI = ROOT / "src" / "workbench_cli.c"


class WorkbenchUiContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.source = DESKTOP.read_text(encoding="utf-8")
        cls.tree = ast.parse(cls.source)
        cls.native_source = NATIVE_CLI.read_text(encoding="utf-8")
        cls.workbench = next(
            node for node in cls.tree.body
            if isinstance(node, ast.ClassDef) and node.name == "PytylikiWorkbench"
        )
        cls.methods = {
            node.name for node in cls.workbench.body
            if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef))
        }
        cls.constants = {}
        for node in cls.tree.body:
            if isinstance(node, ast.Assign):
                for target in node.targets:
                    if isinstance(target, ast.Name) and target.id in {
                        "DEFAULT_REPEAT", "MIN_REPEAT", "MAX_REPEAT"
                    }:
                        cls.constants[target.id] = ast.literal_eval(node.value)

    def test_repeat_range_matches_native_cli(self) -> None:
        self.assertEqual(self.constants["MIN_REPEAT"], 1)
        self.assertEqual(self.constants["DEFAULT_REPEAT"], 3)
        self.assertEqual(self.constants["MAX_REPEAT"], 10)
        match = re.search(r"#define\s+WORKBENCH_MAX_REPEAT\s+(\d+)u", self.native_source)
        self.assertIsNotNone(match)
        self.assertEqual(int(match.group(1)), self.constants["MAX_REPEAT"])

    def test_supported_workbench_actions_remain_available(self) -> None:
        required = {
            "create_project", "open_project", "configure_toolchain", "start_build",
            "cancel_build", "inspect_profile", "run_suite", "configure_measurements",
            "open_report", "save_report", "copy_report", "copy_selection",
            "select_all", "_poll_results", "_show_about",
        }
        self.assertTrue(required.issubset(self.methods), sorted(required - self.methods))

    def test_measurement_suite_uses_the_saved_repeat_count(self) -> None:
        self.assertIn(
            '["--suite", "--repeat", str(self.repeat_count), "--json"]',
            self.source,
        )
        self.assertIn('self.repeat_count = int(self._ui_preferences.get("repeat_count", DEFAULT_REPEAT))',
                      self.source)

    def test_measurement_preferences_stay_inside_the_native_limit(self) -> None:
        self.assertIn("MIN_REPEAT <= repeat_count <= MAX_REPEAT", self.source)
        self.assertIn("minvalue=MIN_REPEAT", self.source)
        self.assertIn("maxvalue=MAX_REPEAT", self.source)

    def test_native_cli_commands_remain_argument_vectors(self) -> None:
        self.assertIn('["--profile", "--json"]', self.source)
        self.assertIn("shell=False", self.source)

    def test_host_status_reports_the_real_exit_code(self) -> None:
        self.assertIn("code == 0", self.source)
        self.assertIn("f'exit {code}'", self.source)
        self.assertNotIn("ttk.Progressbar", self.source)


if __name__ == "__main__":
    unittest.main()
