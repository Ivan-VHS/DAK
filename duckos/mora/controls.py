"""Reusable accessible controls for the Mora PySide6 desktop."""
from __future__ import annotations

from PySide6.QtCore import Qt, Signal
from PySide6.QtWidgets import QSlider


class MoraSlider(QSlider):
    """A named, keyboard-accessible slider with stable range clamping."""

    value_committed = Signal(int)

    def __init__(
        self,
        orientation: Qt.Orientation = Qt.Orientation.Horizontal,
        minimum: int = 0,
        maximum: int = 100,
        value: int = 0,
        parent=None,
    ) -> None:
        super().__init__(orientation, parent)
        if minimum > maximum:
            raise ValueError("slider minimum cannot exceed its maximum")
        self.setRange(minimum, maximum)
        self.setValue(max(minimum, min(maximum, int(value))))
        self.setFocusPolicy(Qt.FocusPolicy.StrongFocus)
        self.setAccessibleName("Mora slider")
        self.setAccessibleDescription("Use arrow keys, Home and End to adjust the value.")
        self.sliderReleased.connect(lambda: self.value_committed.emit(self.value()))
