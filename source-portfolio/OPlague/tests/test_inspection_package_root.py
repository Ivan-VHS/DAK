from __future__ import annotations

import unittest

import oplague
import oplague.inspection as canonical
import oplague.package_inspector as compatibility


class InspectionPackageRootTests(unittest.TestCase):
    def test_package_root_and_compatibility_facade_share_one_implementation(self):
        self.assertIs(oplague.inspect_package, canonical.inspect_package)
        self.assertIs(oplague.parse_inf_text, canonical.parse_inf_text)
        self.assertIs(compatibility.inspect_package, canonical.inspect_package)
        self.assertIs(compatibility.parse_inf_text, canonical.parse_inf_text)

    def test_public_limits_are_the_canonical_limits(self):
        for name in (
            "MAX_PACKAGE_BYTES",
            "MAX_ARCHIVE_ENTRIES",
            "MAX_EXPANDED_BYTES",
            "MAX_INF_BYTES",
            "MAX_COMPRESSION_RATIO",
        ):
            self.assertEqual(getattr(oplague, name), getattr(canonical, name))
            self.assertIn(name, oplague.__all__)

    def test_public_surface_exports_canonical_functions(self):
        self.assertIn("inspect_package", oplague.__all__)
        self.assertIn("parse_inf_text", oplague.__all__)


if __name__ == "__main__":
    unittest.main()
