#!/usr/bin/env python3
"""Pytyliki Mobile Compute Core mobile-local backend. Python 3.10+, stdlib only; no network dependency."""
from __future__ import annotations
import json, os, platform, secrets, threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from runtime_v1 import read_json_request, send_json, error_payload, validate_loopback

PRODUCT = "Pytyliki Mobile Compute Core"
VERSION = "0.1.0"
ROOT = Path(os.environ.get("IVAN_VHS_MOBILE_WORKSPACE", str(Path.home() / "IvanVHS"))).resolve()
MAX_BODY = 65536
import ast, operator
OPS={ast.Add:operator.add,ast.Sub:operator.sub,ast.Mult:operator.mul,ast.Div:operator.truediv,ast.FloorDiv:operator.floordiv,ast.Mod:operator.mod,ast.Pow:operator.pow,ast.USub:operator.neg,ast.UAdd:operator.pos}
def calc(n, depth=0):
    if depth>32: raise ValueError("expression nesting limit")
    if isinstance(n,ast.Expression): return calc(n.body,depth+1)
    if isinstance(n,ast.Constant) and type(n.value) in (int,float): return n.value
    if isinstance(n,ast.UnaryOp) and type(n.op) in OPS: return OPS[type(n.op)](calc(n.operand,depth+1))
    if isinstance(n,ast.BinOp) and type(n.op) in OPS:
        a,b=calc(n.left,depth+1),calc(n.right,depth+1)
        if isinstance(n.op,ast.Pow) and abs(b)>12: raise ValueError("exponent limit")
        return OPS[type(n.op)](a,b)
    raise ValueError("unsupported syntax; names, calls and attributes are forbidden")
def execute(req):
    if req["operation"]!="compute.expression": raise ValueError("unsupported operation")
    expr=req.get("expression")
    if not isinstance(expr,str) or len(expr)>1024: raise ValueError("expression length invalid")
    result=calc(ast.parse(expr,mode="eval"))
    if isinstance(result,float) and (not __import__("math").isfinite(result)): raise ValueError("non-finite result")
    return {"expression":expr,"value":result,"exactness":"integer exact; floating operations use Python IEEE-754"}

class Handler(BaseHTTPRequestHandler):
    server_version = PRODUCT.replace(" ", "-") + "/" + VERSION
    def reply(self, code, data):
        return send_json(self, code, data)

    def do_GET(self):
        if self.path == "/health":
            return self.reply(200, {"ok": True, "product": PRODUCT, "version": VERSION})
        if self.path == "/v1/capabilities":
            return self.reply(200, {"product": PRODUCT, "version": VERSION, "operations": ["compute.expression"], "workspace": str(ROOT)})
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
