from __future__ import annotations

import hashlib
import os
import struct
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from dak import illidia_fabric as fabric


class IllidiaFabricTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        self.executable = self.root / "sample-game"
        self.executable.write_bytes(b"ELF-placeholder-for-header-stub")
        self.pact = self.root / "game.rpr"
        self.pact.write_text(
            'export make GAME_PACT_SCHEMA := "dak.illidia-behavioral-pact.v1"\n',
            encoding="utf-8",
        )
        self.graph = self.root / "sample-game.igg"

    def tearDown(self) -> None:
        self.temporary.cleanup()

    @staticmethod
    def fake_inspector(path: str | Path) -> dict[str, object]:
        candidate = Path(path)
        return {
            "format": "ELF64",
            "architecture": "x86_64",
            "machine": "62",
            "path": str(candidate.resolve()),
            "file_size_bytes": candidate.stat().st_size,
            "executable_bit": False,
        }

    @staticmethod
    def deterministic_digest(data: bytes) -> bytes:
        # Tests replace the optional BLAKE3 module at one seam only. Production
        # code never falls back to SHA-256 when BLAKE3 is unavailable.
        return hashlib.sha256(data).digest()

    def compile_graph(self) -> dict[str, object]:
        with patch.object(fabric, "_digest", side_effect=self.deterministic_digest):
            return fabric.compile_graph(
                self.executable,
                self.graph,
                pact_path=self.pact,
                inspector=self.fake_inspector,
            )

    def test_compiles_and_verifies_igg1_without_execution(self) -> None:
        result = self.compile_graph()
        self.assertEqual(result["status"], "compiled-and-structurally-verified")
        self.assertEqual(result["hash_algorithm"], "BLAKE3-256")
        self.assertFalse(result["execution_performed"])
        self.assertFalse(result["launch_eligible"])

        with patch.object(fabric, "_digest", side_effect=self.deterministic_digest):
            report = fabric.inspect_graph(self.graph)
        self.assertEqual(report["status"], "verified")
        self.assertTrue(report["dag_acyclic"])
        self.assertEqual(report["embedded_pact_bytes"], self.pact.stat().st_size)
        self.assertFalse(report["signature_verified"])
        self.assertFalse(report["reaper_pact_evaluated"])
        self.assertFalse(report["sandbox_enforced"])
        self.assertFalse(report["execution_performed"])
        self.assertFalse(report["launch_eligible"])
        self.assertEqual(
            {node["kind"] for node in report["nodes"]},
            {"binary", "sysroot", "sandbox", "pact-gate"},
        )

    def test_rejects_modified_body_when_digest_does_not_match(self) -> None:
        self.compile_graph()
        payload = bytearray(self.graph.read_bytes())
        payload[-1] ^= 0x01
        self.graph.write_bytes(payload)
        with patch.object(fabric, "_digest", side_effect=self.deterministic_digest):
            with self.assertRaisesRegex(fabric.IllidiaFabricError, "hash mismatch"):
                fabric.inspect_graph(self.graph)

    def test_rejects_cycle_even_when_graph_hash_is_valid(self) -> None:
        self.compile_graph()
        payload = bytearray(self.graph.read_bytes())
        fields = fabric._HEADER.unpack(payload[:fabric._HEADER.size])
        edge_offset = fields[5]
        edge_count = fields[3]
        self.assertGreaterEqual(edge_count, 3)

        # Native ELF graph has 1->2, 1->3 and 1->4. Rewrite 1->3
        # as 2->1, preserving 1->2 and creating a two-node cycle.
        cycle_edge_offset = edge_offset + fabric._EDGE.size
        struct.pack_into("<II", payload, cycle_edge_offset, 2, 1)
        valid_body = bytes(payload[fabric._HEADER.size:])
        digest = self.deterministic_digest(valid_body)
        struct.pack_into("32s", payload, 32, digest)
        self.graph.write_bytes(payload)

        with patch.object(fabric, "_digest", side_effect=self.deterministic_digest):
            with self.assertRaisesRegex(fabric.IllidiaFabricError, "contains a cycle"):
                fabric.inspect_graph(self.graph)

    def test_rejects_truncated_header(self) -> None:
        self.graph.write_bytes(b"IGG1")
        with self.assertRaisesRegex(fabric.IllidiaFabricError, "shorter than its fixed header"):
            fabric.inspect_graph(self.graph)

    def test_rejects_duplicate_or_unknown_dependency_edges(self) -> None:
        self.compile_graph()
        payload = bytearray(self.graph.read_bytes())
        fields = fabric._HEADER.unpack(payload[:fabric._HEADER.size])
        edge_offset = fields[5]
        # Rewrite the final dependency to a node ID that does not exist.
        last_edge_offset = edge_offset + (fields[3] - 1) * fabric._EDGE.size
        struct.pack_into("<II", payload, last_edge_offset, 1, 999)
        digest = self.deterministic_digest(bytes(payload[fabric._HEADER.size:]))
        struct.pack_into("32s", payload, 32, digest)
        self.graph.write_bytes(payload)

        with patch.object(fabric, "_digest", side_effect=self.deterministic_digest):
            with self.assertRaisesRegex(fabric.IllidiaFabricError, "unknown node"):
                fabric.inspect_graph(self.graph)

    def test_requires_regular_non_symlink_inputs(self) -> None:
        link = self.root / "game-link"
        try:
            link.symlink_to(self.executable)
        except (OSError, NotImplementedError):
            self.skipTest("symbolic links are unavailable in this environment")

        with self.assertRaisesRegex(fabric.IllidiaFabricError, "symbolic link"):
            fabric.compile_graph(
                link,
                self.graph,
                pact_path=self.pact,
                inspector=self.fake_inspector,
            )

    def test_refuses_to_overwrite_the_source_executable(self) -> None:
        with patch.object(fabric, "_digest", side_effect=self.deterministic_digest):
            with self.assertRaisesRegex(fabric.IllidiaFabricError, "must not overwrite"):
                fabric.compile_graph(
                    self.executable,
                    self.executable,
                    pact_path=self.pact,
                    inspector=self.fake_inspector,
                )
        self.assertEqual(self.executable.read_bytes(), b"ELF-placeholder-for-header-stub")

    def test_rejects_empty_or_non_utf8_pact(self) -> None:
        self.pact.write_bytes(b"\xff\xfe")
        with self.assertRaisesRegex(fabric.IllidiaFabricError, "UTF-8"):
            fabric.compile_graph(
                self.executable,
                self.graph,
                pact_path=self.pact,
                inspector=self.fake_inspector,
            )

        self.pact.write_text("  \n", encoding="utf-8")
        with self.assertRaisesRegex(fabric.IllidiaFabricError, "must not be empty"):
            fabric.compile_graph(
                self.executable,
                self.graph,
                pact_path=self.pact,
                inspector=self.fake_inspector,
            )

    def test_pe_graph_declares_provider_and_sysroot_as_unresolved(self) -> None:
        def inspect_pe(path: str | Path) -> dict[str, object]:
            candidate = Path(path)
            return {
                "format": "PE32+",
                "architecture": "x86_64",
                "machine": "0x8664",
                "path": str(candidate.resolve()),
                "file_size_bytes": candidate.stat().st_size,
            }

        with patch.object(fabric, "_digest", side_effect=self.deterministic_digest):
            fabric.compile_graph(
                self.executable,
                self.graph,
                pact_path=self.pact,
                inspector=inspect_pe,
            )
            report = fabric.inspect_graph(self.graph)

        by_kind = {node["kind"]: node for node in report["nodes"]}
        self.assertEqual(by_kind["shim"]["metadata"]["state"], "plan-only")
        self.assertEqual(by_kind["sysroot"]["metadata"]["state"], "external-runtime-required")
        self.assertFalse(by_kind["shim"]["metadata"]["thunk_resolution_performed"])
        self.assertFalse(by_kind["sysroot"]["metadata"]["libraries_verified"])


if __name__ == "__main__":
    unittest.main()
