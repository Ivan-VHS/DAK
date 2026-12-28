#!/usr/bin/env python3
"""Create a deterministic, hash-inventoried delivery bundle from a CI artifact."""
from __future__ import annotations
import argparse, gzip, hashlib, json, mimetypes, re, tarfile
from pathlib import Path, PurePosixPath

def sha256_file(path: Path) -> str:
    h=hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024*1024), b""): h.update(chunk)
    return h.hexdigest()

def inventory(root: Path) -> list[dict[str, object]]:
    result=[]
    for path in sorted(root.rglob("*"), key=lambda p:p.as_posix()):
        rel=path.relative_to(root)
        if path.is_symlink(): raise ValueError(f"Symlink not allowed: {rel}")
        if path.is_dir(): continue
        if not path.is_file(): raise ValueError(f"Unsupported file type: {rel}")
        safe=PurePosixPath(rel.as_posix())
        if safe.is_absolute() or any(x in ("", ".", "..") for x in safe.parts): raise ValueError(f"Unsafe path: {rel}")
        result.append({"path":safe.as_posix(),"size_bytes":path.stat().st_size,"sha256":sha256_file(path),"media_type":mimetypes.guess_type(path.name)[0] or "application/octet-stream"})
    if not result: raise ValueError("CI artifact is empty")
    return result

def write_bundle(root: Path, entries: list[dict[str, object]], target: Path) -> None:
    with target.open("wb") as raw:
        with gzip.GzipFile(filename="",mode="wb",fileobj=raw,compresslevel=9,mtime=0) as zipped:
            with tarfile.open(fileobj=zipped,mode="w|") as archive:
                for item in entries:
                    rel=str(item["path"]); source=root.joinpath(*PurePosixPath(rel).parts)
                    info=archive.gettarinfo(str(source),arcname=f"payload/{rel}")
                    info.uid=0; info.gid=0; info.uname=""; info.gname=""; info.mtime=0; info.mode=0o644
                    with source.open("rb") as stream: archive.addfile(info,stream)

def main() -> int:
    p=argparse.ArgumentParser()
    for name in ("source-dir","output-dir"): p.add_argument(f"--{name}",required=True,type=Path)
    for name in ("project","version","repository","source-ref","source-sha","source-run-id"): p.add_argument(f"--{name}",required=True)
    p.add_argument("--channel",required=True,choices=("nightly","beta","stable","research"))
    a=p.parse_args()
    if not re.fullmatch(r"[a-z][a-z0-9-]*",a.project): p.error("invalid project slug")
    if not re.fullmatch(r"(?:[0-9a-f]{40}|[0-9a-f]{64})",a.source_sha): p.error("source-sha must be a full SHA-1 or SHA-256 commit ID")
    if not a.version or any(c in a.version for c in "/\\: "): p.error("version must be artifact-safe")
    source=a.source_dir.resolve(strict=True); output=a.output_dir.resolve()
    output.mkdir(parents=True,exist_ok=True)
    if output==source or source in output.parents: p.error("output must not be nested in source artifact")
    entries=inventory(source); bundle=output/"release-bundle.tar.gz"; write_bundle(source,entries,bundle)
    doc={"schema":"ivan-vhs.delivery-manifest.v1","project":a.project,"channel":a.channel,"version":a.version,
      "source":{"repository":a.repository,"ref":a.source_ref,"commit":a.source_sha,"workflow_run_id":a.source_run_id},
      "bundle":{"file":bundle.name,"size_bytes":bundle.stat().st_size,"sha256":sha256_file(bundle)},"files":entries}
    manifest=output/"delivery-manifest.json"; manifest.write_text(json.dumps(doc,sort_keys=True,indent=2)+"\n",encoding="utf-8")
    (output/"SHA256SUMS").write_text(f"{doc['bundle']['sha256']}  {bundle.name}\n{sha256_file(manifest)}  {manifest.name}\n",encoding="ascii")
    print(json.dumps({"bundle":str(bundle),"sha256":doc["bundle"]["sha256"]}))
    return 0
if __name__=="__main__": raise SystemExit(main())
