from __future__ import annotations

import hashlib
import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from dak.delivery import (
    DeliveryError,
    ReleaseAsset,
    describe_products,
    download_asset,
    find_release_assets,
    load_catalog,
    validate_download_url,
)


class FakeResponse:
    def __init__(self, body: bytes, url: str = "https://github.com/Ivan-VHS/DAK/releases/download/test/asset.bin"):
        self.body = body
        self.offset = 0
        self.headers = {"Content-Length": str(len(body))}
        self.url = url

    def __enter__(self):
        return self

    def __exit__(self, *_args):
        return None

    def geturl(self):
        return self.url

    def read(self, size=-1):
        if size < 0:
            size = len(self.body) - self.offset
        result = self.body[self.offset:self.offset + size]
        self.offset += len(result)
        return result


class DeliveryTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.catalog = load_catalog()

    def test_packaged_catalog_matches_distribution_source(self):
        source = Path(__file__).parents[1].joinpath("distribution/download-catalog.v1.json").read_bytes()
        packaged = Path(__file__).parents[1].joinpath("dak/download-catalog.v1.json").read_bytes()
        self.assertEqual(packaged, source)

    def test_catalog_contains_separate_desktop_android_pwa_and_rom_surfaces(self):
        ids = {product["id"] for product in self.catalog["products"]}
        self.assertEqual(ids, {"dak-desktop", "dak-anthem-android", "dak-anthem-pwa", "dak-anthem-rom"})

    def test_hostile_catalog_publisher_is_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "catalog.json"
            payload = json.loads(Path(__file__).parents[1].joinpath("distribution/download-catalog.v1.json").read_text())
            payload["publisher"] = "attacker"
            path.write_text(json.dumps(payload), encoding="utf-8")
            with self.assertRaisesRegex(DeliveryError, "publisher or repository"):
                load_catalog(path)

    def test_download_url_requires_https_and_allowlisted_github_host(self):
        with self.assertRaises(DeliveryError):
            validate_download_url("http://github.com/Ivan-VHS/DAK/releases/download/a/b")
        with self.assertRaises(DeliveryError):
            validate_download_url("https://example.invalid/a")
        validate_download_url("https://github.com/Ivan-VHS/DAK/releases/download/a/b", self.catalog)

    def test_latest_matching_desktop_asset_is_selected_and_source_only_release_is_ignored(self):
        releases = [
            {"tag_name": "preview-2026-12-04", "draft": False, "prerelease": True, "published_at": "2026-12-05T00:00:00Z", "assets": []},
            {"tag_name": "duckos-4gib-2026-11-25", "draft": False, "prerelease": False, "published_at": "2026-11-25T00:00:00Z", "assets": [{
                "name": "DuckOS-4GiB-2026-11-25-x86_64.iso.zst",
                "browser_download_url": "https://github.com/Ivan-VHS/DAK/releases/download/duckos-4gib/test.iso.zst",
                "size": 1234,
                "digest": "sha256:" + "a" * 64,
            }]},
        ]
        found = find_release_assets(releases, "dak-desktop", catalog=self.catalog)
        self.assertEqual(len(found), 1)
        self.assertEqual(found[0].release_tag, "duckos-4gib-2026-11-25")
        self.assertTrue(found[0].digest.startswith("sha256:"))

    def test_prerelease_android_asset_requires_explicit_opt_in(self):
        releases = [{
            "tag_name": "dak-anthem-v0.3.0-preview", "draft": False, "prerelease": True,
            "published_at": "2026-12-20T00:00:00Z",
            "assets": [{"name": "app-release.apk", "browser_download_url": "https://github.com/Ivan-VHS/DAK/releases/download/dak-anthem-v0.3.0-preview/app-release.apk", "size": 55, "digest": "sha256:" + "b" * 64}],
        }]
        self.assertEqual(find_release_assets(releases, "dak-anthem-android", catalog=self.catalog), [])
        found = find_release_assets(releases, "dak-anthem-android", include_prereleases=True, catalog=self.catalog)
        self.assertEqual(found[0].name, "app-release.apk")

    def test_pwa_is_visible_as_hosted_not_as_rom_archive(self):
        rows = describe_products([], catalog=self.catalog)
        pwa = next(row for row in rows if row["id"] == "dak-anthem-pwa")
        rom = next(row for row in rows if row["id"] == "dak-anthem-rom")
        self.assertEqual(pwa["availability"], "hosted-pwa")
        self.assertEqual(rom["availability"], "disabled")

    def test_download_verifies_digest_and_publishes_atomically(self):
        body = b"DAK release artifact"
        digest = hashlib.sha256(body).hexdigest()
        asset = ReleaseAsset(
            product_id="dak-desktop", release_tag="test-v1", release_name="test",
            published_at="2026-12-01T00:00:00Z", prerelease=False,
            name="DAK-test-x86_64.iso.zst",
            url="https://github.com/Ivan-VHS/DAK/releases/download/test/asset.bin",
            size=len(body), digest="sha256:" + digest,
        )
        with tempfile.TemporaryDirectory() as directory:
            with patch("dak.delivery.urllib.request.urlopen", return_value=FakeResponse(body)):
                result = download_asset(asset, Path(directory), catalog=self.catalog)
            self.assertEqual(result.read_bytes(), body)
            self.assertFalse((Path(directory) / (asset.name + ".part")).exists())

    def test_bad_digest_deletes_partial_file(self):
        body = b"tampered"
        asset = ReleaseAsset(
            product_id="dak-desktop", release_tag="test-v1", release_name="test",
            published_at="2026-12-01T00:00:00Z", prerelease=False,
            name="DAK-test-x86_64.iso.zst",
            url="https://github.com/Ivan-VHS/DAK/releases/download/test/asset.bin",
            size=len(body), digest="sha256:" + "0" * 64,
        )
        with tempfile.TemporaryDirectory() as directory:
            with patch("dak.delivery.urllib.request.urlopen", return_value=FakeResponse(body)):
                with self.assertRaisesRegex(DeliveryError, "SHA-256 mismatch"):
                    download_asset(asset, Path(directory), catalog=self.catalog)
            self.assertFalse((Path(directory) / (asset.name + ".part")).exists())
            self.assertFalse((Path(directory) / asset.name).exists())

    def test_missing_publisher_digest_is_rejected_by_default(self):
        asset = ReleaseAsset(
            product_id="dak-desktop", release_tag="test-v1", release_name="test",
            published_at="2026-12-01T00:00:00Z", prerelease=False,
            name="DAK-test-x86_64.iso.zst",
            url="https://github.com/Ivan-VHS/DAK/releases/download/test/asset.bin",
            size=1, digest="",
        )
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(DeliveryError, "digest is absent"):
                download_asset(asset, Path(directory), catalog=self.catalog)

    def test_download_refuses_existing_file_without_force(self):
        body = b"valid"
        asset = ReleaseAsset(
            product_id="dak-desktop", release_tag="test-v1", release_name="test",
            published_at="2026-12-01T00:00:00Z", prerelease=False,
            name="DAK-test-x86_64.iso.zst",
            url="https://github.com/Ivan-VHS/DAK/releases/download/test/asset.bin",
            size=len(body), digest="sha256:" + hashlib.sha256(body).hexdigest(),
        )
        with tempfile.TemporaryDirectory() as directory:
            (Path(directory) / asset.name).write_bytes(b"keep me")
            with self.assertRaisesRegex(DeliveryError, "already exists"):
                download_asset(asset, Path(directory), catalog=self.catalog)
            self.assertEqual((Path(directory) / asset.name).read_bytes(), b"keep me")


if __name__ == "__main__":
    unittest.main()
