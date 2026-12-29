import tempfile
import unittest
import wave
from pathlib import Path
from tools.lco_sonify import SonificationError, sonify

class LcoSonificationTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory()
        self.root=Path(self.temp.name)
        self.payload={"schema":"lco-sonification-series.v1","domain":"climate",
            "metric":"temperature","unit":"degC","points":[
                {"observed_at":"2026-12-05T10:00:00Z","value":-2.0,"quality":"valid"},
                {"observed_at":"2026-12-05T10:05:00Z","value":1.0,"quality":"valid"},
                {"observed_at":"2026-12-05T10:10:00Z","value":None,"quality":"stale"}]}

    def tearDown(self): self.temp.cleanup()

    def test_deterministic_wave_and_provenance_metadata(self):
        original=repr(self.payload)
        report_a=sonify(self.payload,self.root/"a.wav")
        report_b=sonify(self.payload,self.root/"b.wav")
        self.assertEqual(report_a["audio_sha256"],report_b["audio_sha256"])
        self.assertEqual(report_a["source_sha256"],report_b["source_sha256"])
        self.assertEqual(report_a["audio_representation"],"sonification_not_measurement")
        self.assertEqual(report_a["silent_observation_count"],1)
        self.assertEqual(repr(self.payload),original)
        with wave.open(str(self.root/"a.wav"),"rb") as wav:
            self.assertEqual(wav.getnchannels(),1)
            self.assertEqual(wav.getsampwidth(),2)
            self.assertEqual(wav.getframerate(),22050)
            self.assertEqual(wav.getnframes(),3*int(22050*0.08))

    def test_nonidentifying_only_and_ordered_timestamps(self):
        payload=dict(self.payload)
        payload["patient_id"]="person-123"
        with self.assertRaises(SonificationError): sonify(payload,self.root/"bad.wav")
        payload=dict(self.payload)
        payload["points"]=list(reversed(self.payload["points"]))
        with self.assertRaises(SonificationError): sonify(payload,self.root/"unordered.wav")

    def test_rejects_nonfinite_and_all_invalid_series(self):
        payload=dict(self.payload)
        payload["points"]=[{"observed_at":"2026-12-05T10:00:00Z","value":float("nan"),"quality":"valid"}]
        with self.assertRaises(SonificationError): sonify(payload,self.root/"nan.wav")
        payload["points"]=[{"observed_at":"2026-12-05T10:00:00Z","value":4.0,"quality":"invalid"}]
        with self.assertRaises(SonificationError): sonify(payload,self.root/"silent.wav")

    def test_caps_duration_and_frequency(self):
        with self.assertRaises(SonificationError):
            sonify(self.payload,self.root/"too-long.wav",point_duration_ms=10)
        with self.assertRaises(SonificationError):
            sonify(self.payload,self.root/"nyquist.wav",min_frequency_hz=300,max_frequency_hz=12000)

if __name__=="__main__": unittest.main()
