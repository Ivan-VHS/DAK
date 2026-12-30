import hashlib
import json
import pathlib
import platform
import sys
import tempfile
import unittest

RCC_TOOLS = pathlib.Path(__file__).resolve().parents[2] / "tools" / "rcc"
sys.path.insert(0, str(RCC_TOOLS))

from rcc_module_supervisor import (
    ModuleSupervisorError,
    RccModuleSupervisor,
    build_worker_command,
)


class FakeWorker:
    next_pid = 100

    def __init__(self, **kwargs):
        self.kwargs = kwargs
        self.pid = FakeWorker.next_pid
        FakeWorker.next_pid += 1
        self.closed = False

    def request(self, payload, timeout=3.0):
        del timeout
        if self.closed:
            raise ModuleSupervisorError("closed")
        return b'{"status":"ok"}'

    def close(self):
        self.closed = True


def receipt(feature_id, module_id, generation, digest):
    return {
        "feature_id": feature_id,
        "module_id": module_id,
        "generation": generation,
        "artifact_sha256": digest,
        "sandbox_profile": "bubblewrap.user-namespace.network-isolated.v1",
        "userland_only": True,
        "contract_verified": True,
        "provenance_verified": True,
        "sandbox_verified": True,
        "network_disabled": True,
        "tests_passed": True,
        "capability_grants_verified": True,
        "user_approved": True,
        "rollback_ready": True,
        "capabilities": ["audio.endpoint.inspect"],
    }


class RccModuleSupervisorTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.root = pathlib.Path(self.temporary.name)
        self.workspace = self.root / "workspace"
        self.workspace.mkdir()
        self.artifact = self.workspace / "module.so"
        self.artifact.write_bytes(b"\x7fELFtest-module")
        self.digest = hashlib.sha256(self.artifact.read_bytes()).hexdigest()
        self.feature = "settings.audio.headphones.advanced"
        self.modules = []

        def factory(**kwargs):
            worker = FakeWorker(**kwargs)
            self.modules.append(worker)
            return worker

        self.supervisor = RccModuleSupervisor(
            str(self.root / "state"),
            receipt_verifier=lambda item: item.get("trusted_signature") is True,
            worker_factory=factory,
        )

    def tearDown(self):
        self.supervisor.shutdown()
        self.temporary.cleanup()

    def _activate(self, generation, module_id):
        proof = receipt(self.feature, module_id, generation, self.digest)
        proof["trusted_signature"] = True
        return self.supervisor.activate(
            feature_id=self.feature,
            module_id=module_id,
            generation=generation,
            workspace=str(self.workspace),
            artifact_relative="module.so",
            expected_sha256=self.digest,
            worker_executable="/usr/bin/duck-rcc-module-worker",
            verification_receipt=proof,
        )

    def test_generation_switch_and_atomic_manifest(self):
        first = self._activate(1, "headphones-v1")
        second = self._activate(2, "headphones-v2")
        self.assertEqual(first["status"], "active")
        self.assertEqual(second["generation"], 2)
        self.assertTrue(second["previous_generation_retained"])
        manifest_files = list((self.root / "state").glob("*.active.json"))
        self.assertEqual(len(manifest_files), 1)
        manifest = json.loads(manifest_files[0].read_text(encoding="utf-8"))
        self.assertEqual(manifest["generation"], 2)
        self.assertFalse(manifest["reload_after_reboot"])

    def test_rollback_restores_previous_generation(self):
        self._activate(1, "headphones-v1")
        self._activate(2, "headphones-v2")
        result = self.supervisor.rollback(self.feature)
        self.assertEqual(result["status"], "rolled-back")
        self.assertEqual(result["active_generation"], 1)
        self.assertEqual(result["failed_generation"], 2)
        manifest_file = next((self.root / "state").glob("*.active.json"))
        manifest = json.loads(manifest_file.read_text(encoding="utf-8"))
        self.assertEqual(manifest["generation"], 1)

    def test_previous_generation_is_not_retired_while_leased(self):
        self._activate(1, "headphones-v1")
        self._activate(2, "headphones-v2")
        previous = self.supervisor._previous[self.feature]
        previous.leases = 1
        with self.assertRaisesRegex(ModuleSupervisorError, "still-in-use"):
            self.supervisor.retire_previous(self.feature)
        previous.leases = 0
        pid = self.supervisor.retire_previous(self.feature)
        self.assertGreater(pid, 0)
        self.assertTrue(previous.worker.closed)

    def test_receipt_is_required_and_bound_to_artifact(self):
        self._activate(1, "headphones-v1")
        bad = receipt(self.feature, "headphones-v2", 2, "0" * 64)
        bad["trusted_signature"] = True
        with self.assertRaisesRegex(ModuleSupervisorError, "receipt-binding-invalid"):
            self.supervisor.activate(
                feature_id=self.feature,
                module_id="headphones-v2",
                generation=2,
                workspace=str(self.workspace),
                artifact_relative="module.so",
                expected_sha256=self.digest,
                worker_executable="/usr/bin/duck-rcc-module-worker",
                verification_receipt=bad,
            )

    def test_missing_privilege_or_test_gate_is_rejected(self):
        proof = receipt(self.feature, "headphones-v1", 1, self.digest)
        proof["trusted_signature"] = True
        proof["userland_only"] = False
        with self.assertRaisesRegex(ModuleSupervisorError, "gate-missing"):
            self.supervisor.activate(
                feature_id=self.feature,
                module_id="headphones-v1",
                generation=1,
                workspace=str(self.workspace),
                artifact_relative="module.so",
                expected_sha256=self.digest,
                worker_executable="/usr/bin/duck-rcc-module-worker",
                verification_receipt=proof,
            )
        self.assertEqual(self.modules, [])

    def test_non_monotonic_generation_is_rejected(self):
        self._activate(3, "headphones-v3")
        with self.assertRaisesRegex(ModuleSupervisorError, "not-monotonic"):
            self._activate(2, "headphones-v2")

    @unittest.skipUnless(platform.system() == "Linux", "bubblewrap worker backend is Linux-only")
    def test_worker_command_hides_host_paths_and_disables_network(self):
        command = build_worker_command(
            bwrap="/usr/bin/bwrap",
            worker_path=pathlib.Path("/usr/bin/duck-rcc-module-worker"),
            module_path=self.artifact,
            feature_id=self.feature,
            generation=4,
        )
        self.assertIn("--unshare-all", command)
        self.assertIn("--clearenv", command)
        self.assertIn("--die-with-parent", command)
        self.assertIn("--ro-bind", command)
        self.assertIn("/module.so", command)
        self.assertIn("/rcc-worker", command)
        self.assertIn("--", command)
        self.assertFalse(any("/home/" in value for value in command))
        self.assertFalse(any("/run/" in value for value in command))


if __name__ == "__main__":
    unittest.main()
