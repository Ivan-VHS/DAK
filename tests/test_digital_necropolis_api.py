from __future__ import annotations

import base64
import json
import tempfile
import threading
import unittest
from pathlib import Path
from urllib.error import HTTPError
from urllib.request import Request, urlopen

from dak.digital_necropolis.http_api import ApiConfigurationError, create_server
from dak.digital_necropolis.service import DigitalNecropolisService


class DigitalNecropolisApiTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory()
        self.service=DigitalNecropolisService(Path(self.temp.name)/"archive")
        self.token="x"*48
        self.server=create_server(self.service,port=0,token=self.token)
        self.thread=threading.Thread(target=self.server.serve_forever,daemon=True)
        self.thread.start()
        self.base=f"http://127.0.0.1:{self.server.server_address[1]}"

    def tearDown(self):
        self.server.shutdown()
        self.server.server_close()
        self.thread.join(timeout=2)
        self.temp.cleanup()

    def request(self, path, *, method="GET", body=None, token=True):
        headers={}
        data=None
        if token:
            headers["Authorization"]="Bearer "+self.token
        if body is not None:
            data=json.dumps(body).encode()
            headers["Content-Type"]="application/json"
        req=Request(self.base+path,data=data,headers=headers,method=method)
        with urlopen(req,timeout=3) as response:
            return response.status,json.loads(response.read())

    def test_health_is_public_and_other_routes_require_bearer(self):
        status,body=self.request("/health",token=False)
        self.assertEqual(status,200)
        self.assertEqual(body["status"],"ok")
        with self.assertRaises(HTTPError) as caught:
            self.request("/v1/estates/not-yet/assets",token=False)
        self.assertEqual(caught.exception.code,401)

    def test_estate_ingest_list_and_fixity(self):
        directive={"directive_id":"directive-v1","permitted_purposes":["preservation"],
                   "allowed_modalities":["file_archive"]}
        self.assertEqual(self.request("/v1/estates",method="POST",
            body={"estate_id":"estate-api","directive":directive})[0],201)
        record=self.request("/v1/estates/estate-api/assets",method="POST",body={
            "label":"master","media_type":"application/octet-stream",
            "content_base64":base64.b64encode(b"api bytes").decode(),
        })[1]
        asset_id=record["asset_id"]
        status,listing=self.request("/v1/estates/estate-api/assets")
        self.assertEqual(status,200)
        self.assertEqual(listing["assets"][0]["asset_id"],asset_id)
        status,fixity=self.request(f"/v1/assets/{asset_id}/fixity")
        self.assertEqual(status,200)
        self.assertTrue(fixity["matches"])

    def test_only_loopback_and_strong_tokens_are_accepted(self):
        with self.assertRaises(ApiConfigurationError):
            create_server(self.service,host="0.0.0.0",port=0,token=self.token)
        with self.assertRaises(ApiConfigurationError):
            create_server(self.service,host="127.0.0.1",port=0,token="weak")

    def test_upload_rejects_invalid_base64(self):
        directive={"directive_id":"directive-v1","permitted_purposes":["preservation"]}
        self.request("/v1/estates",method="POST",body={"estate_id":"estate-api","directive":directive})
        with self.assertRaises(HTTPError) as caught:
            self.request("/v1/estates/estate-api/assets",method="POST",body={
                "label":"bad","media_type":"application/octet-stream","content_base64":"***"
            })
        self.assertEqual(caught.exception.code,400)


if __name__ == "__main__":
    unittest.main()
