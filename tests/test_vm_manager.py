from __future__ import annotations

import json
import os
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest.mock import Mock, patch

from dak import vm


class VMManagerTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        self.disk_tool = str(self.root / "qemu-img")
        self.qemu = str(self.root / "qemu-system-x86_64")
        Path(self.disk_tool).write_text("", encoding="utf-8")
        Path(self.qemu).write_text("", encoding="utf-8")

    def tearDown(self):
        self.temporary.cleanup()

    def create_profile(self, *, installed=False, guest_os="linux", network_enabled=False):
        directory = self.root / "lab"
        directory.mkdir(exist_ok=True)
        disk = directory / "disk.qcow2"
        disk.write_bytes(b"qcow2-test-image")
        profile = {
            "schema": vm.SCHEMA,
            "name": "lab",
            "guest_os": guest_os,
            "architecture": "x86_64",
            "memory_mb": 4096 if guest_os != "android" else 4096,
            "cpus": 4,
            "disk_path": str(disk.resolve()),
            "disk_format": "qcow2",
            "disk_size_bytes": 64 * 1024**3,
            "network_enabled": network_enabled,
            "installed": installed,
            "created_at": "2026-12-11T00:00:00Z",
        }
        vm._atomic_json(directory / "vm.json", profile)
        return directory, profile

    @patch("dak.vm._find_program")
    @patch("dak.vm.subprocess.run")
    def test_create_vm_uses_qemu_img_and_defaults_to_private_network_off(self, run, find_program):
        find_program.return_value = self.disk_tool

        def create_disk(argv, **kwargs):
            Path(argv[-2]).write_bytes(b"qcow2")
            return subprocess.CompletedProcess(argv, 0, stdout="created", stderr="")

        run.side_effect = create_disk
        result = vm.create_vm("linux-dev", root=self.root)
        profile = result["profile"]
        self.assertTrue(result["created"])
        self.assertEqual(profile["disk_format"], "qcow2")
        self.assertFalse(profile["network_enabled"])
        self.assertFalse(profile["installed"])
        self.assertEqual(profile["disk_size_bytes"], 64 * 1024**3)
        self.assertEqual(run.call_args.args[0][1:4], ["create", "-f", "qcow2"])
        self.assertFalse(run.call_args.kwargs["shell"])

    def test_malformed_profile_fields_return_controlled_validation_errors(self):
        directory, profile = self.create_profile()
        profile["guest_os"] = ["linux"]
        vm._atomic_json(directory / "vm.json", profile)
        with self.assertRaisesRegex(vm.VMManagerError, "Unsupported guest OS"):
            vm.load_profile("lab", root=self.root)

        profile["guest_os"] = "linux"
        profile["disk_path"] = None
        vm._atomic_json(directory / "vm.json", profile)
        with self.assertRaisesRegex(vm.VMManagerError, "disk path"):
            vm.load_profile("lab", root=self.root)

    def test_rejects_unsafe_names_and_resource_overflow(self):
        with self.assertRaises(vm.VMManagerError):
            vm._safe_name("../escape")
        with self.assertRaises(vm.VMManagerError):
            vm._safe_name("Uppercase")
        with self.assertRaises(vm.VMManagerError):
            vm.create_vm("too-much-ram", memory_mb=65537, root=self.root)
        with self.assertRaises(vm.VMManagerError):
            vm.create_vm("too-small-disk", disk_gb=7, root=self.root)
        with self.assertRaises(vm.VMManagerError):
            vm.create_vm("android-too-small", guest_os="android", memory_mb=1024, root=self.root)

    def test_plan_is_full_system_qemu_network_off_and_snapshot_by_default(self):
        self.create_profile()
        iso = self.root / "installer.iso"
        iso.write_bytes(b"iso")
        with patch("dak.vm._qemu_system", return_value=self.qemu), patch(
            "dak.vm._supported_accelerators", return_value={"tcg", "kvm"}
        ):
            plan = vm.build_qemu_plan("lab", iso=iso, acceleration="tcg", root=self.root)
        self.assertEqual(Path(plan["binary"]).name, "qemu-system-x86_64")
        self.assertEqual(plan["machine"], "q35")
        self.assertEqual(plan["acceleration"], "tcg")
        self.assertFalse(plan["network_enabled"])
        self.assertEqual(plan["network_mode"], "disabled")
        self.assertTrue(plan["snapshot_mode"])
        self.assertNotEqual(plan["active_disk_path"], plan["disk_path"])
        self.assertIn("snapshots", plan["snapshot_overlay_path"])
        self.assertFalse(plan["shell"])
        self.assertFalse(plan["execution_started"])
        self.assertNotIn("-snapshot", plan["argv"])
        block_arg = plan["argv"][plan["argv"].index("-blockdev") + 1]
        self.assertEqual(json.loads(block_arg)["file"]["filename"], plan["snapshot_overlay_path"])
        self.assertIn("-nic", plan["argv"])
        self.assertEqual(plan["argv"][plan["argv"].index("-nic") + 1], "none")
        self.assertIn("-blockdev", plan["argv"])

    def test_first_start_requires_iso_until_guest_is_marked_installed(self):
        self.create_profile()
        with patch("dak.vm._qemu_system", return_value=self.qemu):
            with self.assertRaisesRegex(vm.VMManagerError, "no installed guest OS"):
                vm.build_qemu_plan("lab", root=self.root)
        vm.mark_installed("lab", root=self.root)
        with patch("dak.vm._qemu_system", return_value=self.qemu), patch(
            "dak.vm._supported_accelerators", return_value={"tcg"}
        ):
            plan = vm.build_qemu_plan("lab", acceleration="tcg", persistent=True, root=self.root)
        self.assertFalse(plan["snapshot_mode"])
        self.assertNotIn("-snapshot", plan["argv"])

    def test_network_and_persistent_mode_require_explicit_plan_flags(self):
        self.create_profile()
        iso = self.root / "installer.iso"
        iso.write_bytes(b"iso")
        with patch("dak.vm._qemu_system", return_value=self.qemu), patch(
            "dak.vm._supported_accelerators", return_value={"tcg"}
        ):
            plan = vm.build_qemu_plan("lab", iso=iso, network=True, persistent=True, acceleration="tcg", root=self.root)
        self.assertTrue(plan["network_enabled"])
        self.assertEqual(plan["network_mode"], "QEMU user-mode NAT only")
        self.assertFalse(plan["snapshot_mode"])
        self.assertNotIn("-snapshot", plan["argv"])
        self.assertEqual(plan["argv"][plan["argv"].index("-nic") + 1], "user,model=virtio-net-pci")

    def test_uefi_requires_pair_and_copies_variables_only_when_starting(self):
        directory, _ = self.create_profile()
        iso = self.root / "installer.iso"
        iso.write_bytes(b"iso")
        code = self.root / "OVMF_CODE.fd"
        variables = self.root / "OVMF_VARS.fd"
        code.write_bytes(b"firmware-code")
        variables.write_bytes(b"firmware-vars")
        with patch("dak.vm._qemu_system", return_value=self.qemu), patch(
            "dak.vm._supported_accelerators", return_value={"tcg"}
        ):
            with self.assertRaisesRegex(vm.VMManagerError, "requires both"):
                vm.build_qemu_plan("lab", iso=iso, uefi_code=code, acceleration="tcg", root=self.root)
            plan = vm.build_qemu_plan("lab", iso=iso, uefi_code=code, uefi_vars=variables, acceleration="tcg", root=self.root)
        self.assertFalse((directory / "firmware-vars.fd").exists())
        self.assertEqual(plan["uefi_variables_destination"], str(directory / "firmware-vars.fd"))
        vm._prepare_uefi_variables(plan, directory)
        self.assertEqual((directory / "firmware-vars.fd").read_bytes(), b"firmware-vars")

    @patch("dak.vm.time.sleep")
    @patch("dak.vm.subprocess.Popen")
    @patch("dak.vm.subprocess.run")
    @patch("dak.vm._find_program", return_value="/usr/bin/qemu-img")
    def test_start_vm_spawns_qemu_with_shell_disabled_and_records_pid(self, find_program, run, popen, sleep):
        self.create_profile()
        iso = self.root / "installer.iso"
        iso.write_bytes(b"iso")
        process = Mock(pid=424242)
        process.poll.return_value = None
        popen.return_value = process

        def create_overlay(argv, **kwargs):
            Path(argv[-1]).write_bytes(b"overlay")
            return subprocess.CompletedProcess(argv, 0, stdout="overlay created", stderr="")

        run.side_effect = create_overlay
        with patch("dak.vm._qemu_system", return_value=self.qemu), patch(
            "dak.vm._supported_accelerators", return_value={"tcg"}
        ):
            result = vm.start_vm("lab", iso=iso, acceleration="tcg", root=self.root)
        self.assertTrue(result["started"])
        self.assertEqual(result["pid"], 424242)
        self.assertFalse(popen.call_args.kwargs["shell"])
        self.assertNotIn("-snapshot", popen.call_args.args[0])
        self.assertIn("snapshots", result["plan"]["snapshot_overlay_path"])
        state = json.loads((self.root / "lab" / "run.json").read_text(encoding="utf-8"))
        self.assertEqual(state["pid"], 424242)
        self.assertEqual(state["snapshot_overlay_path"], result["plan"]["snapshot_overlay_path"])
        self.assertTrue(Path(state["snapshot_overlay_path"]).is_file())

    def test_stop_removes_only_stale_process_state(self):
        directory, profile = self.create_profile(installed=True)
        run_state = {
            "schema": "dak.vm-run.v1",
            "name": "lab",
            "pid": 987654321,
            "executable": self.qemu,
            "disk_path": profile["disk_path"],
            "started_at": "2026-12-11T00:00:00Z",
            "log_path": str(directory / "qemu.log"),
            "acceleration": "tcg",
        }
        vm._atomic_json(directory / "run.json", run_state)
        with patch("dak.vm._process_info", return_value=None):
            result = vm.stop_vm("lab", root=self.root)
        self.assertEqual(result["state"], "stale-process-record-removed")
        self.assertFalse((directory / "run.json").exists())

    def test_stop_refuses_to_signal_a_pid_owned_by_another_executable(self):
        directory, profile = self.create_profile(installed=True)
        vm._atomic_json(directory / "run.json", {
            "schema": "dak.vm-run.v1",
            "name": "lab",
            "pid": 987654321,
            "executable": self.qemu,
            "disk_path": profile["disk_path"],
            "started_at": "2026-12-11T00:00:00Z",
        })
        other = {"executable": str(self.root / "other-process"), "arguments": ["other"], "command_line": "other"}
        with patch("dak.vm._process_info", return_value=other), patch("dak.vm.os.kill") as kill:
            with self.assertRaisesRegex(vm.VMManagerError, "refusing to terminate"):
                vm.stop_vm("lab", root=self.root)
        kill.assert_not_called()

    @patch("dak.vm._android_cli_path", return_value=None)
    @patch("dak.vm._android_emulator_path", return_value="C:/Android/emulator/emulator.exe")
    @patch("dak.vm.subprocess.run")
    def test_android_avd_listing_uses_emulator_list_avds(self, run, emulator_path, android_cli):
        run.return_value = subprocess.CompletedProcess(
            ["emulator", "-list-avds"], 0, stdout="Pixel_8_API_35\nTablet-API_34\n../escape\n", stderr=""
        )
        result = vm.android_list_avds()
        self.assertEqual(result["avds"], ["Pixel_8_API_35", "Tablet-API_34"])
        self.assertEqual(run.call_args.args[0], [emulator_path.return_value, "-list-avds"])
        self.assertEqual(result["backend"], "sdk-emulator")
        self.assertFalse(run.call_args.kwargs["shell"])

    @patch("dak.vm.subprocess.run")
    @patch("dak.vm._android_cli_path", return_value="/opt/android-cli/android")
    def test_android_cli_lists_avds_from_the_long_device_table(self, android_cli, run):
        run.return_value = subprocess.CompletedProcess(
            ["android", "emulator", "list", "--long"],
            0,
            stdout="AVD ID AVD Name API Level Status Serial\nPixel_8_API_35 Pixel 8 android-37 Offline\n../escape nope android-37 Offline\n",
            stderr="",
        )
        result = vm.android_list_avds()
        self.assertEqual(result["backend"], "android-cli")
        self.assertEqual(result["avds"], ["Pixel_8_API_35"])
        self.assertIn("--no-metrics", run.call_args.args[0])
        self.assertFalse(run.call_args.kwargs["shell"])

    @patch("dak.vm.time.sleep")
    @patch("dak.vm.subprocess.Popen")
    @patch("dak.vm.android_list_avds")
    @patch("dak.vm.vm_store_root")
    @patch("dak.vm._android_cli_path", return_value=None)
    @patch("dak.vm._android_emulator_path", return_value="/opt/android-sdk/emulator/emulator")
    def test_android_start_launches_existing_avd_without_shell(self, emulator_path, android_cli, store, list_avds, popen, sleep):
        store.return_value = self.root
        list_avds.return_value = {"backend": "sdk-emulator", "avds": ["Pixel_API_35"]}
        process = Mock(pid=50505)
        process.poll.return_value = None
        popen.return_value = process
        result = vm.android_start("Pixel_API_35", headless=True, cold=True)
        self.assertTrue(result["started"])
        self.assertEqual(result["backend"], "sdk-emulator")
        self.assertIn("-no-window", result["argv"])
        self.assertIn("-no-snapshot", result["argv"])
        self.assertFalse(popen.call_args.kwargs["shell"])

    @patch("dak.vm.time.sleep")
    @patch("dak.vm.subprocess.Popen")
    @patch("dak.vm.android_list_avds")
    @patch("dak.vm.vm_store_root")
    @patch("dak.vm._android_cli_path", return_value="/opt/android-cli/android")
    def test_android_cli_start_launches_detached_boot_worker(self, android_cli, store, list_avds, popen, sleep):
        store.return_value = self.root
        list_avds.return_value = {"backend": "android-cli", "avds": ["Pixel_8_API_35"]}
        process = Mock(pid=60606)
        process.poll.return_value = None
        popen.return_value = process
        result = vm.android_start("Pixel_8_API_35", headless=True, cold=True)
        self.assertTrue(result["started"])
        self.assertEqual(result["backend"], "android-cli")
        self.assertEqual(result["pid"], 60606)
        self.assertIn("--headless", popen.call_args.args[0])
        self.assertIn("--cold", popen.call_args.args[0])
        self.assertIn("--no-metrics", popen.call_args.args[0])
        self.assertFalse(popen.call_args.kwargs["shell"])
        self.assertTrue(Path(result["log_path"]).is_file())

    @patch("dak.vm.subprocess.run")
    @patch("dak.vm._android_cli_path", return_value="/opt/android-cli/android")
    def test_android_cli_stop_uses_the_serial(self, android_cli, run):
        run.return_value = subprocess.CompletedProcess(["android", "emulator", "stop"], 0, stdout="stopped", stderr="")
        result = vm.android_stop("emulator-5554")
        self.assertTrue(result["stopped"])
        self.assertEqual(result["backend"], "android-cli")
        self.assertIn("emulator-5554", run.call_args.args[0])
        self.assertFalse(run.call_args.kwargs["shell"])

    def test_stop_fails_closed_when_process_identity_is_unavailable(self):
        directory, profile = self.create_profile(installed=True)
        overlay_dir = directory / "snapshots"
        overlay_dir.mkdir()
        overlay = overlay_dir / "live-overlay.qcow2"
        overlay.write_bytes(b"overlay")
        run_state = {
            "schema": "dak.vm-run.v1",
            "name": "lab",
            "pid": 987654321,
            "executable": self.qemu,
            "disk_path": profile["disk_path"],
            "snapshot_overlay_path": str(overlay),
            "started_at": "2026-12-11T00:00:00Z",
        }
        vm._atomic_json(directory / "run.json", run_state)
        with patch("dak.vm._process_info", return_value={"unknown": True}), patch("dak.vm.os.kill") as kill:
            with self.assertRaisesRegex(vm.VMManagerError, "Cannot verify process identity"):
                vm.stop_vm("lab", root=self.root)
        kill.assert_not_called()
        self.assertTrue(overlay.exists())
        self.assertTrue((directory / "run.json").exists())

    def test_android_stop_rejects_non_emulator_serials(self):
        with self.assertRaises(vm.VMManagerError):
            vm.android_stop("../../host")


if __name__ == "__main__":
    unittest.main()
