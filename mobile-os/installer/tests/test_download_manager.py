from __future__ import annotations

import hashlib
import io
import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import download_manager as manager


PAYLOAD = b"test DAK image bytes"


class FakeResponse:
    def __init__(self, body: bytes, final_url: str) -> None:
        self._stream = io.BytesIO(body)
        self._final_url = final_url

    def __enter__(self):
        return self

    def __exit__(self, *_args):
        self._stream.close()

    def read(self, size: int = -1) -> bytes:
        return self._stream.read(size)

    def geturl(self) -> str:
        return self._final_url


def api_release(tag: str, published: str, assets: list[dict]) -> dict:
    return {
        "tag_name": tag,
        "name": tag,
        "published_at": published,
        "created_at": published,
        "draft": False,
        "assets": assets,
    }


def api_asset(name: str, body: bytes = PAYLOAD, url: str | None = None) -> dict:
    return {
        "name": name,
        "size": len(body),
        "digest": "sha256:" + hashlib.sha256(body).hexdigest(),
        "browser_download_url": url or
            f"https://github.com/Ivan-VHS/DAK/releases/download/old/{name}",
    }


class DownloadManagerTests(unittest.TestCase):
    def test_archival_assets_are_visible_but_never_silently_selected(self) -> None:
        payload = [
            api_release("newest", "2026-12-23T10:00:00Z", []),
            api_release("old", "2026-11-25T10:00:00Z", [
                api_asset("DAK-preview.iso.zst")
            ]),
        ]
        response = FakeResponse(json.dumps(payload).encode(), manager.API_URL)
        with patch.object(manager, "_open_request", return_value=response):
            catalog = manager.load_release_catalog()

        self.assertEqual(len(catalog), 1)
        self.assertTrue(catalog[0].archival)
        self.assertEqual(catalog[0].kind, "dak-desktop-image")

        with tempfile.TemporaryDirectory() as directory:
            with patch.object(manager, "_open_request") as opener:
                with self.assertRaises(manager.DownloadError):
                    manager.download_asset(catalog[0], directory)
                opener.assert_not_called()

    def test_download_checks_digest_and_writes_atomically(self) -> None:
        asset = manager.ReleaseAsset(
            name="anthem-test.dakbundle",
            kind="anthem-android-bundle",
            tag_name="v-test",
            release_name="Test",
            published_at="2026-12-23T10:00:00Z",
            archival=False,
            size=len(PAYLOAD),
            sha256=hashlib.sha256(PAYLOAD).hexdigest(),
            download_url="https://github.com/Ivan-VHS/DAK/releases/download/v-test/anthem-test.dakbundle",
        )
        response = FakeResponse(
            PAYLOAD,
            "https://release-assets.githubusercontent.com/asset.bin",
        )
        with tempfile.TemporaryDirectory() as directory:
            with patch.object(manager, "_open_request", return_value=response):
                saved = manager.download_asset(asset, directory)
            self.assertEqual(saved.read_bytes(), PAYLOAD)
            self.assertEqual(list(Path(directory).glob("*.part")), [])

    def test_digest_mismatch_does_not_leave_a_partial_file(self) -> None:
        asset = manager.ReleaseAsset(
            name="broken.iso",
            kind="dak-desktop-image",
            tag_name="v-test",
            release_name="Test",
            published_at="2026-12-23T10:00:00Z",
            archival=False,
            size=len(PAYLOAD),
            sha256="0" * 64,
            download_url="https://github.com/Ivan-VHS/DAK/releases/download/v-test/broken.iso",
        )
        response = FakeResponse(
            PAYLOAD,
            "https://release-assets.githubusercontent.com/asset.bin",
        )
        with tempfile.TemporaryDirectory() as directory:
            with patch.object(manager, "_open_request", return_value=response):
                with self.assertRaisesRegex(manager.DownloadError, "SHA-256"):
                    manager.download_asset(asset, directory)
            self.assertEqual(list(Path(directory).iterdir()), [])

    def test_rejects_untrusted_redirect_and_existing_file(self) -> None:
        asset = manager.ReleaseAsset(
            name="DAK.iso",
            kind="dak-desktop-image",
            tag_name="v-test",
            release_name="Test",
            published_at="2026-12-23T10:00:00Z",
            archival=False,
            size=len(PAYLOAD),
            sha256=hashlib.sha256(PAYLOAD).hexdigest(),
            download_url="https://github.com/Ivan-VHS/DAK/releases/download/v-test/DAK.iso",
        )
        with tempfile.TemporaryDirectory() as directory:
            target = Path(directory) / asset.name
            target.write_bytes(b"keep")
            with self.assertRaisesRegex(manager.DownloadError, "overwrite"):
                manager.download_asset(asset, directory)

            response = FakeResponse(PAYLOAD, "https://example.com/redirect")
            with patch.object(manager, "_open_request", return_value=response):
                with self.assertRaisesRegex(manager.DownloadError, "redirected"):
                    manager.download_asset(asset, directory, overwrite=True)
            self.assertEqual(target.read_bytes(), b"keep")

    def test_release_parser_ignores_missing_digest_and_untrusted_urls(self) -> None:
        missing_digest = api_asset("unsigned.iso")
        missing_digest.pop("digest")
        wrong_host = api_asset(
            "elsewhere.iso",
            url="https://example.com/Ivan-VHS/DAK/releases/download/v/elsewhere.iso",
        )
        valid = api_asset("signed-by-metadata.iso")
        payload = [
            api_release("v2", "2026-12-23T10:00:00Z", [
                missing_digest, wrong_host, valid, api_asset("notes.txt")
            ])
        ]
        response = FakeResponse(json.dumps(payload).encode(), manager.API_URL)
        with patch.object(manager, "_open_request", return_value=response):
            catalog = manager.load_release_catalog()
        self.assertEqual([item.name for item in catalog], ["signed-by-metadata.iso"])


if __name__ == "__main__":
    unittest.main()
