from __future__ import annotations

import json
import os
import struct
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from dak import illidia


class FakeProcess:
    pid = 2468

    def wait(self) -> int:
        return 0


class IllidiaTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        self.library_path = self.root / "data" / "library.v1.json"

    def tearDown(self) -> None:
        self.temporary.cleanup()

    def make_elf(self, path: Path, machine: int = 62) -> Path:
        header = bytearray(64)
        header[:4] = b"\x7fELF"
        header[4] = 2
        header[5] = 1
        header[6] = 1
        struct.pack_into("<H", header, 16, 2)
        struct.pack_into("<H", header, 18, machine)
        path.write_bytes(header)
        if os.name != "nt":
            path.chmod(0o755)
        return path

    def make_pe(self, path: Path, machine: int = 0x8664) -> Path:
        payload = bytearray(0x80 + 26)
        payload[:2] = b"MZ"
        struct.pack_into("<I", payload, 0x3C, 0x80)
        payload[0x80:0x84] = b"PE\x00\x00"
        struct.pack_into("<H", payload, 0x84, machine)
        struct.pack_into("<H", payload, 0x80 + 24, 0x20B if machine == 0x8664 else 0x10B)
        path.write_bytes(payload)
        return path

    def test_inspects_pe32_plus_and_elf64(self) -> None:
        pe = illidia.inspect_executable(self.make_pe(self.root / "fighter.exe"))
        elf = illidia.inspect_executable(self.make_elf(self.root / "fighter"))
        self.assertEqual((pe["format"], pe["architecture"]), ("PE32+", "x86_64"))
        self.assertEqual((elf["format"], elf["architecture"]), ("ELF64", "x86_64"))

    def test_rejects_non_executable_data_and_invalid_pe_headers(self) -> None:
        data = self.root / "notes.txt"
        data.write_text("not an executable", encoding="utf-8")
        with self.assertRaises(illidia.IllidiaError):
            illidia.inspect_executable(data)
        bad_pe = self.root / "bad.exe"
        bad_pe.write_bytes(b"MZ" + bytes(70))
        with self.assertRaises(illidia.IllidiaError):
            illidia.inspect_executable(bad_pe)

    def test_library_add_inspect_remove_preserves_game_file(self) -> None:
        binary = self.make_elf(self.root / "Potreby")
        record = illidia.add_game(
            binary, name="Potreby", arguments=["--fullscreen", "two words"],
            library_path=self.library_path,
        )
        self.assertEqual(record["id"], "potreby")
        self.assertEqual(illidia.list_games(self.library_path)[0]["arguments"], ["--fullscreen", "two words"])
        self.assertEqual(illidia.inspect_game("potreby", self.library_path)["trust"], "approval-required")
        illidia.remove_game("potreby", self.library_path)
        self.assertTrue(binary.is_file())
        self.assertEqual(illidia.list_games(self.library_path), [])

    def test_rejects_nul_arguments(self) -> None:
        binary = self.make_elf(self.root / "game")
        with self.assertRaises(illidia.IllidiaError):
            illidia.add_game(binary, arguments=["bad\x00arg"], library_path=self.library_path)

    def test_first_launch_requires_digest_review_and_uses_shell_free_argv(self) -> None:
        binary = self.make_pe(self.root / "sample.exe")
        illidia.add_game(binary, name="Sample", arguments=["two words"], library_path=self.library_path)
        calls = []

        def fake_popen(argv, **kwargs):
            calls.append((argv, kwargs))
            return FakeProcess()

        def fake_bridge_plan(path, **kwargs):
            selected = "wine" if kwargs.get("backend") == "auto" else kwargs.get("backend")
            environment = {}
            if selected == "wine" and kwargs.get("wine_prefix") is not None:
                environment["WINEPREFIX"] = str(kwargs["wine_prefix"])
            return {
                "status": "ready",
                "backend": selected,
                "argv": ["/usr/bin/wine", str(path), *kwargs.get("arguments", [])],
                "environment": environment,
                "warnings": [],
            }

        with patch("dak.illidia._host_os", return_value="linux"), patch(
            "dak.illidia._host_architecture", return_value="x86_64"
        ), patch("dak.illidia.build_bridge_launch_plan", side_effect=fake_bridge_plan):
            with self.assertRaisesRegex(illidia.IllidiaError, "explicit digest approval"):
                illidia.launch_game("sample", library_path=self.library_path, popen=fake_popen)
            result = illidia.launch_game(
                "sample", confirm_unverified=True, library_path=self.library_path, popen=fake_popen
            )

        self.assertTrue(result["execution_started"])
        self.assertFalse(result["shell_used"])
        self.assertEqual(calls[0][0][-1], "two words")
        self.assertFalse(calls[0][1]["shell"])
        self.assertEqual(calls[0][1]["env"]["WINEPREFIX"], str(self.library_path.parent / "compatdata" / "sample"))
        self.assertEqual(illidia.inspect_game("sample", self.library_path)["trust"], "approved-digest")

    def test_redacted_report_hides_posix_windows_and_runtime_paths(self) -> None:
        payload = {
            "binary": {"path": "/home/alice/Games/Fighter/game.exe"},
            "runtime": {"command": [r"C:\\Users\\alice\\Wine\\bin\\wine64"]},
            "launch": {
                "environment": {
                    "WINEPREFIX": "/home/alice/.local/share/illidia/compatdata/fighter",
                    "MODE": "game",
                }
            },
            "other_path": "/opt/dak/runtime/tool",
        }

        redacted = illidia._redact_report_paths(payload)

        self.assertEqual(redacted["binary"]["path"], "game.exe")
        self.assertEqual(redacted["runtime"]["command"][0], "wine64")
        self.assertEqual(redacted["launch"]["environment"]["WINEPREFIX"], "fighter")
        self.assertEqual(redacted["launch"]["environment"]["MODE"], "game")
        self.assertEqual(redacted["other_path"], "tool")

    def test_native_linux_host_launches_elf_with_literal_argv(self) -> None:
        binary = self.make_elf(self.root / "native-game")
        illidia.add_game(binary, name="Native Game", library_path=self.library_path)
        calls = []

        def fake_popen(argv, **kwargs):
            calls.append((argv, kwargs))
            return FakeProcess()

        with patch("dak.illidia._host_os", return_value="linux"), patch(
            "dak.illidia._host_architecture", return_value="x86_64"
        ):
            result = illidia.launch_game(
                "native-game", confirm_unverified=True, backend="native",
                library_path=self.library_path, popen=fake_popen,
            )

        self.assertEqual(result["backend"], "native")
        self.assertEqual(calls[0][0][0], str(binary.resolve()))
        self.assertFalse(calls[0][1]["shell"])

    def test_windows_host_launches_pe_natively(self) -> None:
        binary = self.make_pe(self.root / "game.exe")
        illidia.add_game(binary, name="Windows Game", library_path=self.library_path)
        calls = []

        def fake_popen(argv, **kwargs):
            calls.append((argv, kwargs))
            return FakeProcess()

        with patch("dak.illidia._host_os", return_value="windows"), patch(
            "dak.illidia._host_architecture", return_value="x86_64"
        ):
            result = illidia.launch_game(
                "windows-game", confirm_unverified=True,
                library_path=self.library_path, popen=fake_popen,
            )

        self.assertEqual(result["backend"], "native")
        self.assertEqual(calls[0][0][0], str(binary.resolve()))
        self.assertFalse(calls[0][1]["shell"])

    def test_native_elf_requires_matching_host_architecture(self) -> None:
        binary = self.make_elf(self.root / "native-game", machine=183)
        illidia.add_game(binary, name="Native Game", library_path=self.library_path)
        with patch("dak.illidia._host_os", return_value="linux"), patch(
            "dak.illidia._host_architecture", return_value="x86_64"
        ):
            with self.assertRaisesRegex(illidia.IllidiaError, "does not match host"):
                illidia.launch_game(
                    "native-game", confirm_unverified=True, backend="native",
                    library_path=self.library_path, popen=lambda *_a, **_kw: FakeProcess(),
                )

    def test_potreby_build_rejects_unreviewed_manifest_commands(self) -> None:
        (self.root / "projects" / "potreby").mkdir(parents=True)
        (self.root / "projects" / "potreby" / "CMakeLists.txt").write_text("", encoding="utf-8")
        manifest_path = self.root / "apps" / "potreby"
        manifest_path.mkdir(parents=True)
        entry = {
            "schema": "dak.illidia-game-entry.v1",
            "id": "potreby",
            "name": "Potreby",
            "source": {
                "repository": "Ivan-VHS/Potreby",
                "object_format": "sha256",
                "commit": "a" * 64,
            },
            "build": {
                "build_directory": "build/potreby",
                "target": "potreby_native",
                "executable_candidates": ["build/potreby/potreby_native"],
                "commands": [["python", "unexpected-script.py"]],
            },
        }
        (manifest_path / "illidia-entry.v1.json").write_text(json.dumps(entry), encoding="utf-8")
        with patch("dak.illidia.subprocess.run") as run:
            with self.assertRaisesRegex(illidia.IllidiaError, "reviewed DAK command allowlist"):
                illidia.build_potreby(self.root)
        run.assert_not_called()

    def test_changed_runtime_plan_requires_fresh_digest_approval(self) -> None:
        binary = self.make_pe(self.root / "approved.exe")
        illidia.add_game(binary, name="Approved", library_path=self.library_path)
        digests = iter(["a" * 64, "b" * 64])
        calls = []

        def fake_popen(argv, **kwargs):
            calls.append((argv, kwargs))
            return FakeProcess()

        def fake_plan(*_args, **_kwargs):
            digest = next(digests)
            return {
                "status": "ready-to-review",
                "plan_digest": digest,
                "backend": "wine",
                "binary": {"sha256": illidia.sha256_file(binary)},
                "launch": {
                    "argv": ["/usr/bin/wine", str(binary.resolve())],
                    "environment": {"WINEPREFIX": str(self.library_path.parent / "compatdata" / "approved")},
                    "warnings": [],
                    "required_configuration": [],
                },
            }

        with patch("dak.illidia.plan_game", side_effect=fake_plan):
            first = illidia.launch_game(
                "approved", confirm_unverified=True,
                library_path=self.library_path, popen=fake_popen,
            )
            self.assertEqual(first["approval_scope"], "executable-and-runtime-plan")
            with self.assertRaisesRegex(illidia.IllidiaError, "runtime plan"):
                illidia.launch_game(
                    "approved", confirm_unverified=False,
                    library_path=self.library_path, popen=fake_popen,
                )

        self.assertEqual(len(calls), 1)
        self.assertFalse(calls[0][1]["shell"])

    def test_gameweave_plan_is_dry_run_and_does_not_create_compatdata(self) -> None:
        binary = self.make_elf(self.root / "planned-game")
        illidia.add_game(binary, name="Planned Game", library_path=self.library_path)
        runtime_inventory = {
            "schema": "dak.illidia-runtime-inventory.v1",
            "host_os": "linux",
            "host_architecture": "x86_64",
            "runtimes": [],
            "runtime_installation_performed": False,
            "runtime_processes_started": False,
            "discovery_performed_network_access": False,
        }
        host = {
            "schema": "dak.illidia-host-capabilities.v1",
            "host_os": "linux",
            "host_architecture": "x86_64",
            "logical_cpu_count": 8,
            "cpu_features": [],
            "memory_total_bytes": 1024,
            "gpu_devices": [],
            "drm_render_nodes": [],
            "vulkan_loader_found": False,
        }
        bridge = {
            "status": "ready",
            "backend": "native",
            "argv": [str(binary.resolve())],
            "environment": {},
            "required_configuration": [],
            "warnings": [],
        }
        with patch("dak.illidia._host_os", return_value="linux"), patch(
            "dak.illidia._host_architecture", return_value="x86_64"
        ), patch("dak.illidia.host_capabilities", return_value=host), patch(
            "dak.illidia.detect_runtimes", return_value=runtime_inventory
        ), patch("dak.illidia.build_bridge_launch_plan", return_value=bridge):
            result = illidia.plan_game("planned-game", library_path=self.library_path)

        self.assertEqual(result["status"], "ready-to-review")
        self.assertFalse(result["execution_started"])
        self.assertFalse(result["gameplay_verified"])
        self.assertEqual(result["compatibility_ledger"]["overall"], "NOT_VERIFIED")
        self.assertFalse((self.root / "data" / "compatdata").exists())

    def test_runtime_inventory_uses_duckbridge_without_starting_or_installing(self) -> None:
        bridge_inventory = {
            "runtimes": [{
                "id": "wine", "label": "Wine", "available": True,
                "command": ["/usr/bin/wine"], "formats": ["pe"], "note": "test runtime",
            }],
            "discovery_performed_network_access": False,
            "runtime_processes_started": False,
        }
        with patch("dak.illidia.detect_bridge_runtimes", return_value=bridge_inventory):
            inventory = illidia.detect_runtimes()
        self.assertFalse(inventory["runtime_installation_performed"])
        self.assertFalse(inventory["runtime_processes_started"])
        self.assertFalse(inventory["discovery_performed_network_access"])
        self.assertEqual(inventory["runtimes"][0]["command"], ["/usr/bin/wine"])

    def test_potreby_catalog_reports_needs_build_without_executing_source(self) -> None:
        (self.root / "projects" / "potreby").mkdir(parents=True)
        (self.root / "projects" / "potreby" / "CMakeLists.txt").write_text("", encoding="utf-8")
        manifest_path = self.root / "apps" / "potreby"
        manifest_path.mkdir(parents=True)
        entry = {
            "schema": "dak.illidia-game-entry.v1",
            "id": "potreby",
            "name": "Potreby",
            "source": {
                "repository": "Ivan-VHS/Potreby",
                "object_format": "sha256",
                "commit": "b" * 64,
            },
            "build": {
                "build_directory": "build/potreby",
                "executable_candidates": ["build/potreby/potreby_native"],
                "target": "potreby_native",
                "commands": [["cmake", "--version"]],
            },
        }
        (manifest_path / "illidia-entry.v1.json").write_text(json.dumps(entry), encoding="utf-8")
        result = illidia.potreby_catalog(self.root)
        self.assertEqual(result["state"], "needs-build")
        self.assertFalse(result["execution_performed"])


if __name__ == "__main__":
    unittest.main()
