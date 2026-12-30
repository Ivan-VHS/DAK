from __future__ import annotations

import math
import time
from dataclasses import dataclass
from typing import Iterable


class ActionDebouncer:
    """Per-action debounce with an explicit monotonic time source."""

    def __init__(self, default_interval: float = 0.05) -> None:
        self.default_interval = max(0.0, float(default_interval))
        self._last: dict[str, float] = {}

    def allow(self, action: str, *, interval: float | None = None, now: float | None = None) -> bool:
        current = time.monotonic() if now is None else float(now)
        threshold = self.default_interval if interval is None else max(0.0, float(interval))
        previous = self._last.get(str(action))
        if previous is not None and current - previous < threshold:
            return False
        self._last[str(action)] = current
        return True


@dataclass
class SpringValue:
    """Damped spring scalar, integrated with bounded 1 ms substeps.

    This is used for decorative Canvas motion only. Input state and playback
    state are committed synchronously and are never delayed by the animation.
    """

    value: float
    target: float
    velocity: float = 0.0

    def step(
        self,
        delta_seconds: float,
        *,
        stiffness: float = 300.0,
        damping: float = 20.0,
        mass: float = 1.0,
    ) -> float:
        dt = max(0.0, min(0.1, float(delta_seconds)))
        mass = max(0.001, float(mass))
        stiffness = max(0.0, float(stiffness))
        damping = max(0.0, float(damping))
        steps = max(1, math.ceil(dt / 0.001))
        substep = dt / steps if dt else 0.0
        for _ in range(steps):
            acceleration = (stiffness * (self.target - self.value) - damping * self.velocity) / mass
            self.velocity += acceleration * substep
            self.value += self.velocity * substep
        if abs(self.target - self.value) < 0.0005 and abs(self.velocity) < 0.001:
            self.value = self.target
            self.velocity = 0.0
        return self.value


@dataclass(frozen=True)
class FuzzyMatch:
    score: int
    label: str


def fuzzy_score(query: str, candidate: str) -> int | None:
    """Return a deterministic subsequence score; None means no fuzzy match."""
    q = " ".join(str(query).casefold().split())
    c = str(candidate).casefold()
    if not q:
        return 0
    if q in c:
        return 1000 - (c.index(q) * 2) - max(0, len(c) - len(q))

    score = 0
    cursor = 0
    previous = -2
    for character in q:
        found = c.find(character, cursor)
        if found < 0:
            return None
        score += 12
        if found == previous + 1:
            score += 9
        if found == 0 or c[found - 1] in " /_-·:([":
            score += 11
        score -= min(8, found - cursor)
        previous = found
        cursor = found + 1
    return score - (len(c) - len(q))


def rank_fuzzy(query: str, labels: Iterable[str]) -> list[FuzzyMatch]:
    matches = []
    for label in labels:
        score = fuzzy_score(query, label)
        if score is not None:
            matches.append(FuzzyMatch(score=score, label=str(label)))
    return sorted(matches, key=lambda match: (-match.score, match.label.casefold()))


def modifier_step(base_step: float, *, shift: bool = False, control: bool = False) -> float:
    """Shift gives fine control; Ctrl gives coarse control. Ctrl wins if both held."""
    step = abs(float(base_step))
    if control:
        return step * 10.0
    if shift:
        return step * 0.1
    return step


def remember_recent(recent: Iterable[str], label: str, *, limit: int = 3) -> list[str]:
    clean = str(label).strip()
    if not clean:
        return list(recent)[: max(0, limit)]
    result = [clean]
    for item in recent:
        value = str(item).strip()
        if value and value.casefold() != clean.casefold() and value.casefold() not in {
            current.casefold() for current in result
        }:
            result.append(value)
        if len(result) >= max(0, limit):
            break
    return result[: max(0, limit)]


def responsive_chrome_mode(width_dp: float, *, pinned: bool = False) -> str:
    """Return a layout hint without changing the video surface's geometry."""
    if pinned:
        return "expanded"
    return "compact" if float(width_dp) < 1180.0 else "expanded"


def format_frame_counter(position: float, duration: float, fps: float | None) -> str:
    """Format a factual frame index/count; unknown source metadata stays unknown."""
    try:
        current = float(position)
        total_seconds = float(duration)
        rate = float(fps) if fps is not None else 0.0
    except (TypeError, ValueError, OverflowError):
        return "FRAME — / —"
    if not all(math.isfinite(value) for value in (current, total_seconds, rate)) or rate <= 0.0 or total_seconds <= 0.0:
        return "FRAME — / —"
    total_frames = max(1, int(math.ceil(total_seconds * rate)))
    current_frame = max(0, int(math.floor(max(0.0, current) * rate + 0.5)))
    current_frame = min(total_frames - 1, current_frame)
    digits = max(6, len(str(total_frames - 1)))
    return f"FRAME {current_frame:0{digits}d} / {total_frames:0{digits}d}"
