import json, sys, tempfile, unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from ecosystem_foundation import PlaybackSession, PlaybackState, analyze_project, consolidation_plan, decode_pcm_wave, encode_pcm16_wave, improve_files, load_profile, probe_media, record_event, MediaBackendRegistry
PROFILE={"schema":"ecosystem-foundation.profile.v1","repository":{"name":"Noi"},"subsystems":[{"id":"decoder","domain":"media"},{"id":"transport","domain":"playback"}],"observability":{"enabled":False,"mode":"local"}}
class FoundationTests(unittest.TestCase):
 def test_wav_decode(self):
  with tempfile.TemporaryDirectory() as t:
   p=Path(t)/"x.wav"; encode_pcm16_wave([0.0,0.5],p,44100); self.assertEqual(probe_media(p).format,"wav"); self.assertEqual(decode_pcm_wave(p)["frames"],2)
 def test_playback_transport(self):
  s=PlaybackSession(queue_limit=1); s.open(44100,2); s.enqueue(bytes(4)); s.play(); self.assertEqual(s.state,PlaybackState.PLAYING); self.assertTrue(s.drain_one()); s.pause(); s.stop()
 def test_unavailable_decoder_not_claimed(self):
  with self.assertRaises(Exception): MediaBackendRegistry().require("h264","decode")
 def test_project_analysis(self):
  with tempfile.TemporaryDirectory() as t:
   root=Path(t); (root/"player.py").write_text("pass\\n",encoding="utf-8"); self.assertEqual(analyze_project(root,PROFILE)["inventory"]["languages"]["Python"],1)
 def test_consolidation_review(self): self.assertTrue(consolidation_plan(PROFILE)["proposals"][0]["requires_review"])
 def test_improver_backup(self):
  with tempfile.TemporaryDirectory() as t:
   root=Path(t); (root/"prefs.json").write_text('{"x":1}',encoding="utf-8"); out=improve_files(root,apply=True); self.assertTrue((root/out["changes"][0]["backup"]).is_file())
 def test_event_default_off(self):
  with tempfile.TemporaryDirectory() as t: self.assertFalse(record_event(PROFILE,Path(t),"play",{"state":"playing"}))
 def test_profile_schema(self):
  with tempfile.TemporaryDirectory() as t:
   p=Path(t)/"p.json"; p.write_text(json.dumps(PROFILE),encoding="utf-8"); self.assertEqual(load_profile(p)["repository"]["name"],"Noi")
if __name__=="__main__": unittest.main()
