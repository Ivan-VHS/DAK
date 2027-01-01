from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from dak import illidia_engine as engine


class GameWeaveEngineTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)

    def tearDown(self) -> None:
        self.temporary.cleanup()

    def sample_plan(self, digest: str = "a" * 64) -> dict:
        return {
            "schema": engine.PLAN_SCHEMA,
            "game_id": "sample-game",
            "plan_digest": digest,
            "runtime_fingerprint": "b" * 64,
            "backend": "wine",
            "host": {"os": "linux", "architecture": "x86_64"},
            "graph": [{"id": "runtime", "status": "ready"}],
        }

    def test_host_inventory_reads_bounded_local_facts(self) -> None:
        proc = self.root / "proc"
        drm = self.root / "drm"
        proc.mkdir()
        card = drm / "card0" / "device"
        card.mkdir(parents=True)
        (card / "vendor").write_text("0x10de\n", encoding="ascii")
        (card / "device").write_text("0x2684\n", encoding="ascii")
        (drm / "renderD128").mkdir()
        (proc / "cpuinfo").write_text("processor: 0\nflags: sse sse2 avx\n", encoding="ascii")
        (proc / "meminfo").write_text("MemTotal: 8192 kB\n", encoding="ascii")

        report = engine.host_capabilities(
            platform_name="linux",
            architecture="x86_64",
            proc_root=proc,
            drm_root=drm,
        )

        self.assertEqual(report["host_architecture"], "x86_64")
        self.assertEqual(report["memory_total_bytes"], 8192 * 1024)
        self.assertEqual(report["cpu_features"], ["avx", "sse", "sse2"])
        self.assertEqual(report["gpu_devices"][0]["vendor"], "0x10de")
        self.assertEqual(report["drm_render_nodes"], ["renderD128"])
        self.assertFalse(report["network_access_performed"])
        self.assertFalse(report["processes_started"])

    def test_runtime_fingerprint_tracks_executable_content(self) -> None:
        runtime = self.root / "wine"
        runtime.write_bytes(b"runtime-one")
        inventory = {
            "runtimes": [{
                "id": "wine",
                "available": True,
                "command": [str(runtime)],
                "formats": ["pe"],
            }]
        }
        first = engine.runtime_fingerprint(inventory)
        runtime.write_bytes(b"runtime-two")
        second = engine.runtime_fingerprint(inventory)
        self.assertNotEqual(first, second)

    def test_gameweave_plan_is_deterministic_and_does_not_claim_gameplay(self) -> None:
        binary = {
            "path": "/games/sample.exe",
            "format": "PE32+",
            "architecture": "x86_64",
            "machine": "0x8664",
            "sha256": "a" * 64,
        }
        host = {
            "host_os": "linux",
            "host_architecture": "x86_64",
            "logical_cpu_count": 8,
            "memory_total_bytes": 16 * 1024 * 1024 * 1024,
            "cpu_features": ["sse2"],
            "gpu_devices": [],
            "drm_render_nodes": [],
            "vulkan_loader_found": True,
        }
        runtimes = {
            "runtimes": [{
                "id": "wine",
                "available": True,
                "command": ["/usr/bin/wine"],
                "formats": ["pe"],
            }]
        }
        bridge = {
            "status": "ready",
            "backend": "wine",
            "argv": ["/usr/bin/wine", "/games/sample.exe"],
            "environment": {"WINEPREFIX": "/tmp/illidia/compatdata/sample-game"},
            "required_configuration": [],
            "warnings": [],
        }

        first = engine.build_gameweave_plan("sample-game", binary, runtimes, host, bridge)
        second = engine.build_gameweave_plan("sample-game", binary, runtimes, host, bridge)
        dna = engine.build_compat_dna(binary, runtimes, host, bridge)
        ledger = engine.build_compatibility_ledger("sample-game", dna, first)

        self.assertEqual(first["plan_digest"], second["plan_digest"])
        self.assertEqual(first["status"], "ready-to-review")
        self.assertFalse(first["execution_started"])
        self.assertFalse(first["gameplay_verified"])
        self.assertIsNone(dna["game_compatibility_rating"])
        self.assertEqual(dna["dimensions"]["gameplay"]["status"], "unknown")
        self.assertEqual(ledger["overall"], "NOT_VERIFIED")

    def test_framepulse_computes_frame_time_and_tail_metrics(self) -> None:
        report = engine.framepulse_report([16.0, 16.0, 17.0, 100.0])
        self.assertEqual(report["sample_count"], 4)
        self.assertEqual(report["frame_time_ms"]["p50"], 16.0)
        self.assertEqual(report["frame_time_ms"]["p99"], 100.0)
        self.assertEqual(report["fps"]["one_percent_low"], 10.0)
        self.assertGreater(report["stutter_fingerprint"]["outlier_count"], 0)
        self.assertFalse(report["game_process_started"])
        self.assertFalse(report["stutter_fingerprint"]["cause_inference_performed"])

    def test_framepulse_rejects_non_finite_and_non_positive_samples(self) -> None:
        for values in ([], [0.0], [-1.0], [float("nan")], [float("inf")], [True]):
            with self.subTest(values=values):
                with self.assertRaises(engine.GameWeaveError):
                    engine.framepulse_report(values)

    def test_capsule_snapshot_and_rollback_only_touch_illidia_metadata(self) -> None:
        data_root = self.root / "illidia-data"
        external_prefix = self.root / "external-prefix"
        external_prefix.mkdir()
        sentinel = external_prefix / "user.reg"
        sentinel.write_text("prefix-state", encoding="utf-8")

        first = self.sample_plan("a" * 64)
        second = self.sample_plan("c" * 64)
        engine.write_runtime_lock(data_root, "sample-game", first)
        snapshot = engine.snapshot_capsule(data_root, "sample-game")
        engine.write_runtime_lock(data_root, "sample-game", second)

        rolled_back = engine.rollback_capsule_metadata(
            data_root, "sample-game", snapshot["snapshot_id"]
        )
        inspection = engine.inspect_capsule(data_root, "sample-game")

        self.assertTrue(rolled_back["restored"])
        self.assertEqual(
            inspection["runtime_lock"]["plan_digest"], first["plan_digest"]
        )
        self.assertFalse(rolled_back["external_prefix_modified"])
        self.assertEqual(sentinel.read_text(encoding="utf-8"), "prefix-state")

    def test_capsule_rejects_tampered_snapshot(self) -> None:
        data_root = self.root / "illidia-data"
        engine.write_runtime_lock(data_root, "sample-game", self.sample_plan())
        snapshot = engine.snapshot_capsule(data_root, "sample-game")
        snapshot_path = (
            data_root / "capsules" / "sample-game" / "snapshots"
            / f"{snapshot['snapshot_id']}.json"
        )
        payload = json.loads(snapshot_path.read_text(encoding="utf-8"))
        payload["scope"] = "full-prefix-snapshot"
        snapshot_path.write_text(json.dumps(payload), encoding="utf-8")

        with self.assertRaises(engine.GameWeaveError):
            engine.rollback_capsule_metadata(
                data_root, "sample-game", snapshot["snapshot_id"]
            )

    def test_shader_vault_only_cleans_the_selected_game_cache(self) -> None:
        data_root = self.root / "illidia-data"
        selected = data_root / "shader-cache" / "sample-game"
        other = data_root / "shader-cache" / "other-game"
        selected.mkdir(parents=True)
        other.mkdir(parents=True)
        (selected / "cache.bin").write_bytes(b"selected")
        (other / "cache.bin").write_bytes(b"preserve")

        status = engine.shader_vault_status(data_root, "sample-game")
        cleaned = engine.clean_shader_vault(data_root, "sample-game")

        self.assertEqual(status["files"], 1)
        self.assertTrue(cleaned["cleaned"])
        self.assertFalse(cleaned["driver_cache_modified"])
        self.assertFalse((selected).exists())
        self.assertTrue((other / "cache.bin").is_file())


if __name__ == "__main__":
    unittest.main()
