#!/usr/bin/env python3
"""Structural checks for generated DAK Signal files."""
import json, struct
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]; DIST=ROOT/"dist"
def check(ok,msg):
    if not ok: raise SystemExit("FAIL: "+msg)
roles=json.loads((ROOT/"theme.json").read_text(encoding="utf-8"))["cursors"]
check(len(roles)==16,"expected 16 roles")
check(len({r["id"] for r in roles})==16,"role IDs must be unique")
for role in roles:
    path=DIST/"windows"/(role["id"]+".cur")
    check(path.is_file(),"missing "+path.name)
    im=Image.open(path)
    check(im.format=="CUR" and im.size==(64,64),"invalid CUR "+path.name)
    check(struct.unpack_from("<HHH",path.read_bytes(),0)==(0,2,3),"CUR must contain 3 sizes")
    for alias in role["aliases"]:
        x=DIST/"linux"/"DAK-Signal"/"cursors"/alias
        check(x.is_file() and x.read_bytes()[:4]==b"Xcur","invalid Xcursor "+alias)
for cid in ("working","busy"):
    data=(DIST/"windows"/(cid+".ani")).read_bytes()
    check(data[:4]==b"RIFF" and data[8:12]==b"ACON" and b"anih" in data and b"icon" in data,"invalid ANI "+cid)
check((DIST/"linux"/"DAK-Signal"/"index.theme").is_file(),"missing Linux index.theme")
print("PASS: 16 roles, multi-size CUR, 2 ANI states, Xcursor aliases.")
