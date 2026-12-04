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
        self.server=create_server(self.service,port=0,token=self.token,
            allowed_origins=("http://127.0.0.1:4173",))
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

    def test_cors_requires_exact_explicit_local_origin(self):
        request=Request(self.base+"/health",headers={"Origin":"http://127.0.0.1:4173"})
        with urlopen(request,timeout=3) as response:
            self.assertEqual(response.headers.get("Access-Control-Allow-Origin"),"http://127.0.0.1:4173")
        options=Request(self.base+"/v1/lco/summary",method="OPTIONS",headers={
            "Origin":"http://127.0.0.1:4173",
            "Access-Control-Request-Method":"GET",
            "Access-Control-Request-Headers":"authorization",
        })
        with urlopen(options,timeout=3) as response:
            self.assertEqual(response.status,204)
            self.assertEqual(response.headers.get("Access-Control-Allow-Headers"),"Authorization, Content-Type")
        blocked=Request(self.base+"/health",headers={"Origin":"http://evil.example"})
        with urlopen(blocked,timeout=3) as response:
            self.assertIsNone(response.headers.get("Access-Control-Allow-Origin"))
        with self.assertRaises(ApiConfigurationError):
            create_server(self.service,port=0,token=self.token,
                allowed_origins=("https://127.0.0.1:4173",))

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

    def test_persona_registration_lookup_and_revocation_are_explicit(self):
        directive={
            "directive_id":"directive-persona",
            "permitted_purposes":["preservation","persona_approximation"],
            "allowed_modalities":["file_archive","derivative_agent"],
            "allow_persona_approximation":True,
        }
        self.request("/v1/estates",method="POST",
            body={"estate_id":"estate-persona","directive":directive})
        status,manifest=self.request("/v1/estates/estate-persona/personas",method="POST",
            body={"persona_id":"persona-api","model_source_ref":"model-opaque-v1",
                  "capabilities":["archive.read_metadata","response.draft"]})
        self.assertEqual(status,201)
        self.assertEqual(manifest["continuity_claim"],"not_claimed")
        self.assertFalse(manifest["runtime_executed"])
        self.assertEqual(manifest["network_egress"],"deny")
        status,registered=self.request("/v1/personas/persona-api")
        self.assertEqual(status,200)
        self.assertEqual(registered["registration_status"],"registered")
        status,revoked=self.request("/v1/personas/persona-api/revoke",method="POST",body={})
        self.assertEqual(status,200)
        self.assertTrue(revoked["revoked"])
        status,manifest=self.request("/v1/personas/persona-api")
        self.assertEqual(manifest["registration_status"],"revoked")

    def test_cross_repository_evidence_is_stored_as_unverified(self):
        envelope={
            "schema":"ivhs.evidence-envelope.v1","event_id":"kaskad-api-event-001",
            "producer_id":"kaskad","repository":"Ivan-VHS/Kaskad",
            "contract_id":"kaskad.research-ledger.v1","commit_sha":"a"*40,
            "artifact":{"path":"research/ledger.json","sha256":"b"*64},
            "evidence_kind":"research-evidence","created_at_utc":"2026-12-05T12:00:00Z",
            "payload":{"schema":"kaskad.research-ledger.v1","hypothesis_count":2},
        }
        status,stored=self.request("/v1/ecosystem/evidence",method="POST",body=envelope)
        self.assertEqual(status,201)
        self.assertEqual(stored["trust_level"],"producer_asserted_unverified")
        self.assertEqual(stored["signature_status"],"not_verified")
        self.assertFalse(stored["authorizes_actions"])
        status,found=self.request("/v1/ecosystem/evidence/kaskad-api-event-001")
        self.assertEqual(status,200)
        self.assertEqual(found["event"]["producer_id"],"kaskad")
        status,listing=self.request("/v1/ecosystem/evidence?producer_id=kaskad&limit=10")
        self.assertEqual(status,200)
        self.assertEqual(len(listing["events"]),1)

    def test_lco_observation_and_summary_are_served_by_same_backend(self):
        observation={
            "schema_version":"lco-observation.v1","observation_id":"api-observation-1",
            "observed_at":"2026-12-05T10:00:00Z","domain":"climate",
            "source":{"source_id":"meteo-1","source_type":"sensor","method":"station observation"},
            "metric":{"name":"temperature","unit":"degC","subject_class":"environment"},
            "measurement":{"value":4.5,"kind":"measured"},
            "quality":{"status":"valid","flags":[]},
            "provenance":{"recorded_by":"operator-1","input_record_ids":[],"model_version":"lco-v1"},
        }
        status,result=self.request("/v1/lco/observations",method="POST",body=observation)
        self.assertEqual(status,201)
        self.assertEqual(result["observation"]["observation_id"],"api-observation-1")
        status,summary=self.request("/v1/lco/summary")
        self.assertEqual(status,200)
        self.assertTrue(summary["unknown_telemetry_is_not_healthy"])
        status,items=self.request("/v1/lco/observations?domain=climate&limit=10")
        self.assertEqual(status,200)
        self.assertEqual(len(items["observations"]),1)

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
