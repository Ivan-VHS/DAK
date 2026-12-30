#!/usr/bin/env python3
"""Install the centrally published VHS Type Foundry 150 package."""
from __future__ import annotations
import argparse, io, json, sys, urllib.error, urllib.request, zipfile
from pathlib import Path, PurePosixPath
URL="https://raw.githubusercontent.com/Ivan-VHS/DAK/main/assets/type-foundry/VHS-Type-Foundry-150.zip"
def target_for(root: Path, name: str) -> Path:
    part=PurePosixPath(name)
    if part.is_absolute() or ".." in part.parts: raise ValueError(f"Unsafe archive path: {name}")
    target=(root/Path(*part.parts)).resolve()
    if root.resolve() not in target.parents and target!=root.resolve(): raise ValueError(f"Archive path escapes destination: {name}")
    return target
def main() -> int:
    p=argparse.ArgumentParser(description="Install VHS Type Foundry 150")
    p.add_argument("--destination",type=Path,default=Path("assets/type-foundry"))
    args=p.parse_args()
    req=urllib.request.Request(URL,headers={"User-Agent":"VHS-Type-Foundry-Installer/1.0"})
    try:
        with urllib.request.urlopen(req,timeout=90) as response: payload=response.read()
    except (urllib.error.URLError,TimeoutError) as exc:
        print(f"Cannot fetch DAK font package yet: {exc}. Merge DAK PR #563 and retry after its build.",file=sys.stderr); return 2
    try:
        with zipfile.ZipFile(io.BytesIO(payload)) as archive:
            names=archive.namelist()
            manifest=next((n for n in names if PurePosixPath(n).name=="catalog.json"),None)
            if not manifest: raise ValueError("catalog.json missing")
            catalog=json.loads(archive.read(manifest).decode("utf-8"))
            ttf=sum(n.lower().endswith(".ttf") for n in names); woff=sum(n.lower().endswith(".woff2") for n in names)
            if (len(catalog),ttf,woff)!=(150,150,150): raise ValueError(f"Invalid counts: catalogue={len(catalog)}, TTF={ttf}, WOFF2={woff}")
            root=args.destination; root.mkdir(parents=True,exist_ok=True)
            for name in names:
                out=target_for(root,name)
                if name.endswith("/"): out.mkdir(parents=True,exist_ok=True)
                else: out.parent.mkdir(parents=True,exist_ok=True); out.write_bytes(archive.read(name))
    except (zipfile.BadZipFile,UnicodeDecodeError,json.JSONDecodeError,ValueError) as exc:
        print(f"Invalid font archive: {exc}",file=sys.stderr); return 3
    print(f"Installed VHS Type Foundry 150 into {args.destination}"); return 0
if __name__=="__main__": raise SystemExit(main())
