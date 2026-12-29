import unittest

from oplague.framework_scale import (
    FrameworkContract,
    FrameworkHealth,
    FrameworkScaleError,
    from_plugin_specs,
    resolve_pipeline,
    validate_catalog,
)
from oplague.plugins import PLUGIN_SPECS


class FrameworkScaleTests(unittest.TestCase):
    def test_existing_plugin_catalog_adapts_without_executing_plugins(self):
        contracts = from_plugin_specs(PLUGIN_SPECS)
        catalog = validate_catalog(contracts)
        self.assertEqual(len(catalog), len(PLUGIN_SPECS))
        self.assertIn("kali", catalog)
        self.assertTrue(catalog["kali"].provides)

    def test_dependency_composition_is_dependency_first(self):
        contracts = (
            FrameworkContract("runtime-core", "1.0.0", "runtime",
                              provides=("runtime.context.v1",)),
            FrameworkContract("device-inspector", "1.2.0", "inspection",
                              provides=("device.snapshot.v1",),
                              requires=("runtime.context.v1",),
                              dependencies=("runtime-core",)),
            FrameworkContract("report-builder", "1.0.0", "reporting",
                              requires=("device.snapshot.v1",),
                              dependencies=("device-inspector",)),
        )
        self.assertEqual(
            resolve_pipeline(contracts, ("report-builder",)),
            ("runtime-core", "device-inspector", "report-builder"),
        )

    def test_missing_dependency_and_cycle_are_rejected(self):
        with self.assertRaises(FrameworkScaleError):
            validate_catalog((FrameworkContract(
                "child", "1.0.0", "test", dependencies=("missing",)
            ),))
        cyclic = (
            FrameworkContract("alpha", "1.0.0", "test", dependencies=("beta",)),
            FrameworkContract("beta", "1.0.0", "test", dependencies=("alpha",)),
        )
        with self.assertRaisesRegex(FrameworkScaleError, "cycle"):
            validate_catalog(cyclic)

    def test_required_capability_is_enforced(self):
        contracts = (
            FrameworkContract("consumer", "1.0.0", "test",
                              requires=("sensor.read.v1",)),
        )
        with self.assertRaisesRegex(FrameworkScaleError, "unavailable"):
            resolve_pipeline(contracts, ("consumer",))

    def test_health_evidence_is_fail_closed(self):
        health = FrameworkHealth()
        self.assertFalse(health.ready)
        health.record(success=True, duration_ms=12.5)
        self.assertTrue(health.ready)
        health.record(success=False, duration_ms=35.0, diagnostic="driver_unavailable")
        self.assertFalse(health.ready)
        self.assertEqual(health.failures, 1)
        self.assertEqual(health.last_diagnostic, "driver_unavailable")


if __name__ == "__main__":
    unittest.main()
