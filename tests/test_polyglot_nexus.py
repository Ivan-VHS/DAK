from __future__ import annotations

import asyncio
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import polyglot_nexus as nexus


class ParserTests(unittest.TestCase):
    def test_parses_mixed_language_cells(self) -> None:
        source = (
            "%% nexus 1\n"
            "%% cell id=native lang=c11 deps=-\n"
            "int main(void) { return 0; }\n"
            "%% end\n"
            "%% cell id=glue lang=python3 deps=native\n"
            "print('{}')\n"
            "%% end\n"
        )
        cells = nexus.parse_text(source)
        self.assertEqual([cell.language for cell in cells], ["c11", "python3"])
        self.assertEqual(cells[1].dependencies, ("native",))

    def test_rejects_unknown_dependency(self) -> None:
        source = (
            "%% nexus 1\n"
            "%% cell id=app lang=python3 deps=missing\n"
            "print('{}')\n"
            "%% end\n"
        )
        with self.assertRaises(nexus.NexusError) as raised:
            nexus.parse_text(source)
        self.assertEqual(raised.exception.code, "PNX-E0105")

    def test_rejects_dependency_cycle(self) -> None:
        source = (
            "%% nexus 1\n"
            "%% cell id=left lang=python3 deps=right\n"
            "print('{}')\n"
            "%% end\n"
            "%% cell id=right lang=python3 deps=left\n"
            "print('{}')\n"
            "%% end\n"
        )
        with self.assertRaises(nexus.NexusError) as raised:
            nexus.parse_text(source)
        self.assertEqual(raised.exception.code, "PNX-E0106")

    def test_rejects_duplicate_ids(self) -> None:
        source = (
            "%% nexus 1\n"
            "%% cell id=app lang=python3\n"
            "print('{}')\n"
            "%% end\n"
            "%% cell id=app lang=python3\n"
            "print('{}')\n"
            "%% end\n"
        )
        with self.assertRaises(nexus.NexusError) as raised:
            nexus.parse_text(source)
        self.assertEqual(raised.exception.code, "PNX-E0103")


class ExecutionTests(unittest.TestCase):
    def test_python_cells_exchange_json_and_follow_dependencies(self) -> None:
        source = (
            "%% nexus 1\n"
            "%% cell id=seed lang=python3 deps=-\n"
            "import json\n"
            "print(json.dumps({'value': 21}))\n"
            "%% end\n"
            "%% cell id=double lang=python3 deps=seed\n"
            "import json, os\n"
            "inputs = json.loads(os.environ['NEXUS_INPUTS_JSON'])\n"
            "print(json.dumps({'value': inputs['seed']['value'] * 2}))\n"
            "%% end\n"
        )
        cells = nexus.parse_text(source)
        results = asyncio.run(nexus.execute_cells(cells, max_parallel=2, timeout=10))
        self.assertEqual(results["double"], {"value": 42})


    def test_process_output_limit_is_enforced(self) -> None:
        command = [
            sys.executable,
            "-c",
            f"import sys; sys.stdout.write('x' * {nexus.MAX_OUTPUT_BYTES + 1024})",
        ]
        with self.assertRaises(nexus.NexusError) as raised:
            asyncio.run(nexus._run_process(
                command, ROOT, {}, 10, "large-output", "test"
            ))
        self.assertEqual(raised.exception.code, "PNX-E0203")


if __name__ == "__main__":
    unittest.main()
