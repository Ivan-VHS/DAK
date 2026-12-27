from __future__ import annotations

from types import SimpleNamespace

import pytest

from desktop.pytyliki_desktop import (
    PytylikiWorkbench,
    _fallback_workspace_layout,
    validate_workspace_layout,
)


def test_wide_workspace_keeps_all_three_zones():
    layout = _fallback_workspace_layout(1280)
    assert layout["navigation"] == {"visible": True, "width": 224}
    assert layout["inspector"] == {"visible": True, "width": 256}
    assert layout["workspace"]["width"] == 800


def test_compact_workspace_hides_inspector_before_navigation():
    layout = _fallback_workspace_layout(900)
    assert layout["navigation"]["visible"] is True
    assert layout["inspector"] == {"visible": False, "width": 0}
    assert layout["workspace"]["width"] == 712


def test_narrow_workspace_uses_full_width_for_work_area():
    layout = _fallback_workspace_layout(640)
    assert layout["navigation"]["visible"] is False
    assert layout["inspector"]["visible"] is False
    assert layout["workspace"]["width"] == 640


def test_native_layout_response_is_checked_before_use():
    payload = _fallback_workspace_layout(1280)
    assert validate_workspace_layout(payload, 1280) is payload
    payload["inspector"]["width"] = 800
    with pytest.raises(ValueError, match="exceeds the viewport"):
        validate_workspace_layout(payload, 1280)


def test_workspace_rejects_too_small_viewport():
    with pytest.raises(ValueError, match="at least 520"):
        _fallback_workspace_layout(519)


def test_resize_collapses_inspector_then_navigation_and_restores_both():
    class FakePanedWindow:
        def __init__(self, children):
            self.children = list(children)

        def forget(self, child):
            self.children.remove(child)

        def insert(self, index, child, **_options):
            self.children.insert(index, child)

        def add(self, child, **_options):
            self.children.append(child)

    navigation, workspace, inspector = object(), object(), object()
    shell = FakePanedWindow([navigation, workspace, inspector])
    window = PytylikiWorkbench.__new__(PytylikiWorkbench)
    window._shell_panes = shell
    window._shell_navigation = navigation
    window._shell_inspector = inspector
    window._shell_navigation_visible = True
    window._shell_inspector_visible = True

    window._on_shell_resize(SimpleNamespace(widget=shell, width=900))
    assert shell.children == [navigation, workspace]
    assert window._shell_navigation_visible is True
    assert window._shell_inspector_visible is False

    window._on_shell_resize(SimpleNamespace(widget=shell, width=700))
    assert shell.children == [workspace]
    assert window._shell_navigation_visible is False
    assert window._shell_inspector_visible is False

    window._on_shell_resize(SimpleNamespace(widget=shell, width=1280))
    assert shell.children == [navigation, workspace, inspector]
    assert window._shell_navigation_visible is True
    assert window._shell_inspector_visible is True

