#!/usr/bin/env python3
"""VentuSample Mobile Audio Engine mobile-local backend. Python 3.10+, stdlib only; no network dependency."""
from __future__ import annotations
import json, os, platform, secrets, threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from runtime_v1 import read_json_request, send_json, error_payload, validate_loopback

PRODUCT = "VentuSample Mobile Audio Engine"
VERSION = "0.1.0"
ROOT = Path(os.environ.get("IVAN_VHS_MOBILE_WORKSPACE", str(Path.home() / "IvanVHS"))).resolve()
MAX_BODY = 65536
import math, struct, wave
def execute(req):
    if req["operation"]!="audio.render_sine": raise ValueError("unsupported operation")
    freq=float(req.get("frequency_hz",440)); duration=float(req.get("duration_seconds",1)); rate=int(req.get("sample_rate",44100))
    if not 20<=freq<=20000 or not 0.05<=duration<=10 or rate not in (22050,44100,48000): raise ValueError("frequency/duration/sample_rate out of bounds")
    frames=int(rate*duration); out=(ROOT/"mobile-tone.wav").resolve()
    if not out.is_relative_to(ROOT): raise ValueError("workspace path invalid")
    with wave.open(str(out),"wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate)
        block=bytearray()
        for i in range(frames):
            envelope=min(1.0,i/(rate*.01),(frames-i)/(rate*.01))
            sample=int(0.25*32767*envelope*math.sin(2*math.pi*freq*i/rate))
            block.extend(struct.pack("<h",sample))
            if len(block)>=8192: w.writeframesraw(block); block.clear()
        if block: w.writeframesraw(block)
    return {"file":str(out.relative_to(ROOT)),"frames":frames,"sample_rate":rate,"channels":1,"format":"PCM16 WAV","peak_dbfs":-12.04}

class Handler(BaseHTTPRequestHandler):
    server_version = PRODUCT.replace(" ", "-") + "/" + VERSION
    def reply(self, code, data):
        return send_json(self, code, data)

    def do_GET(self):
        if self.path == "/health":
            return self.reply(200, {"ok": True, "product": PRODUCT, "version": VERSION})
        if self.path == "/v1/capabilities":
            return self.reply(200, {"product": PRODUCT, "version": VERSION, "operations": ["audio.render_sine"], "workspace": str(ROOT)})
        return self.reply(404, {"error": "not_found"})
    def do_POST(self):
        if self.path != "/v1/execute": return self.reply(404, {"error":"not_found"})
        try:
            req = read_json_request(self, MAX_BODY)
            result = execute(req)
            return self.reply(200, {"ok":True,"request_id":secrets.token_hex(8),"result":result})
        except Exception as e:
            status, payload = error_payload(e)
            return self.reply(status, payload)

    def log_message(self, fmt, *args): pass

def main():
    ROOT.mkdir(parents=True, exist_ok=True)
    host = os.environ.get("IVAN_VHS_BIND", "127.0.0.1")
    port = int(os.environ.get("IVAN_VHS_PORT", "8765"))
    if host not in ("127.0.0.1", "localhost", "::1"):
        raise SystemExit("Refusing non-loopback bind; configure a reviewed authenticated gateway.")
    server = ThreadingHTTPServer((host, port), Handler)
    server.daemon_threads = True
    print(f"{PRODUCT} mobile backend listening at http://{host}:{port}")
    try: server.serve_forever()
    except KeyboardInterrupt: pass
    finally: server.server_close()

if __name__ == "__main__": main()
