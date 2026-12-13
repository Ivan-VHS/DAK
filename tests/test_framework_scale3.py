import unittest

from dak.frameworks import (
    DesktopFrameworkError, plan_desktop_frameworks,
)


class MoraFrameworkPlanTests(unittest.TestCase):
    def test_primary_shell_and_optional_extensions_are_resolved(self):
        plan = plan_desktop_frameworks(("plots", "terminal-render", "gpu-tools"))
        self.assertIn("native-ui", plan.ordered_frameworks)
        self.assertIn("terminal-ui", plan.ordered_frameworks)
        self.assertIn("gpu-tools", plan.isolated_processes)
        self.assertIn("pyqtgraph", plan.packages)

    def test_web_shell_is_rejected_and_not_auto_installed(self):
        with self.assertRaisesRegex(DesktopFrameworkError, "forbidden"):
            plan_desktop_frameworks(("webview-shell",))

    def test_package_budget_is_enforced(self):
        with self.assertRaisesRegex(DesktopFrameworkError, "package budget"):
            plan_desktop_frameworks(
                ("plots", "terminal-render", "command-input",
                 "windows-native", "native-ffi", "macos-native", "gpu-tools"),
                max_packages=2,
            )


if __name__ == "__main__":
    unittest.main()
