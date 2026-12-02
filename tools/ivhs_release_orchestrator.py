#!/usr/bin/env python3
"""Evidence-first Ivan-VHS ecosystem catalog, dependency graph and release gate.

This is repository tooling only. It does not build, execute, install, publish or
modify peer repositories. GitHub API data is captured at exact commit SHAs.
"""
from __future__ import annotations

import argparse
import base64
import hashlib
import json
import os
import re
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Mapping, Sequence

API = "https://api.github.com"
OWNER = "Ivan-VHS"
HEX40 = re.compile(r"^[0-9a-f]{40}$")
SEMVER = re.compile(r"^v?(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(?:-([0-9A-Za-z.-]+))?(?:\+[0-9A-Za-z.-]+)?$")
RELEASE_ID = re.compile(r"^IVHS-(20[0-9]{2})\.(0[1-9]|1[0-2])\.(0|[1-9][0-9]*)$")
DEFAULT_ROOT = Path(__file__).resolve().parents[1]
POLICY_PATH = Path("federation/ivhs-release-policy.v1.json")
MIGRATION_PATH = Path("federation/ivhs-migration-registry.v1.json")


class ReleaseError(RuntimeError):
    """Invalid release input or incomplete authoritative evidence."""


class GitHubAPI:
    """Small bounded GitHub REST client with pagination and injectable transport."""

    def __init__(self, token: str | None = None, timeout: int = 20, retries: int = 2):
        self.token = token or os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN")
        self.timeout = timeout
        self.retries = retries

    def get(self, url: str) -> tuple[Any, Mapping[str, str]]:
        if not url.startswith(API + "/"):
            raise ReleaseError("only api.github.com repository endpoints are permitted")
        headers = {
            "Accept": "application/vnd.github+json",
            "X-GitHub-Api-Version": "2022-11-28",
            "User-Agent": "ivhs-ecosystem-release-orchestrator/1.0",
        }
        if self.token:
            headers["Authorization"] = "Bearer " + self.token
        request = urllib.request.Request(url, headers=headers, method="GET")
        last_error: Exception | None = None
        for attempt in range(self.retries + 1):
            try:
                with urllib.request.urlopen(request, timeout=self.timeout) as response:
                    payload = response.read(20 * 1024 * 1024 + 1)
                    if len(payload) > 20 * 1024 * 1024:
                        raise ReleaseError("GitHub API response exceeds the 20 MiB safety limit")
                    return json.loads(payload.decode("utf-8")), dict(response.headers.items())
            except urllib.error.HTTPError as error:
                if error.code == 404:
                    return None, dict(error.headers.items())
                if error.code in (403, 429) and attempt < self.retries:
                    retry_after = error.headers.get("Retry-After")
                    delay = min(10, int(retry_after)) if retry_after and retry_after.isdigit() else 2 ** attempt
                    time.sleep(delay)
                    last_error = error
                    continue
                detail = error.read(4000).decode("utf-8", "replace")
                raise ReleaseError(f"GitHub API HTTP {error.code} for {url}: {detail}") from error
            except (urllib.error.URLError, TimeoutError, UnicodeDecodeError, json.JSONDecodeError) as error:
                last_error = error
                if attempt < self.retries:
                    time.sleep(2 ** attempt)
                    continue
                break
        raise ReleaseError(f"GitHub API request failed for {url}: {last_error}")

    def paginate(self, url: str, max_pages: int = 20) -> list[Any]:
        values: list[Any] = []
        current: str | None = url
        pages = 0
        while current:
            pages += 1
            if pages > max_pages:
                raise ReleaseError(f"pagination exceeded configured maximum ({max_pages})")
            payload, headers = self.get(current)
            if payload is None:
                break
            if not isinstance(payload, list):
                raise ReleaseError(f"expected a JSON array from {current}")
            values.extend(payload)
            if len(values) > 5000:
                raise ReleaseError("repository inventory exceeded the 5000-item safety limit")
            current = _next_link(headers.get("Link", ""))
        return values


def _paginate_check_runs(client: GitHubAPI, url: str, max_pages: int = 20) -> list[Any]:
    result: list[Any] = []
    current: str | None = url
    pages = 0
    while current:
        pages += 1
        if pages > max_pages:
            raise ReleaseError("check-run pagination exceeded configured maximum")
        payload, headers = client.get(current)
        if payload is None:
            break
        if not isinstance(payload, dict) or not isinstance(payload.get("check_runs"), list):
            raise ReleaseError("GitHub check-runs endpoint returned an invalid response")
        result.extend(payload["check_runs"])
        if len(result) > 5000:
            raise ReleaseError("check-run inventory exceeded the safety limit")
        current = _next_link(headers.get("Link", ""))
    return result


def _next_link(header: str) -> str | None:
    for part in header.split(","):
        match = re.search(r"<([^>]+)>\s*;\s*rel=\"next\"", part)
        if match:
            return match.group(1)
    return None


def _utc_now() -> str:
    return datetime.now(timezone.utc).replace(microsecond=0).isoformat().replace("+00:00", "Z")


def _canonical_sha256(value: Any) -> str:
    payload = json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")
    return hashlib.sha256(payload).hexdigest()


def _safe_repo_path(path: Any) -> bool:
    if not isinstance(path, str) or not path or path.startswith("/") or "\\" in path:
        return False
    parts = path.split("/")
    return all(part not in ("", ".", "..") for part in parts)


def _decode