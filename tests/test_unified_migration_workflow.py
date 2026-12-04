from __future__ import annotations

import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
WORKFLOW = ROOT / ".github" / "workflows" / "unified-migration.yml"
RECEIPT_PUBLISHER = ROOT / "tools" / "open_migration_receipts.py"


class UnifiedMigrationWorkflowTests(unittest.TestCase):
    def test_sync_token_is_exported_to_the_receipt_publisher_step(self) -> None:
        workflow = WORKFLOW.read_text(encoding="utf-8")
        self.assertIn(
            "IVAN_VHS_SYNC_TOKEN: ${{ secrets.IVAN_VHS_SYNC_TOKEN }}",
            workflow,
        )
        validate_step = workflow.split(
            "- name: Validate the declared migration package", 1
        )[1].split("- name: Report result", 1)[0]
        self.assertIn(
            "IVAN_VHS_SYNC_TOKEN: ${{ secrets.IVAN_VHS_SYNC_TOKEN }}",
            validate_step,
        )
        self.assertIn("python tools/open_migration_receipts.py", validate_step)

    def test_receipt_publisher_reads_the_same_environment_variable(self) -> None:
        publisher = RECEIPT_PUBLISHER.read_text(encoding="utf-8")
        self.assertIn('parser.add_argument("--token-env", default="IVAN_VHS_SYNC_TOKEN")', publisher)
        self.assertIn('token = os.environ.get(args.token_env, "")', publisher)

    def test_missing_sync_token_keeps_the_non_mutating_fallback(self) -> None:
        publisher = RECEIPT_PUBLISHER.read_text(encoding="utf-8")
        self.assertIn('"status": "validated-no-write"', publisher)
        self.assertIn("if not token:", publisher)


if __name__ == "__main__":
    unittest.main()
