from __future__ import annotations

import json
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator, ValidationError

ROOT = Path(__file__).resolve().parents[1]
SCHEMA_PATHS = (
    "schemas/lco-observation.v1.schema.json",
    "schemas/crystalline-pact-sasv.v1.schema.json",
    "schemas/digital-necropolis-archive.v1.schema.json",
    "schemas/digital-necropolis-agent.v1.schema.json",
    "schemas/ivhs-evidence-envelope.v1.schema.json",
)


class NewSchemaContractTests(unittest.TestCase):
    def test_all_new_and_updated_contract_schemas_are_valid_2020_12(self):
        for relative in SCHEMA_PATHS:
            with self.subTest(schema=relative):
                schema=json.loads((ROOT/relative).read_text(encoding="utf-8"))
                Draft202012Validator.check_schema(schema)
                self.assertEqual(schema["$schema"],"https://json-schema.org/draft/2020-12/schema")

    def test_evidence_envelope_is_structurally_accepted(self):
        schema=json.loads((ROOT/"schemas/ivhs-evidence-envelope.v1.schema.json").read_text(encoding="utf-8"))
        validator=Draft202012Validator(schema)
        valid={
            "schema":"ivhs.evidence-envelope.v1","event_id":"reaper-ci-event-001",
            "producer_id":"reaper","repository":"Ivan-VHS/Reaper",
            "contract_id":"reaper.digital-estate-policy.v1","commit_sha":"a"*40,
            "artifact":{"path":"backend/digital_estate.v1.rpr","sha256":"b"*64},
            "evidence_kind":"policy-decision","created_at_utc":"2026-12-05T12:00:00Z",
            "payload":{"policy":"fail-closed","decision":"deny"},
        }
        validator.validate(valid)
        for invalid in (
            dict(valid,commit_sha="short"),
            dict(valid,repository="unknown/repository"),
            dict(valid,artifact={"path":"../escape","sha256":"b"*64}),
        ):
            with self.subTest(invalid=invalid):
                with self.assertRaises(ValidationError):
                    validator.validate(invalid)

if __name__=="__main__":
    unittest.main()
