#!/usr/bin/env python3
"""Verify and vendor the canonical 15-language typography package."""
from __future__ import annotations
import argparse, hashlib, json, shutil, sys
from pathlib import Path

EXPECTED={"en","uk","ru","es","fr","de","pl","pt","tr","it","ar","hi","zh-Hans","ja","ko"}

def digest(path: Path) -> str:
    h=hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda:f.read(1024*1024), b""):
            h.update(block)
    return h.hexdigest()

def verify(root: Path) -> list[str]:
    errors=[]
    try:
        data=json.loads((root/"registry.json").read_text(encoding="utf-8"))
    except Exception as exc:
        return [f"registry.json: {exc}"]
    profiles=data.get("languages",[])
    if len(profiles)!=15 or {x.get("locale") for x in profiles}!=EXPECTED:
        errors.append("expected exactly 15 approved locale profiles")
    faces=data.get("faces",[])
    if len(faces)!=50:
        errors.append(f"expected 50 face records, found {len(faces)}")
    checked_native=set(); checked_web=set()
    for face in faces:
        for key,sha_key,seen in (("native_file","native_sha256",checked_native),("woff2_file","woff2_sha256",checked_web)):
            rel=face.get(key)
            if not rel: continue
            path=root/rel
            if not path.is_file():
                errors.append(f"missing {rel}")
            elif rel not in seen:
                if face.get(sha_key) and digest(path)!=face[sha_key]:
                    errors.append(f"SHA-256 mismatch: {rel}")
                seen.add(rel)
    for name,rel in data.get("licenses",{}).items():
        if not (root/rel).is_file(): errors.append(f"missing license for {name}: {rel}")
    if not errors:
        print(f"verified: {len(profiles)} locales, {len(faces)} face records, {len(checked_native)} native files, {len(checked_web)} WOFF2 files")
    return errors

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--package-dir",type=Path,default=Path(__file__).resolve().parent.parent)
    p.add_argument("--target",type=Path)
    a=p.parse_args()
    root=a.package_dir.resolve()
    errors=verify(root)
    if errors:
        for e in errors: print("ERROR:",e,file=sys.stderr)
        return 1
    if a.target:
        target=a.target.resolve()
        target.parent.mkdir(parents=True,exist_ok=True)
        shutil.copytree(root,target,dirs_exist_ok=True)
        print("embedded:",target)
    return 0
if __name__=="__main__":
    raise SystemExit(main())
