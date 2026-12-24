from __future__ import annotations

import hashlib
import tempfile
import unittest
from pathlib import Path

from tools.dak_setup import (
    DownloadError,
    find_artifact,
    host_profile,
    parse_checksum,
    sha256_file,
)


class DownloadCenterTests(unittest.TestCase):
    def test_checksum_sidecar_formats(self) -> None:
        digest = "a" * 64
        self.assertEqual(parse_checksum(f"{digest}  file.iso.zst\n", "file.iso.zst"), digest)
        self.assertEqual(parse_checksum(f"{digest}\n", "file.iso.zst"), digest)
        self.assertIsNone(parse_checksum(f"{digest}  other.iso\n", "file.iso.zst"))

    def test_release_selects_only_anthem_release_apk(self) -> None:
        apk = {
            "name": "dak-anthem-arm64.apk",
            "browser_download_url": "https://github.com/asset.apk",
            "digest": "sha256:" + "b" * 64,
        }
        releases = [
            {"tag_name": "dak-anthem-v1", "published_at": "2026-12-21T00:00:00Z",
             "assets": [apk]},
            {"tag_name": "preview-2026-12-22", "published_at": "2026-12-22T00:00:00Z",
             "assets": [{"name": "app.apk", "digest": "sha256:" + "c" * 64}]},
        ]
        release, found, checksum = find_artifact(releases, "anthem-apk")
        self.assertEqual(release["tag_name"], "dak-anthem-v1")
        self.assertEqual(found["name"], "dak-anthem-arm64.apk")
        self.assertEqual(checksum, "b" * 64)

    def test_iso_requires_checksum(self) -> None:
        releases = [{
            "tag_name": "preview-1",
            "published_at": "2026-12-01T00:00:00Z",
            "assets": [{"name": "DAK.iso", "browser_download_url": "https://github.com/DAK.iso"}],
        }]
        with self.assertRaises(DownloadError):
            find_artifact(releases, "dak-iso")

    def test_no_unpublished_android_apk_is_invented(self) -> None:
        with self.assertRaisesRegex(DownloadError, "No signed DAK ANTHEM APK"):
            find_artifact([], "anthem-apk")

    def test_sha256_file(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "sample.bin"
            path.write_bytes(b"DAK")
            self.assertEqual(sha256_file(path), hashlib.sha256(b"DAK").hexdigest())

    def test_host_profile_is_nonempty(self) -> None:
        family, architecture = host_profile()
        self.assertTrue(family)
        self.assertTrue(architecture)


if __name__ == "__main__":
    unittest.main()
