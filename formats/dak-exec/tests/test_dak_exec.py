from __future__ import annotations

import hashlib
import json
import struct
import tempfile
import unittest
from pathlib import Path

import dak_exec

WASM = b"\x00asm\x01\x00\x00\x00\x01\x04\x01\x60\x00\x00\x03\x02\x01\x00\x07\x0a\x01\x06_start\x00\x00\x0a\x04\x01\x02\x00\x0b"
MANIFEST = {
    "schema": "dak.manifest.v1", "name": "hello", "version": "1.0.0",
    "target": "wasm32-wasip1", "abi": "dak-wasi-v1", "entrypoint": "_start",
    "capabilities": [],
}


class DakExecTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.manifest = self.root / "app.json"
        self.module = self.root / "app.wasm"
        self.output = self.root / "app.dak"
        self.manifest.write_text(json.dumps(MANIFEST), encoding="utf-8")
        self.module.write_bytes(WASM)

    def tearDown(self) -> None:
        self.temp.cleanup()

    def test_pack_verify_extract_round_trip(self) -> None:
        info = dak_exec.pack(self.manifest, self.module, self.output)
        self.assertEqual(info["verification"], "passed")
        extracted = self.root / "out.wasm"
        dak_exec.extract(self.output, extracted)
        self.assertEqual(extracted.read_bytes(), WASM)
        self.assertEqual(info["payload_sha256"], hashlib.sha256(WASM).hexdigest())

    def test_payload_tamper_is_detected(self) -> None:
        dak_exec.pack(self.manifest, self.module, self.output)
        data = bytearray(self.output.read_bytes())
        data[-1] ^= 1
        self.output.write_bytes(data)
        with self.assertRaisesRegex(dak_exec.DakError, "SHA-256"):
            dak_exec.verify(self.output)

    def test_bad_magic_and_version_are_rejected(self) -> None:
        dak_exec.pack(self.manifest, self.module, self.output)
        data = bytearray(self.output.read_bytes())
        data[0] ^= 1
        self.output.write_bytes(data)
        with self.assertRaisesRegex(dak_exec.DakError, "signature"):
            dak_exec.verify(self.output)
        dak_exec.pack(self.manifest, self.module, self.output, force=True)
        data = bytearray(self.output.read_bytes())
        struct.pack_into("<H", data, 8, 2)
        self.output.write_bytes(data)
        with self.assertRaisesRegex(dak_exec.DakError, "version"):
            dak_exec.verify(self.output)

    def test_reserved_field_and_alignment_padding_are_rejected(self) -> None:
        dak_exec.pack(self.manifest, self.module, self.output)
        data = bytearray(self.output.read_bytes())
        struct.pack_into("<I", data, 28, 1)
        self.output.write_bytes(data)
        with self.assertRaisesRegex(dak_exec.DakError, "header fields"):
            dak_exec.verify(self.output)
        dak_exec.pack(self.manifest, self.module, self.output, force=True)
        data = bytearray(self.output.read_bytes())
        manifest_end = 96 + struct.unpack_from("<Q", data, 40)[0]
        if data[manifest_end:struct.unpack_from("<Q", data, 48)[0]]:
            data[manifest_end] = 1
            self.output.write_bytes(data)
            with self.assertRaisesRegex(dak_exec.DakError, "padding"):
                dak_exec.verify(self.output)

    def test_invalid_manifest_and_wasm_are_rejected(self) -> None:
        self.manifest.write_text('{"schema":"dak.manifest.v1",', encoding="utf-8")
        with self.assertRaises(dak_exec.DakError):
            dak_exec.pack(self.manifest, self.module, self.output)
        self.manifest.write_text(json.dumps(MANIFEST), encoding="utf-8")
        self.module.write_bytes(b"not wasm payload")
        with self.assertRaisesRegex(dak_exec.DakError, "WebAssembly"):
            dak_exec.pack(self.manifest, self.module, self.output)

    def test_duplicate_json_keys_are_rejected(self) -> None:
        with self.assertRaisesRegex(dak_exec.DakError, "duplicate"):
            dak_exec.parse_manifest(b'{"schema":"dak.manifest.v1","schema":"dak.manifest.v1"}')

    def test_refuses_output_alias_and_overwrite_without_force(self) -> None:
        with self.assertRaisesRegex(dak_exec.DakError, "distinct"):
            dak_exec.pack(self.manifest, self.module, self.module)
        dak_exec.pack(self.manifest, self.module, self.output)
        with self.assertRaises(FileExistsError):
            dak_exec.pack(self.manifest, self.module, self.output)

    def test_truncated_header_is_rejected(self) -> None:
        self.output.write_bytes(b"DAKEXE")
        with self.assertRaisesRegex(dak_exec.DakError, "file size"):
            dak_exec.verify(self.output)


if __name__ == "__main__":
    unittest.main()
