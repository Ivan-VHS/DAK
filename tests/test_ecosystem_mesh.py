from __future__ import annotations

import copy
import json
import unittest
from pathlib import Path

from tools.validate_ecosystem_mesh import MESH_PATH, ROOT, validate_mesh, validate_repository


class EcosystemMeshTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.mesh = json.loads((ROOT / MESH_PATH).read_text(encoding="utf-8"))

    def test_checked_in_mesh_is_valid(self) -> None:
        self.assertEqual(validate_repository(), [])

    def test_all_eight_repositories_are_registered_once(self) -> None:
        ids = [item["id"] for item in self.mesh["repositories"]]
        self.assertEqual(len(ids), 8)
        self.assertEqual(len(set(ids)), 8)
        self.assertEqual(
            set(ids),
            {"dak", "reaper", "pytyliki", "oplague", "ventusample", "kaskad", "ynifed", "memento"},
        )

    def test_external_research_and_context_peers_are_not_vendored(self) -> None:
        peers = {item["id"]: item for item in self.mesh["repositories"]}
        for identifier in ("kaskad", "ynifed", "memento"):
            self.assertEqual(peers[identifier]["source"]["kind"], "external-reference")
            self.assertFalse(peers[identifier]["automatic_peer_build"])
            self.assertFalse(peers[identifier]["automatic_peer_execution"])

    def test_peer_code_cannot_become_a_kernel_runtime_dependency(self) -> None:
        altered = copy.deepcopy(self.mesh)
        altered["policy"]["kernel_loads_peer_code"] = True
        self.assertTrue(any("kernel_loads_peer_code" in error for error in validate_mesh(altered)))

        altered = copy.deepcopy(self.mesh)
        altered["links"][0]["runtime_dependency"] = True
        self.assertTrue(any("runtime dependency is forbidden" in error for error in validate_mesh(altered)))

    def test_ventusample_pack_maturity_cannot_be_overstated(self) -> None:
        altered = copy.deepcopy(self.mesh)
        edge = next(item for item in altered["links"] if item["id"] == "ventusample.reaper.pack.v1")
        edge["status"] = "implemented_interoperability"
        self.assertTrue(any("maturity must remain specified_only" in error for error in validate_mesh(altered)))

    def test_gpu_telemetry_remains_policy_adapter_only(self) -> None:
        altered = copy.deepcopy(self.mesh)
        edge = next(item for item in altered["links"] if item["id"] == "oplague.dak.gpu-telemetry.v1")
        edge["status"] = "implemented_interoperability"
        self.assertTrue(any("maturity must remain policy_adapter_only" in error for error in validate_mesh(altered)))

    def test_unknown_peer_and_unknown_link_are_rejected(self) -> None:
        altered = copy.deepcopy(self.mesh)
        altered["repositories"][0]["id"] = "mystery"
        self.assertTrue(any("unknown repository id" in error for error in validate_mesh(altered)))

        altered = copy.deepcopy(self.mesh)
        altered["links"][0]["id"] = "invented.edge.v1"
        self.assertTrue(any("unknown link id" in error for error in validate_mesh(altered)))

    def test_local_evidence_cannot_escape_the_repository(self) -> None:
        altered = copy.deepcopy(self.mesh)
        altered["links"][0]["evidence"] = [{"kind": "local", "path": "../outside.txt"}]
        errors = validate_mesh(altered)
        self.assertTrue(any("unapproved local evidence path" in error or "unsafe local evidence path" in error for error in errors))

    def test_remote_peer_profiles_must_remain_on_ivan_vhs_github(self) -> None:
        altered = copy.deepcopy(self.mesh)
        repo = next(item for item in altered["repositories"] if item["id"] == "ynifed")
        repo["source"]["profile_url"] = "https://example.invalid/peer.md"
        self.assertTrue(any("external peer profile URL mismatch" in error or "must be an Ivan-VHS GitHub" in error for error in validate_mesh(altered)))

    def test_all_link_endpoints_must_exist_and_be_distinct(self) -> None:
        altered = copy.deepcopy(self.mesh)
        altered["links"][0]["to"] = "missing"
        self.assertTrue(any("link endpoints mismatch" in error or "endpoint is not registered" in error for error in validate_mesh(altered)))


if __name__ == "__main__":
    unittest.main()
