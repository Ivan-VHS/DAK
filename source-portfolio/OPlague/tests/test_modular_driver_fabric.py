import unittest

from tools.modular_driver_fabric import CompositionError, compose_bundle


def component(name, role, *, bus="pci", arch="x86_64", abi="dak-driver-v1",
              provides=(), requires=(), trust="verified"):
    return {
        "component_id": name, "role": role, "abi": abi, "architecture": arch,
        "bus": bus, "digest": (name.encode().hex() * 32)[:64].ljust(64, "0"),
        "trust": trust, "provides": list(provides), "requires": list(requires),
    }


class ModularDriverFabricTests(unittest.TestCase):
    def test_retains_compatible_parts_and_replaces_only_mismatched_bus(self):
        parts = [
            component("core", "core", bus="any", provides=["driver-core"]),
            component("pci-old", "bus", bus="pci"),
            component("usb-new", "bus", bus="usb"),
            component("kbd", "device", bus="usb", requires=["driver-core"]),
        ]
        result = compose_bundle(parts, {"abi": "dak-driver-v1", "architecture": "x86_64", "bus": "usb"},
                                ["core", "bus", "device"], current=["core", "pci-old"])
        self.assertEqual(result["retained"], ["core"])
        self.assertEqual(result["replaced"], ["pci-old"])
        self.assertEqual(result["added"], ["kbd", "usb-new"])
        self.assertEqual(result["status"], "composition-ready")

    def test_unverified_component_is_not_selected(self):
        result = compose_bundle([component("core", "core", trust="unknown")],
                                {"abi": "dak-driver-v1", "architecture": "x86_64", "bus": "pci"},
                                ["core"])
        self.assertEqual(result["status"], "review-required")
        self.assertEqual(result["unresolved"], ["core"])

    def test_abi_mismatch_is_rejected(self):
        result = compose_bundle([component("core", "core", abi="old-abi")],
                                {"abi": "dak-driver-v1", "architecture": "x86_64", "bus": "pci"},
                                ["core"])
        self.assertEqual(result["rejected"][0]["reason"], "abi-mismatch")

    def test_dependency_cycle_blocks_bundle(self):
        parts = [
            component("a", "core", provides=["a"], requires=["b"]),
            component("b", "feature", provides=["b"], requires=["a"]),
        ]
        result = compose_bundle(parts, {"abi": "dak-driver-v1", "architecture": "x86_64", "bus": "pci"},
                                ["core", "feature"])
        self.assertIn("dependency-cycle", result["unresolved"])

    def test_duplicate_ids_and_bad_digest_are_rejected(self):
        target = {"abi": "dak-driver-v1", "architecture": "x86_64", "bus": "pci"}
        with self.assertRaises(CompositionError):
            compose_bundle([component("x", "core"), component("x", "feature")], target, ["core"])
        bad = component("bad", "core")
        bad["digest"] = "not-a-digest"
        with self.assertRaises(CompositionError):
            compose_bundle([bad], target, ["core"])

    def test_composition_has_no_side_effects(self):
        result = compose_bundle([component("core", "core")],
                                {"abi": "dak-driver-v1", "architecture": "x86_64", "bus": "pci"},
                                ["core"])
        self.assertFalse(result["side_effects"]["driver_installed"])
        self.assertFalse(result["side_effects"]["system_modified"])


if __name__ == "__main__":
    unittest.main()
