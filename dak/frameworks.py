"""Optional desktop-framework planner for DAK's Mora shell.

The registry describes opt-in integrations. It never imports toolkits or installs
packages. The primary shell remains Qt Widgets; GPU tools remain process-isolated.
"""
from __future__ import annotations

from dataclasses import dataclass
from collections.abc import Iterable


class DesktopFrameworkError(ValueError):
    """Raised when a desktop integration plan violates the shell contract."""


@dataclass(frozen=True)
class DesktopFramework:
    framework_id: str
    package: str
    role: str
    dependencies: tuple[str, ...] = ()
    process: str = "shell"
    primary: bool = False
    forbidden: bool = False


@dataclass(frozen=True)
class DesktopPlan:
    ordered_frameworks: tuple[str, ...]
    packages: tuple[str, ...]
    isolated_processes: tuple[str, ...]


DEFAULT_FRAMEWORKS = (
    DesktopFramework("native-ui", "PySide6", "primary-widget-toolkit",
                     primary=True),
    DesktopFramework("plots", "pyqtgraph", "optional-plotting",
                     dependencies=("native-ui",)),
    DesktopFramework("gpu-tools", "dearpygui", "diagnostic-visualization",
                     process="separate-process"),
    DesktopFramework("terminal-ui", "textual", "recovery-terminal"),
    DesktopFramework("terminal-render", "rich", "terminal-rendering",
                     dependencies=("terminal-ui",)),
    DesktopFramework("command-input", "prompt-toolkit", "terminal-input",
                     dependencies=("terminal-ui",)),
    DesktopFramework("windows-native", "pywin32", "platform-adapter",
                     process="adapter-process"),
    DesktopFramework("native-ffi", "cffi", "reviewed-native-abi",
                     process="adapter-process"),
    DesktopFramework("macos-native", "pyobjc-framework-Cocoa", "platform-adapter",
                     process="adapter-process"),
    DesktopFramework("webview-shell", "webview", "browser-shell", forbidden=True),
    DesktopFramework("electron-shell", "electron", "browser-shell", forbidden=True),
)


def plan_desktop_frameworks(
    selected: Iterable[str],
    *,
    catalog: Iterable[DesktopFramework] = DEFAULT_FRAMEWORKS,
    max_packages: int = 12,
) -> DesktopPlan:
    items = tuple(catalog)
    by_id: dict[str, DesktopFramework] = {}
    for item in items:
        if not item.framework_id or item.framework_id in by_id:
            raise DesktopFrameworkError("framework ids must be unique and non-empty")
        by_id[item.framework_id] = item

    requested = tuple(selected)
    if len(set(requested)) != len(requested):
        raise DesktopFrameworkError("duplicate framework selection")
    closure: set[str] = set()

    def include(key: str) -> None:
        item = by_id.get(key)
        if item is None:
            raise DesktopFrameworkError(f"unknown framework: {key}")
        if item.forbidden:
            raise DesktopFrameworkError(f"{key} is forbidden in the Mora shell")
        if key in closure:
            return
        closure.add(key)
        for dependency in item.dependencies:
            include(dependency)

    for key in requested:
        include(key)

    primaries = [item.framework_id for item in items
                 if item.framework_id in closure and item.primary]
    if len(primaries) > 1:
        raise DesktopFrameworkError("a desktop session may select only one primary widget toolkit")

    ordered: list[str] = []
    state: dict[str, int] = {}

    def visit(key: str) -> None:
        status = state.get(key, 0)
        if status == 1:
            raise DesktopFrameworkError(f"dependency cycle at {key}")
        if status == 2:
            return
        state[key] = 1
        for dependency in by_id[key].dependencies:
            visit(dependency)
        state[key] = 2
        ordered.append(key)

    for key in items:
        if key.framework_id in closure:
            visit(key.framework_id)

    packages = tuple(by_id[key].package for key in ordered)
    if len(packages) > max_packages:
        raise DesktopFrameworkError("desktop framework selection exceeds package budget")
    isolated = tuple(
        key for key in ordered
        if by_id[key].process in {"separate-process", "adapter-process"}
    )
    return DesktopPlan(tuple(ordered), packages, isolated)
