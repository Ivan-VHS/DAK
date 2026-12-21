from __future__ import annotations

import sys
import unittest
from pathlib import Path

REPOSITORY_ROOT = Path(__file__).resolve().parents[1]
REAPER_PACKAGE = REPOSITORY_ROOT / "projects" / "reaper"
if str(REAPER_PACKAGE) not in sys.path:
    sys.path.insert(0, str(REAPER_PACKAGE))

class ApprovalWorkflowReaperTests(unittest.TestCase):
    @unittest.skipUnless(
        (REAPER_PACKAGE / "reaper" / "runtime.py").is_file(),
        "the pinned Reaper submodule is not initialized in this job",
    )
    def test_reference_engine_and_vm_conformance(self) -> None:
        if str(REAPER_PACKAGE) not in sys.path:
            sys.path.insert(0, str(REAPER_PACKAGE))
        from reaper.runtime import Interpreter

        source_path = REPOSITORY_ROOT / "tests" / "reaper" / "approval_workflow_tests.rpr"
        source = source_path.read_text(encoding="utf-8")
        # The test module imports repository-owned services relative to this
        # synthetic root entry point, not relative to tests/reaper/.
        entry_name = str(REPOSITORY_ROOT / "approval_workflow_conformance.rpr")

        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                output: list[str] = []
                runtime = Interpreter(
                    output=output.append,
                    max_steps=250_000,
                    max_collection_items=20_000,
                    max_text_length=64_000,
                )
                runtime.run(source, filename=entry_name, engine=engine)
                self.assertIn("DAK Approval Workflow Reaper contracts passed.", output)


if __name__ == "__main__":
    unittest.main()
