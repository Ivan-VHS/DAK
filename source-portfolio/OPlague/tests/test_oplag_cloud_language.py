from __future__ import annotations

import unittest
from pathlib import Path

from oplag.compiler import OplagError, build_manifest, manifest_json, parse_source


ROOT = Path(__file__).resolve().parents[1]
CLOUD_EXAMPLE = ROOT / "examples" / "cloud-platform.oplag"
FEATURE_IDS = {
    "martial_arts_fantasy",
    "chinese_heroic_fantasy",
    "chinese_martial_arts_fiction",
    "wuxia_fantasy",
    "jianghu_fiction",
    "eastern_martial_arts",
    "oriental_fantasy",
    "swordplay_fantasy",
    "kung_fu_fantasy",
    "chinese_swordplay",
    "ancient_chinese_fantasy",
    "wuxia",
    "xianxia",
    "wuxia_fiction",
    "martial_hero_fiction",
    "chinese_action_fantasy",
    "epic_swordsmanship",
    "eastern_swordplay",
    "historical_martial_arts_fantasy",
    "mythic_martial_arts_fiction",
}


class OplagCloudLanguageTests(unittest.TestCase):
    def setUp(self) -> None:
        self.source = CLOUD_EXAMPLE.read_text(encoding="utf-8")

    def test_cloud_example_compiles_to_v2_static_manifest(self) -> None:
        manifest = build_manifest(self.source)
        self.assertEqual(manifest["schema"], "oplag.manifest.v2")
        self.assertEqual(manifest["language"]["version"], "2.0.0")
        self.assertEqual(manifest["language"]["extensions"], ["oplag.cloud.v2"])
        self.assertEqual(manifest["cloud"]["providers"][0]["provider"], "generic")
        self.assertEqual(len(manifest["cloud"]["resources"]), 11)
        self.assertEqual(len(manifest["cloud"]["language_features"]), 20)
        feature_ids = {item["id"] for item in manifest["cloud"]["language_features"]}
        self.assertEqual(feature_ids, FEATURE_IDS)
        self.assertEqual(manifest["cloud"]["dependency_order"].index("evidence_events") < manifest["cloud"]["dependency_order"].index("evidence_worker"), True)

    def test_cloud_manifest_is_deterministic(self) -> None:
        first = manifest_json(self.source)
        second = manifest_json(self.source)
        self.assertEqual(first.encode("utf-8"), second.encode("utf-8"))

    def test_cloud_execution_and_privilege_escalation_remain_disabled(self) -> None:
        manifest = build_manifest(self.source)
        self.assertFalse(manifest["policy"]["allow_network"])
        self.assertFalse(manifest["policy"]["allow_cloud_provisioning"])
        self.assertFalse(manifest["policy"]["allow_remote_execution"])
        self.assertFalse(manifest["policy"]["allow_public_network"])
        self.assertFalse(manifest["policy"]["allow_secret_export"])
        self.assertEqual(manifest["execution"]["mode"], "static_cloud_plan_only")
        for field in (
            "driver_install_attempted",
            "native_library_loaded",
            "payload_executed",
            "network_accessed",
            "cloud_api_calls",
            "cloud_resources_provisioned",
            "remote_workload_executed",
            "secrets_resolved",
        ):
            self.assertFalse(manifest["execution"][field])

    def test_public_parser_shape_remains_compatible_with_v1(self) -> None:
        source = (
            'oplag 1\n'
            'project legacy.platform version "1.0.0" target "x86_64-test"\n'
            'config device.settings path "config/settings.json" format json\n'
        )
        parsed = parse_source(source)
        self.assertEqual(set(parsed), {"project", "resources", "requirements", "policy"})

    def test_v2_parser_exposes_cloud_model_without_internal_version_field(self) -> None:
        parsed = parse_source(self.source)
        self.assertIn("cloud", parsed)
        self.assertNotIn("language_version", parsed)

    def test_v1_manifest_contract_is_unchanged(self) -> None:
        source = (
            'oplag 1\n'
            'project legacy.platform version "1.0.0" target "x86_64-test"\n'
            'config device.settings path "config/settings.json" format json\n'
            'require device.settings\n'
        )
        manifest = build_manifest(source)
        self.assertEqual(manifest["schema"], "oplag.manifest.v1")
        self.assertEqual(manifest["language"]["version"], "1.0.0")
        self.assertNotIn("cloud", manifest)
        self.assertEqual(
            set(manifest["policy"]),
            {"allow_driver_install", "allow_dll_load", "allow_network", "static_inspection_only", "max_file_bytes"},
        )
        self.assertEqual(
            set(manifest["execution"]),
            {"mode", "driver_install_attempted", "native_library_loaded", "payload_executed", "network_accessed"},
        )

    def test_cloud_declarations_require_v2_header(self) -> None:
        source = 'oplag 1\nproject legacy version "1" target "x64-test"\ncloud primary provider generic region "eu-central-1" topology single_region\n'
        with self.assertRaisesRegex(OplagError, "OPLAG-E0050"):
            parse_source(source)

    def test_v2_requires_at_least_one_cloud_provider(self) -> None:
        source = 'oplag 2\nproject cloudless version "2" target "cloud-neutral"\n'
        with self.assertRaisesRegex(OplagError, "OPLAG-E0050"):
            parse_source(source)

    def test_cloud_policy_escalation_is_rejected(self) -> None:
        for policy in (
            "allow_cloud_provisioning true",
            "allow_remote_execution true",
            "allow_public_network true",
            "allow_secret_export true",
        ):
            with self.subTest(policy=policy):
                source = self.source.replace("policy allow_cloud_provisioning false", f"policy {policy}")
                with self.assertRaisesRegex(OplagError, "OPLAG-E0030"):
                    build_manifest(source)

    def test_public_network_exposure_is_rejected(self) -> None:
        source = self.source.replace("exposure private", "exposure public")
        with self.assertRaisesRegex(OplagError, "OPLAG-E0058"):
            build_manifest(source)

    def test_unknown_provider_scope_is_rejected(self) -> None:
        source = self.source.replace("compute api_pool cloud primary", "compute api_pool cloud missing_scope")
        with self.assertRaisesRegex(OplagError, "OPLAG-E0051"):
            build_manifest(source)

    def test_compute_capacity_limits_are_enforced(self) -> None:
        source = self.source.replace("max 12 cpu_millis", "max 129 cpu_millis")
        with self.assertRaisesRegex(OplagError, "OPLAG-E0058"):
            build_manifest(source)

    def test_invalid_service_references_are_rejected(self) -> None:
        source = self.source.replace("compute api_pool network", "compute missing_pool network")
        with self.assertRaisesRegex(OplagError, "OPLAG-E0056"):
            build_manifest(source)

    def test_cross_scope_service_bindings_are_rejected(self) -> None:
        source = self.source.replace(
            'cloud primary provider generic region "eu-central-1" topology multi_region',
            'cloud primary provider generic region "eu-central-1" topology multi_region\n'
            'cloud secondary provider aws region "eu-west-1" topology single_region',
        ).replace(
            "network private_ingress cloud primary exposure private",
            "network private_ingress cloud secondary exposure private",
        )
        with self.assertRaisesRegex(OplagError, "OPLAG-E0057"):
            build_manifest(source)

    def test_dependency_cycles_are_rejected(self) -> None:
        source = self.source + "depends inspection_api on evidence_worker\ndepends evidence_worker on inspection_api\n"
        with self.assertRaisesRegex(OplagError, "OPLAG-E0060"):
            build_manifest(source)

    def test_dependency_edges_cannot_target_non_resource_records(self) -> None:
        source = self.source + "depends evidence_worker on worker_scaling\n"
        with self.assertRaisesRegex(OplagError, "OPLAG-E0056"):
            build_manifest(source)

    def test_replication_requires_multi_region_topology(self) -> None:
        source = self.source.replace("topology multi_region", "topology single_region")
        with self.assertRaisesRegex(OplagError, "OPLAG-E0061"):
            build_manifest(source)

    def test_single_region_storage_residency_must_match_provider(self) -> None:
        source = self.source.replace("topology multi_region", "topology single_region").replace(
            'residency "eu-central-1"',
            'residency "eu-west-1"',
        ).replace('region "eu-west-1" mode async', 'region "eu-north-1" mode async')
        with self.assertRaisesRegex(OplagError, "OPLAG-E0057"):
            build_manifest(source)

    def test_invalid_storage_encryption_is_rejected(self) -> None:
        source = self.source.replace("encryption required", "encryption optional")
        with self.assertRaisesRegex(OplagError, "OPLAG-E0058"):
            build_manifest(source)


if __name__ == "__main__":
    unittest.main()
