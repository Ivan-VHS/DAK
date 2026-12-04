from __future__ import annotations
import tempfile
import unittest
from pathlib import Path
from dak.life_continuity import LifeContinuityService, LifeContinuityError

class LifeContinuityServiceTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory()
        self.service=LifeContinuityService(Path(self.temp.name)/"lco")
    def tearDown(self): self.temp.cleanup()

    def observation(self,**changes):
        record={
            "schema_version":"lco-observation.v1","observation_id":"obs-001",
            "observed_at":"2026-12-05T09:00:00Z","domain":"water",
            "source":{"source_id":"sensor-1","source_type":"sensor","method":"calibrated probe"},
            "metric":{"name":"conductivity","unit":"uS/cm","subject_class":"water_sample"},
            "measurement":{"value":210.5,"kind":"measured"},
            "quality":{"status":"valid","flags":[]},
            "provenance":{"recorded_by":"operator-1","input_record_ids":[],"model_version":"lco-v1"},
            "location":{"region":"Dnipropetrovsk region"},
        }
        record.update(changes)
        return record

    def sasv(self,**changes):
        assays=[
            {"assay_id":"ph","analyte":"pH","value":7.0,"unit":"pH","observed_at":"2026-12-05T09:00:00Z",
             "method":"validated electrode method","aliquot_id":"aliquot-1","calibration":{"calibration_id":"cal-1","status":"valid"},"quality":"valid"},
            {"assay_id":"conductivity","analyte":"conductivity","value":210,"unit":"uS/cm","observed_at":"2026-12-05T09:00:00Z",
             "method":"conductivity method","aliquot_id":"aliquot-1","calibration":{"calibration_id":"cal-2","status":"valid"},"quality":"valid"},
        ]
        args={"sample_id":"sample-001","sample_origin":"environmental_water",
            "collected_at":"2026-12-05T08:00:00Z","received_at":"2026-12-05T08:05:00Z",
            "assays":assays,"required_assay_ids":["ph","conductivity"],
            "criteria":{"ph":{"unit":"pH","minimum":6.5,"maximum":8.5},
                        "conductivity":{"unit":"uS/cm","minimum":0,"maximum":500}},
            "recorded_by":"lab-1"}
        args.update(changes)
        return args

    def test_observation_persists_hash_and_dashboard_summary(self):
        saved=self.service.record_observation(self.observation())
        self.assertEqual(len(saved["content_sha256"]),64)
        loaded=self.service.get_observation("obs-001")
        self.assertEqual(loaded["observation"]["measurement"]["value"],210.5)
        self.assertEqual(self.service.dashboard_summary()["observations_by_domain"][0]["domain"],"water")

    def test_observation_rejects_precise_location_and_nonfinite_values(self):
        record=self.observation()
        record["location"]={"latitude":48.4,"longitude":35.0}
        with self.assertRaisesRegex(LifeContinuityError,"coordinates"):
            self.service.record_observation(record)
        record=self.observation(observation_id="obs-002")
        record["measurement"]["value"]=float("nan")
        with self.assertRaises(LifeContinuityError):
            self.service.record_observation(record)

    def test_duplicate_and_unknown_observation_fields_fail_closed(self):
        self.service.record_observation(self.observation())
        with self.assertRaises(LifeContinuityError):
            self.service.record_observation(self.observation())
        record=self.observation(observation_id="obs-002")
        record["patient_id"]="private"
        with self.assertRaises(LifeContinuityError):
            self.service.record_observation(record)

    def test_sasv_pass_is_research_sample_only(self):
        result=self.service.assess_sasv(**self.sasv())
        self.assertEqual(result["verdict"]["status"],"PASS")
        self.assertEqual(result["verdict"]["scope"],"research_sample_qualification_only")
        self.assertFalse(result["non_authorizations"]["clinical_use"])
        self.assertFalse(result["non_authorizations"]["cryogenic_equipment_authorization"])

    def test_sasv_fails_when_value_outside_explicit_protocol_criteria(self):
        args=self.sasv()
        args["assays"][0]["value"]=9.5
        result=self.service.assess_sasv(**args)
        self.assertEqual(result["verdict"]["status"],"FAIL")
        self.assertIn("value_outside_protocol_range:ph",result["verdict"]["reason_codes"])

    def test_sasv_indeterminate_for_missing_calibration_or_skew(self):
        args=self.sasv()
        args["assays"][0]["calibration"]["status"]="unknown"
        args["max_observed_skew_ms"]=100
        result=self.service.assess_sasv(**args,allowed_skew_ms=5)
        self.assertEqual(result["verdict"]["status"],"INDETERMINATE")
        self.assertIn("calibration_unverified:ph",result["verdict"]["reason_codes"])
        self.assertIn("clock_skew_exceeds_tolerance",result["verdict"]["reason_codes"])

    def test_sasv_is_indeterminate_without_shared_aliquot_identity(self):
        args=self.sasv()
        args["assays"][1]["aliquot_id"]="aliquot-2"
        result=self.service.assess_sasv(**args)
        self.assertEqual(result["verdict"]["status"],"INDETERMINATE")
        self.assertIn("assays_not_from_same_aliquot",result["verdict"]["reason_codes"])

    def test_sasv_refuses_human_subject_sample_origin(self):
        with self.assertRaises(LifeContinuityError):
            self.service.assess_sasv(**self.sasv(sample_origin="human_subject"))

    def test_event_chain_detects_tampering(self):
        self.service.record_observation(self.observation())
        self.assertTrue(self.service.verify_audit_chain()["valid"])
        with self.service._connect() as db:
            db.execute("UPDATE audit_events SET payload_json='{}' WHERE sequence=1")
        self.assertFalse(self.service.verify_audit_chain()["valid"])

if __name__ == "__main__": unittest.main()
