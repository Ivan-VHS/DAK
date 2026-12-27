"""Static contract checks for the Pytyliki desktop Workbench UI."""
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
                    if isinstance(target, ast.Name) and target.id in {"DEFAULT_REPEAT", "MIN_REPEAT", "MAX_REPEAT", "PAGE_META"}:
                        cls.constants[target.id] = ast.literal_eval(node.value)

    def test_seven_work_areas_are_defined(self) -> None:
        self.assertEqual(
            list(self.constants["PAGE_META"]),
            ["overview", "processor", "measurements", "reports", "console", "capabilities", "settings"],
        )
        for page in self.constants["PAGE_META"]:
            self.assertIn(f'"{page}": self._build_', self.source)

    def test_repeat_range_matches_native_cli(self) -> None:
        self.assertEqual(self.constants["MIN_REPEAT"], 1)
        self.assertEqual(self.constants["DEFAULT_REPEAT"], 3)
        self.assertEqual(self.constants["MAX_REPEAT"], 10)
        match = re.search(r"#define\s+WORKBENCH_MAX_REPEAT\s+(\d+)u", self.native_source)
        self.assertIsNotNone(match)
        self.assertEqual(int(match.group(1)), self.constants["MAX_REPEAT"])

    def test_supported_actions_remain_available(self) -> None:
        required = {
            "inspect_profile", "run_suite", "open_report", "save_report",
            "clear_output", "configure_measurements", "copy_selection",
            "select_all", "copy_report", "_show_about", "_poll_results",
        }
        self.assertTrue(required.issubset(self.methods), sorted(required - self.methods))

    def test_native_cli_arguments_are_preserved(self) -> None:
        self.assertIn('["--profile", "--json"]', self.source)
        self.assertIn('["--suite", "--repeat", str(repeat), "--json"]', self.source)
        self.assertIn("shell=False", self.source)

    def test_no_fake_progress_percentage_is_introduced(self) -> None:
        self.assertIn("не подменяет его выдуманным прогрессом", self.source)


if __name__ == "__main__":
    unittest.main()
