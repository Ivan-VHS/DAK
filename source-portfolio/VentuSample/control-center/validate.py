#!/usr/bin/env python3
"""Validate Control Center catalog structure, repository paths and links."""
import json
import re
import sys
from pathlib import Path
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[1]
CATALOG_FILE = Path(__file__).with_name("catalog.json")
STATUS_VALUES = {"primary", "host", "partial", "docs", "tool"}
LINK_KEYS = {"repo", "readme", "architecture", "actions", "releases", "security"}


def unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("duplicate JSON key: " + key)
        result[key] = value
    return result


def text_value(value, label, errors):
    if not isinstance(value, str) or not value.strip():
        errors.append(label + " must be a non-empty string")
        return False
    return True


def safe_repo_path(value, label, errors, must_exist=True):
    if not text_value(value, label, errors):
        return False
    if "\\" in value or "\x00" in value or value.startswith("/"):
        errors.append(label + " must be a repository-relative path")
        return False
    parts = value.split("/")
    if any(part in ("", ".", "..") or ":" in part for part in parts):
        errors.append(label + " contains an unsafe path segment")
        return False

    candidate = ROOT.joinpath(*parts).resolve()
    try:
        candidate.relative_to(ROOT)
    except ValueError:
        errors.append(label + " resolves outside the repository")
        return False
    if must_exist and not candidate.exists():
        errors.append(label + " does not exist: " + value)
        return False
    return True


def safe_github_link(value, repository, label, errors):
    if not text_value(value, label, errors):
        return False
    try:
        parsed = urlsplit(value)
    except ValueError:
        errors.append(label + " is not a valid URL")
        return False

    root = "/" + repository
    decoded_path = unquote(parsed.path)
    path = decoded_path.rstrip("/")
    segments = decoded_path.split("/")
    unsafe_path = (
        "\\" in decoded_path
        or "\x00" in decoded_path
        or any(part in (".", "..") for part in segments)
        or any(not part for part in segments[1:-1])
    )
    valid = (
        not unsafe_path
        and parsed.scheme == "https"
        and parsed.netloc == "github.com"
        and not parsed.query
        and not parsed.fragment
        and (path == root or path.startswith(root + "/"))
    )
    if not valid:
        errors.append(label + " must be an HTTPS URL inside github.com/" + repository)
        return False
    return True


def validate_catalog(data, errors):
    if not isinstance(data, dict):
        errors.append("catalog root must be an object")
        return

    for field in ("product", "center", "tagline", "description"):
        text_value(data.get(field), field, errors)

    repository = data.get("repo")
    if not text_value(repository, "repo", errors):
        repository = ""
    elif not re.fullmatch(r"[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+", repository):
        errors.append("repo must use owner/name form")
        repository = ""

    links = data.get("links")
    if not isinstance(links, dict):
        errors.append("links must be an object")
    elif repository:
        missing = LINK_KEYS.difference(links)
        if missing:
            errors.append("missing links: " + ", ".join(sorted(missing)))
        for key in sorted(LINK_KEYS.intersection(links)):
            safe_github_link(links[key], repository, "links." + key, errors)
        repo_link = links.get("repo")
        if isinstance(repo_link, str):
            parsed = urlsplit(repo_link)
            if parsed.path.rstrip("/") != "/" + repository:
                errors.append("links.repo must point to the exact repository root")

    main = data.get("mainApplication")
    if not isinstance(main, dict):
        errors.append("mainApplication must be an object")
    else:
        text_value(main.get("name"), "mainApplication.name", errors)
        text_value(main.get("role"), "mainApplication.role", errors)
        safe_repo_path(main.get("path"), "mainApplication.path", errors)
        if main.get("status") not in STATUS_VALUES:
            errors.append("mainApplication.status is not recognized")

    groups = data.get("groups")
    if not isinstance(groups, list) or not groups:
        errors.append("groups must be a non-empty array")
        return

    seen_ids = set()
    for group_index, group in enumerate(groups):
        prefix = "groups[" + str(group_index) + "]"
        if not isinstance(group, dict):
            errors.append(prefix + " must be an object")
            continue
        group_id = group.get("id")
        text_value(group_id, prefix + ".id", errors)
        text_value(group.get("title"), prefix + ".title", errors)
        if isinstance(group_id, str):
            if not re.fullmatch(r"[a-z][a-z0-9_-]*", group_id):
                errors.append(prefix + ".id must be a lowercase identifier")
            if group_id in seen_ids:
                errors.append("duplicate group id: " + group_id)
            seen_ids.add(group_id)

        items = group.get("items")
        if not isinstance(items, list):
            errors.append(prefix + ".items must be an array")
            continue
        for item_index, item in enumerate(items):
            item_prefix = prefix + ".items[" + str(item_index) + "]"
            if not isinstance(item, dict):
                errors.append(item_prefix + " must be an object")
                continue
            text_value(item.get("name"), item_prefix + ".name", errors)
            text_value(item.get("detail"), item_prefix + ".detail", errors)
            safe_repo_path(item.get("path"), item_prefix + ".path", errors)
            if item.get("status") not in STATUS_VALUES:
                errors.append(item_prefix + ".status is not recognized")


def main():
 try:data=json.loads(FILE.read_text(encoding="utf-8"))
 except (OSError,json.JSONDecodeError) as exc:print("catalog error:",exc,file=sys.stderr);return 2
 errors=[]
 if not exists(data.get("mainApplication",{}).get("path","")):errors.append("main application path missing")
 ids=set()
 for g in data.get("groups",[]):
  if not g.get("id") or g["id"] in ids:errors.append("invalid/duplicate group id: "+str(g.get("id")))
  ids.add(g.get("id"))
  for item in g.get("items",[]):
   if not exists(item.get("path","")):errors.append("missing path: "+str(item.get("path")))
 for name in (
  "src/control_center_dialog.cpp",
  "src/control_center_dialog.hpp",
  "src/native_dsp/repository_path_policy.c",
  "src/native_dsp/repository_path_policy.h",
  "tests/test_control_center_dialog.cpp",
  "tests/test_repository_path_policy.c",
 ):
  if not (ROOT/name).is_file():errors.append("missing native asset: "+name)
 if errors:print("\n".join("ERROR: "+e for e in errors),file=sys.stderr);return 1
 print(f"Control Center OK: {data['repo']} · {len(data['groups'])} layers · {sum(len(g['items']) for g in data['groups'])} entries.")
 return 0
if __name__=="__main__":raise SystemExit(main())
