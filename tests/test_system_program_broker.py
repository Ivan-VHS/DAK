from __future__ import annotations

import io
import json
import os
import tempfile
import unittest
from pathlib import Path

from dak.system_programs.broker import SystemProgramBroker, load_catalog


ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / "catalogs" / "system-programs.v1.json"


def policy_file(folder: Path, capabilities: list[str], allow_privileged: bool = False) -> Path:
    path = folder / "policy.json"
    path.write_text(json.dumps({
        "schema": "duck.system-programs-policy/v1",
        "os": "Duck",
        "allow_privileged": allow_privileged,
        "privileged_commands": [],
        "allowed_capabilities": capabilities,
        "max_arguments": 32,
        "max_argument_bytes": 4096,
        "timeout_seconds": 15,
    }), encoding="utf-8")
    return path


class DuckSystemProgramBrokerTests(unittest.TestCase):
    def make_broker(self, folder: Path, capabilities: list[str] | None = None) -> SystemProgramBroker:
        return SystemProgramBroker(
            catalog_path=CATALOG,
            policy_path=policy_file(folder, capabilities if capabilities is not None else [
                "system.execute", "data.read", "fs.read", "fs.write",
                "process.inspect", "process.control", "memory.inspect",
                "device.inspect", "storage.inspect", "network.inspect",
                "diagnostics.read", "packages.inspect", "services.inspect",
                "backup.inspect", "archive.read", "security.audit",
                "session.inspect", "time.read", "locale.read",
                "toolchain.execute", "container.inspect", "vm.inspect",
                "telemetry.read", "power.inspect", "boot.inspect"
            ]),
            system_path="/usr/sbin:/usr/bin:/sbin:/bin",
            stdout=io.StringIO(),
            stderr=io.StringIO(),
        )

    def test_catalogue_has_563_unique_applets(self) -> None:
        entries = load_catalog(CATALOG)
        self.assertEqual(len(entries), 563)
        self.assertEqual(len(set(entries)), 563)

    def test_builtin_status_codes(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            broker = self.make_broker(Path(directory))
            self.assertEqual(broker.execute("true", []), 0)
            self.assertEqual(broker.execute("false", []), 1)

    def test_user_owned_file_can_be_removed_without_root_policy(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            broker = self.make_broker(root)
            target = root / "owned.txt"
            target.write_text("Duck", encoding="utf-8")
            self.assertEqual(broker.execute("rm", [str(target)]), 0)
            self.assertFalse(target.exists())

    def test_privileged_mount_is_denied_by_default(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            broker = self.make_broker(Path(directory))
            result = broker.execute("mount", [])
            self.assertEqual(result, 126)
            self.assertIn("denied", broker.stderr.getvalue())

    def test_missing_capability_is_denied(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            broker = self.make_broker(Path(directory), capabilities=[])
            self.assertEqual(broker.execute("ls", []), 126)

    def test_arguments_are_not_shell_interpolated(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            broker = self.make_broker(root)
            marker = root / "should-not-exist"
            payload = f"$(touch {marker})"
            self.assertEqual(broker.execute("printf", ["%s", payload]), 0)
            self.assertFalse(marker.exists())
            self.assertIn(payload, broker.stdout.getvalue())

    def test_network_neighbour_alias_resolves_to_iproute_service(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            broker = self.make_broker(Path(directory))
            command = broker._resolve("ip-neigh", ["show"])
            self.assertIsNotNone(command)
            self.assertEqual(Path(command[0]).name, "ip")
            self.assertEqual(command[1:3], ["neigh", "show"])

    def test_kernel_health_adapter_produces_structured_report(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            broker = self.make_broker(Path(directory))
            self.assertEqual(broker.execute("healthctl", []), 0)
            report = json.loads(broker.stdout.getvalue())
            self.assertEqual(report["os"], "Duck")
            self.assertIn("cpu_count", report)

    def test_snapshot_is_created_atomically_without_overwrite(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "source"
            source.mkdir()
            (source / "note.txt").write_text("snapshot", encoding="utf-8")
            destination = root / "snapshot.tar.gz"
            broker = self.make_broker(root)
            self.assertEqual(broker.execute("snapshot", [str(source), str(destination)]), 0)
            self.assertTrue(destination.is_file())
            self.assertEqual(broker.execute("snapshot", [str(source), str(destination)]), 1)

    def test_unavailable_provider_fails_explicitly(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            policy_path = policy_file(Path(directory), ["system.execute"])
            broker = SystemProgramBroker(
                catalog_path=CATALOG,
                policy_path=policy_path,
                system_path="/no-such-provider-path",
                stdout=io.StringIO(),
                stderr=io.StringIO(),
            )
            self.assertEqual(broker.execute("zsh", []), 127)
            self.assertIn("provider unavailable", broker.stderr.getvalue())

    def test_argument_count_is_bounded(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            broker = self.make_broker(Path(directory))
            self.assertEqual(broker.execute("ls", [str(index) for index in range(33)]), 2)


if __name__ == "__main__":
    unittest.main()
