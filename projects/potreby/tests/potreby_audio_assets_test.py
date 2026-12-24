#!/usr/bin/env python3
import base64
import hashlib
import json
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
AUDIO = ROOT / "assets" / "audio"
manifest = json.loads((AUDIO / "audio-runtime.v1.json").read_text(encoding="utf-8"))
roster = ["ivan", "mora", "kurt", "vita", "r01", "blop", "shadow", "skech", "vera", "leya", "marta", "nika", "boris", "max", "shcherbaty"]

def require(ok, message):
    if not ok:
        raise AssertionError(message)

def check_wav(path, rate):
    with wave.open(str(path), "rb") as wav:
        require(wav.getcomptype() == "NONE", f"{path.name}: compressed")
        require(wav.getsampwidth() == 2 and wav.getnchannels() == 1, f"{path.name}: expected mono PCM16")
        require(wav.getframerate() == rate and wav.getnframes() > 100, f"{path.name}: invalid sample rate/frame count")

tracks=manifest["music"]["tracks"]
require(len(tracks)==22 and len(manifest["music"]["playlists"]["battle"])==22,"battle playlist must contain all 22 OST tracks")
for item in tracks:
    path=AUDIO/"music"/item["file"]
    require(path.is_file(),f"missing OST {item['file']}")
    check_wav(path,22050)
    require(hashlib.sha256(path.read_bytes()).hexdigest()==item["sha256"],f"OST hash mismatch {item['file']}")

voice=json.loads((AUDIO/"banks"/"voice-bank.v1.json").read_text(encoding="utf-8"))
require(voice.get("schema")=="potreby.voice-bank.v1","voice bank schema mismatch")
require([x["fighter_id"] for x in voice["clips"]]==roster,"voice roster/order mismatch")
require(voice["format"]["sample_rate_hz"]==48000 and voice["format"]["encoding"]=="PCM_S16LE","voice bank format mismatch")
for clip in voice["clips"]:
    pcm=base64.b64decode(clip["pcm16le_base64"],validate=True)
    require(len(pcm)==clip["frame_count"]*2,f"voice frame count mismatch: {clip['fighter_id']}")

impact=json.loads((AUDIO/"banks"/"effect-bank.v1.json").read_text(encoding="utf-8"))
require(impact.get("schema")=="potreby.effect-bank.v1" and len(impact["clips"])==3,"impact bank mismatch")
for clip in impact["clips"]:
    pcm=base64.b64decode(clip["pcm16le_base64"],validate=True)
    require(len(pcm)==clip["frame_count"]*2,f"impact frame count mismatch: {clip['clip_key']}")

for item in manifest["sfx"]["events"]:
    path=AUDIO/"sfx"/item["file"]
    require(path.is_file(),f"missing SFX {item['file']}")
    check_wav(path,48000)
for name in manifest["ambience"]["assets"]:
    require((AUDIO/"ambience"/name).is_file(),f"missing ambience {name}")

print(f"PASS: {len(tracks)} OST, {len(voice['clips'])} fighter voices, 3 impact variants, {len(manifest['sfx']['events'])} SFX, {len(manifest['ambience']['assets'])} ambience/arena WAV.")
