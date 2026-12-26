"""Loopback-only client for submitting producer-asserted evidence envelopes."""
from __future__ import annotations

import argparse
import ipaddress
import json
import os
from pathlib import Path
from urllib.error import HTTPError, URLError
from urllib.parse import urlsplit
from urllib.request import Request, urlopen
from typing import Any

from .evidence_gateway import EvidenceGatewayError, MAX_ENVELOPE_BYTES, SCHEMA, _canonical


class EvidenceClientError(ValueError):
    """Evidence endpoint, credential, or submission error."""


def validate_endpoint(value: str) -> str:
    if not isinstance(value, str):
        raise EvidenceClientError("endpoint must be a URL")
    try:
        parsed = urlsplit(value)
        address = ipaddress.ip_address(parsed.hostname or "")
    except ValueError as error:
        raise EvidenceClientError("endpoint must use an explicit loopback IP address") from error
    if parsed.scheme != "http" or not address.is_loopback or address.version != 4:
        raise EvidenceClientError("evidence submissions are restricted to IPv4 loopback HTTP")
    if parsed.port is None or not 1 <= parsed.port <= 65535:
        raise EvidenceClientError("endpoint must declare a valid port")
    if parsed.username is not None or parsed.password is not None or parsed.query or parsed.fragment:
        raise EvidenceClientError("endpoint cannot contain credentials, query parameters, or fragments")
    if parsed.path not in {"", "/"}:
        raise EvidenceClientError("endpoint base path must be empty")
    return f"http://{address}:{parsed.port}"


def submit_envelope(
    envelope: dict[str, Any],
    *,
    endpoint: str,
    token: str,
    timeout_seconds: float = 5.0,
) -> dict[str, Any]:
    base = validate_endpoint(endpoint)
    if not isinstance(token, str) or len(token) < 32:
        raise EvidenceClientError("bearer token must contain at least 32 characters")
    if not isinstance(envelope, dict) or envelope.get("schema") != SCHEMA:
        raise EvidenceClientError("input must be a valid ivhs.evidence-envelope.v1 object")
    body = _canonical(envelope)
    if len(body) > MAX_ENVELOPE_BYTES:
        raise EvidenceClientError("evidence envelope exceeds the configured size limit")
    if isinstance(timeout_seconds, bool) or not isinstance(timeout_seconds, (int, float)) or not 0.1 <= timeout_seconds <= 30:
        raise EvidenceClientError("timeout_seconds must be in 0.1..30")
    request = Request(
        base + "/v1/ecosystem/evidence",
        data=body,
        method="POST",
        headers={
            "Authorization": "Bearer " + token,
            "Content-Type": "application/json",
            "Accept": "application/json",
        },
    )
    try:
        with urlopen(request, timeout=float(timeout_seconds)) as response:
            if "application/json" not in response.headers.get("Content-Type", ""):
                raise EvidenceClientError("evidence gateway returned an unexpected content type")
            result = json.loads(response.read(MAX_ENVELOPE_BYTES + 1).decode("utf-8"))
    except HTTPError as error:
        detail = error.read(2048).decode("utf-8", errors="replace")
        raise EvidenceClientError(f"evidence gateway rejected request (HTTP {error.code}): {detail}") from error
    except URLError as error:
        raise EvidenceClientError(f"cannot reach the local evidence gateway: {error.reason}") from error
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise EvidenceClientError("evidence gateway returned invalid JSON") from error
    if not isinstance(result, dict) or result.get("trust_level") != "producer_asserted_unverified":
        raise EvidenceClientError("gateway response did not preserve the unverified trust level")
    if result.get("authorizes_actions") is not False:
        raise EvidenceClientError("gateway response violates the no-authority evidence contract")
    return result


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="dak-evidence-submit")
    parser.add_argument("--envelope", required=True, type=Path, help="complete ivhs.evidence-envelope.v1 JSON file")
    parser.add_argument("--endpoint", default=os.environ.get("DAK_EVIDENCE_ENDPOINT", "http://127.0.0.1:8765"))
    parser.add_argument("--token-env", default="DAK_DN_API_TOKEN", help="environment variable containing the bearer token")
    parser.add_argument("--timeout", type=float, default=5.0)
    args = parser.parse_args(argv)
    token = os.environ.get(args.token_env, "")
    try:
        envelope = json.loads(args.envelope.read_text(encoding="utf-8"))
        result = submit_envelope(envelope, endpoint=args.endpoint, token=token, timeout_seconds=args.timeout)
    except (OSError, json.JSONDecodeError, EvidenceClientError) as error:
        parser.exit(2, f"dak-evidence-submit: {error}\n")
    print(json.dumps({
        "event_id": result["event"]["event_id"],
        "event_sha256": result["event_sha256"],
        "trust_level": result["trust_level"],
        "signature_status": result["signature_status"],
        "authorizes_actions": result["authorizes_actions"],
    }, ensure_ascii=False, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
