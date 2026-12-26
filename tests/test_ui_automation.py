from __future__ import annotations

import unittest
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "python"))

from dak.ui_automation import (
    AccessibleNode,
    AutomationError,
    AutomationPolicy,
    AutomationSession,
    AutomationStep,
)


class FakePort:
    def __init__(self) -> None:
        self.generation = 10
        self.calls: list[tuple[str, str, object]] = []
        self.nodes = {
            "settings.save": AccessibleNode(
                "settings.save", 10, "button", True,
                frozenset({"click", "focus"}),
            ),
            "settings.name": AccessibleNode(
                "settings.name", 10, "textbox", True,
                frozenset({"set_value", "focus"}),
            ),
        }

    def resolve(self, selector: str):
        return self.nodes.get(selector)

    def perform(self, node: AccessibleNode, action: str, value) -> bool:
        self.calls.append((node.node_id, action, value))
        return True


class UiAutomationTests(unittest.TestCase):
    def setUp(self) -> None:
        self.port = FakePort()
        self.policy = AutomationPolicy(
            granted_capabilities=frozenset({"ui.click", "ui.focus", "ui.set_value"})
        )
        self.session = AutomationSession(self.port, self.policy)

    def test_semantic_actions_execute(self) -> None:
        result = self.session.run(
            [
                AutomationStep("focus", "settings.name"),
                AutomationStep("set_value", "settings.name", "Duck"),
                AutomationStep("click", "settings.save"),
            ],
            expected_generation=10,
        )
        self.assertTrue(result.succeeded)
        self.assertEqual(result.completed, 3)
        self.assertEqual(len(self.port.calls), 3)

    def test_stale_tree_is_rejected_before_actions(self) -> None:
        result = self.session.run(
            [AutomationStep("click", "settings.save")],
            expected_generation=9,
        )
        self.assertFalse(result.succeeded)
        self.assertEqual(self.port.calls, [])

    def test_missing_capability_is_rejected(self) -> None:
        with self.assertRaises(AutomationError):
            self.session.run(
                [AutomationStep("toggle", "settings.save", True)],
                expected_generation=10,
            )

    def test_raw_selectors_and_oversized_text_are_rejected(self) -> None:
        with self.assertRaises(AutomationError):
            self.session.run(
                [AutomationStep("click", "../bin/sh")],
                expected_generation=10,
            )
        with self.assertRaises(AutomationError):
            self.session.run(
                [AutomationStep("set_value", "settings.name", "x" * 3000)],
                expected_generation=10,
            )

    def test_dry_run_resolves_without_mutation(self) -> None:
        result = self.session.run(
            [AutomationStep("click", "settings.save")],
            expected_generation=10,
            dry_run=True,
        )
        self.assertTrue(result.succeeded)
        self.assertEqual(result.completed, 1)
        self.assertEqual(self.port.calls, [])

    def test_node_cannot_expand_its_action_surface(self) -> None:
        result = self.session.run(
            [AutomationStep("set_value", "settings.save", "unsafe")],
            expected_generation=10,
        )
        self.assertFalse(result.succeeded)
        self.assertEqual(self.port.calls, [])


if __name__ == "__main__":
    unittest.main()
