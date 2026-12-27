import unittest
from kaskad_k3.research_ledger import ResearchLedger, ResearchLedgerError, SCHEMA

class ResearchLedgerTests(unittest.TestCase):
    def setUp(self):
        self.ledger = ResearchLedger()
        self.ledger.add_hypothesis("ice-phase-a", "Proposed phase marker correlates with a measured series.",
            "protocol:sample-screen", created_at_utc="2026-12-01T10:00:00Z")

    def test_evidence_does_not_auto_promote(self):
        self.ledger.add_evidence("evidence-a","ice-phase-a",relation="supports",source_ref="source-a",
            source_sha256="a"*64,method_ref="method-a",observed_at_utc="2026-12-01T11:00:00Z")
        self.ledger.add_evidence("evidence-b","ice-phase-a",relation="contradicts",source_ref="source-b",
            source_sha256="b"*64,method_ref="method-a",observed_at_utc="2026-12-01T12:00:00Z",
            measurement_state="estimated",uncertainty=0.03)
        self.assertEqual(self.ledger.snapshot()["hypotheses"][0]["status"],"proposed")
        self.assertEqual(len(self.ledger.evidence_for("ice-phase-a")),2)

    def test_pass_is_only_sample_quality(self):
        row=self.ledger.add_sample_assessment("sample-1","sasv-v1","PASS",
            measured_at_utc="2026-12-01T12:00:00Z",metric_values={"ph":7.1,"conductivity":210},
            source_sha256="c"*64)
        self.assertEqual(row.scope,"research_sample_quality_only")
        self.assertTrue(self.ledger.snapshot()["semantics"]["sample_pass_is_not_clinical_authorization"])

    def test_manual_review_is_revisioned(self):
        row=self.ledger.review_hypothesis("ice-phase-a","contested",reason="counter-evidence",
            reviewed_at_utc="2026-12-02T10:00:00Z")
        self.assertEqual((row.status,row.revision),("contested",2))

    def test_rejects_bad_digest_naive_time_and_nonfinite_values(self):
        with self.assertRaises(ResearchLedgerError):
            self.ledger.add_evidence("bad-evidence","ice-phase-a",relation="supports",source_ref="src-a",
                source_sha256="bad",method_ref="m-a",observed_at_utc="2026-12-01T11:00:00")
        with self.assertRaises(ResearchLedgerError):
            self.ledger.add_sample_assessment("sample-a","sasv-v1","PASS",
                measured_at_utc="2026-12-01T11:00:00Z",metric_values={"temp":float("nan")},
                source_sha256="d"*64)

    def test_event_chain_detects_tampering(self):
        self.assertTrue(self.ledger.verify_chain())
        self.ledger.events[0]["payload"]["status"]="reviewed"
        self.assertFalse(self.ledger.verify_chain())

    def test_snapshot_is_repeatable(self):
        self.assertEqual(self.ledger.snapshot(),self.ledger.snapshot())
        self.assertEqual(self.ledger.snapshot()["schema"],SCHEMA)
        self.assertEqual(len(self.ledger.snapshot()["snapshot_sha256"]),64)

if __name__ == "__main__": unittest.main()
