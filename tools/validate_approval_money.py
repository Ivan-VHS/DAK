#!/usr/bin/env python3
"""Run the shared approval-money-v1 vectors against the native C ABI."""

from __future__ import annotations

import argparse
import ctypes
import json
import sys
from pathlib import Path
from typing import Any

OK = 0
CURRENCY_MISMATCH = 4
OVERFLOW = 5


def load_library(path: Path) -> ctypes.CDLL:
    resolved = path.resolve(strict=True)
    if not resolved.is_file():
        raise ValueError(f"native library is not a file: {resolved}")
    library = ctypes.CDLL(str(resolved))
    library.dak_approval_abi_version.argtypes = []
    library.dak_approval_abi_version.restype = ctypes.c_uint32
    library.dak_approval_money_rescale.argtypes = [
        ctypes.c_int64, ctypes.c_int32, ctypes.c_int32, ctypes.POINTER(ctypes.c_int64)
    ]
    library.dak_approval_money_rescale.restype = ctypes.c_int32
    library.dak_approval_money_add.argtypes = [
        ctypes.c_int64, ctypes.c_int32, ctypes.c_char_p,
        ctypes.c_int64, ctypes.c_int32, ctypes.c_char_p,
        ctypes.POINTER(ctypes.c_int64), ctypes.POINTER(ctypes.c_int32)
    ]
    library.dak_approval_money_add.restype = ctypes.c_int32
    library.dak_approval_money_compare.argtypes = [
        ctypes.c_int64, ctypes.c_int32, ctypes.c_char_p,
        ctypes.c_int64, ctypes.c_int32, ctypes.c_char_p,
        ctypes.POINTER(ctypes.c_int32)
    ]
    library.dak_approval_money_compare.restype = ctypes.c_int32
    library.dak_approval_money_apply_ratio.argtypes = [
        ctypes.c_int64, ctypes.c_int64, ctypes.c_int64, ctypes.POINTER(ctypes.c_int64)
    ]
    library.dak_approval_money_apply_ratio.restype = ctypes.c_int32
    version = int(library.dak_approval_abi_version())
    if version != 1:
        raise RuntimeError(f"unsupported native approval-money ABI {version}; expected 1")
    return library


def execute_vector(library: ctypes.CDLL, vector: dict[str, Any]) -> None:
    operation = vector.get("operation")
    actual_status = OK

    if operation in {"rescale", "rescale-error"}:
        result = ctypes.c_int64()
        actual_status = int(library.dak_approval_money_rescale(
            vector["amount_minor"], vector["from_scale"], vector["to_scale"], ctypes.byref(result)
        ))
        if operation == "rescale":
            assert actual_status == OK, f"native status {actual_status}"
            assert result.value == vector["expected_minor"], f"expected {vector['expected_minor']}, got {result.value}"
        else:
            assert actual_status == vector["expected_status"], (
                f"expected status {vector['expected_status']}, got {actual_status}"
            )

    elif operation in {"add", "add-error"}:
        result_minor = ctypes.c_int64()
        result_scale = ctypes.c_int32()
        actual_status = int(library.dak_approval_money_add(
            vector["left_minor"], vector["left_scale"], vector["left_currency"].encode("ascii"),
            vector["right_minor"], vector["right_scale"], vector["right_currency"].encode("ascii"),
            ctypes.byref(result_minor), ctypes.byref(result_scale)
        ))
        if operation == "add":
            assert actual_status == OK, f"native status {actual_status}"
            assert result_minor.value == vector["expected_minor"], (
                f"expected {vector['expected_minor']}, got {result_minor.value}"
            )
            assert result_scale.value == vector["expected_scale"], (
                f"expected scale {vector['expected_scale']}, got {result_scale.value}"
            )
        else:
            assert actual_status == vector["expected_status"], (
                f"expected status {vector['expected_status']}, got {actual_status}"
            )

    elif operation in {"compare", "compare-error"}:
        ordering = ctypes.c_int32()
        actual_status = int(library.dak_approval_money_compare(
            vector["left_minor"], vector["left_scale"], vector["left_currency"].encode("ascii"),
            vector["right_minor"], vector["right_scale"], vector["right_currency"].encode("ascii"),
            ctypes.byref(ordering)
        ))
        if operation == "compare":
            assert actual_status == OK, f"native status {actual_status}"
            assert ordering.value == vector["expected_ordering"], (
                f"expected ordering {vector['expected_ordering']}, got {ordering.value}"
            )
        else:
            assert actual_status == vector["expected_status"], (
                f"expected status {vector['expected_status']}, got {actual_status}"
            )

    elif operation == "ratio":
        result = ctypes.c_int64()
        actual_status = int(library.dak_approval_money_apply_ratio(
            vector["amount_minor"], vector["numerator"], vector["denominator"], ctypes.byref(result)
        ))
        assert actual_status == OK, f"native status {actual_status}"
        assert result.value == vector["expected_minor"], (
            f"expected {vector['expected_minor']}, got {result.value}"
        )

    else:
        raise ValueError(f"unsupported vector operation: {operation!r}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--library", required=True, type=Path, help="absolute or relative path to dak_approval_money")
    parser.add_argument(
        "--vectors",
        type=Path,
        default=Path("tests/fixtures/approval-money-v1.json"),
        help="shared JSON conformance fixture",
    )
    args = parser.parse_args()

    try:
        fixture = json.loads(args.vectors.read_text(encoding="utf-8"))
        if fixture.get("schema") != "dak.approval-money.v1" or fixture.get("abi_version") != 1:
            raise ValueError("unsupported approval money fixture schema or ABI version")
        if fixture.get("rounding") != "half-to-even":
            raise ValueError("fixture must declare half-to-even rounding")
        library = load_library(args.library)
        vectors = fixture.get("vectors")
        if not isinstance(vectors, list) or not vectors:
            raise ValueError("fixture vector list is empty or invalid")

        for vector in vectors:
            try:
                execute_vector(library, vector)
            except (AssertionError, KeyError, TypeError, ValueError, OverflowError) as error:
                raise RuntimeError(f"{vector.get('id', '<unknown>')}: {error}") from error

        print(f"DAK approval C11 ABI conformance passed: {len(vectors)} vectors")
        return 0
    except (OSError, ValueError, RuntimeError, json.JSONDecodeError) as error:
        print(f"approval-conformance: error: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
