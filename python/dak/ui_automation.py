"""Bounded, capability-scoped UI automation for Mora test and assistive clients.

This module deliberately exposes semantic node IDs rather than shell commands,
window coordinates, arbitrary keystrokes, or process execution.
"""
from __future__ import annotations

from dataclasses import dataclass
from typing import Protocol, Sequence
import re

_SELECTOR = re.compile(r"^[A-Za-z0-9][A-Za-z0-9_.:-]{0,95}$")
_ACTIONS = frozenset({"click", "focus", "set_value", "toggle", "scroll"})


@dataclass(frozen=True)
class AccessibleNode:
    node_id: str
    generation: int
    role: str
    enabled: bool
    actions: frozenset[str]


@dataclass(frozen=True)
class AutomationStep:
    action: str
    selector: str
    value: str | bool | int | None = None


@dataclass(frozen=True)
class AutomationPolicy:
    granted_capabilities: frozenset[str]
    max_steps: int = 32
    max_text_bytes: int = 2048
    max_scroll_delta: int = 1200

    def validate(self) -> None:
        if not 1 <= self.max_steps <= 128:
            raise ValueError("max_steps must be within 1..128")
        if not 1 <= self.max_text_bytes <= 8192:
            raise ValueError("max_text_bytes must be within 1..8192")
        if not 1 <= self.max_scroll_delta <= 10000:
            raise ValueError("max_scroll_delta must be within 1..10000")


class AutomationPort(Protocol):
    @property
    def generation(self) -> int: ...

    def resolve(self, selector: str) -> AccessibleNode | None: ...

    def perform(
        self, node: AccessibleNode, action: str, value: str | bool | int | None
    ) -> bool: ...


@dataclass(frozen=True)
class AutomationResult:
    completed: int
    failed_index: int | None
    reason: str | None

    @property
    def succeeded(self) -> bool:
        return self.failed_index is None


class AutomationError(ValueError):
    """Raised when a plan is malformed or exceeds its authority."""


class AutomationSession:
    def __init__(self, port: AutomationPort, policy: AutomationPolicy) -> None:
        policy.validate()
        self._port = port
        self._policy = policy

    def _validate_step(self, step: AutomationStep) -> None:
        if step.action not in _ACTIONS:
            raise AutomationError(f"unsupported UI action: {step.action}")
        if not isinstance(step.selector, str) or not _SELECTOR.fullmatch(step.selector):
            raise AutomationError("selector must be a stable semantic node ID")
        capability = f"ui.{step.action}"
        if capability not in self._policy.granted_capabilities:
            raise AutomationError(f"missing capability: {capability}")

        if step.action == "set_value":
            if not isinstance(step.value, str):
                raise AutomationError("set_value requires text")
            try:
                encoded = step.value.encode("utf-8", errors="strict")
            except UnicodeError as error:
                raise AutomationError("set_value contains invalid Unicode") from error
            if len(encoded) > self._policy.max_text_bytes:
                raise AutomationError("text value exceeds policy limit")
        elif step.action == "toggle":
            if not isinstance(step.value, bool):
                raise AutomationError("toggle requires a boolean value")
        elif step.action == "scroll":
            if not isinstance(step.value, int) or isinstance(step.value, bool):
                raise AutomationError("scroll requires an integer delta")
            if abs(step.value) > self._policy.max_scroll_delta:
                raise AutomationError("scroll delta exceeds policy limit")
        elif step.value is not None:
            raise AutomationError(f"{step.action} does not accept a value")

    def run(
        self,
        steps: Sequence[AutomationStep],
        *,
        expected_generation: int,
        dry_run: bool = False,
    ) -> AutomationResult:
        if not isinstance(steps, Sequence) or isinstance(steps, (str, bytes)):
            raise AutomationError("steps must be a sequence of AutomationStep values")
        if len(steps) > self._policy.max_steps:
            raise AutomationError("automation plan exceeds step limit")
        if expected_generation != self._port.generation:
            return AutomationResult(0, 0, "stale UI tree generation")

        resolved: list[tuple[AutomationStep, AccessibleNode]] = []
        for index, step in enumerate(steps):
            if not isinstance(step, AutomationStep):
                raise AutomationError(f"step {index} is not an AutomationStep")
            self._validate_step(step)
            node = self._port.resolve(step.selector)
            if node is None:
                return AutomationResult(0, index, "semantic node was not found")
            if node.generation != expected_generation:
                return AutomationResult(0, index, "semantic node generation is stale")
            if not node.enabled:
                return AutomationResult(0, index, "semantic node is disabled")
            if step.action not in node.actions:
                return AutomationResult(0, index, "action is not exposed by this node")
            resolved.append((step, node))

        if dry_run:
            return AutomationResult(len(resolved), None, None)

        completed = 0
        for index, (step, node) in enumerate(resolved):
            if self._port.generation != expected_generation:
                return AutomationResult(completed, index, "UI tree changed during automation")
            try:
                success = self._port.perform(node, step.action, step.value)
            except Exception as error:  # host adapters are an untrusted boundary
                return AutomationResult(completed, index, f"host adapter failed: {type(error).__name__}")
            if not success:
                return AutomationResult(completed, index, "host rejected the UI action")
            completed += 1

        return AutomationResult(completed, None, None)
