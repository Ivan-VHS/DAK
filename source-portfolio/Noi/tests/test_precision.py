from decimal import Decimal

import pytest

from noi.precision import quantize_dither, rec709_luma, validate_monotonic_lut


def test_rec709_luma_uses_decimal_precision():
    assert rec709_luma((1, 1, 1)) == Decimal("1.0000")
    assert rec709_luma((0, 0, 0)) == Decimal("0.0000")


def test_deterministic_quantization_is_bounded():
    assert quantize_dither(0.5, 8) == 128
    assert quantize_dither(1.2, 10) == 1023
    assert quantize_dither(-0.5, 8) == 0
    with pytest.raises(ValueError):
        quantize_dither(0.5, 24)


def test_monotonic_lut_qc():
    assert validate_monotonic_lut([(0, 0, 0), (0.5, 0.5, 0.5), (1, 1, 1)])[0]
    assert not validate_monotonic_lut([(0, 0, 0), (0.8, 0.8, 0.8), (0.1, 0.1, 0.1)])[0]
