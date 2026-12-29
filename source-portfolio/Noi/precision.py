from __future__ import annotations

from decimal import Decimal, getcontext
from typing import Iterable

getcontext().prec = 34

REC709 = (Decimal("0.2126"), Decimal("0.7152"), Decimal("0.0722"))


def rec709_luma(rgb: Iterable[float | str | Decimal]) -> Decimal:
    channels = tuple(Decimal(str(value)) for value in rgb)
    if len(channels) != 3:
        raise ValueError("RGB requires exactly three channels")
    return sum(weight * value for weight, value in zip(REC709, channels, strict=True))


def quantize_dither(value: float, bit_depth: int = 8, noise: float = 0.0) -> int:
    """Deterministic bounded quantization helper; noise must be supplied by the caller."""
    if not 1 <= bit_depth <= 16:
        raise ValueError("Output bit depth must be from 1 to 16")
    maximum = (1 << bit_depth) - 1
    adjusted = max(0.0, min(1.0, float(value) + float(noise)))
    return max(0, min(maximum, round(adjusted * maximum)))


def validate_monotonic_lut(samples: Iterable[tuple[float, float, float]]) -> tuple[bool, str]:
    rows = list(samples)
    if not rows:
        return False, "No LUT samples supplied"
    previous = None
    for index, row in enumerate(rows):
        if len(row) != 3 or any(not 0.0 <= float(channel) <= 1.0 for channel in row):
            return False, f"Invalid RGB sample at index {index}"
        current = rec709_luma(row)
        if previous is not None and current + Decimal("0.000001") < previous:
            return False, f"Luma reversal near sample {index}"
        previous = current
    return True, f"Validated {len(rows)} monotonic samples"
