import unittest

from duck_platform import NativePlatform


class DuckPlatformNativeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            cls.native = NativePlatform()
        except RuntimeError as error:
            raise unittest.SkipTest(str(error)) from error

    def test_module_validation(self):
        self.assertEqual(self.native.validate_module("duck.mora.shell", "1.0.0"), 0)
        self.assertEqual(self.native.validate_module("../escape", "1.0.0"), 4)

    def test_capability_attenuation(self):
        status, enabled = self.native.authorize_module(
            "duck.graphics.renderer", "2.1.0", required=0x01,
            optional=0x06, granted=0x03)
        self.assertEqual(status, 0)
        self.assertEqual(enabled, 0x02)

    def test_missing_required_capability_is_denied(self):
        status, enabled = self.native.authorize_module(
            "duck.storage.vfs", "1.0.0", required=0x08,
            optional=0x10, granted=0x01)
        self.assertEqual(status, 7)
        self.assertEqual(enabled, 0)

    def test_capability_masks_must_fit_uint64(self):
        with self.assertRaises(ValueError):
            self.native.validate_module("duck.storage.vfs", "1.0.0", required=-1)
        with self.assertRaises(ValueError):
            self.native.validate_module("duck.storage.vfs", "1.0.0", optional=1 << 64)

    def test_boolean_is_not_a_capability_mask(self):
        with self.assertRaises(TypeError):
            self.native.validate_module("duck.storage.vfs", "1.0.0", required=True)


if __name__ == "__main__":
    unittest.main()
