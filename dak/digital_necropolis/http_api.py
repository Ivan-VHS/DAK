"""Loopback-only authenticated JSON API for the Digital Necropolis archive.

The API accepts bounded file uploads and returns metadata/fixity reports. It
never serves archive bytes, runs personas, or exposes host filesystem paths.
"""
from __future__ import annotations

import base64
import binascii
import hmac
import ipaddress
import json
import os
import tempfile
from dataclasses import asdict
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any
from urllib.parse import parse_qs, urlsplit

from dak.ecosystem import EvidenceGateway, EvidenceGatewayError
from dak.life_continuity import LifeContinuityService, LifeContinuityError
from .service import ArchiveError, AuthorizationError, DigitalNecropolisService

MAX_BODY_BYTES = 8 * 1024 * 1024
MAX_DECODED_UPLOAD_BYTES = 5 * 1024 * 1024


class ApiConfigurationError(ValueError):
    """Unsafe host, token, or API configuration."""


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    value: dict[str, Any] = {}
    for key, item in pairs:
        if key in value:
            raise ValueError(f"duplicate JSON field: {key}")
        value[key] = item
    return value


def create_server(
    service: DigitalNecropolisService,
    *,
    host: str = "127.0.0.1",
    port: int = 8765,
    token: str,
    lco_service: LifeContinuityService | None = None,
    evidence_gateway: EvidenceGateway | None = None,
    allowed_origins: tuple[str, ...] = (),
) -> ThreadingHTTPServer:
    try:
        address = ipaddress.ip_address(host)
    except ValueError as error:
        raise ApiConfigurationError("host must be an explicit loopback IP address") from error
    if not address.is_loopback or address.version != 4:
        raise ApiConfigurationError("Digital Necropolis API may bind only to an IPv4 loopback address")
    if isinstance(port, bool) or not isinstance(port, int) or not 0 <= port <= 65535:
        raise ApiConfigurationError("port must be an integer in 0..65535")
    if not isinstance(token, str) or len(token) < 32:
        raise ApiConfigurationError("API bearer token must contain at least 32 characters")

    normalized_origins: set[str] = set()
    if not isinstance(allowed_origins, tuple):
        raise ApiConfigurationError("allowed_origins must be an immutable tuple of exact local origins")
    for origin in allowed_origins:
        parsed_origin = urlsplit(origin)
        if (parsed_origin.scheme != "http" or parsed_origin.hostname not in {"127.0.0.1", "localhost"}
            or parsed_origin.username is not None or parsed_origin.password is not None
            or parsed_origin.path not in {"", "/"} or parsed_origin.query or parsed_origin.fragment):
            raise ApiConfigurationError("CORS origins must be exact http://127.0.0.1:<port> or http://localhost:<port> origins")
        if parsed_origin.port is None or not 1 <= parsed_origin.port <= 65535:
            raise ApiConfigurationError("CORS origin must declare an explicit port")
        normalized_origins.add(origin.rstrip("/"))

    if lco_service is None:
        lco_service = LifeContinuityService(service.root / "lco")
    if evidence_gateway is None:
        evidence_gateway = EvidenceGateway(service.root / "ecosystem-evidence")

    class Handler(BaseHTTPRequestHandler):
        server_version = "DigitalNecropolisAPI/1"
        sys_version = ""

        def log_message(self, fmt: str, *args: Any) -> None:
            # Avoid writing request tokens or estate identifiers to stdout.
            return

        def _cors(self) -> None:
            origin = self.headers.get("Origin", "").rstrip("/")
            if origin and origin in normalized_origins:
                self.send_header("Access-Control-Allow-Origin", origin)
                self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
                self.send_header("Access-Control-Allow-Headers", "Authorization, Content-Type")
                self.send_header("Access-Control-Max-Age", "300")
                self.send_header("Vary", "Origin")

        def _send(self, status: int, payload: dict[str, Any]) -> None:
            body = json.dumps(payload, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")
            self.send_response(status)
            self._cors()
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.send_header("X-Content-Type-Options", "nosniff")
            self.end_headers()
            self.wfile.write(body)

        def _authorized(self) -> bool:
            supplied = self.headers.get("Authorization", "")
            expected = "Bearer " + token
            return hmac.compare_digest(supplied.encode("utf-8"), expected.encode("utf-8"))

        def _body(self) -> dict[str, Any]:
            raw_length = self.headers.get("Content-Length")
            if raw_length is None or not raw_length.isdecimal():
                raise ValueError("Content-Length is required")
            length = int(raw_length)
            if length <= 0 or length > MAX_BODY_BYTES:
                raise ValueError("request body is empty or exceeds the configured limit")
            raw = self.rfile.read(length)
            if len(raw) != length:
                raise ValueError("request body was truncated")
            value = json.loads(raw.decode("utf-8"), object_pairs_hook=_unique_object)
            if not isinstance(value, dict):
                raise ValueError("JSON body must be an object")
            return value

        def do_OPTIONS(self) -> None:  # noqa: N802 - stdlib handler contract
            origin = self.headers.get("Origin", "").rstrip("/")
            if origin not in normalized_origins:
                self._send(403, {"error": "cors_origin_not_allowed"})
                return
            self.send_response(204)
            self._cors()
            self.send_header("Content-Length", "0")
            self.end_headers()

        def do_GET(self) -> None:  # noqa: N802 - stdlib handler contract
            parsed = urlsplit(self.path)
            path = parsed.path
            if path == "/health":
                self._send(200, {"status": "ok", "schema": "digital-necropolis.api.v1"})
                return
            if not self._authorized():
                self._send(401, {"error": "unauthorized"})
                return
            try:
                parts = [part for part in path.split("/") if part]
                if len(parts) == 4 and parts[:2] == ["v1", "estates"] and parts[3] == "assets":
                    self._send(200, {"estate_id": parts[2], "assets": service.list_assets(parts[2])})
                    return
                if len(parts) == 4 and parts[:2] == ["v1", "assets"] and parts[3] == "fixity":
                    self._send(200, asdict(service.verify_asset(parts[2])))
                    return
                if parts == ["v1", "lco", "summary"]:
                    self._send(200, lco_service.dashboard_summary())
                    return
                if parts == ["v1", "ecosystem", "evidence"]:
                    query = parse_qs(parsed.query)
                    producer = query.get("producer_id", [None])[0]
                    contract = query.get("contract_id", [None])[0]
                    limit = int(query.get("limit", ["100"])[0])
                    self._send(200, {"events": evidence_gateway.list(
                        producer_id=producer, contract_id=contract, limit=limit)})
                    return
                if len(parts) == 4 and parts[:3] == ["v1", "ecosystem", "evidence"]:
                    self._send(200, evidence_gateway.get(parts[3]))
                    return
                if parts == ["v1", "lco", "observations"]:
                    query = parse_qs(parsed.query)
                    domain = query.get("domain", [None])[0]
                    limit = int(query.get("limit", ["100"])[0])
                    self._send(200, {"observations": lco_service.list_observations(domain=domain, limit=limit)})
                    return
                if len(parts) == 4 and parts[:3] == ["v1", "lco", "observations"]:
                    self._send(200, lco_service.get_observation(parts[3]))
                    return
                if len(parts) == 4 and parts[:3] == ["v1", "lco", "sasv"]:
                    self._send(200, lco_service.get_sasv_result(parts[3]))
                    return
                if len(parts) == 3 and parts[:2] == ["v1", "personas"]:
                    self._send(200, service.get_persona_manifest(parts[2]))
                    return
                self._send(404, {"error": "not_found"})
            except LifeContinuityError as error:
                self._send(400, {"error": "lco_error", "detail": str(error)})
            except EvidenceGatewayError as error:
                self._send(400, {"error": "evidence_error", "detail": str(error)})
            except (ValueError, TypeError) as error:
                self._send(400, {"error": "invalid_request", "detail": str(error)})
            except AuthorizationError as error:
                self._send(403, {"error": "forbidden", "detail": str(error)})
            except ArchiveError as error:
                self._send(404, {"error": "archive_error", "detail": str(error)})

        def do_POST(self) -> None:  # noqa: N802 - stdlib handler contract
            if not self._authorized():
                self._send(401, {"error": "unauthorized"})
                return
            path = urlsplit(self.path).path
            parts = [part for part in path.split("/") if part]
            try:
                body = self._body()
                if path == "/v1/estates":
                    if set(body) != {"estate_id", "directive"}:
                        raise ValueError("estate request requires exactly estate_id and directive")
                    service.create_estate(body["estate_id"], body["directive"])
                    self._send(201, {"created": True, "estate_id": body["estate_id"]})
                    return

                if len(parts) == 4 and parts[:2] == ["v1", "estates"] and parts[3] == "personas":
                    allowed = {"persona_id", "model_source_ref", "capabilities"}
                    if set(body) - allowed or not {"persona_id", "model_source_ref"}.issubset(body):
                        raise ValueError("persona request has missing or unknown fields")
                    capabilities = body.get("capabilities", ["archive.read_metadata", "response.draft"])
                    if not isinstance(capabilities, list) or len(capabilities) > 8:
                        raise ValueError("capabilities must be a bounded list")
                    manifest = service.create_persona_manifest(
                        parts[2], body["persona_id"], model_source_ref=body["model_source_ref"],
                        capabilities=tuple(capabilities),
                    )
                    self._send(201, manifest)
                    return

                if len(parts) == 4 and parts[:2] == ["v1", "personas"] and parts[3] == "revoke":
                    if body:
                        raise ValueError("persona revocation does not accept a request body")
                    service.revoke_persona(parts[2])
                    self._send(200, {"persona_id": parts[2], "revoked": True})
                    return

                if parts == ["v1", "ecosystem", "evidence"]:
                    result = evidence_gateway.submit(body)
                    self._send(201, result)
                    return

                if parts == ["v1", "lco", "observations"]:
                    result = lco_service.record_observation(body)
                    self._send(201, result)
                    return
                if parts == ["v1", "lco", "sasv"]:
                    try:
                        result = lco_service.assess_sasv(**body)
                    except TypeError as error:
                        raise ValueError(f"invalid SASV request fields: {error}") from error
                    self._send(201, result)
                    return

                if len(parts) == 4 and parts[:2] == ["v1", "estates"] and parts[3] == "assets":
                    allowed = {"label", "media_type", "content_base64", "purpose", "modality",
                               "includes_third_party_data", "provenance", "asset_id"}
                    if set(body) - allowed or not {"label", "media_type", "content_base64"}.issubset(body):
                        raise ValueError("asset request has missing or unknown fields")
                    encoded = body["content_base64"]
                    if not isinstance(encoded, str) or len(encoded) > ((MAX_DECODED_UPLOAD_BYTES + 2) // 3) * 4:
                        raise ValueError("base64 upload exceeds the request limit")
                    try:
                        content = base64.b64decode(encoded, validate=True)
                    except (binascii.Error, ValueError) as error:
                        raise ValueError("content_base64 is invalid") from error
                    if not content or len(content) > MAX_DECODED_UPLOAD_BYTES:
                        raise ValueError("decoded upload is empty or too large")
                    descriptor, name = tempfile.mkstemp(prefix="api-upload-", dir=service.temporary)
                    temporary = Path(name)
                    try:
                        with os.fdopen(descriptor, "wb") as output:
                            output.write(content)
                            output.flush()
                            os.fsync(output.fileno())
                        record = service.ingest_file(
                            parts[2], temporary, label=body["label"], media_type=body["media_type"],
                            purpose=body.get("purpose", "preservation"),
                            modality=body.get("modality", "file_archive"),
                            includes_third_party_data=body.get("includes_third_party_data", False),
                            provenance=body.get("provenance"), asset_id=body.get("asset_id"),
                        )
                    finally:
                        temporary.unlink(missing_ok=True)
                    self._send(201, record)
                    return
                self._send(404, {"error": "not_found"})
            except LifeContinuityError as error:
                self._send(400, {"error": "lco_error", "detail": str(error)})
            except EvidenceGatewayError as error:
                self._send(400, {"error": "evidence_error", "detail": str(error)})
            except AuthorizationError as error:
                self._send(403, {"error": "forbidden", "detail": str(error)})
            except ArchiveError as error:
                self._send(400, {"error": "archive_error", "detail": str(error)})
            except (ValueError, TypeError, UnicodeDecodeError, json.JSONDecodeError) as error:
                self._send(400, {"error": "invalid_request", "detail": str(error)})

    server = ThreadingHTTPServer((str(address), port), Handler)
    server.daemon_threads = True
    return server
