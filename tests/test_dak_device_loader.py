from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from tools.dak_device_loader import (
    LoaderError,
    _safe_asset_name,
    get_profile,
    list_targets,
    load_catalog,
    parse_checksum,
    select_release_asset,
)


class DakDeviceLoaderTests(unittest.TestCase):
    def setUp(self) -> None:
        self.catalog = load_catalog()

    def test_catalog_declares_only_bounded_delivery_profiles(self) -> None:
        rows = list_targets(self.catalog)
        target_ids = {row["target"] for row in rows}
        self.assertIn("desktop-x86_64", target_ids)
        self.assertIn("browser-pwa", target_ids)
        self.assertIn("android-companion", target_ids)
        self.assertIn("native-phone-os", target_ids)

        phone_os = get_profile(self.catalog, "dak-anthem", "native-phone-os")
        self.assertEqual(phone_os["support"], "unsupported")
        self.assertEqual(phone_os["delivery"], "firmware-image")

    def test_dak_image_is_scoped_to_x86_64_bios_and_uefi(self) -> None:
        profile = get_profile(self.catalog, "dak", "desktop-x86_64")
        self.assertEqual(profile["architectures"], ["x86_64"])
        self.assertEqual(set(profile["firmware"]), {"bios", "uefi"})
        self.assertEqual(profile["support"], "experimental")

    def test_android_profile_is_pending_until_a_signed_release_asset_exists(self) -> None:
        profile = get_profile(self.catalog, "dak-anthem", "android-companion")
        self.assertEqual(profile["support"], "release-pending")
        self.assertEqual(profile["minimum_android_api"], 26)
        self.assertEqual(set(profile["architectures"]), {"arm64-v8a", "x86_64"})

    def test_checksum_sidecar_with_filename(self) -> None:
        digest = "a" * 64
        self.assertEqual(parse_checksum(f"{digest}  bundle.iso.zst\n", "bundle.iso.zst"), digest)

    def test_checksum_sidecar_accepts_digest_only(self) -> None:
        digest = "e" * 64
        self.assertEqual(parse_checksum(digest + "\\n", "bundle.iso.zst", allow_unlabeled=True), digest)

    def test_checksum_manifest_selects_exact_asset(self) -> None:
        first = "b" * 64
        second = "c" * 64
        content = f"{first}  unrelated.zip\n{second} *DAK-ANTHEM-test-android.apk\n"
        self.assertEqual(
            parse_checksum(content, "DAK-ANTHEM-test-android.apk"),
            second,
        )

    def test_checksum_manifest_rejects_unlabeled_digest(self) -> None:
        with self.assertRaises(LoaderError):
            parse_checksum("f" * 64, "wanted.apk")

    def test_checksum_without_matching_filename_is_rejected(self) -> None:
        with self.assertRaises(LoaderError):
            parse_checksum(f"{'d' * 64}  another-file.zip\n", "wanted.zip")

    def test_release_selector_skips_source_only_preview(self) -> None:
        profile = get_profile(self.catalog, "dak", "desktop-x86_64")
        releases = [
            {"tag_name": "preview-current", "draft": False, "prerelease": True, "assets": []},
            {
                "tag_name": "image-preview",
                "draft": False,
                "prerelease": False,
                "assets": [
                    {
                        "name": "DuckOS-4GiB-2026-11-25-x86_64.iso.zst",
                        "browser_download_url": "https://github.com/Ivan-VHS/DAK/releases/download/test/image.zst",
                    }
                ],
            },
        ]
        selected = select_release_asset(releases, profile)
        self.assertIsNotNone(selected)
        assert selected is not None
        self.assertEqual(selected[0]["tag_name"], "image-preview")

    def test_release_selector_skips_prerelease_by_default(self) -> None:
        profile = get_profile(self.catalog, "dak", "desktop-x86_64")
        release = {
            "tag_name": "nightly",
            "draft": False,
            "prerelease": True,
            "assets": [{
                "name": "DuckOS-4GiB-2026-11-25-x86_64.iso.zst",
                "browser_download_url": "https://github.com/Ivan-VHS/DAK/releases/download/test/image.zst",
            }],
        }
        self.assertIsNone(select_release_asset([release], profile))

    def test_asset_name_must_not_contain_paths(self) -> None:
        with self.assertRaises(LoaderError):
            _safe_asset_name("../image.iso")
        with self.assertRaises(LoaderError):
            _safe_asset_name("nested/image.iso")

    def test_download_never_overwrites_an_existing_destination(self) -> None:
        from tools.dak_device_loader import download_verified_asset

        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory)
            existing = output / "image.iso.zst"
            existing.write_bytes(b"keep-me")
            asset = {
                "name": "image.iso.zst",
                "browser_download_url": "https://github.com/Ivan-VHS/DAK/releases/download/test/image.iso.zst",
            }
            with self.assertRaises(LoaderError):
                download_verified_asset(asset, "0" * 64, output, 1024)
            self.assertEqual(existing.read_bytes(), b"keep-me")

    def test_unsupported_and_unknown_profiles_are_not_replaced_by_guesses(self) -> None:
        with self.assertRaises(LoaderError):
            get_profile(self.catalog, "dak-anthem", "arbitrary-phone")
        with self.assertRaises(LoaderError):
            get_profile(self.catalog, "unknown-product", "desktop-x86_64")


if __name__ == "__main__":
    unittest.main()
