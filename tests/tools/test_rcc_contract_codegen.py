import importlib.util
import json
import pathlib
import tempfile
import unittest

SCRIPT = pathlib.Path(__file__).resolve().parents[2] / "tools" / "rcc" / "rcc_contract_codegen.py"
SPEC = importlib.util.spec_from_file_location("rcc_contract_codegen", SCRIPT)
assert SPEC is not None and SPEC.loader is not None
codegen = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(codegen)


def manifest():
    return {
        "schema": "duck.rcc.capability-module.v1",
        "module_id": "headphone-descriptor-v1",
        "feature_id": "settings.audio.headphones.advanced",
        "device_id": "audio-headphone-endpoint",
        "device_generation": 3,
        "abi_version": "DABI64/v1",
        "target_layer": "userland",
        "operations": ["audio.endpoint.inspect", "audio.endpoint.pcm_output"],
    }


class RccContractCodegenTests(unittest.TestCase):
    def test_generates_deterministic_descriptor_module(self):
        data = manifest()
        first = codegen.generate_source(data)
        second = codegen.generate_source(data)
        self.assertEqual(first, second)
        self.assertIn("duck_rcc_module_v1_entry", first)
        self.assertIn("audio.endpoint.pcm_output", first)
        self.assertIn("descriptor-only-module-has-no-device-side-effects", first)
        self.assertIn('health_request[] = "{\\"type\\":\\"health\\"}"', first)

    def test_rejects_kernel_target_and_privileged_operations(self):
        data = manifest()
        data["target_layer"] = "kernel"
        with self.assertRaisesRegex(codegen.CodegenError, "privileged-target-layer"):
            codegen.validate_manifest(data)

        data = manifest()
        data["operations"].append("driver.load")
        with self.assertRaisesRegex(codegen.CodegenError, "privileged-operation"):
            codegen.validate_manifest(data)

    def test_rejects_missing_hardware_evidence_for_audio_settings(self):
        data = manifest()
        data["operations"] = ["audio.endpoint.pcm_output"]
        with self.assertRaisesRegex(codegen.CodegenError, "audio-inventory-evidence"):
            codegen.validate_manifest(data)

    def test_rejects_duplicate_wildcard_and_unknown_fields(self):
        data = manifest()
        data["operations"].append("audio.endpoint.inspect")
        with self.assertRaisesRegex(codegen.CodegenError, "duplicate-or-wildcard"):
            codegen.validate_manifest(data)
        data = manifest()
        data["unexpected"] = "ignored?"
        with self.assertRaisesRegex(codegen.CodegenError, "manifest-fields"):
            codegen.validate_manifest(data)

    def test_writes_atomically_inside_workspace(self):
        with tempfile.TemporaryDirectory() as temporary:
            workspace = pathlib.Path(temporary)
            (workspace / "manifest.json").write_text(
                json.dumps(manifest()), encoding="utf-8"
            )
            receipt = codegen.generate_to_workspace(
                str(workspace), "manifest.json", "generated/module.c"
            )
            generated = workspace / "generated" / "module.c"
            self.assertTrue(generated.is_file())
            self.assertEqual(receipt["status"], "generated")
            self.assertIn("device_generation", generated.read_text(encoding="utf-8"))

    def test_rejects_output_path_traversal(self):
        with tempfile.TemporaryDirectory() as temporary:
            workspace = pathlib.Path(temporary)
            (workspace / "manifest.json").write_text(
                json.dumps(manifest()), encoding="utf-8"
            )
            with self.assertRaisesRegex(codegen.CodegenError, "path-traversal"):
                codegen.generate_to_workspace(
                    str(workspace), "manifest.json", "../module.c"
                )


if __name__ == "__main__":
    unittest.main()
