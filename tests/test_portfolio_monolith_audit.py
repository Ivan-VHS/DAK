from __future__ import annotations

import importlib.util
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[1] / "tools" / "portfolio_monolith_audit.py"
SPEC = importlib.util.spec_from_file_location("portfolio_monolith_audit", SCRIPT)
assert SPEC and SPEC.loader
AUDIT = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(AUDIT)


class PortfolioMonolithAuditTests(unittest.TestCase):
    def test_extracts_python_function_symbols_with_lines(self) -> None:
        source = "def transform(value):\n    return value\n\nasync def refresh():\n    return None\n"
        symbols = AUDIT.extract_symbols(source, "python", "sample.py")
        self.assertEqual([item["name"] for item in symbols], ["transform", "refresh"])
        self.assertEqual([item["line"] for item in symbols], [1, 4])

    def test_extracts_cpp_function_definition(self) -> None:
        source = "int calculate_total(int left, int right) {\n    return left + right;\n}\n"
        symbols = AUDIT.extract_symbols(source, "cpp", "src/math.cpp")
        self.assertIn("calculate_total", [item["name"] for item in symbols])

    def test_records_import_and_include_references(self) -> None:
        source = 'from app.core import run\nimport numpy as np\n#include "local_api.h"\n'
        refs = AUDIT.dependencies_for(source, "src/bridge.py")
        targets = {item["target"] for item in refs}
        self.assertIn("app.core", targets)
        self.assertIn("numpy", targets)
        self.assertIn("local_api.h", targets)

    def test_finds_module_cycles(self) -> None:
        graph = {"core": {"audio"}, "audio": {"ui"}, "ui": {"core"}, "tools": set()}
        cycles = AUDIT.find_cycles(graph)
        self.assertTrue(any(cycle[0] == cycle[-1] for cycle in cycles))
        self.assertTrue(any(set(cycle[:-1]) == {"core", "audio", "ui"} for cycle in cycles))

    def test_classifies_repo_paths(self) -> None:
        self.assertEqual(AUDIT.category(".github/workflows/ci.yml"), "ci-and-governance")
        self.assertEqual(AUDIT.category("tests/test_core.py"), "tests-and-conformance")
        self.assertEqual(AUDIT.category("src/audio_engine.cpp"), "source")
        self.assertEqual(AUDIT.component(".architecture/module.json"), ".architecture/module.json")

    def test_extracts_npm_dependency_manifest(self) -> None:
        manifest = '{"dependencies":{"zod":"^3.0.0"},"devDependencies":{"vitest":"^1.0.0"}}'
        deps = AUDIT.external_dependencies("package.json", manifest)
        self.assertEqual({item["name"] for item in deps}, {"zod", "vitest"})


if __name__ == "__main__":
    unittest.main()
