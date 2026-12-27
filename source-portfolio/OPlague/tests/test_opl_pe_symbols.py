from __future__ import annotations

import struct
import tempfile
import unittest
from pathlib import Path

from tools.pe_symbols import PESymbolError, inspect_pe_symbols


def make_pe_with_symbols() -> bytes:
    data = bytearray(0x800)
    data[:2] = b"MZ"
    struct.pack_into("<I", data, 0x3C, 0x80)
    data[0x80:0x84] = b"PE\0\0"
    struct.pack_into("<HHIIIHH", data, 0x84, 0x8664, 1, 0, 0, 0, 0xF0, 0x2022)
    optional = 0x98
    struct.pack_into("<H", data, optional, 0x20B)
    struct.pack_into("<I", data, optional + 60, 0x200)
    struct.pack_into("<I", data, optional + 108, 16)
    struct.pack_into("<II", data, optional + 112, 0x1100, 40)
    struct.pack_into("<II", data, optional + 120, 0x1000, 40)
    section = optional + 0xF0
    data[section:section + 8] = b".rdata\0\0"
    struct.pack_into("<IIII", data, section + 8, 0x600, 0x1000, 0x600, 0x200)

    def offset(rva: int) -> int:
        return 0x200 + rva - 0x1000

    # One import descriptor followed by the required all-zero terminator.
    struct.pack_into("<IIIII", data, offset(0x1000), 0x1040, 0, 0, 0x1080, 0x1050)
    struct.pack_into("<Q", data, offset(0x1040), 0x1090)
    struct.pack_into("<Q", data, offset(0x1048), 0)
    data[offset(0x1080):offset(0x1080) + 13] = b"kernel32.dll\0"
    struct.pack_into("<H", data, offset(0x1090), 0)
    data[offset(0x1092):offset(0x1092) + 12] = b"CreateFileW\0"

    # One named export with ordinal base 1.
    struct.pack_into(
        "<IIHHIIIIIII",
        data,
        offset(0x1100),
        0, 0, 0, 0, 0x1140, 1, 1, 1, 0x1150, 0x1154, 0x1158,
    )
    data[offset(0x1140):offset(0x1140) + 11] = b"sample.dll\0"
    struct.pack_into("<I", data, offset(0x1150), 0x1200)
    struct.pack_into("<I", data, offset(0x1154), 0x1160)
    struct.pack_into("<H", data, offset(0x1158), 0)
    data[offset(0x1160):offset(0x1160) + 9] = b"OplEntry\0"
    return bytes(data)


class PESymbolInspectionTests(unittest.TestCase):
    def test_reads_import_libraries_imported_symbols_and_exports(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "sample.dll"
            path.write_bytes(make_pe_with_symbols())
            report = inspect_pe_symbols(path)
        self.assertEqual(report["import_libraries"], ["kernel32.dll"])
        self.assertEqual(report["imports"], ["kernel32.dll!CreateFileW"])
        self.assertEqual(report["exports"], ["OplEntry"])
        self.assertFalse(report["binary_loaded"])
        self.assertFalse(report["execution_performed"])

    def test_rejects_out_of_file_import_directory(self) -> None:
        data = bytearray(make_pe_with_symbols())
        struct.pack_into("<I", data, 0x98 + 112 + 8, 0x900000)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "broken.dll"
            path.write_bytes(data)
            with self.assertRaises(PESymbolError):
                inspect_pe_symbols(path)

    def test_rejects_non_pe_input(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "not-a-pe.dll"
            path.write_bytes(b"not a PE image")
            with self.assertRaises(PESymbolError):
                inspect_pe_symbols(path)


if __name__ == "__main__":
    unittest.main()
