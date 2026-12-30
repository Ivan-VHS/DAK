#!/usr/bin/env python3
"""Fetch DAK portfolio sources without flattening or executing peer projects."""
from __future__ import annotations
import argparse
import json
import subprocess
import sys
from pathlib import Path
from typing import Any

DEFAULT_ROOT = Path(__file__).resolve().parents[1]
MANIFEST_PATH = Path("federation/full-portfolio-import.v1.json")
ALL_REFS = ("+refs/heads/*:refs/remotes/origin/*", "+refs/tags/*:refs/tags/*")


class PortfolioError(ValueError):
    """Invalid portfolio manifest, source checkout or Git operation."""


def _git(cwd: Path, *args: str, timeout: int = 1800, check: bool = True) -> str:
    try:
        result = subprocess.run(["git", "-C", str(cwd), *args],
            capture_output=True, text=True, encoding="utf-8", errors="replace",
            timeout=timeout, check=False)
    except FileNotFoundError as error:
        raise PortfolioError("Git is required to synchronize portfolio sources") from error
    except subprocess.TimeoutExpired as error:
        raise PortfolioError(f"Git command timed out: {' '.join(args)}") from error
    if check and result.returncode:
        detail = (result.stderr or result.stdout or "unknown Git error").strip()
        raise PortfolioError(f"git {' '.join(args)} failed: {detail[:2000]}")
    return result.stdout.strip()


def validate_manifest(data: Any) -> list[str]:
    if not isinstance(data, dict):
        return ["portfolio manifest must be a JSON object"]
    if data.get("schema") != "DAK.full-portfolio-source-import.v1" or data.get("version") != 1:
        return ["unsupported portfolio manifest schema/version"]
    sources = data.get("sources")
    if not isinstance(sources, list):
        return ["sources must be an array"]
    expected = {"pytyliki", "reaper", "oplague", "ventusample", "kaskad", "sam", "potreby", "dind"}
    seen: set[str] = set()
    errors: list[str] = []
    for item in sources:
        if not isinstance(item, dict):
            errors.append("each source must be an object")
            continue
        source_id = item.get("id")
        if source_id not in expected or source_id in seen:
            errors.append(f"unexpected or duplicate source id: {source_id!r}")
            continue
        seen.add(source_id)
        fmt = item.get("git_object_format")
        pin = item.get("pinned_commit")
        if fmt not in ("sha1", "sha256"):
            errors.append(f"{source_id}: unsupported Git object format")
        expected_length = 40 if fmt == "sha1" else 64
        if not isinstance(pin, str) or len(pin) != expected_length or any(c not in "0123456789abcdef" for c in pin):
            errors.append(f"{source_id}: pinned commit does not match {fmt}")
        checkout = item.get("checkout")
        if not isinstance(checkout, dict) or not isinstance(checkout.get("path"), str):
            errors.append(f"{source_id}: checkout path is required")
        else:
            strategy = "git-submodule" if fmt == "sha1" else "full-git-clone"
            if checkout.get("strategy") != strategy:
                errors.append(f"{source_id}: {fmt} must use {strategy}")
        if item.get("auto_build") is not False or item.get("auto_execute") is not False:
            errors.append(f"{source_id}: imported code must never be auto-built or auto-executed")
        license_info = item.get("license")
        if not isinstance(license_info, dict) or not isinstance(license_info.get("status"), str):
            errors.append(f"{source_id}: license status must be explicit")
    if seen != expected:
        errors.append("portfolio must include exactly: " + ", ".join(sorted(expected)))
    expected_excluded = [{"repository":"Ivan-VHS/Kungen","reason":"Explicitly excluded by the owner request; never clone, import, register or integrate."}]
    if data.get("excluded") != expected_excluded:
        errors.append("Kungen must remain explicitly excluded")
    policy = data.get("policy")
    required_true = ("preserve_independent_repositories","fetch_all_branches","fetch_all_tags",
                     "preserve_full_history","preserve_git_object_format","exclude_kungen")
    required_false = ("auto_build","auto_execute","auto_merge")
    if not isinstance(policy, dict) or any(policy.get(key) is not True for key in required_true):
        errors.append("full-history, all-refs and exclusion policy must be enabled")
    if not isinstance(policy, dict) or any(policy.get(key) is not False for key in required_false):
        errors.append("automatic build, execution and merge must remain disabled")
    return errors


def load_manifest(root: Path) -> dict[str, Any]:
    path = root / MANIFEST_PATH
    try:
        if path.stat().st_size > 2 * 1024 * 1024:
            raise PortfolioError("portfolio manifest exceeds 2 MiB")
        data = json.loads(path.read_text(encoding="utf-8"))
    except OSError as error:
        raise PortfolioError(f"cannot read {path}: {error}") from error
    except json.JSONDecodeError as error:
        raise PortfolioError(f"invalid JSON in {path}: {error}") from error
    errors = validate_manifest(data)
    if errors:
        raise PortfolioError("\n".join(errors))
    return data


def _is_dirty(path: Path) -> bool:
    return bool(_git(path, "status", "--porcelain", "--untracked-files=all"))


def _check_remote(path: Path, url: str) -> None:
    actual = _git(path, "remote", "get-url", "origin")
    if actual.removesuffix(".git") != url.removesuffix(".git"):
        raise PortfolioError(f"{path} origin mismatch: expected {url}, found {actual}")


def _object_format(path: Path) -> str:
    return _git(path, "rev-parse", "--show-object-format")


def _fetch_all_refs(path: Path) -> None:
    _git(path, "fetch", "--prune", "origin", *ALL_REFS)


def _fetch_lfs_if_available(path: Path, enabled: bool) -> str:
    if not enabled:
        return "skipped-by-option"
    probe = subprocess.run(["git", "lfs", "version"], capture_output=True, text=True, check=False)
    if probe.returncode:
        return "git-lfs-not-installed"
    _git(path, "lfs", "fetch", "--all", "origin", timeout=3600)
    return "fetched-all"


def _ref_count(path: Path) -> int:
    refs = _git(path, "for-each-ref", "--format=%(refname)", "refs/remotes/origin", "refs/tags").splitlines()
    return len(refs)


def _sync_submodule(root: Path, source: dict[str, Any], fetch_lfs: bool) -> dict[str, Any]:
    path = root / source["checkout"]["path"]
    if not path.exists():
        raise PortfolioError(f"{path} was not initialized by Git submodule update")
    _check_remote(path, source["url"])
    if _object_format(path) != source["git_object_format"]:
        raise PortfolioError(f"{source['id']}: submodule object format mismatch")
    if _is_dirty(path):
        raise PortfolioError(f"{path} has local changes; refusing to modify it")
    _fetch_all_refs(path)
    head = _git(path, "rev-parse", "HEAD")
    if head != source["pinned_commit"]:
        raise PortfolioError(f"{source['id']}: checked-out gitlink {head} differs from pin {source['pinned_commit']}")
    return {"id":source["id"],"path":source["checkout"]["path"],"commit":head,
            "object_format":source["git_object_format"],"refs":_ref_count(path),
            "lfs":_fetch_lfs_if_available(path,fetch_lfs),"state":"ready"}


def _sync_full_clone(root: Path, source: dict[str, Any], fetch_lfs: bool) -> dict[str, Any]:
    path = root / source["checkout"]["path"]
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.exists() and not (path / ".git").exists():
        raise PortfolioError(f"{path} exists but is not a Git repository; move it manually")
    if not path.exists():
        _git(root, "clone", "--no-checkout", source["url"], str(path.relative_to(root)))
    _check_remote(path, source["url"])
    fmt = _object_format(path)
    if fmt != source["git_object_format"]:
        raise PortfolioError(f"{source['id']}: expected {source['git_object_format']}, found {fmt}")
    if _is_dirty(path):
        raise PortfolioError(f"{path} has local changes; refusing to modify it")
    _fetch_all_refs(path)
    if _git(path, "rev-parse", "--is-shallow-repository") == "true":
        _git(path, "fetch", "--unshallow", "origin", timeout=3600)
    _git(path, "cat-file", "-e", source["pinned_commit"] + "^{commit}")
    head = _git(path, "rev-parse", "HEAD", check=False)
    if head != source["pinned_commit"]:
        _git(path, "checkout", "--detach", source["pinned_commit"])
    return {"id":source["id"],"path":source["checkout"]["path"],"commit":source["pinned_commit"],
            "object_format":fmt,"refs":_ref_count(path),
            "lfs":_fetch_lfs_if_available(path,fetch_lfs),"state":"ready"}


def _source_state(root: Path, source: dict[str, Any]) -> dict[str, Any]:
    path = root / source["checkout"]["path"]
    state = {"id":source["id"],"repository":source["repository"],"path":source["checkout"]["path"],
             "expected_commit":source["pinned_commit"],"present":path.exists(),
             "object_format_expected":source["git_object_format"],"state":"not-cloned"}
    if not path.exists() or not (path / ".git").exists():
        return state
    try:
        fmt = _object_format(path)
        head = _git(path,"rev-parse","HEAD")
        shallow = _git(path,"rev-parse","--is-shallow-repository") == "true"
        state.update({"object_format_actual":fmt,"actual_commit":head,"shallow":shallow,
                      "remote_and_tag_ref_count":_ref_count(path),
                      "state":"ready" if fmt==source["git_object_format"] and head==source["pinned_commit"] and not shallow else "mismatch"})
    except PortfolioError as error:
        state.update({"state":"error","error":str(error)})
    return state


def run(root: Path, action: str, jobs: int = 4, fetch_lfs: bool = True) -> dict[str, Any]:
    root = root.expanduser().resolve()
    manifest = load_manifest(root)
    sources = manifest["sources"]
    if action == "sync":
        if not 1 <= jobs <= 16:
            raise PortfolioError("jobs must be between 1 and 16")
        _git(root,"submodule","sync","--recursive")
        _git(root,"submodule","update","--init","--recursive","--jobs",str(jobs),timeout=3600)
        results = []
        for source in sources:
            if source["git_object_format"] == "sha1":
                results.append(_sync_submodule(root,source,fetch_lfs))
            else:
                results.append(_sync_full_clone(root,source,fetch_lfs))
    else:
        results = [_source_state(root,source) for source in sources]
    return {"schema":"DAK.full-portfolio-source-status.v1","action":action,"root":str(root),
            "repositories":results,"excluded":["Ivan-VHS/Kungen"],
            "all_sources_ready":all(item["state"]=="ready" for item in results),
            "builds_or_execution_started":False}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action",choices=("validate","status","sync"))
    parser.add_argument("--root",type=Path,default=DEFAULT_ROOT)
    parser.add_argument("--jobs",type=int,default=4)
    parser.add_argument("--skip-lfs",action="store_true",help="do not fetch Git LFS objects")
    parser.add_argument("--json",action="store_true")
    args = parser.parse_args(argv)
    try:
        manifest = load_manifest(args.root.resolve())
        if args.action=="validate":
            report={"schema":"DAK.full-portfolio-source-status.v1","action":"validate","valid":True,
                    "repositories":[item["repository"] for item in manifest["sources"]],
                    "excluded":["Ivan-VHS/Kungen"]}
        else:
            report=run(args.root,args.action,args.jobs,not args.skip_lfs)
        if args.json:
            print(json.dumps(report,ensure_ascii=False,indent=2))
        else:
            print(f"Portfolio source sync: {args.action}")
            for item in report.get("repositories",[]):
                print(f"{item['state']:12} {item['id']:12} {item.get('actual_commit',item.get('commit','not cloned'))}")
            print("Excluded: Ivan-VHS/Kungen")
        if args.action=="status" and not report["all_sources_ready"]:
            return 1
        return 0
    except (PortfolioError,OSError,ValueError) as error:
        payload={"schema":"DAK.full-portfolio-source-error.v1","error":str(error)}
        print(json.dumps(payload,ensure_ascii=False,indent=2) if args.json else str(error),file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
