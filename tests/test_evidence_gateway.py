from __future__ import annotations
import tempfile
import unittest
from pathlib import Path
from dak.ecosystem.evidence_gateway import EvidenceGateway, EvidenceGatewayError, SCHEMA

class EvidenceGatewayTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory()
        self.gateway=EvidenceGateway(Path(self.temp.name)/"evidence")
        self.envelope={
            "schema":SCHEMA,"event_id":"kaskad-event-001","producer_id":"kaskad",
            "repository":"Ivan-VHS/Kaskad","contract_id":"kaskad.research-ledger.v1",
            "commit_sha":"a"*40,"artifact":{"path":"research/ledger.json","sha256":"b"*64},
            "evidence_kind":"research-evidence","created_at_utc":"2026-12-05T12:00:00Z",
            "payload":{"schema":"kaskad.research-ledger.v1","hypothesis_count":2,"evidence_count":4},
        }
    def tearDown(self): self.temp.cleanup()

    def test_submit_is_idempotent_and_remains_unverified(self):
        first=self.gateway.submit(self.envelope)
        second=self.gateway.submit(self.envelope)
        self.assertEqual(first,second)
        self.assertEqual(first["trust_level"],"producer_asserted_unverified")
        self.assertEqual(first["signature_status"],"not_verified")
        self.assertFalse(first["authorizes_actions"])
        self.assertEqual(first["event_sha256"],self.gateway.get("kaskad-event-001")["event_sha256"])

    def test_event_id_conflict_and_unregistered_producer_are_rejected(self):
        self.gateway.submit(self.envelope)
        conflict=dict(self.envelope)
        conflict["payload"]={"changed":True}
        with self.assertRaisesRegex(EvidenceGatewayError,"different evidence"):
            self.gateway.submit(conflict)
        bad=dict(self.envelope,producer_id="unknown")
        with self.assertRaises(EvidenceGatewayError):
            self.gateway.submit(bad)

    def test_rejects_path_traversal_unknown_contract_and_credential_fields(self):
        bad=dict(self.envelope,artifact={"path":"../escape","sha256":"b"*64})
        with self.assertRaises(EvidenceGatewayError): self.gateway.submit(bad)
        bad=dict(self.envelope,contract_id="unknown.contract")
        with self.assertRaises(EvidenceGatewayError): self.gateway.submit(bad)
        bad=dict(self.envelope,payload={"api_key":"must-not-be-stored"})
        with self.assertRaises(EvidenceGatewayError): self.gateway.submit(bad)

    def test_rejects_personal_identifiers_and_biometric_payloads(self):
        for field,value in (
            ("email","person@example.test"),
            ("phone_number","+1-555-0100"),
            ("patient_id","subject-123"),
            ("genome_sequence","ACGT"),
            ("date_of_birth","1990-01-01"),
        ):
            with self.subTest(field=field):
                bad=dict(self.envelope,payload={field:value})
                with self.assertRaises(EvidenceGatewayError):
                    self.gateway.submit(bad)

    def test_query_and_hash_chain(self):
        self.gateway.submit(self.envelope)
        listed=self.gateway.list(producer_id="kaskad",limit=10)
        self.assertEqual(len(listed),1)
        self.assertTrue(self.gateway.verify_audit_chain()["valid"])
        with self.gateway._connect() as db:
            db.execute("UPDATE evidence_audit SET envelope_sha256=? WHERE sequence=1",("0"*64,))
        self.assertFalse(self.gateway.verify_audit_chain()["valid"])

if __name__=="__main__": unittest.main()
