#!/usr/bin/env python3
"""Fail-closed DAK release bundle validator/downloader; standard library only."""
from __future__ import annotations
import argparse
import hashlib
import json
import os
import re
import sys
import tempfile
import urllib.error
import urllib.parse
import urllib.request
from datetime import datetime, timezone
from pathlib import Path

SCHEMA = "dak.install-bundle/v1"
REPO = "Ivan-VHS/DAK"
MAX_MANIFEST = 1 << 20
MAX_ARTIFACT = 16 * 1024 * 1024 * 1024
CHUNK = 1024 * 1024
HASH = re.compile(r"^[0-9a-f]{64}$")
NAME = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._+-]{0,179}$")
ASSET_HOSTS = {"github.com", "objects.githubusercontent.com", "release-assets.githubusercontent.com"}

class LoaderError(ValueError):
    pass

def need(ok, code):
    if not ok:
        raise LoaderError(code)

def unique_object(pairs):
    out = {}
    for key, value in pairs:
        need(key not in out, "JSON_DUPLICATE_KEY")
        out[key] = value
    return out

def safe_url(value, asset=False):
    need(isinstance(value, str) and len(value) <= 4096, "URL_INVALID")
    u = urllib.parse.urlsplit(value)
    need(u.scheme == "https" and bool(u.hostname), "URL_HTTPS_REQUIRED")
    need(u.username is None and u.password is None and u.port in (None, 443), "URL_CREDENTIALS_OR_PORT_FORBIDDEN")
    if asset:
        need(u.hostname.lower() in ASSET_HOSTS, "ASSET_HOST_NOT_ALLOWED")
    return value

def valid_name(value):
    return isinstance(value, str) and NAME.fullmatch(value) is not None and value not in {".", ".."}

def validate_manifest(d, published=True):
    need(isinstance(d, dict), "MANIFEST_NOT_OBJECT")
    need(d.get("schema") == SCHEMA and d.get("schema_version") == "1.0.0", "SCHEMA_UNSUPPORTED")
    need(d.get("repository") == REPO, "REPOSITORY_MISMATCH")
    product = d.get("product")
    need(product in {"DAK", "DAK_ANTHEM"}, "PRODUCT_INVALID")
    need(isinstance(d.get("version"), str) and 0 < len(d["version"]) <= 64, "VERSION_REQUIRED")
    need(isinstance(d.get("release_tag"), str) and 0 < len(d["release_tag"]) <= 128, "RELEASE_TAG_REQUIRED")
    commit = d.get("source_commit")
    need(isinstance(commit, str) and re.fullmatch(r"[0-9a-f]{40,64}", commit), "SOURCE_COMMIT_INVALID")
    created = d.get("created_utc")
    need(isinstance(created, str), "CREATED_UTC_INVALID")
    try:
        datetime.strptime(created, "%Y-%m-%dT%H:%M:%SZ")
    except ValueError as exc:
        raise LoaderError("CREATED_UTC_INVALID") from exc
    need(d.get("release_state") == "published" if published else d.get("release_state") in {"template", "published"}, "RELEASE_NOT_PUBLISHED")
    prov = d.get("provenance")
    workflow = ".github/workflows/release-iso.yml" if product == "DAK" else ".github/workflows/dak-anthem-release.yml"
    need(isinstance(prov, dict) and prov.get("type") == "github-actions-attestation", "PROVENANCE_INVALID")
    need(prov.get("source_repository") == REPO and prov.get("source_commit") == commit, "PROVENANCE_MISMATCH")
    need(prov.get("workflow") == workflow and prov.get("attestation") == "required", "PROVENANCE_WORKFLOW_INVALID")
    artifacts = d.get("artifacts")
    need(isinstance(artifacts, list) and 1 <= len(artifacts) <= 16, "ARTIFACT_LIST_INVALID")
    seen = set()
    for a in artifacts:
        need(isinstance(a, dict), "ARTIFACT_NOT_OBJECT")
        ident, filename = a.get("id"), a.get("filename")
        need(valid_name(ident), "ARTIFACT_ID_INVALID")
        need(ident not in seen, "ARTIFACT_ID_DUPLICATE")
        seen.add(ident)
        need(valid_name(filename), "ARTIFACT_FILENAME_INVALID")
        need(a.get("product") == product, "ARTIFACT_PRODUCT_MISMATCH")
        kind, platform, arch = a.get("kind"), a.get("platform"), a.get("architecture")
        need(kind in {"iso", "apk", "aab", "pwa"}, "ARTIFACT_KIND_INVALID")
        size = a.get("size_bytes")
        need(isinstance(size, int) and not isinstance(size, bool) and 0 < size <= MAX_ARTIFACT, "ARTIFACT_SIZE_INVALID")
        need(isinstance(a.get("sha256"), str) and HASH.fullmatch(a["sha256"]), "ARTIFACT_SHA256_INVALID")
        url = safe_url(a.get("url"), asset=True)
        actual_name = urllib.parse.unquote(urllib.parse.urlsplit(url).path.rsplit("/", 1)[-1])
        need(actual_name == filename, "ARTIFACT_URL_FILENAME_MISMATCH")
        if product == "DAK":
            need(kind == "iso" and platform == "pc" and arch == "x86_64", "DAK_TARGET_NOT_SUPPORTED")
        else:
            android = platform == "android" and kind in {"apk", "aab"} and arch == "android-multiabi"
            pwa = platform == "web" and kind == "pwa" and arch == "browser"
            need(android or pwa, "ANTHEM_TARGET_NOT_SUPPORTED")
    return d

class SafeRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        safe_url(newurl, asset=True)
        return super().redirect_request(req, fp, code, msg, headers, newurl)

def opener():
    return urllib.request.build_opener(SafeRedirect())

def pinned_manifest(url, pin):
    need(HASH.fullmatch(pin or "") is not None, "MANIFEST_SHA256_PIN_REQUIRED")
    safe_url(url)
    with opener().open(url, timeout=30) as response:
        safe_url(response.geturl(), asset=True)
        raw = response.read(MAX_MANIFEST + 1)
    need(0 < len(raw) <= MAX_MANIFEST, "MANIFEST_SIZE_INVALID")
    need(hashlib.sha256(raw).hexdigest() == pin, "MANIFEST_SHA256_MISMATCH")
    need(not raw.startswith(b"\xef\xbb\xbf"), "MANIFEST_BOM_FORBIDDEN")
    try:
        doc = json.loads(raw.decode("utf-8"), object_pairs_hook=unique_object)
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise LoaderError("MANIFEST_JSON_INVALID") from exc
    return validate_manifest(doc), raw

def download_artifact(item, outdir, overwrite=False):
    outdir.mkdir(parents=True, exist_ok=True)
    need(not outdir.is_symlink(), "OUTPUT_DIRECTORY_SYMLINK_FORBIDDEN")
    target = outdir / item["filename"]
    need(not target.exists() or overwrite, "OUTPUT_EXISTS_USE_OVERWRITE")
    fd, temp_name = tempfile.mkstemp(prefix=f".{target.name}.", suffix=".part", dir=outdir)
    temp = Path(temp_name)
    digest, total = hashlib.sha256(), 0
    try:
        request = urllib.request.Request(item["url"], headers={"User-Agent": "DAK-Bundle-Loader/1.0"})
        with os.fdopen(fd, "wb") as stream, opener().open(request, timeout=30) as response:
            safe_url(response.geturl(), asset=True)
            length = response.headers.get("Content-Length")
            if length is not None:
                need(length.isdigit() and int(length) == item["size_bytes"], "ARTIFACT_CONTENT_LENGTH_MISMATCH")
            while True:
                chunk = response.read(CHUNK)
                if not chunk:
                    break
                total += len(chunk)
                need(total <= item["size_bytes"] and total <= MAX_ARTIFACT, "ARTIFACT_EXCEEDS_DECLARED_SIZE")
                digest.update(chunk)
                stream.write(chunk)
            stream.flush()
            os.fsync(stream.fileno())
        need(total == item["size_bytes"], "ARTIFACT_SIZE_MISMATCH")
        need(digest.hexdigest() == item["sha256"], "ARTIFACT_SHA256_MISMATCH")
        need(not target.is_symlink(), "OUTPUT_SYMLINK_FORBIDDEN")
        os.replace(temp, target)
        return target
    except Exception:
        temp.unlink(missing_ok=True)
        raise

def parse_artifact(spec):
    parts = spec.split(":", 3)
    need(len(parts) == 4, "ARTIFACT_ARGUMENT_INVALID")
    kind, platform, arch, path_text = parts
    path = Path(path_text)
    need(path.is_file() and not path.is_symlink(), "ARTIFACT_FILE_NOT_FOUND")
    need(valid_name(path.name), "ARTIFACT_FILENAME_INVALID")
    return kind, platform, arch, path

def create_manifest(args):
    need(re.fullmatch(r"[0-9a-f]{40,64}", args.commit) is not None, "SOURCE_COMMIT_INVALID")
    base = safe_url(args.base_url)
    u = urllib.parse.urlsplit(base)
    segments = u.path.strip("/").split("/")
    need(u.hostname == "github.com" and segments[:4] == ["Ivan-VHS", "DAK", "releases", "download"] and len(segments) == 5 and segments[4] == args.tag and u.path.endswith("/"), "RELEASE_BASE_URL_NOT_CANONICAL")
    expected = ".github/workflows/release-iso.yml" if args.product == "DAK" else ".github/workflows/dak-anthem-release.yml"
    need(args.workflow == expected, "PRODUCT_WORKFLOW_MISMATCH")
    artifacts = []
    for spec in args.artifact:
        kind, platform, arch, path = parse_artifact(spec)
        if args.product == "DAK":
            need(kind == "iso" and platform == "pc" and arch == "x86_64", "DAK_TARGET_NOT_SUPPORTED")
        else:
            need((kind in {"apk", "aab"} and platform == "android" and arch == "android-multiabi") or (kind == "pwa" and platform == "web" and arch == "browser"), "ANTHEM_TARGET_NOT_SUPPORTED")
        digest = hashlib.sha256()
        with path.open("rb") as src:
            for chunk in iter(lambda: src.read(CHUNK), b""):
                digest.update(chunk)
        artifacts.append({"id": f"{kind}-{platform}-{arch}", "product": args.product, "kind": kind, "platform": platform, "architecture": arch, "filename": path.name, "url": base + urllib.parse.quote(path.name), "size_bytes": path.stat().st_size, "sha256": digest.hexdigest()})
    doc = {"schema": SCHEMA, "schema_version": "1.0.0", "release_state": "published", "repository": REPO, "product": args.product, "version": args.version, "release_tag": args.tag, "source_commit": args.commit, "created_utc": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"), "provenance": {"type": "github-actions-attestation", "source_repository": REPO, "source_commit": args.commit, "workflow": expected, "attestation": "required"}, "artifacts": artifacts}
    validate_manifest(doc)
    return (json.dumps(doc, indent=2, sort_keys=True) + "\n").encode()

def build_parser():
    p = argparse.ArgumentParser(description="Verify and retrieve DAK / DAK ANTHEM release bundles")
    sub = p.add_subparsers(dest="command", required=True)
    v = sub.add_parser("validate")
    v.add_argument("--manifest", required=True, type=Path)
    v.add_argument("--manifest-sha256")
    d = sub.add_parser("download")
    d.add_argument("--manifest-url", required=True)
    d.add_argument("--manifest-sha256", required=True)
    d.add_argument("--product", required=True, choices=["DAK", "DAK_ANTHEM"])
    d.add_argument("--platform", required=True, choices=["pc", "android", "web", "ios"])
    d.add_argument("--architecture", required=True)
    d.add_argument("--artifact-id")
    d.add_argument("--kind", choices=["iso", "apk", "aab", "pwa"])
    d.add_argument("--output", required=True, type=Path)
    d.add_argument("--overwrite", action="store_true")
    c = sub.add_parser("create-manifest")
    c.add_argument("--product", required=True, choices=["DAK", "DAK_ANTHEM"])
    c.add_argument("--version", required=True)
    c.add_argument("--tag", required=True)
    c.add_argument("--commit", required=True)
    c.add_argument("--workflow", required=True)
    c.add_argument("--base-url", required=True)
    c.add_argument("--artifact", action="append", required=True)
    c.add_argument("--output", required=True, type=Path)
    return p

def main(argv=None):
    args = build_parser().parse_args(argv)
    try:
        if args.command == "validate":
            raw = args.manifest.read_bytes()
            need(not raw.startswith(b"\xef\xbb\xbf"), "MANIFEST_BOM_FORBIDDEN")
            if args.manifest_sha256:
                need(HASH.fullmatch(args.manifest_sha256) and hashlib.sha256(raw).hexdigest() == args.manifest_sha256, "MANIFEST_SHA256_MISMATCH")
            doc = json.loads(raw.decode("utf-8"), object_pairs_hook=unique_object)
            doc = validate_manifest(doc)
            print(f"VALID {doc['product']} {doc['version']} artifacts={len(doc['artifacts'])}")
        elif args.command == "download":
            doc, _ = pinned_manifest(args.manifest_url, args.manifest_sha256)
            need(doc["product"] == args.product, "PRODUCT_MISMATCH")
            platform = "web" if args.platform == "ios" else args.platform
            arch = "browser" if args.platform == "ios" else args.architecture
            kind = args.kind or {"pc": "iso", "android": "apk", "web": "pwa"}[platform]
            found = [x for x in doc["artifacts"] if x["platform"] == platform and x["architecture"] == arch and x["kind"] == kind and (not args.artifact_id or x["id"] == args.artifact_id)]
            need(len(found) == 1, "ARTIFACT_TARGET_NOT_UNIQUE")
            print(f"VERIFIED_DOWNLOAD {download_artifact(found[0], args.output, args.overwrite)}")
            print("INSTALLATION_NOT_STARTED")
        else:
            raw = create_manifest(args)
            args.output.parent.mkdir(parents=True, exist_ok=True)
            args.output.write_bytes(raw)
            digest = hashlib.sha256(raw).hexdigest()
            args.output.with_suffix(args.output.suffix + ".sha256").write_text(f"{digest}  {args.output.name}\n", encoding="ascii")
            print(f"MANIFEST_CREATED {args.output} sha256={digest}")
        return 0
    except (LoaderError, OSError, ValueError, urllib.error.URLError) as exc:
        print(f"DAK_BUNDLE_ERROR: {exc}", file=sys.stderr)
        return 2

if __name__ == "__main__":
    raise SystemExit(main())
