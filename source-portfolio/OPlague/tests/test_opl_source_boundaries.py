from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from oplague.lang.diagnostics import OplDiagnostic
from oplague.lang.lexer import MAX_SOURCE_CHARS
from oplague.lang.runtime import read_source_file


class OplSourceBoundaryTests(unittest.TestCase):
    def test_reads_regular_utf8_source(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "inspection.opl"
            path.write_text('workspace ".";\n', encoding="utf-8")
            resolved, source = read_source_file(path)
            self.assertEqual(resolved, path.resolve())
            self.assertEqual(source, 'workspace ".";\n')

    def test_rejects_source_larger_than_the_lexer_limit(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "oversized.opl"
            path.write_text(" " * (MAX_SOURCE_CHARS + 1), encoding="utf-8")
            with self.assertRaises(OplDiagnostic):
                read_source_file(path)

    def test_rejects_invalid_utf8_source(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "invalid-utf8.opl"
            path.write_bytes(b"not-utf8:\xff")
            with self.assertRaises(OplDiagnostic):
                read_source_file(path)

    def test_rejects_symbolic_link_source(self):
        with tempfile.TemporaryDirectory() as directory:
            target = Path(directory) / "source.opl"
            target.write_text('workspace ".";\n', encoding="utf-8")
            link = Path(directory) / "linked.opl"
            try:
                link.symlink_to(target)
            except (OSError, NotImplementedError):
                self.skipTest("symbolic links are unavailable on this platform")
            with self.assertRaises(OplDiagnostic):
                read_source_file(link)


if __name__ == "__main__":
    unittest.main()
